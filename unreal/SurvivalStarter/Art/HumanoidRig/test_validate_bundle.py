"""Bundle integrity contract; verify tampered and unexpected files are rejected."""
import tempfile,json,unittest
from pathlib import Path
from validate_bundle import validate,digest
from rig_math import CLIPS
from profile_morphs import morph_names
class BundleTests(unittest.TestCase):
    """Test exact expected artifact set and integrity failures."""
    def test_hashes(self):
        """Generate a tiny complete fixture, then alter data and manifest."""
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp); paths=['Humanoids.blend']
            assets={}
            for s in ('female','male'):
                (root/s).mkdir();paths+=[f'{s}/SkeletalMesh.fbx']+[f'{s}/{n}.fbx' for n in CLIPS]
                assets[s]={'bones':55,'morphs':morph_names(),'clips':list(CLIPS)}
            for name in paths:(root/name).write_bytes(name.encode())
            manifest={'fps':30,'clips':CLIPS,'assets':assets,'sha256':{n:digest(root/n) for n in paths}}
            p=root/'manifest.json';p.write_text(json.dumps(manifest));_,signature=validate(root)
            self.assertEqual(len(signature),64)
            (root/'male/idle.fbx').write_bytes(b'tampered')
            with self.assertRaises(ValueError):validate(root)
            (root/'male/idle.fbx').write_bytes(b'male/idle.fbx')
            manifest['sha256']['../untrusted.fbx']='0'*64;p.write_text(json.dumps(manifest))
            with self.assertRaises(ValueError):validate(root)
if __name__=='__main__':unittest.main()
