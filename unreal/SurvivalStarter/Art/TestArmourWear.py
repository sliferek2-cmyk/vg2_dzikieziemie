"""Portable map bake and PNG integration checks."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
import ArmourWear as w


class WearTests(unittest.TestCase):
    """Test repeatability and channel contracts for all three finishes."""
    def test_fields(self):
        """Check bounded masks and deterministic strokes."""
        self.assertEqual([w.clamp(x) for x in (-1,.5,2)],[0,.5,1])
        for fn in (lambda r:w.noise(64,5,r),lambda r:w.scars(64,r)):
            values=fn(w.Random(42))
            self.assertEqual(values,fn(w.Random(42)))
            self.assertTrue(0<=min(values)<max(values)<=1)
        self.assertEqual(w.normals([0]*4,2)[0][:3],bytes((128,128,255)))

    def test_layers(self):
        """Leather remains dielectric except on the raised studs."""
        for kind in range(3):
            rgb,m,z=w.paint(kind,.2,.1,.2,0,.1,.4)
            self.assertEqual(m[1]==0,kind==1)
            _,metal,top=w.paint(kind,.2,.1,.2,0,.2,.205)
            self.assertGreater(top,z)
            self.assertGreater(metal[1],200)

    def test_import_sources(self):
        """Run the full PNG pipeline and assert independent triplets."""
        with TemporaryDirectory() as tmp:
            for i in range(3):
                paths=w.generate(Path(tmp),i,64)
                self.assertEqual(len(w.bake(i,64)),3)
                for path in paths:
                    self.assertTrue(path.read_bytes().startswith(b'\x89PNG'))
            self.assertEqual(len({p.read_bytes() for p in Path(tmp).glob('*.png')}),9)


if __name__=='__main__':
    unittest.main()
