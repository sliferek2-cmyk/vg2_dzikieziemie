"""Offline adaptation of Mint Orc Warrior CC0. Usage: python Art/BakeIronOrc.py mint.glb."""
import hashlib,io,json,struct,sys
from pathlib import Path
import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

def source(path):
    """Read only the pinned GLB, whose geometry layout and texture order are known."""
    b=path.read_bytes()
    if hashlib.sha256(b).hexdigest()!='7eecd4a2e27fab00fef3764012c4b7c2e0864dafea049c4a443f7a53ee7c752a':
        raise ValueError('Unexpected GLB revision')
    length=struct.unpack_from('<I',b,12)[0]
    doc=json.loads(b[20:20+length])
    views=[]
    for a in doc['bufferViews']:
        start=28+length+a.get('byteOffset',0)
        views.append(b[start:start+a['byteLength']])
    arrays=[np.frombuffer(views[a['bufferView']],{5126:'<f4',5123:'<u2',5125:'<u4'}[a['componentType']]).reshape(a['count'],-1) for a in doc['accessors'][:4]]
    return arrays,[Image.open(io.BytesIO(views[i['bufferView']])) for i in doc['images']]

def tangent(p,n,uv,f):
    """Accumulate UV gradients and orthogonalize each tangent including mirrored islands."""
    a,b,c=f.T
    d,e=uv[b]-uv[a],uv[c]-uv[a]
    sign=np.sign(d[:,0]*e[:,1]-e[:,0]*d[:,1])[:,None]
    t=np.zeros_like(n);bit=np.zeros_like(n)
    for i in f.T:
        np.add.at(t,i,sign*((p[b]-p[a])*e[:,1:2]-(p[c]-p[a])*d[:,1:2]))
        np.add.at(bit,i,sign*((p[c]-p[a])*d[:,0:1]-(p[b]-p[a])*e[:,0:1]))
    t-=n*(t*n).sum(1,keepdims=True)
    bad=np.linalg.norm(t,axis=1)<1e-7
    t[bad]=np.cross(n[bad],np.eye(3)[np.abs(n[bad]).argmin(1)])
    t/=np.linalg.norm(t,axis=1,keepdims=True)
    return np.c_[t,np.where((np.cross(n,t)*bit).sum(1)<0,-1,1)]

def body(arrays,path):
    """Remove plinth, weapon, movable limbs. Rebase at pelvis, convert Y-up to UE cm."""
    p,n,uv,f=arrays
    f=f.reshape(-1,3)
    x,y,z=p[f].mean(1).T
    keep=(y>.015)&(abs(x)<np.where(y>.49,.49,.263))&(z<.26)
    ids,remap=np.unique(f[keep].flatten(),return_inverse=True)
    f=remap.reshape(-1,3)
    p,n,uv=p[ids][:,[2,0,1]]*100,n[ids][:,[2,0,1]],uv[ids]
    p[:,2]-=4
    n/=np.linalg.norm(n,axis=1,keepdims=True)
    t=tangent(p,n,uv,f)
    # Unreal uses clockwise faces. Keep the original outward shading normals.
    path.write_bytes(struct.pack('<III',0x3143524f,len(p),f.size)+np.c_[p,n,uv,t].astype('<f4').tobytes()+f[:,::-1].astype('<u4').tobytes())

def maps(images,folder):
    """Layer pigmentation and microrelief on green skin only, convert OpenGL normals to DirectX."""
    base,packed,norm=[np.asarray(i,dtype=np.float32) for i in images]
    r,g,b=base.transpose(2,0,1)
    skin=np.clip((g-np.maximum(r,b)-3)/15,0,1)
    rng=np.random.default_rng(413)
    noise=rng.standard_normal(skin.shape,dtype=np.float32)
    pores=gaussian_filter(noise,.7)
    stain=gaussian_filter(noise,6)*20
    blend=skin[:,:,None]
    pigment=np.clip(.87+.16*stain+.18*pores,.38,1.3)[:,:,None]
    base*=1-blend+blend*pigment*[1.16,.94,1.04]
    dy,dx=np.gradient(pores)
    norm=norm/127.5-1
    norm[:,:,0]-=skin*dx*.52
    norm[:,:,1]=-norm[:,:,1]-skin*dy*.52
    norm/=np.maximum(np.linalg.norm(norm,axis=2,keepdims=True),.001)
    for key,data in [('D',base),('N',127.5*(norm+1)),('R',packed[:,:,[1,2,0]])]:
        image=Image.fromarray(np.clip(data,0,255).astype('uint8'))
        if key=='R':image=image.resize((1024,1024))
        image.save(folder/('T_IronOrc_'+key+'.jpg'),quality=92,subsampling=0)

if __name__=='__main__':
    root=Path(__file__).resolve().parents[1]
    arrays,images=source(Path(sys.argv[1]))
    body(arrays,root/'Content/IronOrc.dzb')
    maps(images,root/'Art/IronOrc')
