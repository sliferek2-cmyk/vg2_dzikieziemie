"""Cross-check shipped material references and shader source without launching the editor."""
from pathlib import Path
import runpy
import sys
import unittest
from unittest.mock import patch, MagicMock

PROJECT = Path(__file__).resolve().parents[2]
ART = PROJECT / "Content/SurvivalArt"


class ValleyTest(unittest.TestCase):
    """Catch missing maps, stale generated shaders and incomplete graph connections."""

    def setUp(self):
        """Load the real generator without running its editor entry point."""
        self.ue = MagicMock()
        self.ue.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD = 1
        self.ue.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL = 2
        with patch.dict(sys.modules, {"unreal": self.ue}):
            self.mod = runpy.run_path(str(PROJECT / "Art/ValleyMaterials.py"))

    def test_assets(self):
        """All 13 materials include their current UV, tint and PBR textures."""
        surfaces = self.mod["SURFACES"]
        self.assertEqual(len(surfaces), 13)
        for name, (maps, uv, color, strength, floor) in surfaces.items():
            with self.subTest(material=name):
                data = (ART / f"Materials/M_{name}.uasset").read_bytes().replace(b"\r", b"")
                self.assertIn(uv.strip().encode(), data)
                self.assertIn(color.strip().encode(), data)
                self.assertIn(f"N.xy*{strength}".encode(), data)
                self.assertIn(f"max({floor},R.r)".encode(), data)
                names = ([maps+"_"+s for s in ("Diffuse","nor_dx","Rough")] if "_" in maps
                         else [f"T_{maps}_{s}" for s in "DNR"])
                for tex in names:
                    self.assertTrue((ART / f"Textures/{tex}.uasset").is_file())
                    self.assertIn(f"/Game/SurvivalArt/Textures/{tex}".encode(), data)

    def test_graph(self):
        """Build each graph against a recorder and verify three connected outputs."""
        for name,spec in self.mod["SURFACES"].items():
            with self.subTest(material=name):
                self.ue.reset_mock()
                self.mod["build"](name,spec)
                edit = self.ue.MaterialEditingLibrary
                props = [call.args[2] for call in edit.connect_material_property.call_args_list]
                self.assertEqual(props,[self.ue.MaterialProperty.MP_BASE_COLOR,
                    self.ue.MaterialProperty.MP_NORMAL,self.ue.MaterialProperty.MP_ROUGHNESS])
                self.ue.EditorAssetLibrary.save_loaded_asset.assert_called_once()

    def test_function_keys(self):
        """Keep gameplay keys from switching the development renderer to debug modes."""
        config = (PROJECT / 'Config/DefaultInput.ini').read_text(encoding="utf-8-sig")
        bindings = config.split('[/Script/Engine.PlayerInput]')[1]
        for key, command in [(2,'viewmode unlit'), (5,'viewmode shadercomplexity'), (9,'shot showui')]:
            self.assertIn(f'-DebugExecBindings=(Key=F{key},Command="{command}")',bindings)

    def test_reject_bad_pin(self):
        """A missing connection must stop the generator before it saves."""
        self.ue.MaterialEditingLibrary.connect_material_expressions.return_value = False
        with self.assertRaises(RuntimeError):
            self.mod["build"]("Ground",self.mod["SURFACES"]["Ground"])
        self.ue.EditorAssetLibrary.save_loaded_asset.assert_not_called()


if __name__ == "__main__":
    unittest.main()
