"""Unit and end-to-end validations for the design-only macro graph."""
import copy
import json
import unittest
from pathlib import Path
from validate_macro import reachable,validate
DATA=json.loads(Path(__file__).with_name("r11_macro.json").read_text())

class MacroTests(unittest.TestCase):
    """Exercise full graph and deliberate negative mutations."""
    def test_reachable(self):
        self.assertEqual(reachable({"a":{"b"},"b":{"a"},"c":set()},"a"),{"a","b"})
    def test_complete(self):
        self.assertEqual(validate(DATA)["extent_m"],(1500,650))
        self.assertEqual(validate(DATA)["depth_m"],150)
    def test_wrong_scale(self):
        data=copy.deepcopy(DATA);data["target_span_m"]=99
        with self.assertRaises(AssertionError):validate(data)
    def test_misaligned_shaft(self):
        data=copy.deepcopy(DATA);next(n for n in data["nodes"] if n["id"]=="shaft_a_bottom")["xyz"][0]+=1
        with self.assertRaises(AssertionError):validate(data)
    def test_disconnected_cache(self):
        data=copy.deepcopy(DATA);data["edges"]=[e for e in data["edges"] if "ore_cache" not in e[:2]]
        with self.assertRaises(AssertionError):validate(data)
    def test_boss_reward_not_open(self):
        data=copy.deepcopy(DATA);data["edges"][-1][2]="walk"
        with self.assertRaises(AssertionError):validate(data)
    def test_exit_blocked_by_boss(self):
        data=copy.deepcopy(DATA);next(n for n in data["nodes"] if n["id"]=="escape_gallery")["kind"]="boss"
        with self.assertRaises(AssertionError):validate(data)
if __name__=="__main__":unittest.main()
