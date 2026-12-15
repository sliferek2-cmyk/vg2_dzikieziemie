/* Deterministic planar rigid-body tree physics; no third-party dependencies. */
(function(root){
'use strict';
const STEP=1/120, GRAVITY=9.81, RELEASE=.48, CUT=.17;
/** Original dry terrain before adding permanent rain-collecting depressions. */
function baseTerrainHeight(x,z){const edge=Math.min(1,Math.max(0,(Math.hypot(x-17,z-13)-4.5)/6));const h=(Math.sin(x*.31)*Math.cos(z*.27)*.62+Math.sin(z*.45+x*.18)*.33+Math.cos(x*.17-z*.24)*.42);const lake=Math.max(0,1-((x-7)**2/18+(z-20)**2/11));return h*edge-lake*.55;}
const BASINS=new Map();
/** Potential basin at maximum erosion, cached independently of world state. */
function potentialBasin(x,z){
 if(!Number.isInteger(x)||!Number.isInteger(z)||x<1||z<1||x>34||z>24||Math.hypot(x-17,z-13)<2.6||((x-7)**2/18+(z-20)**2/11)<1.5)return null;
 const key=x+','+z;if(BASINS.has(key))return BASINS.get(key);
 const wet=(Math.sin(x*.91+z*.67)+Math.cos(x*.53-z*.91)+.42)/1.8;
 const rim=[];for(let dz=-.5;dz<=.5;dz+=.5)for(let dx=-.5;dx<=.5;dx+=.5)if(dx||dz)rim.push(baseTerrainHeight(x+dx,z+dz));
 const low=Math.min(...rim),span=Math.max(...rim)-low,center=baseTerrainHeight(x,z);
 const result=wet>.40&&span<.20?Object.freeze({x,z,rim:low,floor:Math.min(center,low)-(.09+.07*Math.min(1,wet)),capacity:low-(Math.min(center,low)-(.09+.07*Math.min(1,wet)))}):null;
 BASINS.set(key,result);return result;
}
/** Actual basin at the shared seasonal shape fraction. Shape zero restores the original terrain. */
function basin(x,z,shape=1){
 const b=potentialBasin(x,z),f=Number.isFinite(shape)?clamp(shape,0,1):1;
 if(!b||f===0)return null;if(f===1)return b;
 const dry=baseTerrainHeight(x,z),floor=dry+(b.floor-dry)*f;
 return {...b,floor,capacity:Math.max(0,b.rim-floor)};
}
/** Sample the very same half-unit grid vertex that the terrain mesh uses. */
function terrainVertex(x,z,shape=1){const b=basin(x,z,shape);return b?b.floor:baseTerrainHeight(x,z);}
/** Piecewise planar ground shared by collision, actors, trees and both landscape meshes. */
function terrainHeight(x,z,shape=1){
 const x0=Math.floor(x*2)/2,z0=Math.floor(z*2)/2,u=(x-x0)*2,v=(z-z0)*2;
 const a=terrainVertex(x0,z0,shape),b=terrainVertex(x0+.5,z0,shape),c=terrainVertex(x0+.5,z0+.5,shape),d=terrainVertex(x0,z0+.5,shape);
 return u+v<=1?a+(b-a)*u+(d-a)*v:c+(d-c)*(1-u)+(b-c)*(1-v);
}
/** Return the eight exact terrain triangles inside a tile, with the landscape's winding. */
function terrainTriangles(x,z,shape=1){
 const triangles=[],p=(a,b)=>[a,terrainVertex(a,b,shape),b];
 for(let dz=-.5;dz<.5;dz+=.5)for(let dx=-.5;dx<.5;dx+=.5){
 const a=p(x+dx,z+dz),b=p(x+dx+.5,z+dz),c=p(x+dx+.5,z+dz+.5),d=p(x+dx,z+dz+.5);
 triangles.push([a,d,b],[b,d,c]);
 }return triangles;
}
/** Clip the real terrain triangles against a horizontal water plane, then flatten the wetted area. */
function puddleTriangles(x,z,level,shape=1){
 const b=basin(x,z,shape);if(!b||!Number.isFinite(level)||level<=b.floor)return [];
 level=Math.min(level,b.rim);const out=[];
 for(const tri of terrainTriangles(x,z,shape)){
 const poly=[];for(let i=0;i<3;i++){const a=tri[i],c=tri[(i+1)%3],inside=a[1]<level,next=c[1]<level;
 if(inside)poly.push([a[0],level,a[2]]);
 if(inside!==next){const t=(level-a[1])/(c[1]-a[1]);poly.push([a[0]+(c[0]-a[0])*t,level,a[2]+(c[2]-a[2])*t]);}}
 for(let i=1;i+1<poly.length;i++)out.push([poly[0],poly[i],poly[i+1]]);
 }return out;
}
/** Clamp a scalar. */
function clamp(v,lo,hi){return Math.max(lo,Math.min(hi,v));}
/** Elevation under a body in its chosen vertical fall plane. */
function ground(b,u,terrain){return terrain(b.x+b.dx*u,b.z+b.dz*u);}
/** Create a hinged rod with an initial cutting impulse; mass is normalized to one. */
function create(x,z,dir,length,terrain=terrainHeight){const d=Math.hypot(...dir)||1,angle=.035,omega=.65,b={x,z,dx:dir[0]/d,dz:dir[1]/d,length,angle,omega,u:0,h:0,vu:0,vh:0,phase:'hinge',rest:0,accumulator:0,age:0,impacts:0,contact:false};hingePose(b,terrain);return b;}
/** Conserve center-of-mass motion as the stump hinge rotates. */
function hingePose(b,terrain){const r=b.length/2,s=Math.sin(b.angle),c=Math.cos(b.angle);b.u=r*s;b.h=ground(b,0,terrain)+CUT+r*c;b.vu=r*c*b.omega;b.vh=-r*s*b.omega;return b;}
/** Calculate the detached tree's base position and axis in world coordinates. */
function pose(b){const s=Math.sin(b.angle),c=Math.cos(b.angle),u=b.u-b.length*s/2;return {base:[b.x+b.dx*u,b.h-b.length*c/2,b.z+b.dz*u],axis:[b.dx*s,c,b.dz*s],dir:[b.dx,b.dz],angle:b.angle};}
/** Build a capsule-chain approximation of trunk and crown. */
function samples(b){return [[0,.12],[.23,.10],[.46,.08],[.68,.22],[.88,.33],[1.04,.32]].map(([f,r])=>({d:(f-.5)*b.length,r}));}
/** Obtain contact geometry and angular Jacobians for a support sphere. */
function contact(b,sample,terrain){const sn=Math.sin(b.angle),cs=Math.cos(b.angle),u=b.u+sample.d*sn,h=b.h+sample.d*cs,g=ground(b,u,terrain),e=.015,slope=(ground(b,u+e,terrain)-ground(b,u-e,terrain))/(2*e),norm=Math.hypot(slope,1),nx=-slope/norm,ny=1/norm;return {depth:sample.r-(h-g)*ny,nx,ny,ju:sample.d*cs,jh:-sample.d*sn};}
/** Re-seat sleeping debris when a shallow depression forms or levels, without creating motion or loot. */
function alignResting(b,terrain=terrainHeight){
 if(b.phase!=='rest')return b;
 const lift=Math.max(...samples(b).map(s=>{const c=contact(b,s,terrain);return c.depth/c.ny;}));
 if(Number.isFinite(lift))b.h+=lift-.001;return b;
}
/** Return maximum penetration of the collision proxy below the terrain. */
function penetration(b,terrain=terrainHeight){return Math.max(0,...samples(b).map(s=>contact(b,s,terrain).depth));}
/** Apply a normal or tangential impulse, with the appropriate rotational inertia. */
function impulse(b,c,nx,ny,value,invI){const j=c.ju*nx+c.jh*ny;b.vu+=nx*value;b.vh+=ny*value;b.omega+=j*value*invI;}
/** Resolve normal impact, restitution and Coulomb friction. */
function resolveVelocity(b,c,invI){const j=c.ju*c.nx+c.jh*c.ny,vn=b.vu*c.nx+b.vh*c.ny+b.omega*j;if(vn>=0)return;const restitution=vn<-.85?.18:0,jn=-(1+restitution)*vn/(1+j*j*invI);if(vn<-.85)b.impacts++;impulse(b,c,c.nx,c.ny,jn,invI);const tx=c.ny,ty=-c.nx,jt=c.ju*tx+c.jh*ty,vt=b.vu*tx+b.vh*ty+b.omega*jt,jf=clamp(-vt/(1+jt*jt*invI),-.85*jn,.85*jn);impulse(b,c,tx,ty,jf,invI);}
/** Remove small overlap without introducing artificial velocity. */
function resolvePosition(b,c,invI){const depth=Math.max(0,c.depth-.001),j=c.ju*c.nx+c.jh*c.ny,k=depth*.82/(1+j*j*invI);b.u+=c.nx*k;b.h+=c.ny*k;b.angle+=j*k*invI;}
/** Advance exactly one fixed step: gravity torque, then free rigid-body contacts. */
function substep(b,terrain=terrainHeight){if(b.phase==='rest')return b;b.age+=STEP;if(b.phase==='hinge'){b.omega+=(1.5*GRAVITY/b.length*Math.sin(b.angle)-.08*b.omega)*STEP;b.angle+=b.omega*STEP;hingePose(b,terrain);if(b.angle>=RELEASE||penetration(b,terrain)>.025)b.phase='free';return b;}
 const invI=12/(b.length*b.length);b.vh-=GRAVITY*STEP;b.vu*=1-.06*STEP;b.omega*=1-.06*STEP;b.u+=b.vu*STEP;b.h+=b.vh*STEP;b.angle+=b.omega*STEP;
 const points=samples(b);b.contact=false;for(let i=0;i<5;i++){for(const s of points){const c=contact(b,s,terrain);if(c.depth>=-.002){b.contact=true;resolveVelocity(b,c,invI);if(c.depth>0)resolvePosition(b,c,invI);}}}
 if(b.contact){b.vu*=.99;b.omega*=.985;}const speed=Math.hypot(b.vu,b.vh)+Math.abs(b.omega)*b.length/2;b.rest=b.contact&&speed<.13?b.rest+STEP:0;if(b.rest>=.24){b.phase='rest';b.vu=b.vh=b.omega=0;}return b;}
/** Accumulate variable frame durations into identical fixed simulation steps. */
function advance(b,dt,terrain=terrainHeight){if(b.phase==='rest'||!Number.isFinite(dt)||dt<=0)return b;b.accumulator+=Math.min(dt,.5);while(b.accumulator+1e-10>=STEP&&b.phase!=='rest'){b.accumulator=Math.max(0,b.accumulator-STEP);substep(b,terrain);}if(b.phase==='rest')b.accumulator=0;return b;}
const api={STEP,GRAVITY,RELEASE,CUT,baseTerrainHeight,potentialBasin,basin,terrainVertex,terrainHeight,terrainTriangles,puddleTriangles,ground,create,hingePose,pose,samples,contact,alignResting,penetration,impulse,resolveVelocity,resolvePosition,substep,advance};if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.TreePhysics=api;
})(typeof globalThis!=='undefined'?globalThis:this);
