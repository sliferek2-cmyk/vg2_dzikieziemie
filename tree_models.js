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
 /** A plane below all branches/leaves intersects each authored trunk in one closed loop. */
 const CUT_FRACTION=.06;
 /** Interpolate the actual vertex attributes at an intersection with the cut plane. */
 function intersection(a,b){
  const t=(CUT_FRACTION-a[1])/(b[1]-a[1]),p=a.map((v,i)=>v+(b[i]-v)*t);p[1]=CUT_FRACTION;return p;
 }
 /** Clip a polygon to one side of the plane, retaining its original winding and UVs. */
 function clipTriangle(vertices,upper){
  const out=[],inside=v=>upper?v[1]>=CUT_FRACTION:v[1]<=CUT_FRACTION;
  for(let i=0;i<vertices.length;i++){
   const a=vertices[i],b=vertices[(i+1)%vertices.length],ia=inside(a),ib=inside(b);
   if(ia)out.push(a);if(ia!==ib)out.push(intersection(a,b));
  }
  return out;
 }
 /** Read original indexed triangles, including authored normal and UV at each vertex. */
 function triangles(part){
  const pos=unpack(part.position,'float'),normal=unpack(part.normal,'float'),uv=unpack(part.uv,'float'),index=unpack(part.index,'index'),out=[];
  for(let i=0;i<index.length;i+=3)out.push(Array.from(index.slice(i,i+3),j=>[...pos.slice(j*3,j*3+3),...normal.slice(j*3,j*3+3),...uv.slice(j*2,j*2+2)]));
  return out;
 }
 /** Extract the shared, ordered cut contour from all intersected bark triangles. */
 function cutContour(faces){
  const points=new Map();
  for(const tri of faces)for(let i=0;i<3;i++){
   const a=tri[i],b=tri[(i+1)%3];
   if((a[1]<CUT_FRACTION)===(b[1]<CUT_FRACTION))continue;
   const p=intersection(a,b),key=[p[0],p[2]].map(v=>Math.round(v*1e6)).join(',');
   points.set(key,[p[0],p[2]]);
  }
  const ring=[...points.values()];
  if(ring.length<6)throw Error('Missing CC0 trunk cut contour');
  const center=ring.reduce((c,p)=>[c[0]+p[0]/ring.length,c[1]+p[1]/ring.length],[0,0]);
  ring.sort((a,b)=>Math.atan2(a[1]-center[1],a[0]-center[0])-Math.atan2(b[1]-center[1],b[0]-center[0]));
  return {center,ring};
 }
 /** Build the two matching meshes. The trunk meets itself exactly at y=0.
  * Transforming normal components by the inverse local rescale preserves lighting. */
 function sectionGeometry(T,faces,center,upper){
  const p=[],n=[],uv=[],scale=upper?1-CUT_FRACTION:CUT_FRACTION;
  const emit=v=>{
   p.push(v[0]-center[0],(v[1]-CUT_FRACTION)/scale,v[2]-center[1]);
   const len=Math.hypot(v[3],v[4]*scale,v[5])||1;n.push(v[3]/len,v[4]*scale/len,v[5]/len);uv.push(v[6],v[7]);
  };
  for(const tri of faces){
   const poly=clipTriangle(tri,upper);
   for(let i=1;i+1<poly.length;i++)for(const v of [poly[0],poly[i],poly[i+1]])emit(v);
  }
  const g=new T.BufferGeometry();
  for(const [key,data,width] of [['position',p,3],['normal',n,3],['uv',uv,2]])g.setAttribute(key,new T.Float32BufferAttribute(data,width));
  g.computeBoundingSphere();return g;
 }
 /** End grain fills the exact cut contour with non-overlapping concentric bands.
  * This geometry is never drawn for an intact standing tree. */
 function capGeometry(T,{center,ring}){
  const p=[],n=[],color=[],bands=[0,.28,.32,.56,.60,.83,.88,1],colors=[0xd4a46d,0xaa7948,0xe2b981,0xaf7b48,0xd1a16e,0x966137,0x63442d];
  const emit=(v,f,col)=>{p.push((v[0]-center[0])*f,0,(v[1]-center[1])*f);n.push(0,1,0);color.push(col.r,col.g,col.b);};
  for(let i=0;i<ring.length;i++){
   const a=ring[i],b=ring[(i+1)%ring.length];
   for(let j=0;j<colors.length;j++){
    const lo=bands[j],hi=bands[j+1],c=new T.Color(colors[j]);
    emit(a,lo,c);emit(b,hi,c);emit(a,hi,c);
    if(lo>0){emit(a,lo,c);emit(b,lo,c);emit(b,hi,c);}
   }
  }
  const g=new T.BufferGeometry();g.setAttribute('position',new T.Float32BufferAttribute(p,3));g.setAttribute('normal',new T.Float32BufferAttribute(n,3));g.setAttribute('color',new T.Float32BufferAttribute(color,3));g.computeBoundingSphere();return g;
 }
 /** Split the real authored bark, keeping its roots and UVs, not an artificial cylinder. */
 function sections(T,asset){
  const bark=triangles(asset.parts.find(p=>p.kind==='bark')),leaf=triangles(asset.parts.find(p=>p.kind==='leaf')),contour=cutContour(bark);
  return {upper:sectionGeometry(T,bark,contour.center,true),leaf:sectionGeometry(T,leaf,contour.center,true),root:sectionGeometry(T,bark,contour.center,false),cap:capGeometry(T,contour),contour};
 }
 /** Roots remain at the original standing pivot; a little buried bark prevents gaps on slopes. */
 function rootTransform(T,dummy,asset,x,z,game=G){
  const p=game.treePose(x,z,{type:'tree',stage:'standing',amount:game.TREE.hits}).base,d=dimensions(asset,game.treeLength(x,z));
  dummy.position.set(...p);dummy.rotation.set(0,game.hash(x,z,119)*Math.PI*2,0);
  dummy.scale.set(d.horizontal,p[1]-game.terrainHeight(x,z)+.045,d.horizontal);dummy.updateMatrix();return dummy.matrix;
 }
 /** A building may replace a spent stump, but not a full tree or its physical roots. */
 function hasRoot(c,game=G){
  const stage=game.treeStage(c.node);
  return !!stage&&!(stage==='stump'&&(c.structure||c.floor||c.roof));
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
 /** Shared mesh batches for crowns, lower bark and cut surfaces of each species. */
 class Grove{
  constructor(T,scene,lite,game=G){
   this.T=T;this.game=game;this.dummy=new T.Object3D();this.hinge=new T.Object3D();this.capacity=game.W*game.H;
   const loader=new T.TextureLoader();this.batches=new Map();
   for(const asset of assets){
    const s=sections(T,asset),bark=material(T,loader,asset,'bark',lite),leaves=material(T,loader,asset,'leaf',lite);
    const capMaterial=new T.MeshLambertMaterial({vertexColors:true,side:T.DoubleSide});
    const make=(g,mat,name,capacity=this.capacity)=>{
     const mesh=new T.InstancedMesh(g,mat,capacity);mesh.name='CC0 tree '+asset.key+' '+name;
     mesh.count=0;mesh.visible=false;mesh.frustumCulled=false;mesh.castShadow=true;mesh.receiveShadow=true;scene.add(mesh);return mesh;
    };
    const meshes=[make(s.upper,bark,'upper bark'),make(s.leaf,leaves,'leaf')],root=make(s.root,bark,'living base'),cap=make(s.cap,capMaterial,'cut surface',this.capacity*2);
    this.batches.set(asset.key,{asset,meshes,root,cap,entries:[],roots:[],count:0,rootCount:0,capCount:0});
   }
   this.signature=null;this.moving=false;this.range=lite?6:12;
   // Distant standing trees share a small trunk and canopy batch per species.
   for(const b of this.batches.values()){
    const pine=b.asset.key==='pine',palm=b.asset.key==='palm';
    const create=(geo,color)=>{
     const mesh=new T.InstancedMesh(geo,new T.MeshLambertMaterial({color}),this.capacity);
     mesh.count=0;mesh.visible=false;mesh.frustumCulled=false;scene.add(mesh);return mesh;
    };
    const crown=pine?.82:palm?.25:.55,radius=b.asset.rootRadius;
    const trunk=new T.CylinderGeometry(radius*.45,radius,.82,5,1,true).translate(0,.41,0);
    const canopy=pine?new T.CylinderGeometry(.02,b.asset.radius,crown,6):new T.SphereGeometry(1,6,4).scale(b.asset.radius,crown/2,b.asset.radius);
    canopy.translate(0,1-crown/2,0);
    const base=new T.CylinderGeometry(radius,radius*1.1,1,5,1,true).translate(0,-.5,0);
    b.far=[create(trunk,0x654935),create(canopy,pine?0x36592d:palm?0x738a39:0x527335),create(base,0x654935)];
   }
  }
  /** Return true once all six embedded textures have finished loading. */
  ready(){return [...this.batches.values()].every(b=>b.meshes.every(m=>m.material.map.image?.complete&&m.material.map.image.naturalWidth>0));}
  /** Reuse unchanged matrices; only dynamic falling trees require a per-frame refresh. */
  update(state,observer=null){
   const ox=Math.round(observer?.x||0),oz=Math.round(observer?.y||0);
   const game=this.game,entries=Object.entries(state.cells).filter(([,c])=>hasRoot(c,game));
   const signature=(observer?ox+","+oz+";":"")+entries.map(([key,c])=>key+':'+game.treeStage(c.node)+':'+c.node.amount+(game.treeStage(c.node)==='fallen'?JSON.stringify(c.node.physics||c.node.dir):'')).join('|');
   const moving=entries.some(([,c])=>game.treeStage(c.node)==='falling');
   if(signature===this.signature&&!moving&&!this.moving)return;
   this.signature=signature;this.moving=moving;
   for(const b of this.batches.values()){b.farEntries=[];b.farCount=0;b.count=0;b.rootCount=0;b.capCount=0;b.entries=[];b.roots=[];}
   for(const [key,c] of entries){
    const [x,z]=key.split(',').map(Number),asset=assetFor(x,z,game),b=this.batches.get(asset.key),stage=game.treeStage(c.node),cut=stage!=='standing';
    if(observer&&!cut&&(x-ox)**2+(z-oz)**2>this.range**2){
     const i=b.farCount++,matrix=transform(this.T,this.dummy,this.hinge,asset,x,z,c.node,game);
     b.far[0].setMatrixAt(i,matrix);b.far[1].setMatrixAt(i,matrix);
     b.far[2].setMatrixAt(i,rootTransform(this.T,this.dummy,asset,x,z,game));
     b.farEntries.push({key,stage,cut});
     continue;
    }
    if(b.rootCount>=this.capacity)throw Error('Tree instance capacity exceeded');
    const base=rootTransform(this.T,this.dummy,asset,x,z,game);
    b.root.setMatrixAt(b.rootCount++,base);b.roots.push({key,stage,cut});
    if(cut)b.cap.setMatrixAt(b.capCount++,base);
    if(fullTree(c.node,game)){
     const matrix=transform(this.T,this.dummy,this.hinge,asset,x,z,c.node,game),i=b.count++;
     for(const mesh of b.meshes)mesh.setMatrixAt(i,matrix);
     if(cut)b.cap.setMatrixAt(b.capCount++,matrix);
     b.entries.push({key,stage});
    }
   }
   for(const b of this.batches.values()){
    for(const [mesh,count] of [...b.meshes.map(m=>[m,b.count]),[b.root,b.rootCount],[b.cap,b.capCount],...b.far.map(m=>[m,b.farCount])]){
     mesh.count=count;mesh.visible=count>0;mesh.instanceMatrix.needsUpdate=true;
    }
   }
  }
  /** Inspect a model's actual matrix for deterministic regression and diagnostic screenshots. */
  instance(key){
   for(const b of this.batches.values()){
    const index=b.entries.findIndex(e=>e.key===key);
    if(index>=0)return {asset:b.asset.key,stage:b.entries[index].stage,matrix:Array.from(b.meshes[0].instanceMatrix.array.slice(index*16,index*16+16))};
    const far=b.farEntries?.findIndex(e=>e.key===key);
    if(far>=0)return {...b.farEntries[far],asset:b.asset.key,matrix:Array.from(b.far[0].instanceMatrix.array.slice(far*16,far*16+16))};
   }
   return null;
  }
  /** Inspect whether a lower trunk has a visible cut surface and remains at its original pivot. */
  rootInstance(key){
   for(const b of this.batches.values()){
    const index=b.roots.findIndex(e=>e.key===key);
    if(index>=0)return {...b.roots[index],asset:b.asset.key,matrix:Array.from(b.root.instanceMatrix.array.slice(index*16,index*16+16))};
    const far=b.farEntries?.findIndex(e=>e.key===key);
    if(far>=0)return {...b.farEntries[far],asset:b.asset.key,matrix:Array.from(b.far[2].instanceMatrix.array.slice(far*16,far*16+16))};
   }
   return null;
  }
 }

 return {assets,assetFor,fullTree,dimensions,unpack,geometry,intersection,clipTriangle,triangles,cutContour,sectionGeometry,capGeometry,sections,rootTransform,hasRoot,transform,material,Grove};
})();
