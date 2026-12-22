"""Streaming scan, deterministic evidence selection and ASHEN delivery."""
import json
from pathlib import Path
import subprocess
import time

import numpy as np
from PIL import Image, ImageDraw, ImageFont
import PIL
import breakdown
import cli
from .core import atomic, digest, fail, local, read, sha, verify

def selected(cfg,policy):
    anchors = set(policy.get('events',[]))
    for f in policy.get('bursts',[]):
        anchors.update(range(f-1,f+2))
    for a,b in zip(cfg['cuts'],cfg['cuts'][1:]+[cfg['frames']]):
        anchors.update(round(x) for x in np.linspace(a+1,b,min(5,b-a)))
    for a,b in policy.get('transitions',[]):
        anchors.update((a,b))
    return sorted(f for f in anchors if 1<=f<=cfg['frames'])

def measure(images):
    rows,prev = [],None
    for f,img in enumerate(images,1):
        gray = np.asarray(img.convert('L').resize((192,108),Image.Resampling.BOX),dtype=float)
        row = dict(frame=f,mean=round(float(gray.mean()),4))
        if prev is not None:
            diff = abs(gray-prev)
            patch = diff.reshape(9,12,16,12).mean(axis=(1,3))
            y,x = np.unravel_index(patch.argmax(),patch.shape)
            row.update(delta=round(float(diff.mean()),5),peak=round(float(patch.max()),4),
                       region=[int(x),int(y)])
        rows.append(row)
        prev = gray
    return rows

def analyze(rows,cfg,policy):
    """Derive local baselines per continuous shot. Holds/cuts never contaminate the median."""
    flags = []
    exempt = set()
    for a,b in policy.get('holds',[])+policy.get('transitions',[]):
        exempt.update(range(a,b+2))
    for a,b in zip(cfg['cuts'],cfg['cuts'][1:]+[cfg['frames']]):
        sample = [r for r in rows[a+1:b] if r['frame'] not in exempt]
        if not sample:
            continue
        for i,r in enumerate(sample):
            f = r['frame']
            why = []
            if r['delta']==0:
                why.append('repeat')
            if abs(r['mean']-rows[f-2]['mean'])>policy['exposure']:
                why.append('exposure')
            neighbors = sample[max(0,i-5):i]+sample[i+1:i+6]
            for key,minimum in [('delta',policy['motionFloor']),('peak',24)]:
                if neighbors and r[key]>max(minimum,policy['deltaRatio']*np.median([n[key] for n in neighbors])):
                    why.append(key)
            if why:
                flags.append(dict(frame=f,reasons=why,region=r['region'],
                    inspect=list(range(max(a+1,f-1),min(b,f+1)+1))))
    return flags

def sequence(folder,frames,size):
    for f in frames:
        p = folder/f'{f:04}.png'
        with Image.open(p) as im:
            if im.size!=tuple(size):
                fail(f'{p} dimensions changed')
            yield im.convert('RGB')

def decode(movie,size,frames,save_frames=()):
    width,height = size
    count = width*height*3
    with subprocess.Popen(['ffmpeg','-v','error','-xerror','-i',movie,'-map','0:v:0',
                           '-fps_mode','passthrough','-pix_fmt','rgb24','-f','rawvideo','-'],
                          stdout=subprocess.PIPE) as proc:
        try:
            for f in frames:
                data = proc.stdout.read(count)
                if len(data)!=count:
                    fail(f'Missing decoded frame {f}')
                im = Image.frombytes('RGB',tuple(size),data)
                if f in save_frames:
                    im.save(movie.parent/f'decoded-{f:04}.png')
                yield im
            if proc.stdout.read(1) or proc.wait():
                fail('Wrong decoded length or decoder error')
        finally:
            if proc.poll() is None:
                proc.terminate()

def probe(movie,cfg,size):
    data = json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams',
                  '-of','json',movie]))
    video, = [s for s in data['streams'] if s['codec_type']=='video']
    audio = [s for s in data['streams'] if s['codec_type']=='audio']
    n,fps = cfg['frames'],cfg['fps']
    if (int(video['nb_frames'])!=n or [video['width'],video['height']]!=list(size)
        or abs(float(video['duration'])-n/fps)>.001 or
        any(video.get(k)!='bt709' for k in ('color_space','color_transfer','color_primaries'))):
        fail('Output count, duration, dimensions or color mismatch')
    if bool(audio)!=bool(cfg.get('audio')) or any(abs(float(t['start_time']))>.03 or
            abs(float(t['duration'])-n/fps)>.05 for t in audio):
        fail('Audio presence, offset or length mismatch')
    if audio:
        subprocess.run(['ffmpeg','-v','error','-xerror','-i',movie,'-map','0:a','-f','null','-'],check=True)
    pts = json.loads(subprocess.check_output(['ffprobe','-v','error','-select_streams','v:0',
        '-show_entries','frame=best_effort_timestamp_time','-of','json',movie]))['frames']
    if len(pts)!=n or any(abs(float(p['best_effort_timestamp_time'])-i/fps)>.0001 for i,p in enumerate(pts)):
        fail('Nonuniform video timestamps')
    return data['streams']

def sheet(folder,frames,source=''):
    cols = min(3,len(frames))
    im = Image.new('RGB',(cols*384,((len(frames)+cols-1)//cols)*241),'#12181e')
    draw = ImageDraw.Draw(im)
    font = ImageFont.load_default(size=15)
    for i,f in enumerate(frames):
        x,y = i%cols*384,i//cols*241
        with Image.open(folder/f'{source}{f:04}.png') as pic:
            im.paste(pic.resize((384,216),Image.Resampling.LANCZOS),(x,y+24))
        draw.text((x+10,y+3),f'{folder.name.upper()}   /   {f:03}',fill='#ffe4b2',font=font)
    im.save(folder/(source+'contact.png'))

def report(path,m,preset,frames,start,encode=0,streams=None,draw_seconds=0):
    cfg = m['film']
    dest = path/preset
    width = cfg[preset]['width']
    rows = read(path/'checks.json')['frames']
    stats = breakdown.summarize([c+1 for c in cfg['cuts']],frames,
                                [[rows[f-1]['triangles']] for f in frames],m['construction'])
    stats['languages'] = {'Python 3':'ASHEN, Blender scene, checks and export',
                          'C/C++ and Metal':'Blender Cycles and FFmpeg / VideoToolbox',
                          'JavaScript':'optional local Three.js review'}
    meta = dict(action=preset if streams else 'proof',fps=cfg['fps'],size=[width,width*9//16],
                renderer='Cycles '+m['device']['kind']+' '+' '.join(m['device']['devices']),
                samples=cfg[preset]['samples'],breakdown=stats,streams=streams,
                audio='AAC' if streams and cfg.get('audio') else 'silent' if streams else 'stills',
                render_and_encode_seconds=round(draw_seconds+encode,3),encode_seconds=round(encode,3),
                total_seconds=round(time.monotonic()-start,3),worker_seconds=round(draw_seconds,3))
    work = [e for e in read(path/'usage.json')['events']
            if e['action']=='render' and e['preset']==preset]
    meta['shared_worker_seconds'] = round(sum(e['worker_wall'] for e in work),3)
    meta['frame_seconds'] = round(sum(e['local_render_seconds'] for e in work),3)
    atomic(dest/'report.json',meta)
    atomic(dest/'Breakdown.md',breakdown.report(cfg['title'],meta)+
           f"\nWorker {draw_seconds:.3f} s including setup and verified reuse. Encode {encode:.3f} s. "
           f"Geometry counted once per evaluated frame, constant across rigid shutter samples. "
           f"Cumulative worker wall time including earlier proofs and interrupted work "
           f"{meta['shared_worker_seconds']} s. Completed frames {meta['frame_seconds']} s. "
           f"These measurements overlap this run. See ../usage.json.\n")

def export_key(m,preset,files):
    cfg = m['film']
    versions = [subprocess.check_output([exe,'-version']).splitlines()[0].decode()
                for exe in ('ffmpeg','ffprobe')]
    return digest(m['keys'][preset],files,m['assets'].get(cfg.get('audio')),versions,
                  sha(Path(cli.__file__)),sha(Path(__file__)),np.__version__,PIL.__version__,cfg['cuts'])

def assemble(project,path,m,preset,start,draw_seconds):
    cfg,policy = m['film'],m['recipe']['policy']
    folder = path/preset
    n = cfg['frames']
    frames = list(range(1,n+1))
    w = cfg[preset]['width']
    size = (w,w*9//16)
    hashes = read(path/'cache.json')[preset]['files']
    key = export_key(m,preset,hashes)
    state = read(folder/'delivery.json',{})
    if state.get('key')==key and verify(folder,state['files']) and state['policy']==digest(policy):
        return True
    movie = folder/'movie.mp4'
    temp = folder/f'encoding-{time.time_ns()}.mp4'
    audio = local(project,cfg['audio']) if cfg.get('audio') else None
    if audio and sha(audio)!=m['assets'][cfg['audio']]:
        fail('Audio changed during production')
    cmd = cli.movie_command(temp,cfg['fps'],size,audio,0,n,n,
                            {'preview':'8M','master':'38M','uhd':'100M'}[preset])
    # VideoToolbox on macOS 27 can omit the VUI primaries and transfer fields.
    cmd[-1:-1] = ['-bsf:v','h264_metadata=colour_primaries=1:transfer_characteristics=1:matrix_coefficients=1']
    encode_start = time.monotonic()
    with subprocess.Popen(cmd,stdin=subprocess.PIPE) as proc:
        for pic in sequence(folder,frames,size):
            proc.stdin.write(pic.tobytes())
        proc.stdin.close()
        if proc.wait():
            fail('VideoToolbox encode failed')
    encode = time.monotonic()-encode_start
    streams = probe(temp,cfg,size)
    raw = measure(sequence(folder,frames,size))
    decoded = measure(decode(temp,size,frames))
    flags = analyze(raw,cfg,policy)+analyze(decoded,cfg,policy)
    watch = sorted(set(selected(cfg,policy)).union(*(x['inspect'] for x in flags)))
    diffs = [abs(a['mean']-b['mean']) for a,b in zip(raw,decoded)]
    if max(diffs)>3:
        fail('Unexpected decoded luma deviation')
    temp.replace(movie)
    for _ in decode(movie,size,frames,watch):
        pass
    sheet(folder,watch)
    sheet(folder,watch,'decoded-')
    atomic(folder/'scan.json',dict(raw=raw,decoded=decoded,flags=flags,selected=watch,
                                   max_mean_luma_change=max(diffs),timestamps_checked=n))
    report(path,m,preset,frames,start,encode,streams,draw_seconds)
    files = ['movie.mp4','scan.json','contact.png','decoded-contact.png']+[f'decoded-{f:04}.png' for f in watch]
    atomic(folder/'delivery.json',dict(key=key,policy=digest(policy),files={p:sha(folder/p) for p in files}))
    return False
