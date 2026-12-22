"""Verify the shipped riding masks, graph wiring and optional mounted replay log."""
import os
from pathlib import Path
import re
import runpy
import sys
import unittest
from unittest.mock import patch, MagicMock

PROJECT = Path(__file__).resolve().parents[2]


class ForestViewTest(unittest.TestCase):
    """Cover both directions of the material change and the packaged gameplay probe."""

    def setUp(self):
        """Load the actual generator without launching an editor."""
        self.ue = MagicMock()
        with patch.dict(sys.modules, {"unreal": self.ue}):
            self.mod = runpy.run_path(str(PROJECT / "Art/RideMaterials.py"))

    def test_mask_assets(self):
        """Each variant must contain the focus parameter and the reviewed shader code."""
        for source in ("Leaves", "Bark", "PineLog"):
            path = PROJECT / f"Content/SurvivalArt/Materials/M_Ride{source}.uasset"
            data = path.read_bytes().replace(b"\r", b"")
            self.assertIn(self.mod["MASK"].strip().encode(), data)
            self.assertIn(b"RiderFocus", data)

    def test_build_mask(self):
        """Create and connect a mask only on the duplicate."""
        lib = self.ue.EditorAssetLibrary
        lib.does_asset_exist.return_value = False
        edit = self.ue.MaterialEditingLibrary
        edit.get_material_property_input_node.return_value = None
        self.mod["make_variant"]("Leaves")
        lib.duplicate_asset.assert_called_once_with("/Game/SurvivalArt/Materials/M_Leaves",
                                                    "/Game/SurvivalArt/Materials/M_RideLeaves")
        self.assertEqual(edit.connect_material_property.call_args.args[2],
                         self.ue.MaterialProperty.MP_OPACITY_MASK)
        lib.save_loaded_asset.assert_called_once_with(lib.duplicate_asset.return_value,False)

    def test_reject_invalid_mask(self):
        """Never overwrite a material containing an unexpected mask graph."""
        self.ue.MaterialExpressionCustom = str
        with self.assertRaises(RuntimeError):
            self.mod["make_variant"]("Leaves")
        self.ue.EditorAssetLibrary.save_loaded_asset.assert_not_called()

    @unittest.skipUnless(os.environ.get("DZ_RIDE_LOG"),"Set DZ_RIDE_LOG to a packaged -DZCheck replay")
    def test_mounted_replay(self):
        """The riding path must bind four masks and restore exactly the same slot count."""
        text = Path(os.environ["DZ_RIDE_LOG"]).read_text(encoding="utf-8",errors="replace")
        swaps = re.findall(r"ForestView active=(\d+) slots=(\d+) masks=(\d+)",text)
        self.assertEqual(len(swaps),2)
        self.assertGreater(int(swaps[0][1]),0)
        self.assertEqual(swaps,[("1",swaps[0][1],"4"),("0",swaps[0][1],"4")])
        self.assertIn("PineMesh SM_GladePine82 slots=2",text)
        for surface in ("SoftRain","SoftSnow","SoftWind"):
            self.assertIn(f"PineWeather surface={surface} ready=1 count=720",text)
        self.assertIn("DZCheck 103 mount=1 mesh=1 speed=820.0",text)
        self.assertIn("DZCheck 276 mount=0",text)
        self.assertIn("DZCheck 620 mount=0",text)
        self.assertNotRegex(text,r"Fatal error|Ensure condition failed|Failed to compile Material|Set new viewmode:")


if __name__ == "__main__":
    unittest.main()
