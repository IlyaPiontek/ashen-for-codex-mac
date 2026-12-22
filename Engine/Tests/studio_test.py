"""Run with /usr/bin/python3 -B Engine/Tests/studio_test.py. Offline."""
from copy import deepcopy
from pathlib import Path
import struct
import sys
import tempfile
import unittest

from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import cli
from Studio.core import (atomic, checked_copy, digest, glb_info, inputs, local, manifest,
                         read, sha, tracks, verify)
from Studio.history import correct, get_manifest, safe_tree
from Studio.media import analyze, measure, selected
from Studio.review import validate

class Studio(unittest.TestCase):
    def setUp(self):
        self.cfg,self.spec,self.assets = inputs(cli.film_path('Stroke'))
        self.device = dict(kind='METAL',version='test')
        self.original = self.make()
        self.tmp = tempfile.TemporaryDirectory()
        self.folder = Path(self.tmp.name)

    def tearDown(self):
        self.tmp.cleanup()

    def make(self):
        return manifest(self.cfg,self.spec,self.assets,self.device)

    def test_isolation(self):
        self.cfg['title'] += ' new'
        self.assertEqual(self.original['keys'],self.make()['keys'])
        self.assertNotEqual(self.original['source'],self.make()['source'])
        self.spec['lights'][0][5] += 1
        self.assertEqual(self.original['keys']['geometry'],self.make()['keys']['geometry'])
        self.assertEqual(self.original['keys']['simulation'],self.make()['keys']['simulation'])
        self.assertNotEqual(self.original['keys']['master'],self.make()['keys']['master'])

    def test_dependencies(self):
        for edit in ['camera','motion','materials','offsets','device','seed','shutter','color']:
            cfg,spec,dev = deepcopy((self.cfg,self.spec,self.device))
            if edit=='camera':
                spec['camera']['lens']+=1
            elif edit=='motion':
                spec['motion'][0]['to']-=1
            elif edit=='materials':
                spec['materials']['satin'][2]+=.01
            elif edit=='offsets':
                spec['offsets']['stand_left']=[0,0,1]
            elif edit=='device':
                dev['version']='different'
            else:
                cfg[edit]='new'
            changed = manifest(cfg,spec,self.assets,dev)
            for preset in ('master','preview','uhd'):
                self.assertNotEqual(changed['keys'][preset],self.original['keys'][preset],edit)

    def test_scan(self):
        frames = [Image.new('RGB',(192,108),(i,i,i)) for i in range(96)]
        self.assertNotIn(33,selected(self.cfg,self.spec['policy']))
        frames[32]=Image.new('RGB',(192,108),'white')
        rows = measure(frames)
        flags = analyze(rows,self.cfg,self.spec['policy'])
        self.assertEqual(flags[0]['inspect'],[32,33,34])
        self.assertFalse(analyze(rows,dict(self.cfg,cuts=[0,32,33]),self.spec['policy']))
        self.assertFalse(analyze(rows,self.cfg,dict(self.spec['policy'],transitions=[[33,33]])))

    def test_repeat(self):
        rows = measure([Image.new('RGB',(192,108),'gray')]*3)
        self.assertTrue(analyze(rows,self.cfg,self.spec['policy']))
        self.assertFalse(analyze(rows,self.cfg,dict(self.spec['policy'],holds=[[1,3]])))

    def test_travel(self):
        t = [p[0] for p in tracks(self.spec,96)['slide']]
        self.assertEqual(t,sorted(t))
        self.assertEqual((t[9],t[79],t[95]),(0,80,80))

    def test_reject_unsafe_edits(self):
        for op in [dict(type='exec'),dict(type='light_size',object='Key',factor=2),
                   dict(type='camera_target',axis='Y',delta=float('nan')),
                   dict(type='translate_mm',object='stand_left',axis='Z',delta=6),
                   dict(type='translate_mm',object='Rod',axis='Z',delta=1),
                   dict(type='camera_target',axis='X',delta=True),
                   dict(type='camera_target',axis='X',delta=1,script='x')]:
            with self.assertRaises(ValueError):
                correct(deepcopy(self.spec),op)

    def test_cache_integrity(self):
        f = self.folder/'frame'
        atomic(f,b'abc')
        record = {'frame':sha(f)}
        self.assertTrue(verify(self.folder,record))
        f.write_bytes(b'changed')
        self.assertFalse(checked_copy(self.folder,self.folder,record))

    def test_bad_path(self):
        link = self.folder/'away'
        link.symlink_to(Path(__file__))
        with self.assertRaises(ValueError):
            local(self.folder,'away')
        with self.assertRaises(ValueError):
            safe_tree(self.folder)
        with self.assertRaises(ValueError):
            atomic(link,b'x')

    def test_import(self):
        for payload in [b'{"images":[{"uri":"https://invalid"}]}',b'{"extensionsUsed":["test"]}']:
            path = self.folder/'asset.glb'
            atomic(path,struct.pack('<4sIII4s',b'glTF',2,len(payload)+20,len(payload),b'JSON')+payload)
            with self.assertRaises(ValueError):
                glb_info(path)

    def test_manifest(self):
        p = self.folder/'r001'
        p.mkdir()
        atomic(p/'manifest.json',self.original)
        atomic(p/'identity.json',dict(sha256=digest(self.original)))
        self.assertEqual(get_manifest(p)['source'],self.original['source'])
        atomic(p/'manifest.json',{})
        with self.assertRaises(ValueError):
            get_manifest(p)

    def test_empty_approval(self):
        with self.assertRaises(ValueError):
            validate(dict(verdict='approved'),{})

if __name__=='__main__':
    unittest.main()
