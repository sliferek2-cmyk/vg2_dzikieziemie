/* Independent visual customization for the licensed CC0 rig; no gameplay changes. */
'use strict';
const AvatarDesign=class {
 /** Only fields that actually change this rig. Legacy style and beard remain in saved profiles. */
 static fields=['body','face','jaw','nose','haircut','skin','hair','coat'];
 /** Smooth interpolation for anatomical regions, preventing abrupt seams. */
 static smooth(a,b,v){const t=Math.max(0,Math.min(1,(v-a)/(b-a)));return t*t*(3-2*t);}
 /** Deform the actual bind-pose mesh, tapering changes near the wrists and neck. */
 static shape(x,y,z,look){
  const s=AvatarDesign.smooth,ax=Math.abs(x);
  const torso=s(.64,.82,y)*(1-s(1.40,1.51,y))*(1-s(.26,.46,ax));
  const chest=s(1.02,1.30,y),legs=(1-s(.62,.83,y))*(1-s(.24,.38,ax));
  const body=[
   [0,0,0,0],[-.20,-.17,-.14,-.10],[.19,.25,.12,.02],[.26,.15,.34,.15]
  ][look.body]||[0,0,0,0];
  const head=s(1.47,1.53,y);
  const lowerFace=Math.exp(-Math.pow((y-1.53)/.036,2))*head;
  const face=[0,.105,-.095][look.face]||0,jaw=[0,.125,-.115][look.jaw]||0;
  let sx=1+torso*(body[0]+body[1]*chest)+legs*body[3]+head*face+lowerFace*jaw;
  let sy=1,sz=1+torso*body[2]+legs*body[3]*.6+head*face*.35;
  let xx=x*sx,yy=y,zz=z*sz;
  // Nose deformation is restricted to the central, forward-facing face patch.
  const nose=s(.065,.13,z)*Math.exp(-Math.pow(x/.043,2)-Math.pow((y-1.575)/.032,2));
  const noseAmount=[0,-.012,.017][look.nose]||0;
  zz+=nose*noseAmount;
  xx+=x*nose*(noseAmount*5);
  // These are four genuine shapes of the existing curl mesh, not invented separate hair assets.
  const crown=Math.max(s(1.635,1.695,y),s(.105,.142,ax)*s(1.60,1.65,y),s(.075,.145,-z)*s(1.61,1.66,y));
  if(look.haircut===1){
   xx*=1-.13*crown;zz*=1-.07*crown;yy-=Math.max(0,y-1.635)*.32*crown;
   sx*=1-.13*crown;sz*=1-.07*crown;sy=1-.20*crown;
  }else if(look.haircut===2){
   xx+=.032*crown*s(1.63,1.74,y);yy-=.009*crown;zz*=1-.045*crown;sz*=1-.045*crown;
  }else if(look.haircut===3){
   xx*=1+.11*crown;yy+=.027*crown*s(1.63,1.73,y);zz*=1+.08*crown;
   sx*=1+.11*crown;sz*=1+.08*crown;
  }
  return [xx,yy,zz,sx,sy,sz];
 }
 /** Define continuous spatial regions, separate from color classification at texture-pixel level. */
 static regions(x,y,z){
  const s=AvatarDesign.smooth,ax=Math.abs(x);
  const face=s(1.36,1.49,y)*(1-s(.14,.21,ax))*(1-s(1.65,1.69,y));
  const hands=s(.39,.46,ax)*s(.66,.75,y)*(1-s(.99,1.11,y));
  const hair=Math.max(s(1.618,1.653,y),s(.092,.132,ax)*s(1.57,1.63,y),s(.06,.13,-z)*s(1.56,1.63,y))*s(1.56,1.61,y);
  const cloak=s(1.02,1.17,y)*(1-s(1.48,1.53,y))*(1-s(.26,.35,ax));
  return [Math.max(face,hands),hair,cloak];
 }
 /** The CPU reference uses the exact same classification as the pixel shader. */
 static masks(x,y,z,r,g,b){
  const s=AvatarDesign.smooth,region=AvatarDesign.regions(x,y,z);
  const skin=region[0]*s(92,150,r)*s(20,42,b)*s(13,30,r-g)*(1-s(.78,.93,g/Math.max(r,1)));
  const hair=region[1]*(1-s(143,181,r))*s(14,32,r-g)*(1-s(34,68,b))*(1-skin);
  const cloak=region[2]*s(.67,.91,g/Math.max(r,1))*(1-s(.49,.74,b/Math.max(g,1)))*s(28,55,g);
  return [skin,hair,cloak];
 }
 /** Apply tint per texel, not per vertex: avoid bright hair paint leaking across eye/skin UV islands. */
 static installShader(T,material){
  const uniforms={avatarSkin:{value:new T.Vector3(1,1,1)},avatarHair:{value:new T.Vector3(1,1,1)},avatarCloak:{value:new T.Vector3(1,1,1)}};
  material.onBeforeCompile=shader=>{
   Object.assign(shader.uniforms,uniforms);
   shader.vertexShader='attribute vec3 avatarRegion;\nvarying vec3 vAvatarRegion;\n'+shader.vertexShader;
   shader.vertexShader=shader.vertexShader.replace('#include <begin_vertex>','#include <begin_vertex>\nvAvatarRegion=avatarRegion;');
   shader.fragmentShader='varying vec3 vAvatarRegion;\nuniform vec3 avatarSkin;\nuniform vec3 avatarHair;\nuniform vec3 avatarCloak;\n'+shader.fragmentShader;
   const tint=[
    '#include <map_fragment>',
    'vec3 src=max(diffuseColor.rgb,vec3(0.0));',
    'vec3 srgb=255.0*mix(12.92*src,1.055*pow(src,vec3(1.0/2.4))-0.055,step(vec3(0.0031308),src));',
    'float ar=srgb.r,ag=srgb.g,ab=srgb.b;',
    'float skin=vAvatarRegion.x*smoothstep(92.0,150.0,ar)*smoothstep(20.0,42.0,ab)*smoothstep(13.0,30.0,ar-ag)*(1.0-smoothstep(0.78,0.93,ag/max(ar,1.0)));',
    'float hair=vAvatarRegion.y*(1.0-smoothstep(143.0,181.0,ar))*smoothstep(14.0,32.0,ar-ag)*(1.0-smoothstep(34.0,68.0,ab))*(1.0-skin);',
    'float cloak=vAvatarRegion.z*smoothstep(0.67,0.91,ag/max(ar,1.0))*(1.0-smoothstep(0.49,0.74,ab/max(ag,1.0)))*smoothstep(28.0,55.0,ag);',
    'diffuseColor.rgb*=mix(vec3(1.0),avatarSkin,skin)*mix(vec3(1.0),avatarHair,hair)*mix(vec3(1.0),avatarCloak,cloak);'
   ].join('\n');
   shader.fragmentShader=shader.fragmentShader.replace('#include <map_fragment>',tint);
  };
  material.customProgramCacheKey=()=> 'avatar-region-v2';material.needsUpdate=true;
  return uniforms;
 }
 /** Select a safe texel from the self-contained glTF atlas (top-left UV origin). */
 static pixel(data,width,height,u,v){
  const x=Math.max(0,Math.min(width-1,Math.floor(u*width)));
  const y=Math.max(0,Math.min(height-1,Math.floor(v*height)));
  const i=(y*width+x)*4;return [data[i],data[i+1],data[i+2]];
 }
 /** Capture immutable bind-pose coordinates and per-vertex region weights once. */
 static prepare(T,model){
  let mesh=null;model.traverse(o=>{if(o.isSkinnedMesh&&!mesh)mesh=o;});
  if(!mesh||!mesh.material?.map?.image)throw Error('Customizable rig lacks a textured skinned mesh');
  const geo=mesh.geometry,p=geo.attributes.position,n=geo.attributes.normal,uv=geo.attributes.uv;
  if(!p||!n||!uv||p.count!==n.count||p.count!==uv.count)throw Error('Missing rig vertex attributes');
  const image=mesh.material.map.image,canvas=document.createElement('canvas');
  canvas.width=image.width;canvas.height=image.height;
  const ctx=canvas.getContext('2d',{willReadFrequently:true});ctx.drawImage(image,0,0);
  const rgba=ctx.getImageData(0,0,canvas.width,canvas.height).data;
  const positions=new Float32Array(p.count*3),normals=new Float32Array(p.count*3),regions=new Float32Array(p.count*3),counts=[0,0,0];
  for(let i=0;i<p.count;i++){
   const x=p.getX(i),y=p.getY(i),z=p.getZ(i),k=i*3;
   positions.set([x,y,z],k);normals.set([n.getX(i),n.getY(i),n.getZ(i)],k);
   const weights=AvatarDesign.masks(x,y,z,...AvatarDesign.pixel(rgba,canvas.width,canvas.height,uv.getX(i),uv.getY(i)));
   regions.set(AvatarDesign.regions(x,y,z),k);weights.forEach((v,j)=>{if(v>.35)counts[j]++;});
  }
  if(counts.some(n=>n<100))throw Error('Atlas region validation failed: '+counts.join('/'));
  return {meshName:mesh.name,positions,normals,regions,counts};
 }
 /** Give each character independent mutable attributes and material; textures stay shared. */
 static attach(T,model,source){
  const mesh=model.getObjectByName(source.meshName);
  if(!mesh?.isSkinnedMesh)throw Error('Missing cloned skin');
  const geometry=mesh.geometry.clone(),material=mesh.material.clone();
  const pos=new T.Float32BufferAttribute(source.positions.slice(),3),normal=new T.Float32BufferAttribute(source.normals.slice(),3);
  geometry.setAttribute('position',pos);geometry.setAttribute('normal',normal);
  geometry.setAttribute('avatarRegion',new T.Float32BufferAttribute(source.regions.slice(),3));
  const uniforms=AvatarDesign.installShader(T,material);
  mesh.geometry=geometry;mesh.material=material;mesh.frustumCulled=false;
  return {source,mesh,geometry,material,pos,normal,uniforms,key:null};
 }
 /** Convert the target palette to bounded linear-light multipliers while retaining atlas details. */
 static tint(T,hex,reference){
  const a=new T.Color('#'+hex),b=new T.Color('#'+reference);
  return ['r','g','b'].map(k=>Math.max(.055,Math.min(5,a[k]/Math.max(.02,b[k]))));
 }
 /** Stable cache key uses only supported rig fields. */
 static key(look){return AvatarDesign.fields.map(k=>look[k]||0).join(':');}
 /** Apply real deformations and color changes only when the chosen appearance changes. */
 static apply(T,entry,look,palettes){
  const key=AvatarDesign.key(look);
  if(entry.key===key)return false;
  const {source,pos,normal,uniforms}=entry,p=source.positions,n=source.normals;
  const tints=[
   AvatarDesign.tint(T,palettes.skin[look.skin]||palettes.skin[0],'d99b75'),
   AvatarDesign.tint(T,palettes.hair[look.hair]||palettes.hair[0],'8b4329'),
   AvatarDesign.tint(T,palettes.coat[look.coat]||palettes.coat[0],'60652e')
  ];
  [uniforms.avatarSkin,uniforms.avatarHair,uniforms.avatarCloak].forEach((u,i)=>u.value.set(...tints[i]));
  for(let k=0;k<p.length;k+=3){
   const q=AvatarDesign.shape(p[k],p[k+1],p[k+2],look);
   pos.array[k]=q[0];pos.array[k+1]=q[1];pos.array[k+2]=q[2];
   const nx=n[k]/q[3],ny=n[k+1]/q[4],nz=n[k+2]/q[5],len=Math.hypot(nx,ny,nz)||1;
   normal.array[k]=nx/len;normal.array[k+1]=ny/len;normal.array[k+2]=nz/len;
  }
  pos.needsUpdate=normal.needsUpdate=true;
  entry.geometry.computeBoundingSphere();entry.key=key;
  return true;
 }
 /** Average the real walk cycle into a relaxed neutral stance rather than freezing a lifted foot. */
 static captureIdle(T,entry,clip){
  const bones=[];entry.model.traverse(o=>{if(o.isBone)bones.push(o);});
  const sums=bones.map(()=>({q:[0,0,0,0],p:new T.Vector3(),ref:null}));
  const frames=12;
  for(let i=0;i<frames;i++){
   entry.mixer.setTime(clip.duration*i/frames);
   bones.forEach((b,j)=>{
    const dst=sums[j],q=b.quaternion;
    dst.ref??=q.clone();const sign=q.dot(dst.ref)<0?-1:1;
    dst.q[0]+=sign*q.x;dst.q[1]+=sign*q.y;dst.q[2]+=sign*q.z;dst.q[3]+=sign*q.w;dst.p.add(b.position);
   });
  }
  const idle=bones.map((bone,j)=>({bone,position:sums[j].p.multiplyScalar(1/frames),rotation:bone.quaternion.clone().set(...sums[j].q).normalize()}));
  AvatarDesign.applyIdle(idle);entry.root.updateMatrixWorld(true);
  const mesh=entry.design.mesh,points=entry.design.source.positions,vertex=new T.Vector3();
  let bottom=Infinity;
  for(let i=0;i<points.length/3;i+=4)if(points[i*3+1]<.075){
   mesh.getVertexPosition(i,vertex);mesh.localToWorld(vertex);bottom=Math.min(bottom,vertex.y);
  }
  return {idle,lift:Number.isFinite(bottom)?Math.max(-.075,Math.min(.075,-bottom)):0};
 }
 /** Restore the cached neutral bone pose without mutating the shared walk clip. */
 static applyIdle(idle){for(const p of idle){p.bone.position.copy(p.position);p.bone.quaternion.copy(p.rotation);}}
 /** Release only per-character resources, never shared original texture maps. */
 static dispose(entry){if(entry){entry.geometry.dispose();entry.material.dispose();}}
 /** Calibrate the grip at the palm, using vertices bound to the actual right-hand bone. */
 static gripAnchor(T,mesh,hand){
  const joint=mesh.skeleton.bones.indexOf(hand),si=mesh.geometry.attributes.skinIndex,sw=mesh.geometry.attributes.skinWeight;
  if(joint<0||!si||!sw)return new T.Vector3();
  const center=new T.Vector3(),v=new T.Vector3();let total=0;
  const read=['getX','getY','getZ','getW'];
  for(let i=0;i<si.count;i+=2){
   let weight=0;for(let k=0;k<4;k++)if(si[read[k]](i)===joint)weight+=sw[read[k]](i);
   if(weight<.7)continue;
   mesh.getVertexPosition(i,v);mesh.localToWorld(v);center.addScaledVector(v,weight);total+=weight;
  }
  if(!total)return new T.Vector3();
  center.multiplyScalar(1/total);
  center.lerp(hand.getWorldPosition(new T.Vector3()),.24);
  return hand.worldToLocal(center);
 }
 /** Relative scales chosen to fit a .95-unit actor: pick head no wider than .25 units. */
 static toolScale(tool){
  return ({pick:[.42,.62,.66],axe:[.55,.62,.66],shovel:[.70,.63,.66],hoe:[.65,.63,.66],rake:[.65,.63,.66],bucket:[.68,.68,.68]})[tool]||[.62,.62,.62];
 }
 /** Scale native tool vertices and inverse-transform normals for correct lighting. */
 static scaleTool(mesh,scale){
  const [x,y,z]=scale;
  for(let i=0;i<mesh.a.length;i+=9){
   mesh.a[i]*=x;mesh.a[i+1]*=y;mesh.a[i+2]*=z;
   const nx=mesh.a[i+3]/x,ny=mesh.a[i+4]/y,nz=mesh.a[i+5]/z,l=Math.hypot(nx,ny,nz)||1;
   mesh.a[i+3]=nx/l;mesh.a[i+4]=ny/l;mesh.a[i+5]=nz/l;
  }
  return mesh;
 }
 /** Keep an idle tool beside the body, not in front of the face; preserve a moving swing pose. */
 static toolBasis(T,angle,p,root,tool,phase=0){
  const forward=new T.Vector3(Math.sin(angle),0,Math.cos(angle));
  const side=new T.Vector3(p.x-root.x,0,p.z-root.z);
  if(side.lengthSq()<.0001)side.set(-Math.cos(angle),0,Math.sin(angle));
  side.normalize();
  const swing=Math.max(0,Math.min(1,Number.isFinite(phase)?phase:0));
  const lowHead=['axe','pick'].includes(tool);
  const vertical=lowHead?-.74+1.48*swing:.70-.44*swing;
  const shaft=tool==='bucket'?new T.Vector3(0,1,0):
   new T.Vector3().addScaledVector(forward,.33+.17*swing).addScaledVector(side,.40).add(new T.Vector3(0,vertical,0)).normalize();
  const cross=side.clone().addScaledVector(shaft,-side.dot(shaft));
  if(cross.lengthSq()<.001)cross.set(1,0,0).addScaledVector(shaft,-shaft.x);
  cross.normalize();
  const normal=new T.Vector3().crossVectors(cross,shaft).normalize();
  return [cross.toArray(),shaft.toArray(),normal.toArray()];
 }
};
if(typeof module!=='undefined'&&module.exports)module.exports=AvatarDesign;
