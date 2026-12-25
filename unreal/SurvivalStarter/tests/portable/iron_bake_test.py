"""Rebuild the CC0 adaptation and compare it with the distributed geometry and maps."""
import sys,tempfile
from pathlib import Path
sys.path.insert(0,str(Path('Art').resolve()))
import BakeIronOrc as bake

def test_bake(path):
    """Cover source validation, UV tangent basis, mesh extraction and texture generation."""
    with tempfile.TemporaryDirectory() as d:
        folder=Path(d)
        try:
            bake.source(Path(__file__))
            raise AssertionError('Unknown revision accepted')
        except ValueError:
            pass
        arrays,images=bake.source(path)
        bake.body(arrays,folder/'IronOrc.dzb')
        assert (folder/'IronOrc.dzb').read_bytes()==Path('Content/IronOrc.dzb').read_bytes()
        bake.maps(images,folder,arrays)
        for key in 'DNR':
            name=f'T_IronOrc_{key}.jpg'
            assert (folder/name).read_bytes()==(Path('Art/IronOrc')/name).read_bytes()

if __name__=='__main__':test_bake(Path(sys.argv[1]))
