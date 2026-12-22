"""Portable unit checks for second shaft and level join."""
import unittest,json
from lower_layout import *
from lower_paths import NETWORK_KIT
class Tests(unittest.TestCase):
    """Preserve upper geometry and validate exact V3 layout."""
    def test_catalog(self):
        """Check source dimensions and two tunnel endpoints."""
        verify_catalog()
    def test_shaft(self):
        """There are ten ladder segments, eleven landings and correct gate openings."""
        r=shaft_records()
        self.assertEqual(len([x for x in r if x["mesh"]=="SM_ShaftLadder6"]),10)
        self.assertEqual(len([x for x in r if x["mesh"] in ("SM_ShaftLandingClimb","SM_ShaftRoomRingClimb","SM_ShaftRoomRing")]),11)
        self.assertEqual(len([x for x in r if x["mesh"]=="SM_ShaftWallDoor6"]),2)
    def test_join(self):
        """Only old cap is removed; exact total run and separate anchors."""
        old=json.loads((NETWORK_KIT/"manifest.json").read_text());d=assembly(old,[])
        self.assertEqual(d["placements"][:len(old["placements"])-1],[r for r in old["placements"] if r["mesh"]!="SM_R11EndCap"])
        self.assertEqual(d["lower_tunnel_m"],427)
        self.assertEqual(d["shaft_b_ladder_cm"],[35000,-18325,-6000])
        self.assertEqual(d["shaft_origin_cm"],old["shaft_origin_cm"])
if __name__=="__main__":unittest.main()
