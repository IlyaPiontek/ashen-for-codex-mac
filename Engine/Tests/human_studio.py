"""Build an isolated Studio exercise. No film state or publisher content enters it."""
from pathlib import Path
import tempfile,shutil,json,sys,os,subprocess
from human_test import build,E
def put(path,data):path.write_text(json.dumps(data,indent=2))
def run():
    base=E.parent/'.build';base.mkdir(exist_ok=True)
    job=Path(tempfile.mkdtemp(prefix='actor-calibration-',dir=base)).resolve()
    print(job,flush=True)
    results,stage=build(job/'private',sys.argv[1] if len(sys.argv)>1 else None)
    put(job/'cpu.json',results)
    import cli
    from Studio.core import doctor
    from Studio.pipeline import main
    cli.ROOT=job;cli.FILMS=job/'Films'
    p=cli.FILMS/'Calibration';p.mkdir(parents=True)
    source=E/'Tests/Calibration'
    (p/'Scene').mkdir()
    shutil.copyfile(source/'film.json',p/'film.json')
    recipe=p/'Scene/stage.json'
    put(recipe,stage)
    doctor(p,'METAL')
    def proof(frame,tier='preview'):main(['proof','Calibration',str(frame),'--preset',tier])
    proof(145)
    path=p/'Renders/studio/test-calibration'
    checks=json.loads((path/'r001/checks.json').read_text())['frames']
    assert len(checks)==240
    a=checks[144]['actors'][0]
    print('sample 144',a,flush=True)
    assert abs(a['morphs']['blink']-1)<1e-5 and abs(a['morphs']['smile']-.75)<1e-5
    import math
    def angle(row):
        # Remove the neutral glTF Y-up -> Blender Z-up change of basis.
        q=row['actors'][0]['bones']['head'][1]
        rest=checks[0]['actors'][0]['bones']['head'][1]
        return 2*math.acos(min(1,abs(sum(x*y for x,y in zip(q,rest)))))
    assert abs(angle(checks[144])-.5)<1e-4 and abs(angle(checks[72])-.25)<1e-4
    assert abs(a['bounds'][0][2])<.001 and a['bounds']!=checks[0]['actors'][0]['bounds']
    proof(145)
    proof(145,'master')
    stage['lights'][0][5]*=1.3;put(recipe,stage)
    proof(145)
    stage['actors'][0]['controls']['smile'][1][1]=.05;put(recipe,stage)
    proof(145)
    from Studio.core import sha
    paths=[path/f'r00{i}' for i in [1,2,3]]
    assert len({sha(d/'preview/0145.png') for d in paths})==3
    hits=[[e for e in json.loads((d/'usage.json').read_text())['events'] if e['action']=='lookup'] for d in paths]
    assert hits[0][1]['reused_frames']==1 and hits[1][0]['stages']==['geometry','simulation'] and hits[2][0]['stages']==['geometry']
    print('Verified actual pixel and stage cache dependencies.',flush=True)
if __name__=='__main__':run()
