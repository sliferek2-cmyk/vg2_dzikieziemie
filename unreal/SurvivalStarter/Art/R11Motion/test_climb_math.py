"""Portable regression for physical rung contact and cyclic movement."""
import unittest
from climb_math import limb,phase,CYCLE,smooth
class ClimbTest(unittest.TestCase):
    """Exercise all pure functions and world-space planting invariant."""
    def test_smooth(self):
        """Endpoints and bounded easing."""
        self.assertEqual((smooth(-1),smooth(.5),smooth(2)),(0,.5,1))
    def test_phase(self):
        """60 cm per clip; paused/reversed positions deterministic."""
        self.assertEqual([phase(i) for i in [0,30,60,90,120,90,60]],[0,.5,0,.5,0,.5,0])
    def test_contact(self):
        """During stance, the grip world Z remains the same rung."""
        for off in (0,.5):
            vals=[limb(i/100,off,1.3)[0]+CYCLE*i/100 for i in range(100) if limb(i/100,off,1.3)[2]]
            self.assertLess(max(vals)-min(vals),1e-8)
    def test_loop(self):
        """Both endpoints are identical, swing releases from the rung."""
        for off in (0,.5):
            self.assertEqual(limb(0,off,1.3),limb(1,off,1.3))
        self.assertGreater(limb(.75,0,1.3)[1],.08)
if __name__=="__main__":unittest.main()
