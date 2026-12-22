"""Portable layout tests for the mineral branch, loop and secret route."""
import unittest,json,math
from secret_layout import *
from secret_paths import LOWER_KIT
class Tests(unittest.TestCase):
    """Check joins and exact Room coordinates against catalogue."""
    def test_catalog(self):
        """The rooms and source topology are unchanged."""
        verify_catalog()
    def test_segmentation(self):
        """Every new corridor is covered without length gaps."""
        for runs in RUNS.values():
            for a,b in runs:self.assertAlmostEqual(sum(r[2] for r in sorted_segments(a,b)),math.dist(a,b))
    def test_join(self):
        """Replace only the identified T18 module and old nest."""
        old=json.loads((LOWER_KIT/"manifest.json").read_text());d=assembly(old,[])
        before=d["placements"][:len(old["placements"])]
        self.assertEqual(sum(a!=b for a,b in zip(before,old["placements"])),2)
        self.assertEqual(d["secret_door"]["position_cm"],[-6400,-65000,-6000])
        self.assertEqual(d["cache"]["iron"]+d["cache"]["copper"],6)
        self.assertEqual([x["mineral"] for x in d["ore_nodes"]],[1,2])
        self.assertEqual(d["shaft_b_origin_cm"],old["shaft_b_origin_cm"])
if __name__=="__main__":unittest.main()
