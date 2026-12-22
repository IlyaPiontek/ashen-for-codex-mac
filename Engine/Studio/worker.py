"""Blender-only, offline worker. Recipes are data. Never load a film's Python."""
import json
import math
import os
from pathlib import Path
import sys
import time

import bpy
import bmesh
from mathutils import Vector
from bpy_extras.object_utils import world_to_camera_view

sys.path.insert(0, str(Path(__file__).resolve().parent))
from device import select

job = Path(sys.argv[-1]).resolve()
request = json.loads(job.read_text())
root = job.parent
manifest = json.loads((root/'manifest.json').read_text())
cfg, spec = manifest['film'], manifest['recipe']
if spec.get('actors'):
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
    from Human import blender_actor
V = lambda a: Vector(a) * .001

def save(path, data):
    tmp = path.with_suffix('.partial')
    tmp.write_text(json.dumps(data, allow_nan=False, separators=(',', ':')))
    tmp.replace(path)

def blend(name):
    bpy.context.preferences.filepaths.save_version = 0
    temp = root / 'saving.blend'
    bpy.ops.wm.save_as_mainfile(filepath=str(temp), compress=True, check_existing=False)
    temp.replace(root/name)

def reopen(name):
    bpy.ops.wm.open_mainfile(filepath=str(root/name), load_ui=False, use_scripts=False)
    return bpy.context.scene

def obj(name, data, at):
    ob = bpy.data.objects.new(name, data)
    bpy.context.scene.collection.objects.link(ob)
    ob.location = V(at)
    return ob

def part(p):
    """Machine closed annuli or solid stock with a real edge radius."""
    mesh = bpy.data.meshes.new(p['id'])
    bm = bmesh.new()
    if 'size' in p:
        bmesh.ops.create_cube(bm, size=1)
        bmesh.ops.scale(bm, vec=V(p['size']), verts=list(bm.verts))
    else:
        n, outer, inner = p['segments'], p['r'], p['inner']
        if not (3 <= n <= 1024 and 0 <= inner < outer and p['length'] > 0):
            raise ValueError(f"{p['id']} invalid section")
        rings = []
        for r in ([outer,inner] if inner else [outer]):
            for side in (-.5,.5):
                row = []
                for i in range(n):
                    a = 2*math.pi*i/n
                    point = (r*math.cos(a),r*math.sin(a),p['length']*side)
                    if p['axis']=='X':
                        point = (point[2],point[0],point[1])
                    row.append(bm.verts.new(V(point)))
                rings.append(row)
        def join(a,b):
            for i in range(n):
                f = bm.faces.new([a[i-1],a[i],b[i],b[i-1]])
                f.smooth = n>16 and (a is rings[0] or a is rings[-1])
        join(*rings[:2])
        if inner:
            join(rings[1],rings[3])
            # Planar end faces stay flat.
            join(rings[3],rings[2])
            join(rings[2],rings[0])
        else:
            bm.faces.new(list(reversed(rings[0])))
            bm.faces.new(rings[1])
    bm.normal_update()
    if p['bevel']:
        edges = [e for e in bm.edges if e.calc_face_angle() > .35]
        result = bmesh.ops.bevel(bm,geom=edges,offset=p['bevel']*.001,
                                 segments=4,affect='EDGES',clamp_overlap=True)
        for f in result['faces']:
            f.smooth = True
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    ob = obj(p['id'],mesh,p['at'])
    ob['material_id'] = p['material']
    ob['group'] = p.get('group',p['id'])
    if 'r' in p:
        ob['inner'] = p['inner']
        ob['outer'] = p['r']
    return ob

def geometry():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.unit_settings.system = 'METRIC'
    s.unit_settings.length_unit = 'MILLIMETERS'
    for p in spec['parts']:
        part(p)
    for i,asset in enumerate(spec['imports']):
        before = set(s.objects)
        bpy.ops.import_scene.gltf(filepath=str(root/f'asset{i}.glb'),import_pack_images=True)
        new = set(s.objects)-before
        for ob in new:
            if ob.type not in ('MESH','EMPTY','ARMATURE'):
                raise ValueError(f"{ob.name}: import expects mesh/rig assets only")
            if not ob.parent:
                ob.location += V(asset['at'])
                ob['group'] = asset['id']
    bpy.context.view_layer.update()
    errors, stats = [], {}
    for ob in s.objects:
        if ob.type != 'MESH':
            continue
        bm = bmesh.new()
        bm.from_mesh(ob.data)
        holes = sum(not e.is_manifold for e in bm.edges)
        normals = sum(not e.is_contiguous for e in bm.edges)
        degenerate = sum(f.calc_area()<1e-16 for f in bm.faces)
        volume = bm.calc_volume(signed=True)
        if holes or normals or degenerate or volume<=0:
            errors.append(f"{ob.name}: {holes} nonmanifold edges, {normals} inconsistent edges, "
                          f"{degenerate} degenerate faces, volume {volume*1e9:.4f} mm3")
        bm.free()
        stats[ob.name] = dict(triangles=len(ob.data.loop_triangles),
                              size_mm=list(ob.dimensions*1000),volume_mm3=volume*1e9)
    for name,i,want in spec['constraints'].get('sizes',[]):
        got = stats[name]['size_mm'][i]
        if abs(want-got)>.01:
            errors.append(f'{name} dimension {i}: {got:.4f} vs {want} mm')
    save(root/'mesh.json',dict(objects=stats,errors=errors))
    if errors:
        raise ValueError(errors[:3])
    # Open garment seams are checked by the actor importer separately.
    # Preserve the closed-stock tests above unchanged for machine parts.
    if spec.get('actors'):
        blender_actor.load(s,root,spec['actors'],cfg['fps'])
    blend('geometry.blend')

def shader(name,props):
    color, metal, rough, *brushed = props
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*color,1)
    mat.use_nodes = True
    t = mat.node_tree
    bs = t.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value = (*color,1)
    bs.inputs['Metallic'].default_value = metal
    bs.inputs['Roughness'].default_value = rough
    if brushed:
        coord = t.nodes.new('ShaderNodeTexCoord')
        scale = t.nodes.new('ShaderNodeVectorMath')
        scale.operation = 'MULTIPLY'
        scale.inputs[1].default_value = (2600,26,26)
        noise = t.nodes.new('ShaderNodeTexNoise')
        noise.inputs['Scale'].default_value = 1
        noise.inputs['Detail'].default_value = 2
        adjust = t.nodes.new('ShaderNodeMapRange')
        adjust.inputs['To Min'].default_value = rough-.08*brushed[0]
        adjust.inputs['To Max'].default_value = rough+.08*brushed[0]
        t.links.new(coord.outputs['Object'],scale.inputs[0])
        t.links.new(scale.outputs[0],noise.inputs[0])
        t.links.new(noise.outputs['Fac'],adjust.inputs[0])
        t.links.new(adjust.outputs[0],bs.inputs['Roughness'])
        bs.inputs['Anisotropic'].default_value = .27*brushed[0]
    return mat

def animate(s):
    cam = spec['camera']
    c = obj('Shot',bpy.data.cameras.new('Lens'),cam['from'])
    s.camera = c
    c.data.lens = cam['lens']
    c.data.clip_start = cam['near']*.001
    c.data.clip_end = cam['far']*.001
    c.rotation_mode = 'QUATERNION'
    tracks = json.loads((root/'motion.json').read_text())
    for ob in list(s.objects):
        group = ob.get('group')
        if group in spec['offsets']:
            ob.location += V(spec['offsets'][group])
        if group in tracks:
            start = ob.location.copy()
            for f,delta in enumerate(tracks[group],1):
                ob.location = start+V(delta)
                ob.keyframe_insert('location',frame=f)
    for f in range(1,cfg['frames']+1):
        u = (f-1)/max(1,cfg['frames']-1)
        t = u*u*(3-2*u)
        c.location = V(cam['from']).lerp(V(cam['to']),t)
        aim = V(cam['aim']).lerp(V(cam['endAim']),t)
        c.rotation_quaternion = (aim-c.location).to_track_quat('-Z','Y')
        c.keyframe_insert('location',frame=f)
        c.keyframe_insert('rotation_quaternion',frame=f)
    s.frame_set(1)

def measure(s):
    con = spec['constraints']
    rows, errors, start = [], [], {}
    objects = s.objects
    for f in range(1,cfg['frames']+1):
        s.frame_set(f)
        dg = bpy.context.evaluated_depsgraph_get()
        bounds, pos, visible = {}, {}, {}
        triangles = 0
        for ob in objects:
            if ob.type != 'MESH' and ob != s.camera:
                continue
            o = ob.evaluated_get(dg)
            if (not all(math.isfinite(x) for row in o.matrix_world for x in row)
                    or min(o.matrix_world.to_scale())<=0):
                raise ValueError(f"{f}: {o.name} invalid transform")
            pos[o.name] = o.matrix_world.translation*1000
            if o.type != 'MESH':
                continue
            triangles += len(o.data.loop_triangles)
            corners = [o.matrix_world@Vector(v) for v in o.bound_box]
            bounds[o.name] = [min(v.z for v in corners)*1000,max(v.z for v in corners)*1000]
            if o.name not in con.get('visible',[]):
                continue
            cam = s.camera
            projected = [world_to_camera_view(s,cam,v) for v in corners]
            if any(not (cam.data.clip_start < v.z < cam.data.clip_end and
                        0<v.x<1 and 0<v.y<1) for v in projected):
                # A rotated box may run past the silhouette. Check the actual contour.
                for v in o.data.vertices:
                    q = world_to_camera_view(s,cam,o.matrix_world@v.co)
                    if not (cam.data.clip_start < q.z < cam.data.clip_end and 0<q.x<1 and 0<q.y<1):
                        errors.append(f'{f} {o.name} clipped')
                        break
            eye = cam.matrix_world.translation
            visible[o.name] = False
            verts = o.data.vertices
            for i in range(0,len(verts),max(1,len(verts)//96)):
                dest = o.matrix_world@verts[i].co
                direction = dest.lerp(o.matrix_world.translation,.001)-eye
                hit = s.ray_cast(dg,eye,direction.normalized())[4]
                if hit and hit.name==o.name:
                    visible[o.name] = True
                    break
        for name in con.get('visible',[]):
            if not visible.get(name):
                errors.append(f'{f} {name} occluded or missing')
        if f == 1:
            start = pos
        for name in con.get('stationary',[]):
            if (pos[name]-start[name]).length>.01:
                errors.append(f'{f} {name} moved')
        gaps, clearances = {}, {}
        for a,b,tol in con.get('contact',[]):
            gap = bounds[a][0]-bounds[b][1]
            gaps[a] = round(gap,5)
            if abs(gap)>tol:
                errors.append(f'{f} {a} to {b} gap {gap:.4f} mm (limit {tol})')
        for a,b,tol,want in con.get('coaxial',[]):
            drift = math.hypot(*(pos[a]-pos[b])[1:])
            clearance = objects[a]['inner']-objects[b]['outer']-drift
            clearances[a] = round(clearance,5)
            if drift>tol or abs(clearance-want)>tol:
                errors.append(f'{f} {a}/{b} offset {drift:.4f}, radial gap {clearance:.4f} mm')
        travel = None
        if con.get('travel'):
            name,axis,want,tol = con['travel']
            travel = (pos[name]-start[name])[axis]
            if f==cfg['frames'] and abs(travel-want)>tol:
                errors.append(f'{name} stroke {travel:.4f} mm')
        rows.append(dict(frame=f,gaps=gaps,clearances=clearances,visible=visible,
                         triangles=triangles,travel=travel,camera=list(pos[s.camera.name])))
        if spec.get('actors'):
            rows[-1]['actors']=blender_actor.sample(s,dg,spec['actors'],f)
    save(root/'checks.json',dict(frames=rows,errors=errors))
    s.frame_set(1)
    if errors and not request.get('fixture'):
        raise ValueError(errors[:4])

def build():
    if not (root/'geometry.blend').exists():
        geometry()
    s = reopen('geometry.blend')
    s.frame_start,s.frame_end,s.render.fps = 1,cfg['frames'],cfg['fps']
    s.render.resolution_x,s.render.resolution_y = 1920,1080
    s.render.resolution_percentage = 100
    mats = {name:shader(name,props) for name,props in spec['materials'].items()}
    for o in s.objects:
        if 'material_id' in o:
            o.data.materials.append(mats[o['material_id']])
    animate(s)
    if spec.get('actors'):
        blender_actor.animate(s,spec['actors'])
    s.world = bpy.data.worlds.new('Studio')
    s.world.color = spec['world']
    for name,at,aim,w,h,power,col in spec['lights']:
        light = bpy.data.lights.new(name,'AREA')
        light.shape = 'RECTANGLE'
        light.energy,light.size,light.size_y,light.color = power,w*.001,h*.001,col
        o = obj(name,light,at)
        o.rotation_euler = (V(aim)-o.location).to_track_quat('-Z','Y').to_euler()
    black = shader('negative fill',[[.001]*3,0,1])
    for i,(x,y,z,w,h) in enumerate(spec['cards']):
        o = part(dict(id=f'flag{i}',at=[x,y,z],size=[w,1,h],bevel=0,material='black'))
        o.data.materials.append(black)
        o.visible_camera = o.visible_shadow = o.visible_diffuse = False
    s.view_settings.view_transform = cfg['color']
    s.render.engine = 'CYCLES'
    s.cycles.seed = cfg['seed']
    s.cycles.use_animated_seed = False
    s.cycles.use_adaptive_sampling = False
    s.cycles.use_denoising = True
    s.cycles.max_bounces = 6
    s.render.use_motion_blur = bool(cfg['shutter'])
    s.render.motion_blur_shutter = cfg['shutter']
    s.render.image_settings.file_format = 'PNG'
    s.render.image_settings.color_mode = 'RGB'
    s.render.image_settings.color_depth = '16'
    s.render.image_settings.compression = 18
    quality(s,cfg['master'])
    measure(s)
    s.render.filepath = '//manual/'
    blend('scene.blend')
    if not request.get('fixture'):
        bpy.ops.object.select_all(action='DESELECT')
        for ob in s.objects:
            if ob.visible_camera and ob.type!='LIGHT':
                ob.select_set(True)
        bpy.ops.export_scene.gltf(filepath=str(root/'viewport.glb'),use_selection=True,
            export_format='GLB',export_cameras=True,export_yup=True,export_frame_range=True,
            export_animations=True,export_animation_mode='SCENE',export_force_sampling=True)
        save(root/'limitations.json',dict(approximate=['AgX','Cycles reflections and shadows',
            'brushed roughness and anisotropy','motion blur','studio light rig and flags'],
            baked='GLB transforms sampled each frame. Rigid motion supported. Check imported rigs manually.',
            unsupported=['procedural effects','particles','live constraints']))

def quality(s,q):
    s.render.resolution_x = q['width']
    s.render.resolution_y = q['width']*9//16
    s.cycles.samples = q['samples']

def render():
    s = reopen('scene.blend')
    devices = select(manifest['device']['kind'])
    if devices != manifest['device']['devices']:
        raise RuntimeError('Render device changed. Rerun doctor.')
    # Metal on 4.5.18 can retain stale glossy shading across the start of motion.
    # Keep one process but rebuild Cycles render data at every exposure.
    s.render.use_persistent_data = False
    quality(s,request['quality'])
    dest = root/request['folder']
    if dest.resolve().parent!=root:
        raise ValueError('Unsafe output folder')
    for f in request['frames']:
        start = time.monotonic()
        s.frame_set(f)
        s.render.filepath = str(dest/'pending.png')
        bpy.ops.render.render(write_still=True)
        (dest/'pending.png').replace(dest/f'{f:04}.png')
        save(dest/f'{f:04}.time',dict(frame=f,devices=devices,seconds=round(time.monotonic()-start,4)))
        print('ASHEN frame',f,devices,flush=True)

if request['build']:
    build()
if request['frames']:
    render()
