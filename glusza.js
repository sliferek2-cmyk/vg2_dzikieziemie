/* Głusza · CC0 instanced trees, shared textures and WebXR view models. */
const Glusza=(()=>{
const T=GluszaThree,{RoundedBoxGeometry}=T;
const maps={ground,normal,bark,rock,sky};
const cache=new Map();
let lowPower=false;
/** Repeatable needle placement. */
function randomGenerator(seed){return ()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296);}
const loader=new T.TextureLoader();
/** Reuse offline material maps. */
function texture(key,repeat=1){
  if(cache.has(key+repeat))return cache.get(key+repeat);
  const map=loader.load(maps[key]);
  if(key!=='normal') map.colorSpace=T.SRGBColorSpace;
  map.wrapS=map.wrapT=T.RepeatWrapping;
  map.repeat.setScalar(repeat);
  map.anisotropy=lowPower?1:4;
  cache.set(key+repeat,map);return map;
}
/** Small seamless leaf reflectance map for the shrub's modeled pointed leaves. */
function shrubTexture(){
 const canvas=document.createElement('canvas');canvas.width=canvas.height=128;
 const ctx=canvas.getContext('2d'),img=ctx.createImageData(128,128);
 for(let y=0;y<128;y++)for(let x=0;x<128;x++){
  const a=x*TAU/128,b=y*TAU/128,i=(y*128+x)*4;
  const v=225+10*Math.sin(8*a+Math.sin(b*4))+9*Math.cos(11*b+Math.sin(a*6))+5*Math.sin(21*a+17*b);
  img.data[i]=v;img.data[i+1]=Math.min(255,v+5);img.data[i+2]=v-9;img.data[i+3]=255;
 }
 ctx.putImageData(img,0,0);const map=new T.CanvasTexture(canvas);map.colorSpace=T.SRGBColorSpace;map.wrapS=map.wrapT=T.RepeatWrapping;map.anisotropy=lowPower?1:4;return map;
}
/** Draw instanced forest silhouettes with transparent needle clusters. */
function forest(scene,trees){
  const random=randomGenerator(524);
  const canvas=document.createElement('canvas');
  canvas.width=512;canvas.height=1024;
  const ctx=canvas.getContext('2d');
  /** Draw a single needle or twig. */
function line(x,y,u,v,width,color){
    ctx.strokeStyle=color;ctx.lineWidth=width;ctx.beginPath();ctx.moveTo(x,y);ctx.lineTo(u,v);ctx.stroke();
  }
  for(let i=0;i<(lowPower?80:150);i++){
    const y=32+random()*755, side=random()<.5?1:-1;
    const length=side*(8+Math.pow(y/820,.72)*215)*(.28+random()*.72);
    const drop=Math.abs(length)*(.15+random()*.5);
    line(256,y,256+length,y+drop,3,'#493827');
    const shade=26+random()*47;
    for(let j=0;j<52;j++){
      const t=random(),x=256+t*length,v=y+t*drop;
      const taper=Math.min(1,y/206);
      const dx=side*(4+random()*29)*taper,dy=(random()*61-34)*taper;
      const color='rgb('+shade+','+(shade+22)+','+(shade*.73)+')';
      line(x,v,x+dx,v+dy,2,color);
      for(let k=0;k<(lowPower?4:8);k++){
        const f=random();
        line(x+dx*f,v+dy*f,x+dx*f+side*(4+random()*11),v+dy*f+random()*24-14,2.3,color);
      }
    }
  }
  const needles=new T.CanvasTexture(canvas);
  needles.colorSpace=T.SRGBColorSpace;
  const crowns=new T.InstancedMesh(new T.PlaneGeometry(1,1),new T.MeshLambertMaterial({map:needles,alphaTest:.27,side:T.DoubleSide}),trees.length*3);
  const trunks=new T.InstancedMesh(new T.CylinderGeometry(.025,.19,1,10),new T.MeshStandardMaterial({map:texture('bark')}),trees.length);
  const dummy=new T.Object3D();
  trees.forEach((t,i)=>{
    const h=t.size;
    dummy.position.set(t.x,t.y+h*.48,t.z);
    dummy.scale.set(h*.24,h*.82,h*.24);dummy.position.y=t.y+h*.395;dummy.rotation.y=i;
    dummy.updateMatrix();trunks.setMatrixAt(i,dummy.matrix);
    dummy.position.y=t.y+h*.49;
    dummy.scale.set(h*.70,h,1);
    for(let j=0;j<3;j++){
      dummy.rotation.y=i+j*Math.PI/3;
      dummy.updateMatrix();crowns.setMatrixAt(i*3+j,dummy.matrix);
    }
  });
  crowns.castShadow=trunks.castShadow=true;
  scene.add(crowns,trunks);
  return {crowns,trunks};
}
const box=new RoundedBoxGeometry(1,1,1,3,.18);
const cylinder=new T.CylinderGeometry(1,1,1,24);
const materials=new Map();
/** Fit a tool component. */
function piece(parent,color,x,y,z,w,h,d,angle=0,geometry=box){
  if(!materials.has(color)) materials.set(color,new T.MeshStandardMaterial({color,roughness:.67,metalness:color==='#718083'?.6:0}));
  const mesh=new T.Mesh(geometry,materials.get(color));
  mesh.position.set(x,y,z);mesh.scale.set(w,h,d);mesh.rotation.z=angle;
  parent.add(mesh);
  return mesh;
}
/** Construct the selectable tools. */
function equipment(parent){
  const hammer=new T.Group(),lamp=new T.Group();
  parent.add(hammer,lamp);
  const wood=new T.MeshStandardMaterial({map:texture('bark'),color:0xf5c78b});
  piece(hammer,'#976443',0,.065,0,.033,.355,.035);
  piece(hammer,'#55372a',0,.229,0,.18,.079,.08);
  for(const sign of [-1,1]){
    piece(hammer,'#718083',sign*.073,.229,0,.025,.085,.085);
    piece(hammer,'#302921',0,sign*.066,0,.036,.014,.038);
  }
  piece(lamp,'#303a3b',0,.044,0,.027,.24,.027,0,cylinder);
  piece(lamp,'#718083',0,.146,0,.046,.069,.046,0,cylinder);
  piece(lamp,'#ffb955',0,.11,0,.045,.009,.045,0,cylinder);
  piece(lamp,'#fff6d0',0,.182,0,.042,.006,.042,0,cylinder);
  hammer.children[0].material=wood;hammer.children[1].material=wood;
  const head=new T.Group();
  head.position.y=.127;
  for(const part of lamp.children.slice(1)){
    head.add(part);part.position.y-=.127;
  }
  head.rotation.x=-Math.PI/2;
  lamp.add(head);
  /** Extrude a beveled metal head. */
function gatheringTool(points){
    const tool=new T.Group();
    parent.add(tool);
    const shaft=piece(tool,'#976443',0,.067,0,.032,.407,.033);
    shaft.material=wood;
    for(let i=0;i<5;i++)piece(tool,'#462d1f',0,-.071+i*.009,0,.035,.006,.036);
    const shape=new T.Shape(points.map(([x,y])=>new T.Vector2(x,y)));
    const iron=new T.MeshStandardMaterial({color:0x778387,metalness:.28,roughness:.48});
    const edge=new T.MeshStandardMaterial({color:0xd9d3be,metalness:.18});
    const head=new T.Mesh(new T.ExtrudeGeometry(shape,{depth:.027,bevelThickness:.004,bevelSize:.003,bevelSegments:3}),[iron,edge]);
    head.position.set(0,.224,-.014);
    tool.add(head);
    piece(tool,'#493827',0,.225,0,.049,.067,.053);
    tool.position.set(-.006,0,-.004);
    return tool;
  }
  const axe=gatheringTool([[.053,.023],[-.045,.025],[-.107,.046],[-.12,.009],[-.119,-.037],[-.107,-.074],[-.057,-.026],[.053,-.017]]);
  const pick=gatheringTool([[-.153,-.065],[-.11,-.012],[-.049,.022],[.044,.022],[.102,-.006],[.15,-.064],[.052,-.023],[-.058,-.023]]);
  const shovel=gatheringTool([[-.055,.046],[.055,.046],[.055,-.05],[0,-.077],[-.055,-.05]]);
  const hoe=gatheringTool([[-.105,-.056],[-.09,.025],[.025,.018],[.022,-.012],[-.069,-.01]]);
  const rake=gatheringTool([[-.12,.01],[.12,.01],[.12,-.01],[-.12,-.01]]);
  for(let i=-4;i<=4;i++)piece(rake,'#85847a',i*.026,.197,0,.008,.055,.012);
  const bucket=new T.Group();parent.add(bucket);
  piece(bucket,'#64452d',0,-.08,0,.085,.133,.085,0,cylinder);
  for(const sign of [-1,1])piece(bucket,'#718083',sign*.082,-.034,0,.008,.092,.008);
  piece(bucket,'#71563f',0,0,0,.175,.019,.018);
  return [null,hammer,lamp,axe,pick,shovel,hoe,rake,bucket];

}
/** Interpolate the rest and grip poses. */
function handMesh(){
  const geometry=new T.BufferGeometry();
  geometry.setIndex(handData.indices);
  geometry.setAttribute('position',new T.Float32BufferAttribute(handData.rest,3));
  geometry.setAttribute('uv',new T.Float32BufferAttribute(handData.uv,2));
  geometry.computeVertexNormals();
  const normals=geometry.attributes.normal.clone();
  geometry.setAttribute('position',new T.Float32BufferAttribute(handData.grip,3));
  geometry.computeVertexNormals();
  geometry.morphAttributes.normal=[geometry.attributes.normal.clone()];
  geometry.morphAttributes.position=[geometry.attributes.position];
  geometry.setAttribute('position',new T.Float32BufferAttribute(handData.rest,3));
  geometry.setAttribute('normal',normals);
  const grain=texture('rock',4);
  const skin=new T.MeshStandardMaterial({color:0xd08d68,roughness:.72,bumpMap:grain,bumpScale:.00033});
  return new T.Mesh(geometry,skin);
}
/** Build a layered leather wrist guard. */
function bracer(parent){
  const leather=new T.MeshStandardMaterial({color:0x804725,map:texture('bark'),roughness:.81});
  const cord=new T.MeshStandardMaterial({color:0x382119,roughness:.93});
  const bronze=new T.MeshStandardMaterial({color:0xbd8343,metalness:.32,roughness:.49});
  const arm=new T.Group();
  parent.add(arm);
  arm.position.set(.033,.002,.058);
  arm.rotation.set(.24,.17,0);
  const cuff=new T.Mesh(new T.CylinderGeometry(.036,.061,.265,32),leather);
  cuff.rotation.x=-Math.PI/2;
  cuff.position.z=.132;
  arm.add(cuff);
  for(const z of [.002,.012,.022,.066,.089,.111,.144,.158]){
    const radius=.036+z*.098;
    const ring=new T.Mesh(new T.TorusGeometry(radius,.004,9,40),z===.012||z===.144?bronze:cord);
    ring.position.z=z;ring.rotation.y=z>.04?.24:0;arm.add(ring);
  }
  for(let i=0;i<6;i++){
    const rivet=new T.Mesh(new T.SphereGeometry(.0036,12,8),bronze);
    rivet.position.set(-.024,.031+i*.0016,.038+i*.017);
    arm.add(rivet);
  }
}
/** Draw the near camera overlay. */
function hands(renderer){
  const scene=new T.Scene(),camera=new T.PerspectiveCamera(54,1,.01,3);
  const ambient=new T.HemisphereLight(0xffe6ca,0x899ece,1.35);
  const light=new T.DirectionalLight(0xffddaa,2.1);
  light.position.set(-2,3,1);
  scene.add(ambient,light);
  const arms=[],fingers=[];
  for(const side of [-1,1]){
    const arm=new T.Group(),mesh=handMesh();
    mesh.scale.setScalar(1.13);
    arm.add(mesh);
    bracer(arm);
    arm.scale.x=side;
    scene.add(arm);
    arms.push(arm);fingers.push(mesh);
  }
  const tools=equipment(arms[1]);
  tools[1].position.set(-.006,0,-.004);
  tools[2].rotation.x=0;
  tools[2].scale.set(.65,.91,.65);
  tools[2].position.set(-.006,0,-.004);
  let grip=null;
  renderer.autoClear=false;
  return (view,time,darkness,fire)=>{
    camera.aspect=renderer.domElement.width/renderer.domElement.height;camera.updateProjectionMatrix();
    ambient.intensity=1.35-darkness*.72;
    light.intensity=2.1-darkness*1.72+fire*2;
    light.color.set(fire>.18?0xffa45c:0xffddaa);
    for(let i=1;i<tools.length;i++) tools[i].visible=i===view.tool;
    grip??=view.tool?1:0;
    grip+=((view.tool?1:0)-grip)*.42;
    arms.forEach((arm,i)=>{
      const side=i?1:-1;
      const swing=i?view.swing:0;
      const holding=i?grip:0;
      fingers[i].material.color.set('#'+G.LOOK.skin[view.skin]||0xd08d68);
      fingers[i].morphTargetInfluences[0]=holding;
      const sway=Math.sin(time*2+i)*.003;
      arm.position.set(side*Math.min(.265,camera.aspect*.14)+holding*.052-swing*.10,-.121+(i?.014:-.014)+view.bob*.42+sway,-.495-holding*.057-swing*.09);
      arm.rotation.set(.24-.27*holding-swing*.78,side*(.58-.29*holding),side*(1.04-holding*1.13)+swing*.4,'YXZ');
    });
    renderer.clearDepth();renderer.render(scene,camera);
  };
}
/** Map tagged native triangles to textured Three.js geometry in one draw per material. */
function convert(source,materials,profile){
 const bins=new Map(),group=new T.Group();
 for(let i=0;i<source.a.length;i+=27){
  const tag=source.tags[i/27],id=tag===1&&profile&&(profile.snow>0||profile.season!=='summer')&&G.biome(Math.round((source.a[i]+source.a[i+9]+source.a[i+18])/3),Math.round((source.a[i+2]+source.a[i+11]+source.a[i+20])/3))==='forest'?14:materials[tag]?tag:0;
  if(!bins.has(id))bins.set(id,{pos:[],uv:[],col:[],n:[]});
  const b=bins.get(id),v=source.a;
  for(let j=i;j<i+27;j+=9){
   const x=v[j],y=v[j+1],z=v[j+2];
   b.pos.push(x,y,z);b.n.push(v[j+3],v[j+4],v[j+5]);
   if(id===1){
    const desert=G.biome(x,z)==='desert';
    b.col.push(desert?2.45:1.04,desert?1.99:1.31,desert?1.2:.88);
    b.uv.push(x*.56,z*.56);
   }else{
    for(let n=6;n<9;n++)b.col.push(Math.pow(v[j+n],1.9)*(id===4?6:id===5?3:1));
    if(id===5)b.uv.push(x*.9+z*.37,y*.95+z*.51);else if(id===11)b.uv.push((x+y*.52)*9,(z+y*.72)*9);else b.uv.push(Math.abs(v[i+3])>.65?z:x,Math.abs(v[i+4])>.65?z:y);
   }
  }
 }
 for(const [id,b] of bins){
  const geo=new T.BufferGeometry();
  for(const [key,data] of Object.entries({position:b.pos,normal:b.n,color:b.col,uv:b.uv}))geo.setAttribute(key,new T.Float32BufferAttribute(data,key==='uv'?2:3));
  const mesh=new T.Mesh(geo,materials[id]);mesh.castShadow=id!==1&&id!==14&&id!==13&&id!==8&&id!==12;mesh.receiveShadow=true;group.add(mesh);
 }
 return group;
}
/** Keep GPU buffers for animated meshes. Only upload the vertices used by this frame. */
function streamActors(view,source){
 const streams=view.streams??=new Map(),counts=new Map();
 for(const tag of source.tags){
  const id=view.materials[tag]?tag:0;
  counts.set(id,(counts.get(id)||0)+3);
 }
 for(const [id,mesh] of streams)mesh.visible=counts.has(id);
 for(const [id,count] of counts){
  let mesh=streams.get(id);
  if(!mesh||mesh.geometry.attributes.position.count<count){
   const capacity=2**Math.ceil(Math.log2(count)),geo=new T.BufferGeometry();
   for(const name of ['position','normal','color','uv']){
    const size=name==='uv'?2:3;
    geo.setAttribute(name,new T.Float32BufferAttribute(capacity*size,size));
   }
   if(mesh){mesh.geometry.dispose();mesh.geometry=geo;}
   else{
    mesh=new T.Mesh(geo,view.materials[id]);mesh.frustumCulled=false;
    mesh.castShadow=id!==13&&id!==8&&id!==12;mesh.receiveShadow=true;
    streams.set(id,mesh);view.scene.add(mesh);
   }
  }
  mesh.geometry.setDrawRange(0,count);mesh.written=0;
 }
 const v=source.a;
 for(let i=0;i<source.tags.length;i++){
  const tag=source.tags[i],id=view.materials[tag]?tag:0,mesh=streams.get(id);
  const {position,normal,color,uv}=mesh.geometry.attributes,base=i*27;
  for(let j=base;j<base+27;j+=9){
   const k=mesh.written++,x=v[j],y=v[j+1],z=v[j+2];
   position.setXYZ(k,x,y,z);normal.setXYZ(k,v[j+3],v[j+4],v[j+5]);
   const factor=id===4?6:id===5?3:1;
   color.setXYZ(k,v[j+6]**1.9*factor,v[j+7]**1.9*factor,v[j+8]**1.9*factor);
   if(id===5)uv.setXY(k,x*.9+z*.37,y*.95+z*.51);
   else uv.setXY(k,Math.abs(v[base+3])>.65?z:x,Math.abs(v[base+4])>.65?z:y);
  }
 }
 for(const [id,count] of counts){
  for(const attr of Object.values(streams.get(id).geometry.attributes)){
   attr.clearUpdateRanges();attr.addUpdateRange(0,count*attr.itemSize);attr.needsUpdate=true;
  }
 }
}
/** Remove replaced geometry without destroying shared materials. */
function removeGroup(scene,group){
 if(!group)return;
 scene.remove(group);
 for(const child of group.children)child.geometry.dispose();
}
/** Three.js presentation layer. Physics and picking use the simulation's coordinate system. */
class Wilderness{
 constructor(canvas,gl,quality="auto"){
  Object.assign(this,{canvas,gl,backend:'Głusza · Three.js r'+T.REVISION,yaw:0,pitch:.12,firstPitch:-.18,cameraMode:'first',distance:3.65,dirty:true,lastScene:-999});
  const r=this.renderer=new T.WebGLRenderer({canvas,context:gl,antialias:true});
  const ext=gl.getExtension('WEBGL_debug_renderer_info');
  this.lite=quality==='lite'||quality==='auto'&&!!(ext&&/swiftshader|llvmpipe/i.test(gl.getParameter(ext.UNMASKED_RENDERER_WEBGL)));
  this.high=quality==='high';
  this.backend+=this.lite?' · Lekka':this.high?' · Wysoka':' · Standard';
  lowPower=this.lite;
  r.shadowMap.enabled=!this.lite;r.shadowMap.type=T.PCFShadowMap;
  const scene=this.scene=new T.Scene();
  scene.fog=new T.FogExp2(0xcbb995,.055);
  this.dome=new T.Mesh(new T.SphereGeometry(88,36,22),new T.MeshBasicMaterial({map:texture('sky'),side:T.DoubleSide,fog:false,depthWrite:false}));
  this.dome.renderOrder=-5;scene.add(this.dome);
  this.lens=new T.PerspectiveCamera(70,1,.04,130);
  this.sun=new T.DirectionalLight(0xffdbac,2.6);
  this.sun.castShadow=true;
  this.sun.shadow.mapSize.setScalar(this.high?2048:1536);
  Object.assign(this.sun.shadow.camera,{left:-10,right:10,bottom:-10,top:10,near:.1,far:48});
  this.sun.shadow.normalBias=.018;this.sun.shadow.bias=-.0002;
  this.ambient=new T.HemisphereLight(0xfff1d8,0x8294aa,1.45);
  this.gateLight=new T.PointLight(0x49f6ff,0,3);
  scene.add(this.sun,this.sun.target,this.ambient,this.gateLight);
  const Surface=this.lite?T.MeshLambertMaterial:T.MeshStandardMaterial;
  const opts={side:T.DoubleSide,vertexColors:true};
  this.materials={13:new T.MeshBasicMaterial(opts),14:new Surface(opts),12:new T.MeshBasicMaterial({...opts,transparent:true,opacity:.63,depthWrite:false}),0:new Surface(opts),1:new Surface({...opts,map:texture('ground'),normalMap:this.lite?null:texture('normal'),normalScale:new T.Vector2(.65,.65)}),4:new Surface({...opts,map:texture('bark')}),5:new Surface({...opts,map:texture('rock')}),8:new T.MeshLambertMaterial({side:T.DoubleSide,vertexColors:true}),11:new Surface({...opts,map:shrubTexture()})};
  const terrain=nativeLandscape();
  // Fine, curved grass in the foreground between the larger clumps.
  const rand=randomGenerator(81);
  terrain.material=8;
  for(let i=0;i<(this.lite?1000:3200);i++){
   const x=rand()*35,z=rand()*25;
   if(G.water(x,z)||G.biome(x,z)==='desert'||Math.hypot(x-17,z-13)<.85)continue;
   const y=height(x,z),h=.04+rand()*.125;
   const col=blend(rgb('466330'),rgb('b4a75d'),rand());
   for(let j=0;j<5;j++){
    const dx=Math.cos(j*2.4+i),dz=Math.sin(j*2.4+i);
    terrain.tri([x-.009*dz,y,z+.009*dx],[x+.009*dz,y,z-.009*dx],[x+dx*.078,y+h*(.6+rand()*.5),z+dz*.078],col,[0,1,0]);
   }
  }
  for(let i=0;i<15;i++){
   const x=i<10?30.55:31+i-10,z=i<10?i*.57:5.52;
   terrain.material=5;terrain.blob(x,height(x,z)+.48,z,.59,1.1+G.hash(i,1),.6,rgb('898481'),9,5,i);
  }
  this.terrainBase=compileNative(terrain);
  this.land=convert(terrain,this.materials);scene.add(this.land);
  this.hands=hands(r);
  this.horizon=[];
  for(let i=0;i<(this.lite?100:320);i++){
   const x=17+Math.sin(i*2.4)*(22+G.hash(i,2)*8),z=13+Math.cos(i*2.4)*(18+G.hash(i,4)*9);
   this.horizon.push({x,z,y:-1.3,size:3+G.hash(i,9)*6});
  }
  forest(scene,this.horizon);
  this.grove=new TreeModels.Grove(T,scene,this.lite);
  this.cache=new NativeChunks(4,true);
  this.regions=new Map();
  this.lastShadow=-Infinity;
  r.shadowMap.autoUpdate=false;
 }
 /** Shared camera basis. */
 camera(a){return nativeCamera.call(this,a);}
 /** Project interaction labels. */
 project(p){return View3D.prototype.project.call(this,p);}
 /** Pick from the actual camera. */
 pick(...args){return View3D.prototype.pick.apply(this,args);}
 /** Rebuild only when visible resource stages or structures change. */
 sync(s,a){
  const chunks=this.cache.refresh(s,a),active=new Set(chunks);
  for(const [chunk,group] of this.regions){
   if(active.has(chunk))continue;
   removeGroup(this.scene,group);this.regions.delete(chunk);
  }
  for(const chunk of chunks){
   if(this.regions.has(chunk))continue;
   const group=convert(chunk,this.materials);
   this.regions.set(chunk,group);this.scene.add(group);
  }
  const plants=Nature.plants(s,a,this.plantBuffer);
  if(this.plantBuffer!==plants){
   removeGroup(this.scene,this.plantGroup);
   this.plantBuffer=plants;this.scene.add(this.plantGroup=convert(plants,this.materials));
  }
  const shadows=[];
  for(const [k,c] of Object.entries(s.cells)){
   if(c.structure||c.node?.amount||c.site?.type==='cave'){
    const [x,z]=k.split(',').map(Number);
    shadows.push([x,z,c.structure ? .64 : c.node?.type==='tree' ? .72 : .48]);
   }
  }
  const key=shadows.join('|');
  if(key===this.signature)return;
  this.signature=key;
  if(!this.shadeMat){
   const pad=document.createElement('canvas');pad.width=pad.height=96;
   const ctx=pad.getContext('2d'),fade=ctx.createRadialGradient(48,48,0,48,48,48);
   fade.addColorStop(0,'rgba(22,16,8,.78)');fade.addColorStop(1,'rgba(18,16,8,0)');
   ctx.fillStyle=fade;ctx.fillRect(0,0,96,96);
   this.shadeMat=new T.MeshBasicMaterial({map:new T.CanvasTexture(pad),transparent:true,depthWrite:false,side:T.DoubleSide});
  }
  if(this.shades){this.scene.remove(this.shades);this.shades.geometry.dispose();}
  const points=[],uv=[];
  for(const [x,z,r] of shadows)for(let i=0;i<10;i++){
   points.push(x,height(x,z)+.017,z);uv.push(.5,.5);
   for(const j of [i,i+1]){
    const u=Math.cos(j*TAU/10),v=Math.sin(j*TAU/10),xx=x+r*u,zz=z+r*v;
    points.push(xx,height(xx,zz)+.017,zz);uv.push(.5+u*.5,.5+v*.5);
   }
  }
  const geo=new T.BufferGeometry();
  geo.setAttribute('position',new T.Float32BufferAttribute(points,3));
  geo.setAttribute('uv',new T.Float32BufferAttribute(uv,2));
  this.scene.add(this.shades=new T.Mesh(geo,this.shadeMat));

 }
 /** Render weather, moving characters and the separate near-camera hand pass. */
 draw(s,id,tool,heading,t,target){
  const start=performance.now(),a=s.players[id],r=this.renderer,w=this.canvas.clientWidth,h=this.canvas.clientHeight;
  if(!a||!w||!h)return;
  const automatic=Math.min(this.high?Math.max(1.25,devicePixelRatio):1,Math.sqrt((this.high?3840*2160:2560*1440)/(w*h)));
  const scale=this.lite?Math.min(1,720/w):Field.scale(w,h,automatic);
  if(this.canvas.width!==Math.floor(w*scale)||this.canvas.height!==Math.floor(h*scale))r.setSize(w*scale,h*scale,false);
  const seasonal=seasonalTerrain(this,s,this.terrainBase,t);
  if(seasonal){
   const profile=G.climateProfile(s);
   for(const batch of this.grove.batches.values()){
    if(batch.asset.key==='palm')continue;
    const crown=batch.far[1].material;
    crown.summer??=crown.color.clone();
    crown.color.copy(crown.summer).lerp(new T.Color(0xd8ebf3),profile.snow*.68);
    batch.meshes[1].material.color.setRGB(1+profile.snow,1+profile.snow*.45,1+profile.snow*1.6);
   }
   removeGroup(this.scene,this.land);
   this.land=convert(seasonal,this.materials,G.climateProfile(s));this.scene.add(this.land);
  }
  const cam=this.camera(a),lens=this.lens;
  lens.aspect=w/h;lens.fov=360/Math.PI*Math.atan(1/cam.lens[1]);lens.updateProjectionMatrix();
  lens.position.set(...cam.eye);lens.lookAt(...V.add(cam.eye,cam.forward));
  if(this.dirty||s.treeRevision!==this.rev||t-this.lastScene>.6){this.sync(s,a);this.dirty=false;this.rev=s.treeRevision;this.lastScene=t;}
  this.grove.update(s,a);
  if(!this.lite&&(t-this.lastShadow>=.08||this.grove.moving)){
   r.shadowMap.needsUpdate=true;this.lastShadow=t;
  }
  const light=nativeLight(s),day=.42+.58*light.day;
  this.dome.position.copy(lens.position);this.dome.material.color.setScalar(day*(light.wet?.47:.95));
  this.scene.fog.color.setRGB(...light.sky.map(c=>c*.66));this.scene.fog.density=light.wet?.082:.052;
  this.sun.intensity=(light.wet?.8:2.85)*light.day;
  this.sun.target.position.set(a.x,0,a.y);
  this.sun.position.set(...V.add([a.x,0,a.y],V.mul(light.dir,19)));
  const cold=G.environment(s,a.x,a.y).snow;
  this.ambient.color.setRGB(1, .88+.10*cold, .70+.44*cold);
  this.sun.color.setRGB(1,.72+.20*cold,.42+.58*cold);
  this.ambient.intensity=day*(1.72+.24*cold);
  if(s.expedition?.stage===3){
   const {x,y}=s.expedition.gate;this.gateLight.position.set(x,height(x,y)+.75,y+.22);
   this.gateLight.intensity=1.2+.22*Math.sin(t*3);
  }else this.gateLight.intensity=0;
  streamActors(this,nativeActors(s,id,tool,heading,t,target,cam,this.cameraMode,true));
  r.clear();r.render(this.scene,lens);
  this.visibleTriangles=r.info.render.triangles;
  if(this.cameraMode==='first'){
   const swing=a.swing?.end>s.time?Math.sin(Math.PI*(a.swing.end-s.time)/.48):0;
   this.hands({skin:G.appearance(a.look).skin,tool:({axe:3,pick:4,shovel:5,hoe:6,rake:7,bucket:8})[swing?a.swing.tool:tool]||0,swing,bob:(a.walking||a.path.length)?.02*Math.sin(t*10):0},t,1-day,0);
  }
  this.lastRenderMs=performance.now()-start;
 }
}
return Wilderness;
})();
