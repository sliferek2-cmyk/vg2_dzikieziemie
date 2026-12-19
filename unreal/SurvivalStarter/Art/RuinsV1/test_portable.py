"""Portable unit and full-catalog E2E tests, no Unreal dependencies."""
import gzip, json, math, tempfile, unittest, os
from pathlib import Path
import numpy as np
from surfaces import maps,png,generate,SURFACES
from layout import validate_demo,ue_transform
from catalog_bridge import sector,split,index

class Portable(unittest.TestCase):
    """Validate repeatability, formats, and no loss of authored route data."""
    def test_texture_determinism(self):
        for name in SURFACES:
            a=maps(name,64); b=maps(name,64)
            for x,y in zip(a,b):
                self.assertEqual(x.shape,(64,64,3));self.assertTrue(np.array_equal(x,y))
            self.assertGreater(a[1][:,:,2].min(),180)
    def test_png(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"a.png";png(p,np.zeros((2,3,3),dtype=np.uint8))
            import struct,zlib
            raw=p.read_bytes();self.assertEqual(raw[:8],b"\x89PNG\r\n\x1a\n")
            self.assertEqual(struct.unpack(">II",raw[16:24]),(3,2))
            pos=8
            while pos<len(raw):
                n=struct.unpack(">I",raw[pos:pos+4])[0];body=raw[pos+4:pos+8+n]
                self.assertEqual(zlib.crc32(body),struct.unpack(">I",raw[pos+8+n:pos+12+n])[0]);pos+=12+n
    def test_generate(self):
        with tempfile.TemporaryDirectory() as d:
            generate(d,32);self.assertEqual(len(list(Path(d).glob("*.png"))),12)
    def test_demo(self):self.assertGreater(validate_demo(),15)
    def test_coordinates(self):self.assertEqual(ue_transform((1,-2,3),90),([100,200,300],-90))
    def test_sector(self):self.assertEqual(sector((-1,128,0),128),[-1,1])
    def test_split(self):
        a,b=[-10,-10,-20],[260,260,-20];res=split(a,b,128)
        self.assertEqual(len(res),4);self.assertEqual(res[0][0],a);self.assertEqual(res[-1][1],b)
        self.assertAlmostEqual(sum(math.dist(p,q) for p,q,_ in res),math.dist(a,b))
        self.assertEqual(res[1][2],[0,0])
    def test_split_boundary(self):
        self.assertEqual(len(split([128,0,0],[128,128,0],128)),1)
    def test_catalog_e2e(self):
        with gzip.open(os.environ["RUIN_CATALOG"],"rt",encoding="utf-8") as f:src=json.load(f)
        result=index(src);self.assertEqual(len(result["variants"]),20)
        for old,new in zip(src["variants"],result["variants"]):
            cells=new["sectors"]
            self.assertEqual({r["id"] for r in old["rooms"]},{r["id"] for c in cells for r in c["rooms"]})
            self.assertEqual({s["id"] for s in old["shafts"]},{s["id"] for c in cells for s in c["shafts"]})
            self.assertEqual({t["id"] for t in old["tunnels"]},{t["id"] for c in cells for t in c["segments"]})
            source=sum(math.dist(a,b) for t in old["tunnels"] for a,b in zip(t["centerline"],t["centerline"][1:]))
            dest=sum(math.dist(s["from_cm"],s["to_cm"])/100 for c in cells for s in c["segments"])
            self.assertAlmostEqual(source,dest,places=3)
        self.assertEqual(result,index(src))
if __name__=="__main__":unittest.main()
