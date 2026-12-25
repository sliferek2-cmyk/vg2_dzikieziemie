"""Portable graph tests and optional packaged Demo 8.6 replay checks."""
from pathlib import Path
import os
import re
import runpy
import sys
import unittest
from unittest.mock import MagicMock,patch

ROOT=Path(__file__).resolve().parents[2]


class WindTests(unittest.TestCase):
    """Check all five generated shader variants without claiming a GPU test."""

    def setUp(self):
        """Mock only the Unreal editor boundary, retaining actual graph helpers."""
        self.ue=MagicMock()
        self.editor=self.ue.EditorAssetLibrary
        self.lib=self.ue.MaterialEditingLibrary
        self.editor.does_asset_exist.return_value=False
        self.lib.get_material_property_input_node.return_value=None
        self.lib.create_material_expression.side_effect=lambda *args: MagicMock()
        with patch.dict(sys.modules,{'unreal':self.ue}):
            self.mod=runpy.run_path(str(ROOT/'Art/TreeWind.py'))

    def test_commandlet_renderer(self):
        """The UE 5.9 material compiler needs a renderer even for a headless cook."""
        build=(ROOT/'Build-Demo8.ps1').read_text(encoding='utf-8')
        imports=[line.lower() for line in build.splitlines() if '-run=pythonscript' in line.lower()]
        self.assertTrue(any('-script=$windscript' in line for line in imports))
        self.assertTrue(any('-script=$source' in line and '-dzorcs' in line for line in imports))
        for invocation in imports:
            with self.subTest(invocation=invocation):
                self.assertIn('-allowcommandletrendering',invocation)
                self.assertIn('-renderoffscreen',invocation)
                self.assertNotIn('-nullrhi',invocation)

    def test_brood_material(self):
        """Check the two creature channels and prevent saving a disconnected shader."""
        self.mod['brood_material']()
        self.editor.duplicate_asset.assert_called_with('/Game/SurvivalArt/Materials/M_Stone',
                                                      '/Game/SurvivalArt/TreeWind/M_Brood')
        self.assertEqual(self.lib.connect_material_property.call_count,2)
        self.editor.save_loaded_asset.assert_called_once()
        self.lib.connect_material_property.return_value=False
        with self.assertRaises(RuntimeError):
            self.mod['brood_material']()
        self.editor.save_loaded_asset.assert_called_once()

    def test_graph(self):
        """Exercise all pin, world and relative helpers through complete material generation."""
        for name in ('Bark','Needles','RideBark','RideNeedles','Grass'):
            self.lib.reset_mock()
            self.mod['generate'](name)
            self.editor.duplicate_asset.assert_called_with('/Game/SurvivalArt/Materials/M_'+name,
                                                          '/Game/SurvivalArt/TreeWind/M_'+name)
            graph=self.lib.connect_material_property.call_args.args
            self.assertEqual(graph[2],self.ue.MaterialProperty.MP_WORLD_POSITION_OFFSET)
            graph[0].set_editor_property.assert_any_call('code',(ROOT/('Art/MeadowWind.ush' if name=='Grass' else 'Art/TreeWind.ush')).read_text())
            self.lib.recompile_material.assert_called_once()
            self.assertEqual(len([c for c in self.lib.create_material_expression.call_args_list
                                  if c.args[1] is self.ue.MaterialExpressionTransformPosition]),2)
        self.assertEqual(self.editor.save_loaded_asset.call_count,5)

    def test_slots(self):
        """Ensure primitive data names and indices match both C++ and the material graph."""
        header=(ROOT/'Source/SurvivalStarter/SurvivalTreeWind.h').read_text()
        for i,name in enumerate(self.mod['SLOTS']):
            obj=self.mod['pin'](None,i)
            obj.set_editor_property.assert_any_call('use_custom_primitive_data',True)
            obj.set_editor_property.assert_any_call('primitive_data_index',i)
            self.assertIn(('DetailRadius' if name=='Radius' else name)+'='+str(i),header)
        args=self.mod['inputs'](None)
        self.assertEqual(set(args),set('Strength Radius Axis Vertex EyeDelta Seconds Root'.split()))

    def test_contact_slots(self):
        """Only grass should bind the 24 contact coordinates after the wind slots."""
        for name,count in [('Grass',29),('Bark',5)]:
            self.lib.reset_mock()
            self.mod['generate'](name)
            entries=[call for call in self.lib.create_material_expression.call_args_list
                     if call.args[1] is self.ue.MaterialExpressionScalarParameter]
            self.assertEqual(len(entries),count)
        for i in range(5,29):
            self.mod['pin'](None,i).set_editor_property.assert_any_call('primitive_data_index',i)

    def test_refresh(self):
        """Only refresh disposable material copies marked by this generator."""
        self.editor.does_asset_exist.return_value=True
        self.editor.get_metadata_tag.return_value='other'
        with self.assertRaises(RuntimeError):self.mod['generate']('Bark')
        self.editor.delete_asset.assert_not_called()
        self.editor.get_metadata_tag.return_value='TreeWind'
        self.mod['generate']('Bark')
        self.editor.delete_asset.assert_called_once_with('/Game/SurvivalArt/TreeWind/M_Bark')

    def test_fail_closed(self):
        """No generated material is saved if wiring fails or source WPO exists."""
        self.lib.connect_material_property.return_value=False
        with self.assertRaises(RuntimeError):self.mod['generate']('Bark')
        self.lib.get_material_property_input_node.return_value=object()
        with self.assertRaises(RuntimeError):self.mod['generate']('Needles')
        self.editor.save_loaded_asset.assert_not_called()

    @unittest.skipUnless(os.getenv('DZ_TREE_LOG'),'requires a packaged Demo 8.6 weather replay')
    def test_replay(self):
        """Confirm both scenery groups, harvest crowns and weather changes on Windows."""
        log=Path(os.environ['DZ_TREE_LOG']).read_text(encoding='utf-8',errors='replace')
        samples=re.findall(r'TreeIK groups=(\d+) crowns=(\d+) quality=\d+ radius=[\d.]+ gust=([\d.]+)',log)
        self.assertGreaterEqual(len(set(x[2] for x in samples)),2)
        self.assertTrue(all(int(a)>=2 and int(b)>0 for a,b,_ in samples))
        self.assertNotRegex(log,r'Fatal error|Ensure condition failed|Failed to compile Material|Shader compilation failures')


if __name__=='__main__':
    unittest.main()
