"""Portable unit tests and whole-catalog E2E tests for expansion contracts."""
import copy,json,unittest
from pathlib import Path
from generate import reach,scaled_z,trim,make_tunnel,make_shaft,overlaps,proper_cross,derive,r11,metrics,validate,generate
ROOT=Path(__file__).parent
OLD=json.loads((ROOT/'source_catalog.json').read_text())
MINE=json.loads((ROOT/'source_r11.json').read_text())
CAT=generate(OLD,MINE)
class CatalogTests(unittest.TestCase):
    """Check positive and negative geometry/topology invariants."""
    def test_reach(self):self.assertEqual(reach({'a':{'b'},'b':{'a'},'c':set()},'a'),{'a','b'})
    def test_scale_z(self):self.assertEqual([scaled_z(x) for x in [-9,-3,0,3]],[-90,-30,0,3])
    def test_trim(self):self.assertEqual(trim([0,0,0],[20,20,0],[4,2,4]),[1,1,0])
    def test_tunnel(self):
        a={'id':'a','xyz':[0,0,-30],'size_m':[10,10,3],'kind':'low_tunnel'}
        b={'id':'b','xyz':[300,0,-30],'size_m':[10,10,3],'kind':'room'}
        t=make_tunnel(1,a,b,'walk');self.assertEqual(t['length_m'],290);self.assertEqual(len(t['markers']),2);self.assertEqual(t['low_choke']['height_m'],1.4)
    def test_shaft(self):
        a={'id':'a','xyz':[0,0,-30]};b={'id':'b','xyz':[0,0,-90]}
        self.assertEqual(len(make_shaft(1,a,b)['landings_m']),9)
    def test_overlap(self):
        a={'xyz':[0,0,0],'size_m':[10,10,3]};b={'xyz':[8,0,0],'size_m':[10,10,3]}
        self.assertTrue(overlaps(a,b));b['xyz'][2]=-3;self.assertFalse(overlaps(a,b))
    def test_cross(self):self.assertTrue(proper_cross([0,0],[10,10],[0,10],[10,0]));self.assertFalse(proper_cross([0,0],[10,0],[0,2],[10,2]))
    def test_r11_identity(self):
        p=r11(MINE)
        for k in ['rooms','tunnels','shafts']:self.assertEqual(p[k],MINE[k])
    def test_all_20(self):
        self.assertEqual(len(CAT['variants']),20)
        self.assertEqual(len({p['id'] for p in CAT['variants']}),20)
        for p in CAT['variants']:self.assertEqual(validate(p),p['metrics'])
    def test_determinism(self):self.assertEqual(generate(OLD,MINE),CAT)
    def test_bad_scale(self):
        p=copy.deepcopy(CAT['variants'][0]);p['rooms'][0]['xyz'][0]+=2000
        with self.assertRaises(AssertionError):validate(p)
    def test_bad_gate(self):
        p=copy.deepcopy(CAT['variants'][0]);next(t for t in p['tunnels'] if t['kind']=='boss_gate')['kind']='walk'
        with self.assertRaises(AssertionError):validate(p)
    def test_missing_secret(self):
        p=copy.deepcopy(CAT['variants'][1]);p['tunnels']=[t for t in p['tunnels'] if t['kind']!='secret']
        with self.assertRaises(AssertionError):validate(p)
    def test_bad_shaft(self):
        p=copy.deepcopy(CAT['variants'][1]);p['shafts'][0]['landings_m']=[]
        with self.assertRaises(AssertionError):validate(p)
if __name__=='__main__':unittest.main()
