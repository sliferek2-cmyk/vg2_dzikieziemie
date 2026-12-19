"""Portable tests of design anchors, transforms, placements and manifest."""
import unittest
from pathlib import Path
import shaft_layout as s
class TestShaft(unittest.TestCase):
    """Check all public layout functions."""
    def test_source(self):
        """Read catalog V2 and verify authoritative V1 dimensions."""
        p=Path(__file__).resolve().parent.parent
        base=p/"RuinsV1" if (p/"RuinsV1").exists() else p/"ruinart"
        self.assertEqual(s.source(base/"CatalogV2.json.gz")["xy"],[350,0])
    def test_transform(self):
        """UE cm and mirrored Y/yaw."""
        self.assertEqual(s.transform((1,2,-3),90),([100,-200,-300],-90))
    def test_placements(self):
        """No duplicate placements; all intermediate landing edges guarded."""
        p=s.placements()
        self.assertEqual(len(p),112)
        self.assertEqual(len({(r["mesh"],*r["xyz"],r["yaw_deg"]) for r in p}),112)
        for z in s.LEVELS:
            g=[r for r in p if r["mesh"]=="SM_ShaftGuard" and r["xyz"][2]==z and abs(r["xyz"][0])<=2.2]
            self.assertEqual(len(g),3 if z in (0,30) else 4)
    def test_manifest(self):
        """Preserve travel, source anchor, spawn and actual placements."""
        m=s.manifest([])
        self.assertEqual(m["travel_m"],30)
        self.assertEqual(m["ladder_anchor_cm"],[0,-325,0])
        self.assertEqual(m["ladder_docks_cm"],[0,600,1200,1800,2400,3000])
        self.assertEqual(m["source_anchor_m"],[350,0,-30])
        self.assertEqual(m["placements"],s.placements())
if __name__=="__main__":unittest.main()
