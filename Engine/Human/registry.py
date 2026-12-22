"""Private, content-pinned actor revisions. No writer updates an existing identity."""
from pathlib import Path
import tempfile, os, re, json, shutil, fcntl, hashlib, math
from .glb import inspect, digest, require

HERE=Path(__file__).resolve().parent
PIN='29ef3b4d429ff6211194d36fe369158e784d0e1c'
DEFAULT=HERE.parents[1]/'.ashen-private'

def home():
    base=Path(os.environ.get('ASHEN_HUMAN_ROOT',DEFAULT))
    require(base.is_absolute() and base.resolve()==base,'Use an absolute, unlinked private root')
    return base

def name(ref):
    require(re.fullmatch(r'[a-z][a-z0-9_]{0,47}@[1-9][0-9]{0,5}',ref),'Expected an ID such as actor_001@1')
    key,rev=ref.split('@')
    return key,int(rev)

def file(base,rel):
    path=base/rel
    require(isinstance(rel,str) and not Path(rel).is_absolute() and '..' not in Path(rel).parts
            and path.resolve()==path and path.is_file() and base in path.parents,'Only unlinked local files inside the private root')
    return path

def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda:stream.read(2**20),b''): h.update(chunk)
    return h.hexdigest()

def validate_rights(r):
    require(r.get('commit')==PIN and r.get('purpose')=='commercial film' and r.get('localOnly') is True,'Unresolved provenance or permissions')
    for role in ('character','rig','hair','clothing','textures','motion'):
        dep=r['dependencies'][role]
        require(all(isinstance(dep[k],str) and dep[k].strip() and dep[k].lower() not in ('unknown','pending','unresolved') for k in
            ('origin','version','license','attribution','distribution')) and dep['cleared'] is True,'Unresolved rights for '+role)
    require('safehair' not in re.sub('[^a-z]','',json.dumps(r).lower()),'Restricted hair inputs excluded')

def register(ref,rel,*,fixture=False):
    key,revision=name(ref)
    require((fixture and key.startswith('test_')) or (not fixture and not key.startswith('test_')),'Reserved synthetic identity')
    root=home(); inbox=root/'inbox'; parent=root/'actors'
    require(parent.resolve()==parent and inbox.resolve()==inbox,'Linked private directories are not allowed')
    parent.mkdir(parents=True,exist_ok=True,mode=0o700)
    target=parent/ref
    require(not target.exists() and not target.is_symlink(),'Revision already exists')
    path=file(inbox,rel)
    require(path.suffix=='.glb','Import the animation GLB')
    source=path.parent
    stage=Path(tempfile.mkdtemp(prefix='.import-',dir=parent))
    try:
        paths={'rig.glb':path,'rights.json':file(source,'rights.json')}
        if not fixture:
            for filename in ['posed.glb','master.humanoit','front.png','profile.png','three-quarter.png']:
                paths[filename]=file(source,filename)
        for k,v in paths.items():
            require(v.stat().st_size>0,'Empty input '+k)
            shutil.copyfile(v,stage/k)
        rights=json.loads((stage/'rights.json').read_text())
        if not fixture: validate_rights(rights)
        r=inspect(stage/'rig.glb')
        require(r['maxInfluences'] and len(r['clips'])==1 and r['clips'][0]['duration']>0,'Select one baked rig animation and clip range')
        animated={v[1] for v in r['clips'][0]['channels'] if v[0] in r['jointMap'] and v[2]>1}
        require(animated & {'rotation','translation'},'No animated skeleton')
        require('head' in r['semantics'],'No unambiguous head joint')
        refs=None
        if not fixture:
            from PIL import Image
            for view in ('front.png','profile.png','three-quarter.png'):
                with Image.open(stage/view) as im: im.verify()
            require(.9<r['height']<2.6 and abs(r['footPlane'])<.1,'Check neutral height, ground and GLB units')
            require(all(k in r['semantics'] for k in ('leftFoot','rightFoot','hips')),'Map pelvis and both feet before import')
            require(r['capabilities']['blink'] and r['capabilities']['smile'] and r['capabilities']['gaze'],'Missing facial controls for performance')
            pelvis=r['jointMap'][r['semantics']['hips']]
            for role in ('head','leftFoot','rightFoot'):
                joint=r['jointMap'][r['semantics'][role]]
                while joint is not None and joint!=pelvis:
                    joint=r['hierarchy'][joint][1]
                require(joint==pelvis,'Joint outside pelvis hierarchy: '+role)
            posed=inspect(stage/'posed.glb',posed=True)
            require(posed['maxInfluences'],'Expected a posed rigged reference')
            refs={k:sha(stage/k) for k in paths if k.endswith('.png')}
            (stage/'posed-inventory.json').write_text(json.dumps(posed,indent=2))
            require(set(rights['wardrobe'])>={'jacket','trousers','shoes','hair','eyes'},'Identify wardrobe and eye meshes')
            for label,mesh in rights['wardrobe'].items():
                require(all(mesh in {m['mesh'] for m in inv['meshes']} for inv in (posed,r)),'Missing component in one export: '+label)
        (stage/'inventory.json').write_text(json.dumps(r,indent=2))
        assets={f.name:sha(f) for f in stage.iterdir()}
        m=dict(schema=1,actor=key,revision=revision,synthetic=fixture,files=assets,
            source=dict(commit=PIN if not fixture else None,glbSha256=r['glbSha256'],rightsRecord=assets['rights.json']),
            rig=dict(bindHash=r['bindHash'],jointMap=r['semantics'],metresPerUnit=1,sourceAxes='RH Y-up',
                     height=r['height'],footPlane=r['footPlane'],unmapped=r['unmapped']),
            appearance=dict(meshHash=r['meshHash'],materialsHash=r['materialsHash'],wardrobeHash=digest([r['meshes'],rights.get('wardrobe')])),
            motion=dict(clips=r['clips'],morphMap=r['morphs'],rootPolicy='baked clip only',animatedMorphs=r['animatedMorphs']),
            capabilities=r['capabilities'],referenceSet=refs)
        (stage/'manifest.json').write_text(json.dumps(m,indent=2,allow_nan=False))
        with (parent/'.lock').open('a') as lock:
            fcntl.flock(lock,fcntl.LOCK_EX)
            require(not target.exists() and not target.is_symlink(),'Revision already exists')
            for p in stage.iterdir(): p.chmod(0o400)
            stage.rename(target)
        return digest(m)
    finally:
        if stage.exists(): shutil.rmtree(stage)

def resolve(ref,pin=None):
    key,rev=name(ref); root=home()/'actors'/ref
    m=json.loads(file(root,'manifest.json').read_text())
    require((m['schema'],m['actor'],m['revision'])==(1,key,rev) and (pin is None or pin==digest(m)),'Actor manifest pin mismatch')
    require({'rights.json','rig.glb','inventory.json'}<=set(m['files']),'Incomplete manifest')
    for k,h in m['files'].items(): require(sha(file(root,k))==h,'Private asset changed: '+k)
    require(m['files']['rig.glb']==m['source']['glbSha256'],'Rig hash mismatch')
    return root,m

def bind(spec,cfg):
    require(os.getenv('ASHEN_HUMAN')=='1','Actor support is off. Enable ASHEN_HUMAN=1 for this command')
    hashes={};ids=set()
    for a in spec['actors']:
        label=a['id']
        require(re.fullmatch('[a-zA-Z0-9_-]{1,48}',label) and label not in ids,'Invalid or repeated actor instance')
        ids.add(label)
        require(re.fullmatch('[0-9a-f]{64}',a.get('pin') or ''),'Expected a pinned manifest digest. Register and attach an authorised actor first')
        root,m=resolve(a['ref'],a['pin'])
        if m['synthetic']:
            require(spec['shot'].startswith('test-') and os.getenv('ASHEN_SYNTHETIC')=='1','Synthetic revisions can only appear in isolated tests')
        require(len(a['at'])==3 and all(math.isfinite(x) for x in a['at']) and math.isfinite(a.get('yaw',0)),'Invalid placement')
        for contact in a.get('plants',[]):
            require(contact['joint'] in ('leftFoot','rightFoot') and contact['joint'] in m['rig']['jointMap']
                    and 0<=contact['first']<=contact['last']<cfg['frames'] and 0<contact['tolerance']<1
                    and len(contact['target'])==3 and all(math.isfinite(x) for x in contact['target']),'Invalid foot contact')
        require(a.get('start',0)>=0 and a.get('start',0)+(cfg['frames']-1)/cfg['fps']<=m['motion']['clips'][0]['duration']+.0001,'Clip too short for requested time range')
        for morph,keys in a.get('controls',{}).items():
            require(morph in m['motion']['morphMap'] and morph not in m['motion']['animatedMorphs'],'Unknown or already animated morph '+morph)
            require('jaw' not in morph.lower(),'Jaw belongs to the source skeleton')
            prior=-1
            for f,w in keys:
                require(type(f) is int and prior<f<cfg['frames'] and 0<=w<=1,'Invalid frame/weight curve')
                prior=f
            require(prior>=0,'Empty control track')
        a['rigHash']=m['source']['glbSha256']
        a['jointMap']=m['rig']['jointMap']
        hashes['actor/'+label]=a['pin']
    return hashes

def snapshot(path,spec):
    path.chmod(0o700)
    for i,a in enumerate(spec['actors']):
        root,m=resolve(a['ref'],a['pin'])
        dest=path/f'actor{i}.glb'
        shutil.copyfile(root/'rig.glb',dest)
        require(sha(dest)==m['source']['glbSha256'],'Actor changed during snapshot')
        dest.chmod(0o400)
