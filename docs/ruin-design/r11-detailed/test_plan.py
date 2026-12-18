"""Tests for physical design data and topological safeguards."""
import unittest,copy,json
from pathlib import Path
from plan import distance,trim,subsections,make_plan,metrics,reach,validate
MACRO=json.loads(Path(__file__).with_name('r11_macro.json').read_text())
class PlanTest(unittest.TestCase):
    """Verify helpers and intentional bad connections."""
    def test_distance(self):self.assertEqual(distance([0,0,0],[3,4,0]),5)
    def test_trim(self):self.assertEqual(trim([0,0,0],[10,10,0],[4,2,4]),[1,1,0])
    def test_sections(self):self.assertEqual(subsections([0,0,0],[201,0,0]),[[0,0,0],[67,0,0],[134,0,0],[201,0,0]])
    def test_reach(self):self.assertEqual(reach({'a':{'b'},'b':{'a'},'c':set()},'a'),{'a','b'})
    def test_e2e(self):
        p=make_plan(MACRO);m=validate(p);self.assertEqual(m['rooms'],27);self.assertEqual(m['shafts'],4)
        self.assertEqual(len(p['tunnels']),25);self.assertEqual(metrics(p),m)
    def test_bad_shaft(self):
        p=make_plan(MACRO);p['shafts'][0]['landings_m']=[] 
        with self.assertRaises(AssertionError):validate(p)
    def test_bad_door(self):
        p=make_plan(MACRO);next(t for t in p['tunnels'] if t['kind']=='boss_gate')['kind']='walk'
        with self.assertRaises(AssertionError):validate(p)
    def test_bad_corridor(self):
        p=make_plan(MACRO);p['tunnels'][0]['centerline'][0][0]+=10
        with self.assertRaises(AssertionError):validate(p)
if __name__=='__main__':unittest.main()
