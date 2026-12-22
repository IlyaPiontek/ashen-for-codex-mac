"""No graphics session required."""
from pathlib import Path
import tempfile
import sys
import os
import time
import unittest
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import breakdown

class ClipTest(unittest.TestCase):
    def test_partial_and_multiple_samples(self):
        b=breakdown.summarize([0,5,8],range(4,8),[[12,14],[20,18],[21,20],[0,0]],{})
        self.assertEqual((b['shot_count'],b['frame_count']), (2,4))
        self.assertEqual(b['scene_triangles'],dict(min=0,max=21,mean=13.12,observations=8))
        self.assertEqual(b['shots'][1]['frames'],3)
        self.assertEqual(b['shots'][0]['triangles']['mean'],13)

    def test_sparse_proofs(self):
        b=breakdown.summarize([0,5,8],[9,0,10],[[0],[4],[0]],{})
        self.assertEqual(b['shot_count'],2)
        self.assertEqual(b['frame_count'],3)
        self.assertEqual(b['shots'][0]['triangles']['max'],0)

    def test_clock(self):
        with tempfile.TemporaryDirectory() as folder:
            p=Path(folder)
            film=p/'film.json'
            film.write_text('{}')
            old=time.time()-60
            os.utime(film,(old,old))
            breakdown.begin(p)
            self.assertIsNone(breakdown.construction(p)['seconds'])
            time.sleep(.025)
            (p/'Scene').mkdir()
            (p/'Scene'/'scene.h').write_text('void compose(int mode) {}')
            clock=breakdown.construction(p)
            self.assertGreater(clock['seconds'],0)
            (p/'Renders').mkdir()
            (p/'Renders'/'newest').write_text('render')
            self.assertEqual(clock,breakdown.construction(p))

if __name__=='__main__':
    unittest.main()
