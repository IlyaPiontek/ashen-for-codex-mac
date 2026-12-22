"""A shot is a chain of immutable input snapshots and isolated render folders."""
from contextlib import contextmanager
import fcntl
import json
import os
import re
import shutil
import signal
import time
from pathlib import Path
from PIL import Image, ImageChops

import breakdown
from .core import (atomic, checked_copy, device, digest, directory, fail, inputs,
                   local, manifest, read, run_worker, sha, tracks, verify)

def history(project,shot):
    return directory(directory(directory(project,'Renders'),'studio'),shot)

@contextmanager
def locked(base):
    if (base/'.lock').is_symlink():
        fail('Invalid lock path')
    with (base/'.lock').open('a') as lock:
        try:
            fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
        except BlockingIOError:
            fail('Another worker holds this shot. Check status or cancel.')
        lock.seek(0)
        lock.truncate()
        lock.write(str(os.getpid()))
        lock.flush()
        yield

def revisions(base):
    return sorted([p for p in base.glob('r[0-9][0-9][0-9]*') if
                   re.fullmatch(r'r\d+',p.name) and not p.is_symlink() and (p/'manifest.json').is_file()],
                  key=lambda p:int(p.name[1:]),reverse=True)

def current(base):
    rows = revisions(base)
    if not rows:
        fail('Render a preview first')
    name = read(base/'active.json',{}).get('revision',rows[0].name)
    for path in rows:
        if path.name==name:
            return path
    fail('The active revision is missing. Restore an accepted revision.')

def activate(base,path):
    atomic(base/'active.json',dict(revision=path.name))

def get_manifest(path):
    if path.is_symlink() or not re.fullmatch('r[0-9]+',path.name):
        fail('Invalid revision')
    data = read(local(path,'manifest.json'))
    if digest(data)!=read(path/'identity.json')['sha256']:
        fail('Manifest changed. Preserve the job and create a clean revision.')
    return data

def usage(path,action,**fields):
    p = path/'usage.json'
    info = read(p,dict(shot=get_manifest(path)['shot'],revision=path.name,production_model_calls=0,
                      images_sent=0,repeated_evidence=0,local_render_seconds=0,cache_hits=0,retries=0,
                      provider_tokens=None,events=[]))
    for k in ('production_model_calls','images_sent','repeated_evidence','local_render_seconds','cache_hits','retries'):
        info[k] += fields.get(k,0)
    info['events'].append(dict(at=time.time(),action=action,**fields))
    atomic(p,info)

def safe_tree(root):
    if any(p.is_symlink() for p in root.rglob('*')):
        fail('Remove symbolic links from this job before resuming')

def snapshot(project,base,fixture=None):
    cfg,spec,assets = inputs(project)
    if fixture:
        cfg,spec = fixture
    m = manifest(cfg,spec,assets,device(project))
    prev = revisions(base)
    if prev:
        active = current(base)
        old = get_manifest(active)
        if old['source']==m['source'] and old['keys']==m['keys']:
            safe_tree(active)
            return active,old
    number = int(prev[0].name[1:])+1 if prev else 1
    while (base/f'r{number:03}').exists():
        number += 1
    path = directory(base,f'r{number:03}')
    m.update(revision=path.name,created=time.time(),parent=active.name if prev else None,
             construction=breakdown.construction(project))
    if prev:
        before = old
        m['changed'] = [k for k in spec if spec[k]!=before['recipe'].get(k)]
        m['changed'] += [k for k in cfg if cfg[k]!=before['film'].get(k)]
        if assets!=before['assets']:
            m['changed'].append('assets')
        if before['worker']!=m['worker']:
            m['changed'].append('Blender worker')
    for i,item in enumerate(spec['imports']):
        shutil.copyfile(local(project,item['path']),path/f'asset{i}.glb')
        if sha(path/f'asset{i}.glb')!=assets[item['path']]:
            fail('Import changed during snapshot')
    if spec.get('actors'):
        from Human.registry import snapshot as snapshot_actors
        snapshot_actors(path,spec)
    atomic(path/'identity.json',dict(sha256=digest(m)))
    atomic(path/'manifest.json',m)
    activate(base,path)
    usage(path,'created',changes=m.get('changed',[]))
    return path,m

def correct(spec,op):
    if not isinstance(op,dict):
        fail('Expected one structured operation')
    def bounded(value,limit):
        if type(value) not in (int,float) or not 0<abs(value)<=limit:
            fail('Edit outside bounds')
        return value
    def axis():
        if op.get('axis') not in ('X','Y','Z'):
            fail('Axis must be X, Y or Z')
        return 'XYZ'.index(op['axis'])
    if op.get('type')=='translate_mm' and set(op)=={'type','axis','object','delta'}:
        name,i = op['object'],axis()
        if name not in spec['editable']:
            fail('Object is protected')
        vec = spec['offsets'].setdefault(name,[0,0,0])
        limit = spec['editable'][name][i]
        vec[i] += bounded(op['delta'],limit)
        if abs(vec[i])>limit:
            fail('Cumulative offset exceeds limit')
    elif op.get('type')=='light_size' and set(op)=={'type','object','factor'}:
        item = next((x for x in spec['lights'] if x[0]==op['object']),None)
        if not item or not .65<=bounded(op['factor'],1.5)<=1.5:
            fail('Light size outside bounds')
        item[4] = round(item[4]*op['factor'],4)
    elif op.get('type')=='camera_target' and set(op)=={'type','axis','delta'}:
        i = axis()
        for key in ('aim','endAim'):
            spec['camera'][key][i] += bounded(op['delta'],25)
    else:
        fail('Unknown operation or arguments')

def revise(project,base,change):
    cfg,spec,assets = inputs(project)
    path = current(base)
    safe_tree(path)
    m = get_manifest(path)
    if (set(change)!={'revision','operation'} or change['revision']!=path.name or
        m['source']!=manifest(cfg,spec,assets,device(project))['source']):
        fail('Stale revision or unexpected fields')
    count = spec.get('iteration',0)
    if count>=spec['policy'].get('passes',3):
        usage(path,'iteration_limit',outcome='pending_visual_review')
        fail('Iteration cap reached. Keep the best revision and request review.')
    correct(spec,change['operation'])
    spec['iteration'] = count+1
    def candidate(value):
        return {k:v for k,v in value.items() if k!='iteration'}
    if any(candidate(get_manifest(p)['recipe'])==candidate(spec) for p in revisions(base)):
        fail('Repeated candidate. Inspect or restore the earlier revision.')
    atomic(local(project,cfg['studio']),spec)
    child,_ = snapshot(project,base)
    atomic(child/'change.json',change)
    return child

def stage(path,m,key,wanted):
    """Reuse complete records only, never borrow a draft for a master."""
    state = read(path/'cache.json',{})
    files = state.get(key,{}).get('files',{})
    def usable(row):
        return row.get('key')==m['keys'][key] and set(wanted)<=row.get('files',{}).keys()
    if usable(state.get(key,{})) and verify(path,{n:files[n] for n in wanted}):
        return True
    for other in revisions(path.parent):
        if other==path:
            continue
        row = read(other/'cache.json',{}).get(key,{})
        if usable(row):
            record = {n:row['files'][n] for n in wanted}
            if checked_copy(other,path,record):
                state[key] = dict(key=m['keys'][key],files=record)
                atomic(path/'cache.json',state)
                return True
    return False

def record(path,m,key,names):
    state = read(path/'cache.json',{})
    row = state.setdefault(key,dict(key=m['keys'][key],files={}))
    if row['key']!=m['keys'][key]:
        fail('Wrong revision cache key')
    for name in names:
        row['files'][name] = sha(local(path,name))
    atomic(path/'cache.json',state)

def deviation(reference,target):
    """Local 16x9 search for large missing regions across render qualities."""
    def luma(p):
        with Image.open(p) as frame:
            return frame.convert('L').resize((192,108),Image.Resampling.BOX)
    diff = ImageChops.difference(luma(reference),luma(target))
    cells = diff.resize((16,9),Image.Resampling.BOX)
    peak = cells.getextrema()[1]
    return peak,divmod(list(cells.getdata()).index(peak),16)

def draw(path,m,preset,frames,fixture=False,clean=False):
    cfg = m['film']
    dest = directory(path,preset)
    job = path/'worker.json'
    logs = directory(path,'logs')
    required = ['geometry.blend','mesh.json']
    scene = ['scene.blend','checks.json']+([] if fixture else ['viewport.glb','limitations.json'])
    hits = []
    geo = stage(path,m,'geometry',required)
    if geo:
        hits.append('geometry')
    elif (path/'geometry.blend').exists():
        (path/'geometry.blend').replace(logs/f'invalid-{time.time_ns()}.blend')
    if stage(path,m,'simulation',['motion.json']):
        hits.append('simulation')
    else:
        atomic(path/'motion.json',tracks(m['recipe'],cfg['frames']))
        record(path,m,'simulation',['motion.json'])
    built = geo and stage(path,m,'scene',scene)
    if built:
        hits.append('scene')
    files = read(path/'cache.json',{}).get(preset,{}).get('files',{})
    needed = [f'{preset}/{f:04}.png' for f in frames]
    if not built or not stage(path,m,preset,needed):
        missing = [f for f,n in zip(frames,needed) if not built or n not in files
                   or not verify(path,{n:files[n]})]
    else:
        missing = []
    if clean:
        missing = list(frames)
    usage(path,'lookup',stages=hits,cache_hits=len(hits)+len(frames)-len(missing),
          reused_frames=len(frames)-len(missing),preset=preset)
    print(f'{path.name} {preset} • {len(missing)} to render • {len(frames)-len(missing)} verified • {hits}',flush=True)
    if built and not missing:
        return []
    for f in missing:
        stamp = dest/f'{f:04}.time'
        if stamp.exists():
            stamp.replace(logs/f'old-{time.time_ns()}.time')
    atomic(job,dict(build=not built,frames=missing,folder=preset,quality=cfg[preset],fixture=fixture))
    log = logs/f'{preset}-{time.time_ns()}.log'
    start = time.monotonic()
    remaining = iter(missing)
    next_frame = next(remaining,None)
    def monitor():
        nonlocal next_frame
        while next_frame is not None:
            stamp = dest/f'{next_frame:04}.time'
            if not stamp.exists():
                return
            ref = path/f'preview/{next_frame:04}.png'
            if preset!='preview' and ref.exists():
                frame = dest/f'{next_frame:04}.png'
                peak,region = deviation(ref,frame)
                if peak>m['recipe']['policy'].get('cross_quality_limit',55):
                    folder = directory(logs,f'outlier-{time.time_ns()}')
                    frame.replace(folder/frame.name)
                    stamp.replace(folder/stamp.name)
                    atomic(folder/'flag.json',dict(frame=next_frame,peak=peak,row_col=region))
                    fail(f'Frame {next_frame} diverges from preview in region {region} by {peak} luma. Inspect {folder}')
            next_frame = next(remaining,None)
    try:
        run_worker('worker.py',[job],log,monitor)
    finally:
        if all((path/f).is_file() for f in required) and not geo:
            record(path,m,'geometry',required)
        if all((path/f).is_file() for f in scene) and not built and not read(path/'checks.json')['errors']:
            record(path,m,'scene',scene)
        done = []
        seconds = 0
        for f in missing:
            stamp = dest/f'{f:04}.time'
            if stamp.exists():
                name = f'{preset}/{f:04}.png'
                with Image.open(path/name) as img:
                    w = cfg[preset]['width']
                    if img.size!=(w,w*9//16):
                        fail(f'Wrong size at {f}')
                    img.verify()
                done.append(name)
                seconds += read(stamp)['seconds']
        record(path,m,preset,done)
        usage(path,'render',local_render_seconds=round(seconds,4),frames=len(done),
              worker_wall=round(time.monotonic()-start,3),preset=preset,log=log.name)
    return missing

def summary(path):
    info = read(path/'usage.json')
    events = info['events']
    reports = [e['reported'] for e in events if 'reported' in e]
    def measured(k):
        if not reports or any(r[k] is None for r in reports):
            return None
        return sum(r[k] for r in reports)
    return dict(shot=info['shot'],revision=path.name,production_model_calls=info['production_model_calls'],
                images=info['images_sent'],repeated=info['repeated_evidence'],
                tokens={k:measured(k) for k in ('input','cached_input','output','image_tokens','reasoning')},
                retries=info['retries'],cache_hits=info['cache_hits'],
                verified_frames=sum(e.get('reused_frames',0) for e in events),
                local_render_seconds=round(info['local_render_seconds'],3),
                worker_seconds=round(sum(e.get('worker_wall',0) for e in events),3),
                review=[(e.get('preset'),e['outcome']) for e in events if 'outcome' in e])

