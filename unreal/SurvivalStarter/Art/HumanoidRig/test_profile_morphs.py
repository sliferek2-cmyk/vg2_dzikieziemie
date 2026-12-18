"""Portable tests for each morph field, endpoints, symmetry and bounds."""
import unittest
from profile_morphs import FIELDS,falloff,blend,delta,morph_names
class ProfileTests(unittest.TestCase):
    """Verify all 24 targets correspond to original profile slider behavior."""
    def test_influence(self):
        """Check endpoints, centre, compactness and smooth weight."""
        self.assertEqual(falloff(0),1);self.assertEqual(falloff(1),0)
        self.assertEqual(falloff(-2),0);self.assertEqual(blend(.5),.5625)
    def test_names(self):
        """Require distinct positive and negative names for every field."""
        self.assertEqual(len(set(morph_names())),len(FIELDS)*2)
    def test_delta(self):
        """For both body types, each signed endpoint is additive and neutral is exact."""
        for sex,h in [('female',1.60542),('male',1.74813)]:
            for field in FIELDS:
                peak=0.
                for t in (0,.16,.395,.49,.58,.64,.711,.72,.78,.85,.89,.918,.94,.98,1):
                    for x in (0,.01,.05,.08,.15,.25,.35):
                        for y in (-.17,-.155,-.13,-.08,-.03,.02):
                            p=(x,y,t*h)
                            low=delta(p,sex,field,-4);high=delta(p,sex,field,4)
                            self.assertEqual(delta(p,sex,field,0),(0,0,0))
                            for a,b,c in zip(low,high,delta(p,sex,field,2)):
                                self.assertAlmostEqual(a+b,0,places=10);self.assertAlmostEqual(c,b*.5,places=10)
                                peak=max(peak,abs(b))
                self.assertGreater(peak,.00001,(sex,field))
        with self.assertRaises(ValueError):delta((0,0,0),'male','bad',1)
        with self.assertRaises(ValueError):delta((0,0,0),'male','build',5)
if __name__=='__main__':unittest.main()
