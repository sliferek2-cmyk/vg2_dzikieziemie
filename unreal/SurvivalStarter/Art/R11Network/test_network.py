"""Unit tests for catalogue integrity, transforms and continuous module layout."""
import unittest,json,math
from pathlib import Path
from network_layout import *
from network_paths import RUINS,GALLERY_KIT,SHAFT_KIT
ROOT=Path(__file__).resolve().parent.parent
class NetworkTests(unittest.TestCase):
    """Validate pure Python assembly independently of Blender."""
    def test_catalog(self):
        """Endpoints and dimensions match the pinned design."""
        verify_catalog(RUINS/"CatalogV2.json.gz")
    def test_transform(self):
        """Unreal mirror, yaw and scaling are preserved."""
        r=record("x",(2,3,-4),90,(1,.9,1),False)
        self.assertEqual((r["position_cm"],r["yaw"],r["scale"],r["collision"]),([200,-300,-400],-90,[1,.9,1],False))
    def test_segments(self):
        """Uniform segments cover each exact run with no gap."""
        for a,b in RUNS.values():
            ss=segments(a,b);self.assertAlmostEqual(sum(s[2] for s in ss),math.dist(a,b))
            self.assertTrue(all(0<s[2]<=12 for s in ss))
            self.assertAlmostEqual(math.dist(a,ss[0][0][:2]),ss[0][2]/2)
            self.assertAlmostEqual(math.dist(b,ss[-1][0][:2]),ss[-1][2]/2)
        for b in ((0,0),(-1,0),(2,3)):
            with self.assertRaises(ValueError):segments((0,0),b)
    def test_assembly(self):
        """Original access guard only removed at connected dock; previous modules preserved."""
        g=json.loads((GALLERY_KIT/"manifest.json").read_text());s=json.loads((SHAFT_KIT/"manifest.json").read_text())
        d=assembly(g,s,[]);self.assertAlmostEqual(d["new_tunnel_m"],907.5)
        self.assertEqual(sum(r["kit"]=="shaft" for r in d["placements"]),len(s["placements"])-1)
        self.assertEqual(sum(r["kit"]=="gallery" for r in d["placements"]),len(g["placements"])+3+sum((len(segments(*r))+1)//2 for r in RUNS.values())+2*len(ROOMS))
        self.assertNotIn((-136,0,0),[tuple(r["xyz"]) for r in d["placements"] if r["mesh"]=="SM_ShaftGuard"])
        self.assertEqual(sum(r["mesh"]=="SM_R11EndCap" for r in d["placements"]),1)
if __name__=="__main__":unittest.main()
