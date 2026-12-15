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
  const face=[0,.18,-.16][look.face]||0,jaw=[0,.22,-.19][look.jaw]||0;
  let sx=1+torso*(body[0]+body[1]*chest)+legs*body[3]+head*face+lowerFace*jaw;
  let sy=1,sz=1+torso*body[2]+legs*body[3]*.6+head*face*.35;
  let xx=x*sx,yy=y,zz=z*sz;
  // Nose deformation is restricted to the central, forward-facing face patch.
  const nose=s(.065,.13,z)*Math.exp(-Math.pow(x/.043,2)-Math.pow((y-1.575)/.032,2));
  const noseAmount=[0,-.020,.030][look.nose]||0;
  zz+=nose*noseAmount;
  xx+=x*nose*(noseAmount*5);
  // These are four genuine shapes of the existing curl mesh, not invented separate hair assets.
  const crown=Math.max(s(1.61,1.67,y),s(.085,.132,ax)*s(1.565,1.62,y),s(.055,.13,-z)*s(1.57,1.64,y));
  if(look.haircut===1){
   xx*=1-.24*crown;zz*=1-.12*crown;yy-=Math.max(0,y-1.605)*.60*crown;
   sx*=1-.24*crown;sz*=1-.12*crown;sy=1-.36*crown;
  }else if(look.haircut===2){
   xx+=.058*crown*s(1.60,1.72,y);yy-=.020*crown;zz*=1-.08*crown;sz*=1-.08*crown;
  }else if(look.haircut===3){
   xx*=1+.17*crown;yy+=.045*crown*s(1.59,1.71,y);zz*=1+.11*crown;
   sx*=1+.17*crown;sz*=1+.11*crown;
  }
  return [xx,yy,zz,sx,sy,sz];
 }
 /** Identify only actual skin, hair and green cloak pixels using position and the original UV atlas. */
 static masks(x,y,z,r,g,b){
  const s=AvatarDesign.smooth,ax=Math.abs(x);
  const face=s(1.36,1.49,y)*(1-s(.13,.21,ax));
  const hands=s(.39,.46,ax)*s(.66,.75,y)*(1-s(.99,1.11,y));
  const skinRegion=Math.max(face,hands);
  const skin=skinRegion*s(105,170,r)*s(17,45,b)*s(18,43,r-g)*(1-s(.74,.90,g/Math.max(r,1)));
  const hairRegion=s(1.49,1.55,y)*s(1.56,1.63,y);
  const hair=hairRegion*(1-s(140,193,r))*s(12,35,r-g)*(1-s(35,78,b))*(1-skin);
  const cloakRegion=s(1.02,1.17,y)*(1-s(1.48,1.53,y))*(1-s(.26,.35,ax));
  const cloak=cloakRegion*s(.67,.91,g/Math.max(r,1))*(1-s(.49,.74,b/Math.max(g,1)))*s(28,55,g);
  return [skin,hair,cloak];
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
  const positions=new Float32Array(p.count*3),normals=new Float32Array(p.count*3),masks=new Float32Array(p.count*3),counts=[0,0,0];
  for(let i=0;i<p.count;i++){
   const x=p.getX(i),y=p.getY(i),z=p.getZ(i),k=i*3;
   positions.set([x,y,z],k);normals.set([n.getX(i),n.getY(i),n.getZ(i)],k);
   const weights=AvatarDesign.masks(x,y,z,...AvatarDesign.pixel(rgba,canvas.width,canvas.height,uv.getX(i),uv.getY(i)));
   masks.set(weights,k);weights.forEach((v,j)=>{if(v>.35)counts[j]++;});
  }
  if(counts.some(n=>n<100))throw Error('Atlas region validation failed: '+counts.join('/'));
  return {meshName:mesh.name,positions,normals,masks,counts};
 }
 /** Give each character independent mutable attributes and material; textures stay shared. */
 static attach(T,model,source){
  const mesh=model.getObjectByName(source.meshName);
  if(!mesh?.isSkinnedMesh)throw Error('Missing cloned skin');
  const geometry=mesh.geometry.clone(),material=mesh.material.clone();
  const pos=new T.Float32BufferAttribute(source.positions.slice(),3),normal=new T.Float32BufferAttribute(source.normals.slice(),3);
  const colors=new T.Float32BufferAttribute(new Float32Array(source.positions.length).fill(1),3);
  geometry.setAttribute('position',pos);geometry.setAttribute('normal',normal);geometry.setAttribute('color',colors);
  material.vertexColors=true;material.needsUpdate=true;
  mesh.geometry=geometry;mesh.material=material;mesh.frustumCulled=false;
  return {source,mesh,geometry,material,pos,normal,colors,key:null};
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
  const {source,pos,normal,colors}=entry,p=source.positions,n=source.normals,m=source.masks;
  const tints=[
   AvatarDesign.tint(T,palettes.skin[look.skin]||palettes.skin[0],'d99b75'),
   AvatarDesign.tint(T,palettes.hair[look.hair]||palettes.hair[0],'8b4329'),
   AvatarDesign.tint(T,palettes.coat[look.coat]||palettes.coat[0],'60652e')
  ];
  for(let k=0;k<p.length;k+=3){
   const q=AvatarDesign.shape(p[k],p[k+1],p[k+2],look);
   pos.array[k]=q[0];pos.array[k+1]=q[1];pos.array[k+2]=q[2];
   const nx=n[k]/q[3],ny=n[k+1]/q[4],nz=n[k+2]/q[5],len=Math.hypot(nx,ny,nz)||1;
   normal.array[k]=nx/len;normal.array[k+1]=ny/len;normal.array[k+2]=nz/len;
   for(let c=0;c<3;c++){
    let f=1;for(let j=0;j<3;j++)f*=1+(tints[j][c]-1)*m[k+j];
    colors.array[k+c]=Math.max(.035,Math.min(5,f));
   }
  }
  pos.needsUpdate=normal.needsUpdate=colors.needsUpdate=true;
  entry.geometry.computeBoundingSphere();entry.key=key;
  return true;
 }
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
  const shaft=tool==='bucket'?new T.Vector3(0,1,0):
   new T.Vector3().addScaledVector(forward,.80-.28*swing).addScaledVector(side,.40).add(new T.Vector3(0,.27+.58*swing,0)).normalize();
  const cross=side.clone().addScaledVector(shaft,-side.dot(shaft));
  if(cross.lengthSq()<.001)cross.set(1,0,0).addScaledVector(shaft,-shaft.x);
  cross.normalize();
  const normal=new T.Vector3().crossVectors(cross,shaft).normalize();
  return [cross.toArray(),shaft.toArray(),normal.toArray()];
 }
};
if(typeof module!=='undefined'&&module.exports)module.exports=AvatarDesign;
