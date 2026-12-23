"""Bake the four credited GLBs into bind vertices and sampled joint palettes.

Run with Python 3, numpy, scipy and Pillow. No source scripts are executed.
Coordinates in the output use UE centimetres. The third clip ends after impact.
"""
import json
import struct
import hashlib
import io
import sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.spatial.transform import Rotation, Slerp

# Source slug, SHA-256, target height (spider uses span).
MODELS=[
('tarantula','2c9cd2a0347e606aa76a5c0c140cca866545bec5915543e84aa118baa2e7ec0f',210),
('werewolf','a9a862fc1ad7ab454a0b3f87f3215a234921b698d38dbced1c77c4ba0baa1afa',179),
('horned-demon','1838b48ee68791b6887b1a53d9d9f7c54c632d99912cfb476051fe7a0b90ad94',251),
('antler-wraith','55c280fe1c9f6085ca64c1c0834bb464c87044ba4d9652bd5d3a7c2f77708ff8',220)]
BASIS=np.array([[0,0,1],[-1,0,0],[0,1,0]],float)


class Asset:
    """Strict reader for the pinned, embedded GLB data."""
    def __init__(self,path,digest):
        """Check source identity before deserialization."""
        raw=path.read_bytes()
        if hashlib.sha256(raw).hexdigest()!=digest:
            raise ValueError(path)
        size=struct.unpack_from('<I',raw,12)[0]
        self.g=json.loads(raw[20:20+size])
        self.bin=memoryview(raw)[28+size:]
        self.skin=self.g['skins'][0]

    def array(self,index):
        """Decode interleaved or packed accessors and normalized weights."""
        a=self.g['accessors'][index]
        view=self.g['bufferViews'][a['bufferView']]
        t=np.dtype({5126:'<f4',5121:'u1',5123:'<u2',5125:'<u4'}[a['componentType']])
        dim={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}[a['type']]
        data=np.ndarray((a['count'],dim),t,self.bin,view.get('byteOffset',0)+a.get('byteOffset',0),
                        (view.get('byteStride',dim*t.itemsize),t.itemsize))
        if not np.isfinite(data).all():
            raise ValueError(index)
        return data/np.iinfo(t).max if a.get('normalized') else data

    def colour(self,attr,material):
        """Sample base-colour maps, vertex tints and eye emission markers."""
        pbr=material['pbrMetallicRoughness']
        c=np.tile(np.array(pbr.get('baseColorFactor',[1,1,1,1])[:3],float),(len(attr['POSITION']),1))
        if 'COLOR_0' in attr:
            c*=attr['COLOR_0'][:,:3]
        if 'baseColorTexture' in pbr:
            src=self.g['textures'][pbr['baseColorTexture']['index']]['source']
            v=self.g['bufferViews'][self.g['images'][src]['bufferView']]
            start=v.get('byteOffset',0)
            img=np.asarray(Image.open(io.BytesIO(self.bin[start:start+v['byteLength']])).convert('RGB'))
            x,y=((attr['TEXCOORD_0']%1)*img.shape[1::-1]).astype(int).T
            c*=np.power(img[y,x]/255.,2.2)
        glow=material['name'].startswith(('Eye','Glow'))
        if glow:
            c[:]=[.05,.72,1.] if 'Glow' in material['name'] else [1,.15,.008]
        result=np.zeros((len(c),4),'u1')
        result[:,:3]=np.round(np.sqrt(np.clip(c,0,1))*255)
        result[:,3]=255 if glow else 0
        return result

    def vertices(self):
        """Flatten primitives with at most four normalized influences per vertex."""
        vertices=[];faces=[];base=0
        for p in self.g['meshes'][0]['primitives']:
            a={k:self.array(i) for k,i in p['attributes'].items()}
            rgba=self.colour(a,self.g['materials'][p['material']])
            rows=np.zeros(len(rgba),[('p','<f4',3),('n','<f4',3),('c','u1',4),('j','u1',4),('w','<f4',4)])
            rows['p']=a['POSITION']@BASIS.T
            rows['n']=a['NORMAL']@BASIS.T
            rows['j']=a['JOINTS_0']
            rows['w']=a['WEIGHTS_0']
            rows['c']=rgba
            assert np.allclose(rows['w'].sum(axis=1),1,atol=.0002)
            assert rows['j'].max()<len(self.skin['joints'])
            vertices.append(rows)
            faces.append(self.array(p['indices']).astype('<i4').ravel()+base)
            base+=len(rows)
        return np.concatenate(vertices),np.concatenate(faces)

    def palette(self,clip,scale):
        """Interpolate joint channels, accumulate parent transforms and remove bind pose."""
        nodes=self.g['nodes']
        joints=self.skin['joints']
        samplers=clip['samplers']
        length=max(self.array(s['input'])[-1,0] for s in samplers)
        times=np.linspace(0,length,round(length*24)+1)
        trs=[{k:np.tile(v,(len(times),1)) for k,v in n.items() if k in ('rotation','scale','translation')} for n in nodes]
        for ch in clip['channels']:
            s=samplers[ch['sampler']]
            target=ch['target']
            t=self.array(s['input']).ravel()
            values=self.array(s['output'])
            path=target['path']
            if path=='rotation' and len(t)>1:
                out=Slerp(t,Rotation.from_quat(values))(times.clip(t[0],t[-1])).as_quat()
            else:
                out=np.stack([np.interp(times,t,col) for col in values.T],axis=1)
            trs[target['node']][path]=out
        world=np.tile(np.eye(4),(len(times),len(nodes),1,1))
        def visit(i,parent):
            """Compose one joint in glTF T-R-S order."""
            local=world[:,i]
            k=trs[i]
            if 'rotation' in k:
                local[:,:3,:3]=Rotation.from_quat(k['rotation']).as_matrix()
            if 'scale' in k:
                local[:,:3,:3]*=k['scale'][:,None,:]
            local[:,:3,3]=k.get('translation',0)
            world[:,i]=parent@local
            for child in nodes[i].get('children',[]):
                visit(child,world[:,i])
        for i in self.g['scenes'][0]['nodes']:
            visit(i,np.eye(4))
        inverse=self.array(self.skin['inverseBindMatrices']).reshape(-1,4,4).transpose(0,2,1)
        matrices=(world[:,joints]@inverse)[:,:,:3,:]
        matrices[:,:,:,:3]=BASIS@matrices[:,:,:,:3]@BASIS.T
        matrices[:,:,:,3]=(matrices[:,:,:,3]@BASIS.T)*scale
        return length,matrices.astype('<f4')

    def save(self,path,size):
        """Write rest mesh and four small clips without per-frame mesh duplication."""
        v,f=self.vertices()
        extent=np.ptp(v['p'],axis=0)
        clips={a['name']:a for a in self.g['animations']}
        spider='Threat' in clips
        scale=size/(extent.max() if spider else extent[2])
        v['p']*=scale
        print(path,len(v),len(f),v['p'].min(0),v['p'].max(0),v['c'].mean(0))
        with path.open('wb') as out:
            out.write(struct.pack('<4sIII',b'DZB1',len(v),len(f),len(self.skin['joints'])))
            out.write(v.tobytes());out.write(f.tobytes())
            for key in ['Idle','Run' if 'werewolf' in path.name else 'Walk','Threat' if spider else 'Attack','Idle' if spider else 'Die']:
                length,frames=self.palette(clips[key],scale)
                assert np.isfinite(frames).all()
                out.write(struct.pack('<If',len(frames),length))
                out.write(frames.tobytes())


if __name__=='__main__':
    for slug,digest,size in MODELS:
        Asset(Path(sys.argv[1])/(slug+'.glb'),digest).save(Path(sys.argv[2])/(slug+'.dzb'),size)
