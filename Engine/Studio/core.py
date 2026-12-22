"""Inputs, stage keys and local process boundary for ASHEN Studio 1."""
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import signal
import struct
import subprocess
import sys
import time

from PIL import Image
import cli

HERE = Path(__file__).resolve().parent
TOOLS = cli.ROOT/'.ashen-tools'
VERSION = 1

def read(p, default=None):
    if not p.exists() and default is not None:
        return default
    return json.loads(p.read_bytes(),parse_constant=lambda x: fail('Non-finite number '+x))

def fail(message):
    raise ValueError(message)

def atomic(p,data):
    if p.is_symlink():
        fail('Symlink output denied')
    temp = p.with_name('.'+p.name+'.tmp')
    if temp.is_symlink():
        fail('Unsafe temporary file')
    if isinstance(data,bytes):
        temp.write_bytes(data)
    else:
        temp.write_text(data if isinstance(data,str) else json.dumps(data,indent=2,allow_nan=False)+'\n')
    temp.replace(p)

def digest(*values):
    return hashlib.sha256(json.dumps(values,sort_keys=True,allow_nan=False,
                                     separators=(',',':')).encode()).hexdigest()

def sha(p):
    h = hashlib.sha256()
    with p.open('rb') as f:
        for chunk in iter(lambda:f.read(1024*1024),b''):
            h.update(chunk)
    return h.hexdigest()

def local(base,name):
    path = (base/name).resolve()
    if Path(name).is_absolute() or base.resolve() not in path.parents or not path.is_file():
        fail(f'Expected an existing local file: {name}')
    return path

def directory(base,name):
    p = base/name
    if p.is_symlink() or p.resolve().parent!=base.resolve():
        fail('Unsafe directory')
    p.mkdir(exist_ok=True)
    return p

def blender():
    for key in ('ASHEN_BLENDER','BLENDER_BIN','BLENDER_PATH','BLENDER'):
        if os.getenv(key):
            exe = Path(os.environ[key]).expanduser()
            if exe.suffix=='.app':
                exe /= 'Contents/MacOS/Blender'
            if not exe.is_file():
                fail(f'Invalid {key}')
            return exe
    for p in (TOOLS/'Blender.app',Path('/Applications/Blender.app'),Path.home()/'Applications/Blender.app'):
        if (p/'Contents/MacOS/Blender').is_file():
            return p/'Contents/MacOS/Blender'
    if shutil.which('blender'):
        return Path(shutil.which('blender'))
    fail('Set ASHEN_BLENDER to the arm64 binary or app. See docs/3d-production.md.')

def run_worker(script,args,log,monitor=None):
    cmd = ['/usr/bin/time','-l',blender(),'-b','-t','6','--factory-startup','--disable-autoexec',
           '--offline-mode','--python-exit-code','1','-P',HERE/script,'--',*args]
    with log.open('wb') as out:
        proc = subprocess.Popen(cmd,stdout=out,stderr=subprocess.STDOUT,start_new_session=True)
        try:
            while True:
                try:
                    code = proc.wait(timeout=1 if monitor else None)
                    if monitor:
                        monitor()
                    break
                except subprocess.TimeoutExpired:
                    monitor()
        except BaseException:
            if proc.poll() is not None:
                raise
            os.killpg(proc.pid,signal.SIGTERM)
            try:
                proc.wait(timeout=8)
            except subprocess.TimeoutExpired:
                os.killpg(proc.pid,signal.SIGKILL)
                proc.wait()
            raise
    if code:
        rows = log.read_text(errors='replace').splitlines()
        errors = [x for x in rows if re.search('Error|Exception|failed|not found',x,re.I)]
        raise RuntimeError(f'{script} ({code}) '+ ' '.join(dict.fromkeys(errors[-3:]))[:450]+f' • {log}')

def doctor(project,choice='auto'):
    folder = directory(directory(project,'Renders'),'doctor')
    modes = ['METAL','CPU'] if choice=='auto' else [choice]
    for mode in modes:
        try:
            path = folder/'probe.json'
            run_worker('device.py',[mode,path],folder/(mode.lower()+'-probe.log'))
            with Image.open(path.with_suffix('.png')) as img:
                if img.size!=(320,180) or len(set(img.convert('L').getdata()))<8:
                    fail('Smoke image invalid')
            d = read(path)
            if d['arch']!=platform.machine():
                fail('Architecture mismatch')
            d['binary'] = sha(blender())
            d['ffmpeg'] = subprocess.check_output(['ffmpeg','-version'],text=True).splitlines()[0]
            d['ffprobe'] = subprocess.check_output(['ffprobe','-version'],text=True).splitlines()[0]
            atomic(folder/'device.json',d)
            print(d)
            return d
        except RuntimeError as err:
            if mode==modes[-1]:
                raise
            print(f'Metal smoke test failed. Falling back to CPU. {err}',file=sys.stderr)

def device(project):
    d = read(project/'Renders/doctor/device.json',{})
    if d.get('binary')!=sha(blender()) or d.get('platform')!=platform.platform():
        fail('Run ./ashen studio doctor "'+project.name+'" in a Mac graphics session first.')
    return {k:v for k,v in d.items() if k not in ('seconds','ffmpeg','ffprobe')}

def glb_info(path):
    with path.open('rb') as f:
        magic,version,length,n,kind = struct.unpack('<4sIII4s',f.read(20))
        if (magic!=b'glTF' or version!=2 or kind!=b'JSON' or n>16000000 or length!=path.stat().st_size):
            fail('Invalid GLB 2.0')
        data = json.loads(f.read(n))
    if any('uri' in row for key in ('images','buffers') for row in data.get(key,[])):
        fail('GLB assets must be self-contained')
    if data.get('extensionsUsed') or data.get('extensionsRequired'):
        fail('Import expects standard GLB meshes without extensions or external dependencies')
    return data

def tracks(spec,count):
    result = {}
    for move in spec['motion']:
        a,b = move['from'],move['to']
        if not 1<=a<b<=count or move['group'] in result:
            fail('Invalid motion interval or duplicate group')
        frames = []
        for f in range(1,count+1):
            t = min(1,max(0,(f-a)/(b-a)))
            frames.append([d*t**3*(10+t*(-15+6*t)) for d in move['delta']])
        result[move['group']] = frames
    return result

def inputs(project):
    local(project,'film.json')
    cfg = cli.load(project)
    if cfg.get('backend')!='studio':
        fail('Studio is opt-in. Use the native commands for this film.')
    spec = read(local(project,cfg['studio']))
    if (spec['version']!=VERSION or spec['units']!='mm' or spec['axes']!='Z up, right handed'
        or not re.fullmatch('[a-zA-Z0-9_-]+',spec['shot'])):
        fail('Unsupported recipe version, coordinates or shot ID')
    ids = [p['id'] for p in spec['parts']]
    if len(set(ids))!=len(ids) or any(not re.fullmatch('[A-Za-z0-9_-]{1,60}',x) for x in ids):
        fail('Object IDs must be unique simple names')
    if not spec['parts'] and not spec['imports']:
        fail('The recipe must contain local parts or a reviewed import')
    if not 0<=cfg['shutter']<=1 or not 1<=cfg['fps']<=120:
        fail('Invalid frame rate or exposure interval')
    cam = spec['camera']
    if not (0<cam['near']<cam['far'] and 1<=cam['lens']<=5000):
        fail('Invalid camera clipping range or focal length')
    groups = {p.get('group',p['id']) for p in spec['parts']}
    groups.update(item['id'] for item in spec['imports'])
    if any(move['group'] not in groups for move in spec['motion']):
        fail('Motion refers to a missing object or group')
    for part in spec['parts']:
        if part.get('axis','X') not in ('X','Z') or min(part.get('size',[1]))<=0 or part['bevel']<0:
            fail('Invalid stock dimensions or axis for '+part['id'])
        if part['material'] not in spec['materials']:
            fail('Missing material for '+part['id'])
    for frame in spec['policy'].get('events',[])+spec['policy'].get('bursts',[]):
        if type(frame)!=int or not 1<=frame<=cfg['frames']:
            fail('Review event outside shot')
    for k in ('preview','master','uhd'):
        w,n = cfg[k]['width'],cfg[k]['samples']
        if type(w)!=int or w%32 or not 256<=w<=16384 or type(n)!=int or not 1<=n<=65536:
            fail('Invalid preset')
    assets = {}
    for item in spec['imports']:
        path = local(project,item['path'])
        if path.suffix!='.glb' or not item.get('license'):
            fail('Only reviewed GLB files with license metadata are supported')
        glb_info(path)
        assets[item['path']] = sha(path)
    for name in spec['brief']['references']+([cfg['audio']] if cfg.get('audio') else []):
        assets[name] = sha(local(project,name))
    if spec.get('actors'):
        from Human.registry import bind
        assets.update(bind(spec,cfg))
    return cfg,spec,assets

def manifest(cfg,spec,assets,dev):
    # Explicit stage boundary. No simulated state crosses a motion edit.
    worker = digest(sha(HERE/'worker.py'),sha(HERE/'device.py'),dev)
    geo = digest(worker,spec['units'],spec['axes'],spec['parts'],spec['imports'],
                 [assets[x['path']] for x in spec['imports']],spec['constraints'].get('sizes',[]))
    if spec.get('actors'):
        # The importer samples source seconds at the scene frame rate.
        worker=digest(worker,[sha(HERE.parent/'Human'/f) for f in ('glb.py','registry.py','blender_actor.py')])
        geo=digest(geo,worker,cfg['fps'],[(a['id'],a['pin']) for a in spec['actors']])
    motion = digest(geo,cfg['frames'],cfg['fps'],spec['motion'],tracks(spec,cfg['frames']))
    if spec.get('actors'):
        motion=digest(motion,spec['actors'])
    shade = digest(motion,spec['offsets'],spec['materials'],spec['lights'],spec['world'],
                   spec['cards'],spec['camera'],cfg['seed'],cfg['color'],cfg['shutter'])
    scene = digest(shade,spec['constraints'],cfg['master'])
    deps = dict(geometry=geo,simulation=motion,shading=shade,scene=scene)
    for name in ('preview','master','uhd'):
        deps[name] = digest(scene,name,cfg[name])
    source = digest(VERSION,cfg,spec,assets,worker)
    return dict(schema=VERSION,source=source,shot=spec['shot'],film=cfg,recipe=spec,assets=assets,
                device=dev,keys=deps,range=[1,cfg['frames']],unit_metres=.001,output='./',
                worker=worker)

def verify(root,record):
    return bool(record) and all((root/p).is_file() and sha(local(root,p))==h for p,h in record.items())

def checked_copy(old,new,record):
    if not verify(old,record):
        return False
    for name,h in record.items():
        dest = new/name
        if new not in dest.resolve().parents:
            fail('Path escaped revision')
        dest.parent.mkdir(exist_ok=True)
        temp = dest.with_suffix('.copy')
        shutil.copyfile(old/name,temp)
        if sha(temp)!=h:
            fail('Source changed during copy')
        temp.replace(dest)
    return True
