"""Topology and material regression tests for the shipped valley pine and weather."""
from pathlib import Path
import math
import runpy
import sys
import tempfile
import unittest
from unittest.mock import patch, MagicMock

PROJECT=Path(__file__).resolve().parents[2]
ART=PROJECT/'Art'
CONTENT=PROJECT/'Content/SurvivalArt'


class PineTest(unittest.TestCase):
    """Test the repeatable OBJ source and the actual cooked-input packages."""

    def test_geometry(self):
        """Check pivot, extent, complete UVs, bounded triangle count and local indices."""
        gen=runpy.run_path(str(ART/'PineGeometry.py'))
        text=gen['pine_obj']()
        with tempfile.TemporaryDirectory() as folder:
            mesh=gen['export_obj'](folder)
            self.assertEqual(mesh.read_text(encoding='ascii'),text)
            self.assertTrue((mesh.parent/'Pine82.mtl').is_file())
        self.assertNotEqual(text,gen['pine_obj'](908))
        pos=[]
        uv=[]
        triangles={'Bark':0,'Needles':0}
        for line in text.splitlines():
            tag,*words=line.split()
            if tag=='usemtl':
                surface=words[0]
                self.assertIn(surface,triangles)
            if tag=='v':
                pos.append(tuple(map(float,words)))
            if tag=='vt':
                uv.append(tuple(map(float,words)))
            if tag=='f':
                ids=[tuple(map(int,item.split('/'))) for item in words]
                self.assertEqual(len(set(ids)),4)
                self.assertTrue(all(0<i==j<=len(uv) for i,j in ids))
                triangles[surface]+=2
        self.assertEqual(len(pos),len(uv))
        self.assertTrue(all(math.isfinite(x) for v in pos+uv for x in v))
        self.assertEqual(min(v[1] for v in pos),0)
        self.assertTrue(420<max(v[1] for v in pos)<460)
        self.assertTrue(all(math.hypot(x,z)<160 for x,y,z in pos))
        self.assertTrue(7000<triangles['Needles']<12000)
        self.assertTrue(900<triangles['Bark']<2300)

    def test_profiles(self):
        """The five surface packages must embed the intended shader source and riding mask."""
        with patch.dict(sys.modules,{'unreal':MagicMock()}):
            mod=runpy.run_path(str(ART/'PineMaterials.py'))
        for label,profile in [('SoftRain','RAIN'),('SoftSnow','SNOW'),('SoftWind','WIND'),
                              ('Needles','SPRAY'),('RideNeedles','SPRAY')]:
            data=(CONTENT/f'Materials/M_{label}.uasset').read_bytes().replace(b'\r',b'')
            self.assertIn(mod[profile].strip().encode(),data,label)
            if label.endswith('Needles'):
                self.assertIn(mod['TINT'].strip().encode(),data)
            if label=='RideNeedles':
                self.assertIn(mod['ride']['MASK'].strip().encode(),data)
                self.assertIn(b'RiderFocus',data)

    def test_parameters(self):
        """Make the two foliage graphs and three weather profiles against a graph recorder."""
        ue=MagicMock()
        with patch.dict(sys.modules,{'unreal':ue}):
            runpy.run_path(str(ART/'PineMaterials.py'),run_name='__main__')
        self.assertEqual(ue.EditorAssetLibrary.save_loaded_asset.call_count,5)
        self.assertEqual(ue.MaterialEditingLibrary.connect_material_property.call_count,14)


if __name__=='__main__':
    unittest.main()
