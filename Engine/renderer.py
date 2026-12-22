"""ASHEN scene bridge, shader composition and Apple GPU rendering."""
from bisect import bisect_right
import ctypes as ct
from pathlib import Path
import re

import numpy as np
from PIL import Image, ImageDraw, ImageFont

ENGINE = Path(__file__).resolve().parent
import moderngl as gl


def context():
    try:
        ctx = gl.create_standalone_context(require=330)
    except Exception as exc:
        raise RuntimeError(f'Cannot open the Apple GPU ({exc}). Run in a signed-in Mac desktop session with graphics access.') from exc
    renderer = ctx.info['GL_RENDERER']
    print(renderer, ctx.info['GL_VERSION'], flush=True)
    if 'Apple M' not in renderer:
        raise RuntimeError(f'Apple Silicon GPU required. Reported renderer was {renderer}')
    return ctx


def compile_scene(project, fps, profile=None):
    if profile is None:
        from native_pipeline import profile_for
        profile = profile_for(project)
    # Keep legacy frame timing and sampling while caching repeat Mac builds.
    from native_build import compile_library
    lib, info = compile_library(project, fps, precise=profile.get('local_clock', False),
                                reuse=profile.get('compile_cache', True))
    build = lib.build
    build.argtypes = [ct.c_int, ct.c_int, ct.c_int, ct.c_int, ct.c_float, ct.c_void_p,
                      ct.POINTER(ct.c_void_p), ct.POINTER(ct.c_int), ct.c_int]
    build.restype = ct.c_int
    build.build_info = info
    return build


def sample_pattern(n, balanced):
    # Pixel-space offsets in [-.5,.5]. Keep the shutter order independent.
    # The old 5*i mod n sequence collapses to a diagonal for n=4 and one
    # scanline for multiples of five.
    if balanced and n in (4,8):
        x,y = {4:((-3,3,-1,1),(-1,1,3,-3)),
               8:((-7,-1,3,5,7,1,-3,-5),(-5,7,5,-7,1,-3,-1,3))}[n]
        return [(a/(2*n),b/(2*n)) for a,b in zip(x,y)]
    step = 5
    if balanced:
        from math import gcd
        while gcd(n,step)!=1:
            step += 1
    return [((2*i+1-n)/(2*n),(2*(step*i%n)+1-n)/(2*n)) for i in range(n)]


def shutter_map(config,mode):
    exposure = {}
    for span in config.get('shutter_intervals', []):
        if span.get('mode',mode)==mode:
            fraction = float(span['fraction'])
            if not 0<=fraction<=1:
                raise ValueError('Shutter fraction must be in [0, 1]')
            for frame in range(span['start'],span['end']):
                exposure[frame]=fraction
    for frame in config.get('shutter_locks',[]):
        exposure[frame]=0.
    return exposure


def shutter_offset(exposure,frame,sub,n):
    return exposure.get(frame,.43)*((sub+.5)/n-.5)


def check_camera(cam,shot,frame):
    axes = cam[1:4,:3]
    if (not np.isfinite(cam).all() or cam[0,3]<=0 or cam[1,3]<=0 or cam[2,3]<=0
        or np.max(np.abs(axes@axes.T-np.eye(3)))>2e-4):
        raise ValueError(f'Invalid camera basis, focus, aperture or lens at shot {shot}, frame {frame}')


def shader(project, name):
    def source(name, optional=False):
        for folder in [project / 'Look', ENGINE / 'Shaders']:
            path = folder / name
            if path.is_file():
                return path.read_text() + '\n'
        if optional:
            return ''
        raise FileNotFoundError(name)
    return re.sub(r'#include "(\w+)"', lambda m: source(m[1]+'.glsl', True), source(name))


def title_image(size, title, subtitle):
    w, h = size
    im = Image.new('RGB', size, (2, 3, 4))
    draw = ImageDraw.Draw(im)
    for text, y, height, spacing in [(title, .47, .062, .024), (subtitle, .59, .012, .005)]:
        font = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', int(height*w))
        x = (w - sum(font.getlength(c)+w*spacing for c in text) + w*spacing)/2
        for c in text:
            draw.text((x, h*y), c, font=font, fill=(229, 222, 204), anchor='lm')
            x += font.getlength(c)+w*spacing
    return im


class Renderer:
    def __init__(self, project, config, width, scale, samples, mode, prepared=None):
        self.config = config
        self.cuts = config['cuts'] + [config['frames']]
        self.w, self.h = width, width*9//16
        self.samples, self.mode = samples, mode
        self.exposure = shutter_map(config,mode)
        self.profile = config.get('native_pipeline',{})
        self.pattern = sample_pattern(samples,self.profile.get('balanced_samples',False))
        self.build = prepared[0] if prepared else compile_scene(project, config['fps'],self.profile)
        self.cam = np.zeros((18, 4), 'f4')
        self.ptr = ct.c_void_p()
        self.opaque = ct.c_int()
        ctx = self.ctx = prepared[1] if prepared else context()
        size = (self.w*scale, self.h*scale)
        common = shader(project, 'common.glsl')

        # Specialise only opted-in modes so the driver can discard unrelated
        # material branches before the graphics pipeline is compiled.
        specialised = mode in config.get('specialise_surface_modes', [])
        def program(vert, frag=None):
            define = f'#define ASHEN_MODE {int(mode)}\n' if specialised and frag in ('surface.frag', 'post.frag') else ''
            return ctx.program(vertex_shader=common+shader(project, vert),
                               fragment_shader=common+define+(shader(project, frag) if frag else 'void main(){}'))

        self.sh = program('shadow.vert')
        self.pr = program('scene.vert', 'surface.frag')
        self.post = program('fullscreen.vert', 'post.frag')
        self.vbo = ctx.buffer(reserve=128*1024**2, dynamic=True)
        self.shadow = ctx.vertex_array(self.sh, [(self.vbo, '4f 48x', 'pos')])
        self.main = ctx.vertex_array(self.pr, [(self.vbo, '4f 4f 4f 4f', 'pos', 'nor', 'col', 'local')])
        self.screen = ctx.vertex_array(self.post, [])
        self.shadows = []
        for resolution in (3072, 2048):
            depth = ctx.depth_texture((resolution, resolution))
            depth.compare_func = ''
            self.shadows.append((depth, ctx.framebuffer(depth_attachment=depth)))
        # Alpha carries linear camera depth. Depth derivatives for fine contact
        # shadows can need more precision than half floats at room distances.
        self.hdr = ctx.texture(size, 4, dtype='f4' if config.get('full_precision_depth') else 'f2')
        self.hdr.repeat_x = self.hdr.repeat_y = False
        self.scene = ctx.framebuffer([self.hdr], ctx.depth_renderbuffer(size))
        precision = 'f4' if self.profile.get('float_accumulation') else 'f2'
        self.finish = ctx.simple_framebuffer((self.w, self.h), components=4, dtype=precision)

        def texture(path):
            with Image.open(path) as src:
                im = src.convert('RGB')
            tex = ctx.texture(im.size, 3, im.tobytes())
            tex.build_mipmaps()
            return tex

        self.atlas = texture(project / config['atlas'] if 'atlas' in config else ENGINE / 'Materials/atlas.png')
        self.decal = None
        if 'decal' in self.pr or 'decal' in self.post:
            self.decal = texture(project / config['decal'])
            for program_with_art in (self.pr, self.post):
                if 'decal' in program_with_art:
                    program_with_art['decal'] = 6
        # Optional film-owned surface maps share the renderer's mipmap policy.
        self.surface_maps = {}
        for unit, (name, path) in enumerate(config.get('surface_maps', {}).items(), 7):
            for program_with_map in (self.pr, self.post):
                if name in program_with_map:
                    program_with_map[name] = unit
                    if unit not in self.surface_maps:
                        self.surface_maps[unit] = texture(project / path)
        self.water = ctx.texture((self.w//2, self.h//2), 4, dtype='f2')
        self.water.repeat_x = self.water.repeat_y = False
        self.pond = ctx.framebuffer([self.water], ctx.depth_renderbuffer(self.water.size))
        self.pond.clear()
        self.water.build_mipmaps()
        for key, value in dict(atlas=1, depthMap=2, fillMap=3, room=4, wet=5, viewport=size).items():
            if not specialised or key in self.pr:
                self.pr[key] = value
        self.post['source'] = 0
        if 'sunDepth' in self.post:
            self.post['sunDepth'] = 2
        self.capture(program('probe.vert', 'probe.frag'))
        self.card = config.get('title_card')
        if self.card:
            self.title = title_image((self.w, self.h), config['title'], self.card.get('subtitle', ''))
            self.black = Image.new('RGB', self.title.size)

    def geometry(self, frame, offset, mode):
        shot = bisect_right(self.cuts, frame)
        start, end = self.cuts[shot-1:shot+1]
        count = self.build(shot, start, end, frame, offset,
                           self.cam.ctypes.data, ct.byref(self.ptr), ct.byref(self.opaque), mode)
        if self.profile:
            if (count<0 or count%3 or not 0<=self.opaque.value<=count
                or self.opaque.value%3 or (count and not self.ptr.value)):
                raise ValueError(f'Invalid scene vertex range at frame {frame}')
            if mode!=6:
                check_camera(self.cam,shot,frame)
        if count:
            buf = (ct.c_ubyte*(count*64)).from_address(self.ptr.value)
            if len(buf) > self.vbo.size:
                self.vbo.orphan(len(buf)+8000000)
            self.vbo.write(buf)
        if mode != 6 and not self.cam[1, 3] > 0:
            raise ValueError(f'No camera for shot {shot}, frame {frame}')
        return count

    def capture(self, program):
        ctx = self.ctx
        vao = ctx.vertex_array(program, [(self.vbo, '4f 4f 4f 16x', 'pos', 'nor', 'col')])
        self.cube = ctx.texture_cube((768, 768), 4, dtype='f2')
        face = ctx.simple_framebuffer((768, 768), components=4, dtype='f2')
        self.geometry(self.config.get('probe_frame', 0), 0, 6)
        ctx.enable_only(gl.DEPTH_TEST)
        directions = [((1,0,0),(0,-1,0)), ((-1,0,0),(0,-1,0)), ((0,1,0),(0,0,1)),
                      ((0,-1,0),(0,0,-1)), ((0,0,1),(0,-1,0)), ((0,0,-1),(0,-1,0))]
        for j, (forward, up) in enumerate(directions):
            face.use()
            face.clear(depth=1)
            program['forward'], program['up'], program['right'] = forward, up, tuple(np.cross(forward, up))
            if self.opaque.value:
                vao.render(vertices=self.opaque.value)
            self.cube.write(j, face.read(components=4, dtype='f2'))
        self.cube.build_mipmaps()
        self.cube.use(4)
        for unit, tex in self.surface_maps.items():
            tex.use(unit)
        vao.release()
        face.release()
        program.release()

    def camera(self, program):
        if 'C' in program:
            program['C'].write(self.cam.tobytes()[:16*program['C'].array_length])

    def sample(self, frame, sub):
        ctx, n = self.ctx, self.samples
        offset = shutter_offset(self.exposure,frame,sub,n)
        count = self.geometry(frame, offset, self.mode)
        self.frame_triangles.append(count // 3)
        opaque = self.opaque.value
        ctx.enable_only(gl.DEPTH_TEST)
        self.camera(self.sh)
        for ix, (depth, fb) in enumerate(self.shadows):
            fb.use()
            fb.clear(depth=1)
            self.sh['cascade'] = ix
            if opaque:
                self.shadow.render(vertices=opaque)
            depth.use(ix+2)
        dx,dy = self.pattern[sub]
        self.pr['jitter'].value = (2*dx/self.w,2*dy/self.h)
        self.camera(self.pr)
        self.atlas.use(1)
        self.cube.use(4)
        for unit, tex in self.surface_maps.items():
            tex.use(unit)
        if self.decal is not None:
            self.decal.use(6)
        if 'floor_shots' not in self.config or int(self.cam[4,0]) in self.config['floor_shots']:
            self.atlas.use(5)
            self.pond.use()
            self.pond.clear(depth=1)
            self.pr['floorPass'] = 1
            if opaque:
                self.main.render(vertices=opaque)
            self.water.build_mipmaps()
        self.scene.use()
        self.scene.clear(.003, .005, .009, 32., depth=1)
        self.water.use(5)
        self.pr['floorPass'] = 0
        if opaque:
            self.main.render(vertices=opaque)
        if count > opaque:
            ctx.enable(gl.BLEND)
            ctx.blend_func = gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA, gl.ZERO, gl.ONE
            self.main.render(first=opaque, vertices=count-opaque)
        ctx.enable_only(gl.BLEND)
        ctx.blend_func = gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA
        self.post['blend'] = 1/(sub+1)
        self.finish.use()
        self.hdr.build_mipmaps(max_level=7)
        self.hdr.use(0)
        self.camera(self.post)
        self.screen.render(vertices=3)

    def frame(self, i):
        self.frame_triangles = []
        c = self.card
        if c and i >= c['start']:
            self.frame_triangles = [0] * self.samples
            end = self.config['frames']-c.get('black', 0)
            alpha = min(1, (i-c['start'])/c['fade_in'], max(0, (end-i)/c['fade_out']))
            return Image.blend(self.black, self.title, alpha).tobytes()
        for sub in range(self.samples):
            self.sample(i, sub)
        pixels = self.finish.read(components=3, alignment=1)
        error = self.ctx.error
        if error != 'GL_NO_ERROR':
            raise RuntimeError(f'{error} at frame {i}')
        return pixels
