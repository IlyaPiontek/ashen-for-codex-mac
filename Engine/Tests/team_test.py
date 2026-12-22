"""Transport and ordering regressions, without a GPU or a LAN listener."""
import socket
import sys
import threading
import time
import unittest
import zlib
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
import team


class Scene:
    w,h,samples = 16,16,2
    def frame(self,i):
        time.sleep(.002)
        self.frame_triangles = [i,i]
        return bytes([i])*768


class TeamTests(unittest.TestCase):
    def simulate(self,mode):
        frames = range(7,58)
        a,b = socket.socketpair()
        a.settimeout(3)
        b.settimeout(3)
        def work():
            with b:
                while True:
                    batch = team.receive(b)
                    if batch is None:
                        return
                    for i in batch:
                        if i==9 and mode=='drop':
                            return
                        blob = zlib.compress(bytes([i if mode!='wrong' else 150])*768)
                        team.send(b,[i,[i,i],len(blob)])
                        b.sendall(blob)
                        if mode=='wrong':
                            return
                        time.sleep(.003)
        t = threading.Thread(target=work)
        t.start()
        info = dict(worker_frames=[])
        try:
            with a:
                results = list(team.distribute(a,Scene(),frames,info))
        finally:
            t.join(4)
        self.assertEqual(results,[(bytes([i])*768,[i,i]) for i in frames])
        self.assertGreater(len(info['worker_frames']),0)
        self.assertEqual('disconnect' in info,mode=='drop')

    def test_disconnect(self):
        self.simulate('drop')

    def test_order(self):
        self.simulate('normal')

    def test_bad_control(self):
        with self.assertRaisesRegex(ValueError,'Control frame mismatch'):
            self.simulate('wrong')

    def test_bounded_decode(self):
        for size in (1,1001):
            with self.assertRaises(ValueError):
                team.unpack(zlib.compress(bytes(1000)),size)

if __name__=='__main__':
    unittest.main()
