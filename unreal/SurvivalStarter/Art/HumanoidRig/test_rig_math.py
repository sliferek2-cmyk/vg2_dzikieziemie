"""Portable unit tests for the skeleton, weight rules and timing contract."""
import unittest
import json
from pathlib import Path
from rig_math import *
class RigTests(unittest.TestCase):
    """Test topology and independent animation utilities on both body types."""
    def test_skeleton(self):
        """Check topology identity, parent order and nonzero lengths."""
        j=json.loads(Path(__file__).with_name('joints.json').read_text())
        ss=[skeleton(v) for v in j.values()]
        self.assertEqual([(n,p,d) for n,p,a,b,d in ss[0]],[(n,p,d) for n,p,a,b,d in ss[1]])
        for bones in ss:
            seen=set()
            for n,p,a,b,d in bones:
                self.assertNotIn(n,seen)
                self.assertTrue(p is None or p in seen)
                self.assertGreater(sum((x-y)**2 for x,y in zip(a,b)),1e-8)
                seen.add(n)
            self.assertEqual(len(seen),55)
            self.assertIn('grip_r',seen)
    def test_interpolation(self):
        """Cover easing, nested vectors, endpoints and midpoint."""
        self.assertEqual(ease(-1),0);self.assertEqual(ease(2),1)
        self.assertEqual(ease(.5),.5)
        self.assertEqual(lerp(((0,2),(4,6)),((2,4),(6,8)),.5),((1,3),(5,7)))
        self.assertEqual(track([(0,2),(1,4)],-.1),2)
        self.assertEqual(track([(0,2),(1,4)],.5),3)
        self.assertEqual(track([(0,2),(1,4)],2),4)
    def test_contact(self):
        """Each contact action has a wind-up, exact contact and completed recovery."""
        for n,(duration,contact,loop) in CLIPS.items():
            if contact:
                self.assertFalse(loop)
                self.assertEqual(attack_phase(n,0),0)
                self.assertEqual(attack_phase(n,contact*.6),-1)
                self.assertEqual(attack_phase(n,contact),1)
                self.assertEqual(attack_phase(n,duration),0)
    def test_gait(self):
        """Loops close, sprint exceeds walk, and crouch lowers body."""
        for n,(duration,_,loop) in CLIPS.items():
            if loop:
                for a,b in zip(gait(n,0),gait(n,duration)):self.assertAlmostEqual(a,b)
        self.assertGreater(gait('sprint',5)[2],gait('walk',5)[2])
        self.assertLess(gait('crouch_idle',0)[1],gait('idle',0)[1]-.2)
    def test_segment(self):
        """Check interior projections, clamped ends and degenerate segments."""
        self.assertEqual(segment_distance_sq((.5,2,0),(0,0,0),(1,0,0)),4)
        self.assertEqual(segment_distance_sq((2,0,0),(0,0,0),(1,0,0)),1)
        self.assertEqual(segment_distance_sq((2,0,0),(0,0,0),(0,0,0)),4)
    def test_weights(self):
        """Check normalized nonnegative nearest-four skin influence weights."""
        w=normalized_weights([(str(i),i) for i in range(8)])
        self.assertEqual(len(w),4);self.assertAlmostEqual(sum(v for _,v in w),1)
        self.assertGreater(w[0][1],w[1][1]);self.assertEqual(normalized_weights([]),[])
    def test_two_bone_ik(self):
        """Reachable and clamped targets preserve both limb lengths."""
        for target in ((0,0,-1.2),(0,0,-3)):
            k,a=two_bone_knee((0,0,0),target,(0,-1,0),.8,.8)
            self.assertAlmostEqual(sum(v*v for v in k)**.5,.8,places=5)
            self.assertAlmostEqual(sum((x-y)**2 for x,y in zip(k,a))**.5,.8,places=5)
            self.assertLess(k[1],0)
        with self.assertRaises(ValueError):two_bone_knee((0,0,0),(0,0,0),(0,-1,0),.8,.8)
if __name__=='__main__':unittest.main()
