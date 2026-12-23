"""Audit the selected GLB source files locally. No network or Unreal installation required."""
from pathlib import Path
import json,struct,hashlib,sys
import numpy as np

def decode(raw):
    """Check GLB framing and return the JSON document and binary chunk."""
    magic,version,total,length,kind=struct.unpack_from('<4sIII4s',raw)
    if (magic,version,total,kind)!=(b'glTF',2,len(raw),b'JSON'):raise ValueError('bad GLB header')
    size,tag=struct.unpack_from('<I4s',raw,20+length)
    if tag!=b'BIN\0' or size+length+28!=total:raise ValueError('bad binary chunk')
    return json.loads(raw[20:20+length]),memoryview(raw)[28+length:]

def array(doc,blob,index):
    """Read the supported dense weight, joint or time accessor with optional byte stride."""
    item=doc['accessors'][index]
    view=doc['bufferViews'][item['bufferView']]
    dtype=np.dtype({5121:'u1',5123:'<u2',5126:'<f4'}[item['componentType']])
    count={'VEC4':4,'SCALAR':1}[item['type']]
    start=view.get('byteOffset',0)+item.get('byteOffset',0)
    a=np.ndarray((item['count'],count),dtype,buffer=blob,offset=start,strides=(view.get('byteStride',count*dtype.itemsize),dtype.itemsize))
    return a/np.iinfo(dtype).max if item.get('normalized') else a

def inspect(raw):
    """Verify positive joint weights, joint bounds, bind matrices and timed bone channels."""
    doc,blob=decode(raw)
    skin=doc['skins'][0]
    bones=skin['joints']
    if doc['accessors'][skin['inverseBindMatrices']]['count']!=len(bones):raise ValueError('bad bind count')
    vertices=0
    for node in doc['nodes']:
        if node.get('skin')!=0:continue
        for primitive in doc['meshes'][node['mesh']]['primitives']:
            a=primitive['attributes']
            weights=array(doc,blob,a['WEIGHTS_0'])
            indices=array(doc,blob,a['JOINTS_0'])
            if weights.shape!=indices.shape or indices.max()>=len(bones):raise ValueError('joint out of range')
            if not np.isfinite(weights).all() or weights.min()<0 or weights.sum(axis=1).min()<=0:raise ValueError('unweighted vertex')
            vertices+=len(weights)
    clips=[]
    for anim in doc['animations']:
        channels=[c for c in anim['channels'] if c['target'].get('node') in bones]
        if not channels:raise ValueError('no skeletal tracks')
        length=max(array(doc,blob,anim['samplers'][c['sampler']]['input']).max() for c in channels)
        if not length>0:raise ValueError('empty clip')
        clips.append(anim['name'])
    if not vertices or not clips:raise ValueError('incomplete rig')
    return len(bones),vertices,clips,doc['asset']['copyright'],hashlib.sha256(raw).hexdigest()

if __name__=='__main__':
    for path in sorted(Path(sys.argv[1]).rglob('*.glb')):
        print(path.name,*inspect(path.read_bytes()))
