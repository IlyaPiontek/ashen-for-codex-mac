"""Native engine regression checks. No GL context, drawings or encodes."""
from pathlib import Path
import tempfile
import sys
import unittest
import shutil
import json

import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import cli
import native_build
import native_pipeline as pipeline
import renderer

class NativeJobs(unittest.TestCase):
    def setUp(self):
        tmp=tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root=Path(tmp.name)
        self.cfg=dict(cuts=[0,1612,1658], shutter_intervals=[
            dict(start=1612,end=1658,fraction=.26)])

    def test_strata(self):
        for n in (1,2,3,4,5,6,8,10,16):
            samples=np.array(renderer.sample_pattern(n,True))
            np.testing.assert_allclose(samples.mean(axis=0),0,atol=1e-14)
            for column in samples.T:
                self.assertEqual(len(set(column)),n)
            if n in (4,8):
                self.assertAlmostEqual(float(np.dot(samples[:,0],samples[:,1])),0.)
        legacy=renderer.sample_pattern(4,False)
        self.assertTrue(all(x==y for x,y in legacy))

    def test_threshold(self):
        for mode in (0,56):
            exposure=renderer.shutter_map(self.cfg,mode)
            self.assertEqual(pipeline.boundaries(self.cfg,mode,1536,1728),[1536,1612,1658])
            for n in (4,8):
                for f in range(1536,1728):
                    width=.26 if 1612<=f<1658 else .43
                    actual=[renderer.shutter_offset(exposure,f,s,n) for s in range(n)]
                    self.assertEqual(actual,[width*((s+.5)/n-.5) for s in range(n)])
                    self.assertLess(max(map(abs,actual)),.5)
            self.assertEqual(renderer.shutter_map(dict(self.cfg,shutter_locks=[1634]),mode)[1634],0)

    def test_camera(self):
        cam=np.zeros((18,4),'f4')
        cam[1:4,:3]=np.eye(3)
        cam[:3,3]=[1,35/36,.003]
        renderer.check_camera(cam,11,1634)
        for i,j,bad in [(0,3,-1),(2,3,0),(0,0,float('nan')),(3,1,1)]:
            broken=cam.copy()
            broken[i,j]=bad
            with self.assertRaisesRegex(ValueError,'1634'):
                renderer.check_camera(broken,11,1634)

    def test_profiles(self):
        self.assertEqual(pipeline.profile_for(self.root),{})
        profile=dict(version=1,local_clock=False,balanced_samples=False,
                     float_accumulation=False,compile_cache=True,job_cache=False,
                     verify_movie=False,scene_assets=['Assets/part.dat'])
        (self.root/'Assets').mkdir()
        (self.root/'Assets/part.dat').write_bytes(b'test')
        (self.root/'Production').mkdir()
        (self.root/'Production/native.json').write_text(json.dumps(profile))
        self.cfg['native_pipeline']=pipeline.profile_for(self.root)
        self.assertIn('Assets/part.dat',pipeline.assets(self.root,self.cfg,None))

    def test_verified_job(self):
        src=self.root/'Renders'/'job'
        src.mkdir(parents=True)
        dst=self.root/'Renders'/'repeat'
        dst.mkdir()
        (src/'inputs.json').write_text('{}')
        check=src/'review.json'
        check.write_text('{"visual":"pending_visual_review"}')
        report=dict(source='test',artifacts={'review.json':pipeline.sha(check)})
        (src/'report.json').write_text(json.dumps(report))
        pipeline.remember(self.root,src,'test')
        self.assertIsNone(pipeline.retrieve(self.root,dst,'other'))
        self.assertEqual(pipeline.retrieve(self.root,dst,'test'),(src,report))
        self.assertEqual((dst/'review.json').read_bytes(),check.read_bytes())
        check.write_text('corrupt')
        self.assertIsNone(pipeline.retrieve(self.root,dst,'test'))

    def test_compiler_inputs(self):
        scene=self.root/'Scene'
        scene.mkdir()
        (scene/'scene.h').write_text('#include "part.h"\nvoid compose(int){}\n')
        header=scene/'part.h'
        header.write_text('extern "C" int revision(){static int k=0;return ++k;}\n')
        def check(fps=24):
            return native_build.compile_library(self.root,fps,precise=True)
        one,a=check()
        self.assertFalse(a['cache_hit'])
        self.assertEqual(one.revision(),1)
        two,b=check()
        self.assertTrue(b['cache_hit'])
        self.assertEqual(two.revision(),1)
        self.assertEqual(one.revision(),2)
        header.write_text('extern "C" int revision(){return 42;}\n')
        three,c=check()
        self.assertNotEqual(c['key'],a['key'])
        self.assertEqual(three.revision(),42)
        self.assertNotEqual(check(30)[1]['key'],c['key'])
        artifact=self.root/'.build/native-v1'/(c['key']+'.dylib')
        artifact.write_bytes(b'broken')
        four,d=check()
        self.assertFalse(d['cache_hit'])
        self.assertEqual(four.revision(),42)

if __name__=='__main__':
    unittest.main()
