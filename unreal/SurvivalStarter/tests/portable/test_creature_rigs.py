"""Portable validator checks using a small synthetic GLB, with no asset downloads."""
import unittest
from pathlib import Path
import sys,json,struct
sys.path.insert(0,str(Path(__file__).resolve().parents[2]))
from Art.CheckCreatureRigs import decode,array,inspect
class Rigs(unittest.TestCase):
    """Cover both binary framing and skeletal channel validation."""
    def sample(self,joint=0):
        """Generate one weight set and one timed joint channel."""
        data=bytes([joint,0,0,0,255,0,0,0])+struct.pack('<ff',0,1)
        doc=dict(asset=dict(copyright='test'),nodes=[dict(skin=0,mesh=0)],
            skins=[dict(joints=[0],inverseBindMatrices=0)],
            bufferViews=[dict(byteOffset=x) for x in (0,4,8)],
            accessors=[dict(count=1,bufferView=0,componentType=5121,type='VEC4'),
                       dict(count=1,bufferView=1,componentType=5121,type='VEC4',normalized=True),
                       dict(count=2,bufferView=2,componentType=5126,type='SCALAR')],
            animations=[dict(name='Walk',channels=[dict(target=dict(node=0),sampler=0)],samplers=[dict(input=2)])],
            meshes=[dict(primitives=[dict(attributes=dict(JOINTS_0=0,WEIGHTS_0=1))])])
        j=json.dumps(doc).encode()
        j+=b' '*(-len(j)%4)
        return struct.pack('<4sIII4s',b'glTF',2,28+len(j)+len(data),len(j),b'JSON')+j+struct.pack('<I4s',len(data),b'BIN\0')+data
    def test_rig(self):
        """Check normalized weights and named clips."""
        raw=self.sample()
        d,b=decode(raw)
        self.assertEqual(array(d,b,1)[0,0],1)
        self.assertEqual(inspect(raw)[:3],(1,1,['Walk']))
    def test_invalid(self):
        """Reject truncated chunks and unknown joints."""
        with self.assertRaises(ValueError):decode(self.sample()[:-2])
        with self.assertRaises(ValueError):inspect(self.sample(1))
