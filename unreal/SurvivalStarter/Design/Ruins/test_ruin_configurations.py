"""Portable unit and graph E2E regression for the design-only ruin catalog."""
import contextlib
import copy
import io
import unittest
from ruin_configurations import (RAW, cells, neighbors, reach, vertical_options,
                                 allocate_links, build, validate, generate)

class DesignTests(unittest.TestCase):
    """Tests the same data exported to JSON and architectural plans."""
    def test_cells(self):
        self.assertEqual(cells(['eh','.c']),{(0,0):'e',(1,0):'h',(1,1):'c'})
        with self.assertRaises(ValueError):cells(['x'])
    def test_neighbors(self):
        self.assertEqual(set(neighbors((0,0))),{(-1,0),(1,0),(0,-1),(0,1)})
    def test_reach(self):
        self.assertEqual(reach({0:{1},1:{0},2:set()},0),{0,1})
    def test_vertical_options(self):
        a,b=cells(['hh']),cells(['rr'])
        self.assertEqual(next(vertical_options(a,b,set(),3)),((0,0),'stairs',(1,0)))
        self.assertTrue(all(k=='ladder' for _,k,_ in vertical_options(a,b,set(),6)))
        self.assertEqual(list(vertical_options(cells(['n']),cells(['h']),set(),3)),[])
    def test_allocate_links(self):
        maps={3:cells(['hhr']),0:cells(['hhh']),-3:cells(['..h'])}
        links=allocate_links([3,0,-3],maps,{z:set() for z in maps})
        self.assertEqual(len(links),2)
        self.assertNotEqual(links[0]['xy'],links[1]['xy'])
        self.assertIsNone(allocate_links([0,-3],{0:cells(['h']),-3:cells(['.h'])},{0:set(),-3:set()}))
    def test_secret_dead_end(self):
        with self.assertRaises(ValueError):build(1,('Bad','',[(0,['ehs','..c'])]))
    def test_e2e_all(self):
        with contextlib.redirect_stdout(io.StringIO()):
            data=generate()
            self.assertEqual(data,generate())
        self.assertEqual(len(data['variants']),20)
        self.assertEqual(min(c['min_floor_m'] for c in data['variants']),-18)
        self.assertEqual(max(c['max_floor_m'] for c in data['variants']),9)
        for c in data['variants']:
            self.assertGreater(validate(c)[0],0)
    def test_reject_broken_route(self):
        c=build(1,RAW[0]);c['vertical_links']=[]
        with self.assertRaises(AssertionError):validate(c)
    def test_reject_bad_depth(self):
        c=build(1,RAW[0]);c['vertical_links'][0]['low_m']=-99
        with self.assertRaises(AssertionError):validate(c)
    def test_reject_optional_secret_on_required_path(self):
        c=build(2,RAW[1])
        entry=next(l for l in c['levels'] if l['elevation_m']==0)
        # One entry edge removed from ordinary routes; mandatory rooms become unreachable.
        entry['secret_edges'].append([[0,1],[1,1]])
        with self.assertRaises(AssertionError):validate(c)

if __name__=='__main__':unittest.main()
