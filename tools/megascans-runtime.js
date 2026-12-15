/* Optional local GLB presentation layer; never modifies authoritative gameplay. */
'use strict';
const MegascansPreview=class {
 /** Choose the scan only for intact rock or a cleared stump; preserve damage, loot and falling physics. */
 static slot(game,x,z,cell){
  const n=cell.node;
  if(game.rockStage(n)==='solid'&&n.amount===game.ROCK.hits)
   return game.biome(x,z)==='desert'?'rock-desert':'rock-forest';
  if(game.treeStage(n)==='stump'&&!Object.values(n.loot||{}).some(v=>v>0))return 'stump';
  return null;
 }
 /** Fit an imported model in a gameplay cell while retaining its proportions. */
 static fitScale(size,slot){
  const d=Math.hypot(size.x,size.z),h=size.y;
  if(!Number.isFinite(d)||!Number.isFinite(h)||d<=0||h<=0)throw new Error('Empty or invalid mesh bounds');
  return Math.min((slot==='stump'?.50:.94)/d,(slot==='stump'?.22:.68)/h);
 }
 /** Load the local scans asynchronously, retaining procedural art until ready. */
 constructor(T,scene,onReady,pack=typeof MegascansPack==='undefined'?{}:MegascansPack){
  Object.assign(this,{T,scene,onReady,models:new Map(),placements:new Map(),instances:[],errors:[]});
  this.pending=Promise.all(Object.entries(pack).map(([slot,encoded])=>this.load(slot,encoded)));
 }
 /** Decode a self-contained GLB with the official Three.js loader and prepare shared instancing data. */
 async load(slot,encoded){
  const T=this.T;
  try{
   const bytes=Uint8Array.from(atob(encoded),c=>c.charCodeAt(0));
   const result=await new T.GLTFLoader().parseAsync(bytes.buffer,'');
   const root=result.scene;root.updateMatrixWorld(true);
   const bounds=new T.Box3().setFromObject(root),size=bounds.getSize(new T.Vector3()),center=bounds.getCenter(new T.Vector3());
   const scale=MegascansPreview.fitScale(size,slot);
   const transform=new T.Matrix4().makeScale(scale,scale,scale).multiply(new T.Matrix4().makeTranslation(-center.x,-bounds.min.y,-center.z));
   const parts=[];let triangles=0;
   root.traverse(obj=>{
    if(!obj.isMesh)return;
    if(obj.isSkinnedMesh||obj.isInstancedMesh||obj.morphTargetInfluences)throw new Error('Only static meshes are supported');
    triangles+=(obj.geometry.index?.count||obj.geometry.attributes.position.count)/3;
    parts.push({geometry:obj.geometry,material:obj.material,matrix:new T.Matrix4().multiplyMatrices(transform,obj.matrixWorld)});
   });
   if(!parts.length||triangles>6000||parts.length>8)throw new Error('Choose a static low-LOD mesh (max 6000 triangles, 8 parts)');
   this.models.set(slot,parts);this.onReady();
  }catch(error){this.errors.push({slot,message:String(error)});console.warn('Private scan unavailable:',slot,error);}
 }
 /** Begin a fresh list of instances for a changed scene signature. */
 begin(){this.placements=new Map();}
 /** Register a replacement at terrain height; false leaves original procedural geometry intact. */
 place(game,x,z,cell,y){
  const slot=MegascansPreview.slot(game,x,z,cell);
  if(!this.models.has(slot))return false;
  if(!this.placements.has(slot))this.placements.set(slot,[]);
  this.placements.get(slot).push({x,y:y-.012,z,angle:game.hash(x,z,173)*Math.PI*2});
  return true;
 }
 /** Replace instance batches, sharing immutable geometry and PBR materials across cells. */
 finish(){
  const T=this.T;
  for(const instance of this.instances){this.scene.remove(instance);instance.dispose();}
  this.instances=[];
  for(const [slot,placements] of this.placements){
   for(const part of this.models.get(slot)){
    const mesh=new T.InstancedMesh(part.geometry,part.material,placements.length);
    mesh.name='megascans:'+slot;mesh.castShadow=mesh.receiveShadow=true;
    placements.forEach(({x,y,z,angle},i)=>{
     const matrix=new T.Matrix4().makeRotationY(angle);matrix.setPosition(x,y,z);
     mesh.setMatrixAt(i,matrix.multiply(part.matrix));
    });
    mesh.instanceMatrix.needsUpdate=true;mesh.computeBoundingSphere();
    this.scene.add(mesh);this.instances.push(mesh);
   }
  }
 }
};
if(typeof module!=='undefined'&&module.exports)module.exports=MegascansPreview;
