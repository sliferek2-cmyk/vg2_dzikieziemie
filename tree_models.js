/* Static, offline CC0 tree meshes rendered by the already bundled Three.js. */
'use strict';
const TreeModels=(()=>{
 const assets=Object.freeze([CC0_TREE_PINE,CC0_TREE_BROADLEAF,CC0_TREE_PALM]);
 const byKey=Object.fromEntries(assets.map(a=>[a.key,a]));
 /** Stable species selection matches the forest classifier in the native renderer. */
 function assetFor(x,z,game=G){
  const b=game.biome(x,z);
  return byKey[b==='desert'?'palm':b==='forest'&&game.hash(x,z,81)<.55?'pine':'broadleaf'];
 }
 /** The imported full crown replaces only full standing, falling or settled trees. */
 function fullTree(n,game=G){
  const stage=game.treeStage(n);
  return stage==='standing'||stage==='falling'||(stage==='fallen'&&n.amount===game.TREE.cuts);
 }
 /** Preserve the simulation's tree length; limit the visual canopy's radial extent. */
 function dimensions(asset,length){
  const horizontal=Math.min(length,.68/asset.radius);
  return {horizontal,length,rootRadius:Math.max(.035,Math.min(.22,asset.rootRadius*horizontal))};
 }
 /** Decode packed, little-endian arrays embedded in the offline HTML. */
 function unpack(base64,type){
  const s=atob(base64),bytes=new Uint8Array(s.length);
  for(let i=0;i<s.length;i++)bytes[i]=s.charCodeAt(i);
  if(bytes.length%4)throw Error('Invalid tree buffer');
  const v=new DataView(bytes.buffer),out=type==='index'?new Uint32Array(bytes.length/4):new Float32Array(bytes.length/4);
  for(let i=0;i<out.length;i++)out[i]=type==='index'?v.getUint32(i*4,true):v.getFloat32(i*4,true);
  return out;
 }
 /** Build the real indexed BufferGeometry with the author's normals and texture coordinates. */
 function geometry(T,part){
  const g=new T.BufferGeometry();
  for(const [name,field,width] of [['position','position',3],['normal','normal',3],['uv','uv',2]]){
   const data=unpack(part[field],'float');
   if(data.length!==part.vertices*width||!data.every(Number.isFinite))throw Error('Invalid tree '+name);
   g.setAttribute(name,new T.Float32BufferAttribute(data,width));
  }
  const indices=unpack(part.index,'index');
  if(indices.length!==part.triangles*3||!indices.every(i=>i<part.vertices))throw Error('Invalid tree indices');
  g.setIndex(Array.from(indices));g.computeBoundingSphere();return g;
 }
 /** Apply the same authoritative hinge rotation used by the game physics, after local yaw. */
 function transform(T,dummy,hinge,asset,x,z,node,game=G){
  const pose=game.treePose(x,z,node),d=dimensions(asset,game.treeLength(x,z));
  dummy.position.set(...pose.base);dummy.scale.set(d.horizontal,d.length,d.horizontal);
  dummy.rotation.set(0,game.hash(x,z,119)*Math.PI*2,0);
  hinge.quaternion.setFromAxisAngle(new T.Vector3(pose.dir[1],0,-pose.dir[0]),pose.angle);
  dummy.quaternion.premultiply(hinge.quaternion);dummy.updateMatrix();
  return dummy.matrix;
 }
 /** Data URLs prevent network requests; use source UV orientation and mipmap filtering. */
 function material(T,loader,asset,kind,lite){
  const leaf=kind==='leaf',map=loader.load(leaf?asset.leaf:asset.bark);
  map.colorSpace=T.SRGBColorSpace;map.flipY=asset.flipY;map.wrapS=map.wrapT=T.RepeatWrapping;
  map.anisotropy=lite?1:4;
  const opts={map,side:T.DoubleSide,alphaTest:leaf?.2:0,alphaToCoverage:leaf};
  return lite?new T.MeshLambertMaterial(opts):new T.MeshStandardMaterial({...opts,roughness:.88,metalness:0});
 }
 /** Six shared instanced batches, rather than one draw call per tree. */
 class Grove{
  constructor(T,scene,lite,game=G){
   this.T=T;this.game=game;this.dummy=new T.Object3D();this.hinge=new T.Object3D();this.capacity=game.W*game.H;
   const loader=new T.TextureLoader();this.batches=new Map();
   for(const asset of assets){
    const meshes=asset.parts.map(part=>{
     const mesh=new T.InstancedMesh(geometry(T,part),material(T,loader,asset,part.kind,lite),this.capacity);
     mesh.name='CC0 tree '+asset.key+' '+part.kind;
     mesh.count=0;mesh.visible=false;mesh.frustumCulled=false;mesh.castShadow=true;mesh.receiveShadow=true;
     scene.add(mesh);return mesh;
    });
    this.batches.set(asset.key,{asset,meshes,entries:[],count:0});
   }
   this.signature=null;this.moving=false;
  }
  /** Return true once all six embedded textures have finished loading. */
  ready(){return [...this.batches.values()].every(b=>b.meshes.every(m=>m.material.map.image?.complete&&m.material.map.image.naturalWidth>0));}
  /** Reuse unchanged matrices; only dynamic falling trees require a per-frame refresh. */
  update(state){
   const game=this.game,entries=Object.entries(state.cells).filter(([,c])=>fullTree(c.node,game));
   const signature=entries.map(([key,c])=>key+':'+game.treeStage(c.node)+(game.treeStage(c.node)==='fallen'?JSON.stringify(c.node.physics||c.node.dir):'')).join('|');
   const moving=entries.some(([,c])=>game.treeStage(c.node)==='falling');
   if(signature===this.signature&&!moving&&!this.moving)return;
   this.signature=signature;this.moving=moving;
   for(const b of this.batches.values()){b.count=0;b.entries=[];}
   for(const [key,c] of entries){
    const [x,z]=key.split(',').map(Number),asset=assetFor(x,z,game),b=this.batches.get(asset.key),i=b.count++;
    if(i>=this.capacity)throw Error('Tree instance capacity exceeded');
    const matrix=transform(this.T,this.dummy,this.hinge,asset,x,z,c.node,game);
    for(const mesh of b.meshes)mesh.setMatrixAt(i,matrix);
    b.entries.push({key,stage:game.treeStage(c.node)});
   }
   for(const b of this.batches.values())for(const mesh of b.meshes){mesh.count=b.count;mesh.visible=b.count>0;mesh.instanceMatrix.needsUpdate=true;}
  }
  /** Inspect a model's actual matrix for deterministic regression and diagnostic screenshots. */
  instance(key){
   for(const b of this.batches.values()){
    const index=b.entries.findIndex(e=>e.key===key);
    if(index>=0)return {asset:b.asset.key,stage:b.entries[index].stage,matrix:Array.from(b.meshes[0].instanceMatrix.array.slice(index*16,index*16+16))};
   }
   return null;
  }
 }
 return {assets,assetFor,fullTree,dimensions,unpack,geometry,transform,material,Grove};
})();
