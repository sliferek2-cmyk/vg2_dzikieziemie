"""Portable R11 design and PBR tests."""
import sys,unittest,os,tempfile,math
from pathlib import Path
import numpy as np
HERE=Path(__file__).resolve().parent;BASE=HERE.parent/"ruinart"
if not BASE.exists():BASE=HERE.parent/"RuinsV1"
sys.path.insert(0,str(BASE))
from mine_layout import get_gallery,transform,placements,lights,manifest
from mine_surfaces import maps,generate,MATERIALS
class Mine(unittest.TestCase):
    """Check exact plan, deterministic data, textures, and editor coordinate contract."""
    def test_source(self):self.assertEqual(get_gallery(BASE/"CatalogV2.json.gz")["id"],"gallery")
    def test_transform(self):self.assertEqual(transform([1,-3,-30],90),([100,300,-3000],-90))
    def test_unique(self):
        p=placements();keys={(r["mesh"],*r["xyz"],r["yaw_deg"]) for r in p}
        self.assertEqual(len(keys),len(p))
    def test_openings(self):
        p=placements();s=[r for r in p if r["mesh"]=="SM_MineTunnelFloor"]
        self.assertEqual(len(s),9);self.assertEqual({tuple(r["xyz"]) for r in s},{(x,0,0) for x in (-24,-20,-16,16,20,24)}|{(0,y,0) for y in (12,16,20)})
    def test_lights(self):self.assertEqual(len(lights()),sum(r["mesh"]=="SM_Torch" for r in placements()))
    def test_collision_policy(self):
        for r in placements():self.assertEqual(r["collision"],r["mesh"] not in ("SM_Rail4","SM_Puddle","SM_Torch"))
    def test_manifest(self):
        m=manifest([]);self.assertEqual(m["source_anchor_m"],[500,0,-30]);self.assertEqual(m["source_tunnels"],["T04","T05","T07"]);self.assertEqual(len(m["test_caps"]),3);self.assertEqual(m["player_start_cm"],[-2400,0,100])
    def test_maps(self):
        for n in MATERIALS:
            a=maps(n,32);b=maps(n,32)
            self.assertTrue(all(x.shape==(32,32,3) and np.array_equal(x,y) for x,y in zip(a,b)))
    def test_generate(self):
        with tempfile.TemporaryDirectory() as d:
            generate(d,32);self.assertEqual(len(list(Path(d).glob("*.png"))),24)
if __name__=="__main__":unittest.main()
