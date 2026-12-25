"""Check the procedural orc textures outside the Unreal importer."""
import sys
import tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Art'))
import OrcAtlas

def test_atlas():
    """Verify PNG chunks, channel bounds, tile identity and repeatable output."""
    with tempfile.TemporaryDirectory() as temp:
        dest=Path(temp)
        colour,mask=OrcAtlas.generate(dest)
        data=colour.read_bytes()
        assert OrcAtlas.chunk(b'IEND',b'')==data[-12:]
        for path in (colour,mask):
            with Image.open(path) as image:
                assert image.size==(512,512) and image.mode=='RGB'
                image.verify()
        with Image.open(mask) as image:
            assert image.crop((256,0,512,256)).getextrema()[1]==(15,238)
            assert image.crop((256,0,512,256)).getextrema()[0]==(76,220)
            assert image.getpixel((10,80))[1]==0
            assert image.getextrema()[0][0]>0
        assert data==OrcAtlas.generate(dest)[0].read_bytes()
        for i in range(4):
            assert OrcAtlas.surface(i,24,46,0)!=OrcAtlas.surface(i,24,46,.8)

if __name__=='__main__':test_atlas()
