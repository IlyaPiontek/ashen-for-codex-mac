"""Portable actor boundary, negative fixtures, seek and cache regressions."""
from pathlib import Path
import copy,sys,struct,subprocess,json,time,statistics,tempfile,os
E=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(E))
from Human.registry import register,resolve,bind,home,PIN,file
from Human.glb import inspect,GLB
from Studio.core import manifest

def load(p):return json.loads(p.read_text())
def reject(fn):
    try:fn()
    except (ValueError,FileNotFoundError):return
    raise AssertionError('Expected rejection')

def encode(d,b):
    js=json.dumps(d,separators=(',',':')).encode();js+=b' '*(-len(js)%4)
    return struct.pack('<4sIII4s',b'glTF',2,len(js)+len(b)+28,len(js),b'JSON')+js+struct.pack('<I4s',len(b),b'BIN\0')+b

def build(root,editor=None):
    os.environ['ASHEN_HUMAN_ROOT']=str(root)
    inbox=root/'inbox';inbox.mkdir(parents=True)
    src=inbox/'fixture.glb'
    cmd=['node','--expose-gc',str(E/'Viewport/human-test.mjs'),str(src)]
    if editor:
        assert subprocess.check_output(['git','-C',editor,'rev-parse','HEAD'],text=True).strip()==PIN
        assert not subprocess.check_output(['git','-C',editor,'status','--porcelain'])
        cmd.append(editor)
    test=json.loads(subprocess.check_output(cmd))
    base=GLB(src)
    if editor:assert any('sparse' in a for a in base.d['accessors'])
    raw=bytearray(base.bin)
    src.write_bytes(encode(base.d,raw))
    match=inspect(src)
    assert match['morphRanges']['blink']==[0,1] and match['maxInfluences']==2 and match['semantics']['head']=='Head'
    posed=copy.deepcopy(base.d)
    posed['nodes'][match['jointMap']['Head']]['translation']=[0,.78,0]
    reference=inbox/'posed-test.glb'
    reference.write_bytes(encode(posed,raw))
    reject(lambda:inspect(reference))
    assert abs(inspect(reference,posed=True)['height']-match['height']-.07)<1e-4
    bad=inbox/'bad.glb'
    def invalid(change):
        d=copy.deepcopy(base.d);b=bytearray(raw)
        change(d,b)
        bad.write_bytes(encode(d,b))
        reject(lambda:inspect(bad))
    def corrupt(what,val,typ=None):
        def fn(d,b):
            p=d['meshes'][0]['primitives'][0]
            aid=p['indices'] if what=='indices' else p['attributes'][what]
            a=d['accessors'][aid];v=d['bufferViews'][a['bufferView']]
            struct.pack_into(typ or '<f',b,v.get('byteOffset',0)+a.get('byteOffset',0),val)
        invalid(fn)
    invalid(lambda d,b:d.update(extensionsRequired=['no_such_decoder']))
    invalid(lambda d,b:d['buffers'][0].update(uri='https://invalid.invalid/mesh'))
    invalid(lambda d,b:d.update(images=[dict(uri='../foo')]))
    invalid(lambda d,b:d['skins'][0]['joints'].append(9999))
    invalid(lambda d,b:d['nodes'][0].update(children=[0]))
    invalid(lambda d,b:d['nodes'][0].update(scale=[float('nan'),1,1]))
    invalid(lambda d,b:d['bufferViews'][0].update(byteOffset=len(b)+1))
    invalid(lambda d,b:d['materials'][0].update(normalTexture={'index':47}))
    corrupt('POSITION',float('inf'));corrupt('indices',65535,'<H')
    corrupt('JOINTS_0',654,'<H');corrupt('WEIGHTS_0',.41)
    bad.write_bytes(src.read_bytes()[:31]); reject(lambda:inspect(bad))
    (inbox/'alias').symlink_to(src)
    for path in ['../bad.glb','/etc/passwd','alias']: reject(lambda:file(inbox,path))
    (inbox/'rights.json').write_text('{"purpose":"synthetic calibration only"}')
    ref='test_calibration@1'
    reject(lambda:register('actor_001@1','fixture.glb'))
    reject(lambda:register(ref,'bad.glb',fixture=True))
    start=time.perf_counter();pin=register(ref,'fixture.glb',fixture=True)
    cold=time.perf_counter()-start
    reject(lambda:register(ref,'fixture.glb',fixture=True))
    reject(lambda:resolve(ref,'0'*64))
    warm=[]
    for i in range(3):
        start=time.perf_counter();actor,m=resolve(ref,pin);warm.append(time.perf_counter()-start)
    assert m['source']['glbSha256']==match['glbSha256'] and not list((root/'actors').glob('.import-*'))
    film=E/'Tests/Calibration'
    spec=load(film/'Scene/stage.json');cfg=load(film/'film.json')
    spec.update(shot='test-calibration',actors=[dict(ref=ref,pin=pin,id='Probe',at=[0,0,-440],
        controls={'smile':[[0,0],[144,.75],[239,0]]})])
    spec['camera'].update({'from':[0,-2710,790],'aim':[0,0,280],'to':[220,-2060,580],'endAim':[0,0,300]})
    os.environ.pop('ASHEN_HUMAN',None);reject(lambda:bind(spec,cfg))
    os.environ['ASHEN_HUMAN']='1';os.environ.pop('ASHEN_SYNTHETIC',None);reject(lambda:bind(spec,cfg))
    os.environ['ASHEN_SYNTHETIC']='1'
    assets=bind(spec,cfg)
    unpinned=copy.deepcopy(spec);unpinned['actors'][0]['pin']=None
    reject(lambda:bind(unpinned,cfg))
    conflict=copy.deepcopy(spec);conflict['actors'][0]['controls']['blink']=[[0,0]]
    reject(lambda:bind(conflict,cfg))
    bad_motion=copy.deepcopy(spec);bad_motion['actors'][0]['start']=4;reject(lambda:bind(bad_motion,cfg))
    def keys(s):return manifest(cfg,s,assets,dict(kind='test'))['keys']
    control=keys(spec)
    lighting=copy.deepcopy(spec);lighting['lights'][0][5]+=10
    motion=copy.deepcopy(spec);motion['actors'][0]['controls']['smile'][1][1]=.9
    same=lambda a:[k for k,v in control.items() if keys(a)[k]==v]
    assert same(spec)==list(control) and same(lighting)==['geometry','simulation'] and same(motion)==['geometry']
    assert control['master']!=control['preview']
    return dict(viewport=test,coldImport=cold,warmLoads=warm,medianWarm=statistics.median(warm),
        cacheHits=dict(unchanged=same(spec),light=same(lighting),motion=same(motion)),pin=pin),spec

if __name__=='__main__':
    with tempfile.TemporaryDirectory() as tmp:
        result,_=build(Path(tmp).resolve(),sys.argv[1] if len(sys.argv)>1 else None)
        print(json.dumps(result,indent=2))
