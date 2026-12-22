"""Validate the static asset path with an original closed GLB, without a render."""
import json
from pathlib import Path
import shutil
import struct
import sys
import tempfile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import cli
from Studio.core import atomic,directory,read,inputs,run_worker,tracks
from Studio.history import snapshot

def tetrahedron():
    binary = struct.pack('<12f12H',0,0,0,.04,0,0,0,.04,0,0,0,.04,0,2,1,0,1,3,1,2,3,2,0,3)
    gltf = dict(asset=dict(version='2.0'),scene=0,scenes=[dict(nodes=[0])],
        nodes=[dict(name='Caliper',mesh=0)],
        meshes=[dict(primitives=[dict(attributes={'POSITION':0},indices=1)])],
        accessors=[dict(bufferView=0,componentType=5126,count=4,type='VEC3',
                        min=[0]*3,max=[.04]*3),
                   dict(bufferView=1,componentType=5123,count=12,type='SCALAR')],
        bufferViews=[dict(buffer=0,byteLength=48),dict(buffer=0,byteOffset=48,byteLength=24)],
        buffers=[dict(byteLength=72)])
    header = json.dumps(gltf).encode()
    header += b' '*(-len(header)%4)
    return (struct.pack('<4sIII4s',b'glTF',2,len(header)+100,len(header),b'JSON')+header+
            struct.pack('<I4s',72,b'BIN\0')+binary)

def main():
    demo = cli.film_path('Stroke')
    cfg,spec,_ = inputs(demo)
    with tempfile.TemporaryDirectory() as work:
        project = Path(work)
        directory(project,'Scene')
        directory(project,'Renders')
        shutil.copytree(demo/'Renders/doctor',project/'Renders/doctor')
        atomic(project/'film.json',cfg)
        atomic(project/'Scene/test.glb',tetrahedron())
        spec.update(parts=[],motion=[],imports=[dict(id='part',path='Scene/test.glb',
                    at=[0,0,0],license='Original test asset')],constraints=dict(sizes=[['Caliper',0,40]]))
        atomic(project/cfg['studio'],spec)
        job,m = snapshot(project,project/'Renders')
        atomic(job/'motion.json',tracks(spec,cfg['frames']))
        atomic(job/'request.json',dict(build=True,frames=[]))
        run_worker('worker.py',[job/'request.json'],job/'worker.log')
        data = read(job/'mesh.json')['objects']['Caliper']
        assert data['triangles']==4 and abs(data['size_mm'][0]-40)<.01
        print('GLB import',data)

if __name__=='__main__':
    main()
