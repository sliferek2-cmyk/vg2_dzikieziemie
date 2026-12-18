"""Portable source parser tests; use tiny split inl fixtures or the actual checkout."""
import tempfile,unittest,os
from pathlib import Path
from source_mesh import decode_avatar

class SourceMeshTests(unittest.TestCase):
    """Cover unit conversion, hair filtering, invalid geometry and source format."""
    def test_decode(self):
        """Decode coordinates and split face rows without an external asset."""
        with tempfile.TemporaryDirectory() as root:
            p=Path(root)
            for sex in ('Female','Male'):
                (p/('SurvivalAvatar'+sex+'.inl')).write_text('static constexpr short P[][3]={{1,2,3}, {4,5,6},')
                (p/('SurvivalAvatar'+sex+'1.inl')).write_text('{7,8,9}}; static unsigned short F[][4]={{0,0,1,2},')
                (p/('SurvivalAvatar'+sex+'2.inl')).write_text('{11,0,1,2},{12,0,1,2}};')
            v,f=decode_avatar(p,'female')
            self.assertEqual(v[0],(.0001,-.0002,.0003))
            self.assertEqual(f,[(0,0,1,2),(12,0,1,2)])
            self.assertEqual(decode_avatar(p,'male')[1],[(0,0,1,2),(11,0,1,2)])
            (p/'SurvivalAvatarFemale2.inl').write_text('{0,0,1,999}};')
            with self.assertRaises(ValueError):decode_avatar(p,'female')
            with self.assertRaises(ValueError):decode_avatar(p,'bad')
    def test_real_source(self):
        """Validate actual tracked geometry if the caller provides its directory."""
        source=os.getenv('DZ_AVATAR_SOURCE')
        if not source:self.skipTest('set DZ_AVATAR_SOURCE to the game Source/SurvivalStarter directory')
        for s,v,f in [('female',25275,47312),('male',30189,55184)]:
            p,t=decode_avatar(source,s);self.assertEqual((len(p),len(t)),(v,f))

if __name__=='__main__':unittest.main()
