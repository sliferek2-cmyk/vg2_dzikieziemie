/* Offline CC0 player art. Authoritative actors and original CPU/WebGL 2 renderers remain unchanged. */
'use strict';
const VillagerVisual=class {
 /** Find the right wrist, excluding individual fingers. */
 static rightHand(root){
  let hand=null;root.traverse(o=>{if(!o.isBone)return;
   const n=o.name.toLowerCase().replace(/[^a-z0-9]/g,'');
   if(/(?:righthand|rightwrist|handr|wristr|rhand|rwrist)$/.test(n)&&!hand)hand=o;
  });return hand;
 }
 /** Choose a genuine walking clip without relying on animation order. */
 static walking(clips){return clips.find(c=>/walk/i.test(c.name))||null;}
 /** Strip horizontal root motion; world movement is authoritative, not animation driven. */
 static inPlace(clip){
  const result=clip.clone();
  for(const t of result.tracks)if(/(?:root|hips|pelvis)[^.\]]*\]?\.position$/i.test(t.name)&&t.getValueSize()===3){
   const x=t.values[0],z=t.values[2];for(let i=0;i<t.values.length;i+=3){t.values[i]=x;t.values[i+2]=z;}
  }return result;
 }
 /** Calculate a stable world pose, preserving terrain, heading and jump. */
 static pose(a,angle,time,ground){
  const bend=Math.max(0,Math.min(1,a.bend||0)),moving=!!a.path?.length;
  return {x:a.x,y:ground+(a.lift||0),z:a.y,angle,bend,moving,phase:moving?Math.max(0,time):0};
 }
 /** Replace actual players, not NPCs, escort duplicates or wanderers. */
 static eligible(ids,a){return ids.has(a.id)&&!a.npc;}
 /** Find a valid model size and scale the asset to the established actor height. */
 static fit(size,center,bottom){
  if(![size.x,size.y,size.z,center.x,center.z,bottom].every(Number.isFinite)||size.y<=0)throw Error('Invalid character bounds');
  return {scale:.95/size.y,offset:[-center.x,-bottom,-center.z]};
 }
 /** Load the embedded self-contained rig exactly once, sharing geometry and textures. */
 constructor(T,scene,encoded){
  Object.assign(this,{T,scene,ready:false,entries:new Map(),active:new Set(),ids:new Set(),error:null,portraitEntry:null});
  this.pending=this.load(encoded);
 }
 /** Validate the loaded rig and retain its original bounds. */
 async load(encoded){
  const T=this.T;
  try{
   const bytes=Uint8Array.from(atob(encoded),c=>c.charCodeAt(0));
   const gltf=await new T.GLTFLoader().parseAsync(bytes.buffer,'');
   const model=gltf.scene;model.updateMatrixWorld(true);
   const bounds=new T.Box3().setFromObject(model),size=bounds.getSize(new T.Vector3()),center=bounds.getCenter(new T.Vector3());
   const walk=VillagerVisual.walking(gltf.animations);
   let triangles=0,skins=0,textures=0;
   model.traverse(o=>{if(o.isMesh){triangles+=(o.geometry.index?.count||o.geometry.attributes.position.count)/3;o.castShadow=o.receiveShadow=true;
    for(const material of [].concat(o.material||[]))if(material?.map)textures++;
   }if(o.isSkinnedMesh)skins++;});
   if(!walk||!(walk.duration>0)||!skins||!textures||!VillagerVisual.rightHand(model)||triangles>120000)throw Error('Model lacks valid walk, skin, textures, right wrist or exceeds triangle budget');
   this.model=model;this.walk=VillagerVisual.inPlace(walk);
   this.design=AvatarDesign.prepare(T,model);this.toolMeshes=new Map();
   Object.assign(this,VillagerVisual.fit(size,center,bounds.min.y),{triangles,skins,textures,ready:true});
  }catch(e){this.error=String(e);console.warn('Villager asset unavailable; using original model',e);}
 }
 /** Clone the skeleton, never the material or immutable geometry. */
 createEntry(){
  const T=this.T,model=T.cloneSkeleton(this.model),offset=new T.Group(),pivot=new T.Group(),root=new T.Group();
  offset.position.set(...this.offset);offset.add(model);pivot.scale.setScalar(this.scale);pivot.add(offset);root.add(pivot);
  root.name='villager:player';const mixer=new T.AnimationMixer(model),action=mixer.clipAction(this.walk);
  const design=AvatarDesign.attach(T,model,this.design),hand=VillagerVisual.rightHand(model);
  root.updateMatrixWorld(true);
  const grip=AvatarDesign.gripAnchor(T,design.mesh,hand);
  action.play();const entry={root,pivot,model,mixer,action,hand,grip,design,phase:null};
  const neutral=AvatarDesign.captureIdle(T,entry,this.walk);entry.idle=neutral.idle;entry.idleLift=neutral.lift;return entry;
 }
 /** Advance the real walk clip or hold its selected idle frame. Crouch is a prototype height approximation. */
 apply(entry,pose){
  entry.root.position.set(pose.x,pose.y+(pose.moving?0:entry.idleLift*(1-.19*pose.bend)),pose.z);entry.root.rotation.y=pose.angle;
  entry.root.scale.set(1,1-.19*pose.bend,1);
  const duration=this.walk.duration,phase=pose.moving?((pose.phase%duration+duration)%duration):'idle';
  if(entry.phase!==phase){if(phase==='idle')AvatarDesign.applyIdle(entry.idle);else entry.mixer.setTime(phase);entry.phase=phase;}
  entry.root.updateMatrixWorld(true);
 }
 /** Start collecting visible players for this frame. */
 begin(state){this.ids=new Set(Object.keys(state.players));this.active.clear();}
 /** Render a proportionate tool centered on the moving, animated palm. */
 heldTool(mesh,entry,angle,tool,actor){
  if(!tool||!entry.hand)return;
  const T=this.T,p=entry.hand.localToWorld(entry.grip.clone());
  let temp=this.toolMeshes.get(tool);
  if(!temp){
   temp=new NativeMesh();nativeTool(temp,0,0,0,tool);
   AvatarDesign.scaleTool(temp,AvatarDesign.toolScale(tool));this.toolMeshes.set(tool,temp);
  }
  const axes=AvatarDesign.toolBasis(T,angle,p,entry.root.position,tool,actor.swingPhase);
  appendBasis(mesh,temp,p.toArray(),...axes);
 }
 /** Replace the player body and attach equipment to the real rig. */
 place(mesh,a,angle,time,tool){
  if(!this.ready||!VillagerVisual.eligible(this.ids,a))return false;
  this.active.add(a.id);let entry=this.entries.get(a.id);
  if(!entry){entry=this.createEntry();this.entries.set(a.id,entry);this.scene.add(entry.root);}
  AvatarDesign.apply(this.T,entry.design,G.appearance(a.look),G.LOOK);
  this.apply(entry,VillagerVisual.pose(a,angle,time,height(a.x,a.y)));
  this.heldTool(mesh,entry,angle,tool,a);
  if(a.carry){mesh.material=4;mesh.box(a.x+Math.sin(angle)*.21,height(a.x,a.y)+.47+(a.lift||0)-.16*(a.bend||0),a.y+Math.cos(angle)*.21,.24,.17,.18,BOARD,angle);mesh.material=0;}
  return true;
 }
 /** Release hidden, disconnected or first-person entries without disposing shared resources. */
 finish(){
  for(const [id,e] of this.entries)if(!this.active.has(id)){this.scene.remove(e.root);e.mixer.stopAllAction();e.mixer.uncacheRoot(e.model);AvatarDesign.dispose(e.design);this.entries.delete(id);}
 }
 /** Render the actual GLB and PBR textures in the rotatable character creator. */
 portrait(surface,degrees,framing={centerY:.48,scale:surface.height*.86},look=G.appearance(null)){
  if(!this.ready)return false;const T=this.T;
  try{
   if(!this.portraitEntry){
    const r=new T.WebGLRenderer({alpha:true,antialias:true,preserveDrawingBuffer:true});
    const scene=new T.Scene(),camera=new T.PerspectiveCamera(33,surface.width/surface.height,.01,8);
    const light=new T.DirectionalLight(0xffe6ce,2.4);light.position.set(-1.5,2,2);
    scene.add(light,new T.HemisphereLight(0xfff0d7,0x8294aa,1.8));
    const entry=this.createEntry();scene.add(entry.root);
    this.portraitEntry={r,scene,camera,entry};
   }
   const {r,scene,camera,entry}=this.portraitEntry;
   r.setSize(surface.width,surface.height,false);r.setClearColor(0,0);
   camera.aspect=surface.width/surface.height;camera.updateProjectionMatrix();
   const distance=surface.height/(2*framing.scale*Math.tan(camera.fov*Math.PI/360));
   camera.position.set(0,framing.centerY,distance);camera.lookAt(0,framing.centerY,0);
   AvatarDesign.apply(T,entry.design,G.appearance(look),G.LOOK);
   this.apply(entry,{x:0,y:0,z:0,angle:degrees*Math.PI/180,bend:0,moving:false,phase:0});
   r.render(scene,camera);const ctx=surface.getContext('2d');ctx.clearRect(0,0,surface.width,surface.height);ctx.drawImage(r.domElement,0,0);return true;
  }catch(e){console.warn('Villager portrait unavailable',e);return false;}
 }
};
if(typeof module!=='undefined'&&module.exports)module.exports=VillagerVisual;
