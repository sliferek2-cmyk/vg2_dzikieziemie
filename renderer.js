/* Dependency-free WebGL renderer: procedural terrain, meshes, lighting and third-person camera. */
'use strict';
const G=Game, TAU=Math.PI*2;
/** Vector primitives. */
const V={add:(a,b)=>a.map((v,i)=>v+b[i]),sub:(a,b)=>a.map((v,i)=>v-b[i]),mul:(a,s)=>a.map(v=>v*s),dot:(a,b)=>a.reduce((s,v,i)=>s+v*b[i],0),cross:(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]],unit:a=>{const n=Math.hypot(...a)||1;return a.map(v=>v/n);}};
/** Convert sRGB-style hex color into shader RGB. */
function rgb(hex){return [0,2,4].map(i=>parseInt(hex.slice(i,i+2),16)/255);}
/** Vary the color of procedural detail without random flicker. */
function shade(c,s){return c.map(v=>Math.max(0,Math.min(1,v*s)));}
/** Terrain follows the same grid as the simulation; a level camp ensures easy construction. */
function height(x,z){return G.terrainHeight(x,z);}
/** Smooth terrain color, based on climate and proximity to the encampment. */
function groundColor(x,z){const b=G.biome(Math.round(x),Math.round(z)),h=G.hash(Math.round(x*2),Math.round(z*2),11),camp=Math.hypot(x-17,z-12.5);if(camp<4.2)return shade(rgb('8c7854'),.85+.22*h);if(b==='desert')return shade(rgb('bd9d66'),.89+.19*h);if(b==='jungle')return shade(rgb('4b6b3b'),.8+.35*h);return shade(rgb('788351'),.79+.29*h);}
/** Append a lit triangle to an interleaved mesh. */
class Mesh {
 constructor(){this.a=[];}
 tri(a,b,c,col,normal){const n=normal||V.unit(V.cross(V.sub(b,a),V.sub(c,a)));for(const p of [a,b,c])this.a.push(...p,...n,...col);}
 quad(a,b,c,d,col,normal){this.tri(a,b,c,col,normal);this.tri(a,c,d,col,normal);}
 /** Place a rotated cuboid with flat normals. */
 box(x,y,z,w,h,d,c,rot=0){const cs=Math.cos(rot),sn=Math.sin(rot);const p=(a,b,k)=>[x+a*cs+k*sn,y+b,z-a*sn+k*cs];const a=p(-w/2,-h/2,-d/2),b=p(w/2,-h/2,-d/2),q=p(w/2,-h/2,d/2),e=p(-w/2,-h/2,d/2),f=p(-w/2,h/2,-d/2),g=p(w/2,h/2,-d/2),j=p(w/2,h/2,d/2),k=p(-w/2,h/2,d/2);this.quad(a,f,g,b,c);this.quad(b,g,j,q,shade(c,.92));this.quad(q,j,k,e,c);this.quad(e,k,f,a,shade(c,.88));this.quad(f,k,j,g,shade(c,1.12));this.quad(a,b,q,e,c);}
 /** A tapering radial shape between arbitrary points. */
 rod(a,b,r1,r2,c,n=8){const axis=V.unit(V.sub(b,a)),u=V.unit(V.cross(axis,Math.abs(axis[1])>.9?[1,0,0]:[0,1,0])),v=V.cross(axis,u);const ring=(p,r,i)=>V.add(p,V.add(V.mul(u,r*Math.cos(i*TAU/n)),V.mul(v,r*Math.sin(i*TAU/n))));for(let i=0;i<n;i++){const p=ring(a,r1,i),q=ring(a,r1,i+1),t=ring(b,r2,i+1),s=ring(b,r2,i);this.quad(p,q,t,s,shade(c,.92+.15*(i%3)/2));if(r2>0)this.tri(b,s,t,c);if(r1>0)this.tri(a,q,p,c);}}
 /** Faceted, elliptical rock, foliage or body. */
 blob(x,y,z,rx,ry,rz,c,segments=8,rings=4,seed=0){const pt=(j,i)=>{const a=j*Math.PI/rings,b=i*TAU/segments,noise=j===0||j===rings?1:.87+.24*G.hash(i%segments,j,seed);return [x+rx*Math.sin(a)*Math.cos(b)*noise,y+ry*Math.cos(a)*noise,z+rz*Math.sin(a)*Math.sin(b)*noise];};for(let j=0;j<rings;j++)for(let i=0;i<segments;i++){const co=shade(c,.88+.2*G.hash(i,j,seed+20));this.quad(pt(j,i),pt(j+1,i),pt(j+1,i+1),pt(j,i+1),co);}}
 /** An inexpensive contact shadow, terrain-conforming. */
 shadow(x,z,rx,rz){const c=shade(groundColor(x,z),.64);for(let i=0;i<14;i++){const a=i*TAU/14,b=(i+1)*TAU/14;const p=[x+Math.cos(a)*rx,z+Math.sin(a)*rz],q=[x+Math.cos(b)*rx,z+Math.sin(b)*rz];this.tri([x,height(x,z)+.012,z],[q[0],height(...q)+.013,q[1]],[p[0],height(...p)+.013,p[1]],c,[0,1,0]);}}
}
const WOOD=rgb('795338'),BOARD=rgb('9a704a'),STONE=rgb('87857a'),IRON=rgb('8d9ba0'),LEAF=rgb('3d6037'),GOLD=rgb('d8b558');
/** Terrain, grass, rocks on the horizon, and the water surface. */
function landscape(){const m=new Mesh();for(let z=-.5;z<G.H-.5;z+=.5)for(let x=-.5;x<G.W-.5;x+=.5){const p=(a,b)=>[a,height(a,b),b];const a=p(x,z),b=p(x+.5,z),c=p(x+.5,z+.5),d=p(x,z+.5);const color=groundColor(x+.25,z+.25);m.tri(a,d,b,color);m.tri(b,d,c,shade(color,1.025));}for(let z=0;z<G.H;z++)for(let x=0;x<G.W;x++){if(G.water(x,z)){const y=-.18;m.quad([x-.51,y,z-.51],[x-.51,y,z+.51],[x+.51,y,z+.51],[x+.51,y,z-.51],rgb('4e8790'),[0,1,0]);continue;}const b=G.biome(x,z),camp=Math.hypot(x-17,z-13);if(b==='desert'||camp<3.2)continue;for(let i=0;i<4;i++){const xx=x+(G.hash(x,z,i+35)-.5)*.8,zz=z+(G.hash(x,z,i+41)-.5)*.8,yy=height(xx,zz)+.008,hh=.04+G.hash(x,z,i+50)*.11;const c=shade(rgb('849348'),.7+G.hash(x,z,i+55)*.4);m.tri([xx-.018,yy,zz],[xx+.023,yy,zz],[xx+.03,yy+hh,zz+.024],c,[0,1,0]);m.tri([xx,yy,zz-.025],[xx,yy,zz+.018],[xx-.025,yy+hh*.8,zz],c,[0,1,0]);}}
 // Low-poly mountain silhouettes give the demo a distant world beyond its playable grid.
 for(let i=0;i<23;i++){const angle=i*TAU/23,x=17+Math.sin(angle)*35,z=13+Math.cos(angle)*35,h=3+G.hash(i,2,77)*6;const col=rgb(i%3?'73827d':'8b9180');m.blob(x,-2+h*.45,z,7+G.hash(i,3)*5,h,7,col,7,3,i);}
 return m;}
/** Build a small list of active fallen-tree bounds once per ray cast. */
/** Index only visible rubble sites; ray marching resolves their original authoritative cell. */
function rockPickTargets(s){return Object.entries(s.cells).filter(([k,c])=>['breaking','rubble'].includes(G.rockStage(c.node))).map(([k,c])=>{const [x,y]=k.split(',').map(Number);return{x,y,fragments:c.node.fragments||[]};});}
/** Test the fragment's rendered bounds rather than its original tile alone. */
function rockPick(p,targets){for(const t of targets)for(const f of t.fragments)if(Math.hypot(p[0]-f.x,p[1]-f.z,p[2]-f.y)<f.size*1.35+.035)return{x:t.x,y:t.y};return null;}
function forestryPickTargets(s){return Object.entries(s.cells).filter(([k,c])=>['fallen','debris','falling'].includes(G.treeStage(c.node))).map(([k,c])=>{const [x,y]=k.split(',').map(Number);return{x,y,n:c.node,pose:G.treePose(x,y,c.node),length:G.treeLength(x,y),hasLoot:Object.values(c.node.loot||{}).some(v=>v>0)};});}
/** Ray sample against the trunk axis or its detached material piles. */
function forestryPick(p,targets,s){if(!targets.length)return null;
 const dy=p[1]-height(p[0],p[2]);
 if(dy<-.035)return null;
 for(const t of targets){
 const pose=t.pose||G.treePose(t.x,t.y,t.n),[dx,dz]=pose.dir,length=t.length??G.treeLength(t.x,t.y);
 const [bx,,bz]=pose.base,rx=p[0]-bx,rz=p[2]-bz,r=Math.max(length+1,2.4);
 if((Math.abs(rx)>r||Math.abs(rz)>r)&&(Math.abs(p[0]-t.x)>.23||Math.abs(p[2]-t.y)>.23))continue;
 const stage=G.treeStage(t.n),delta=V.sub(p,pose.base),along=V.dot(delta,pose.axis),off=V.sub(delta,V.mul(pose.axis,along));
 if(stage==='falling'||stage==='fallen'){const full=stage==='falling'||t.n.amount===G.TREE.cuts,end=full?length+.25:Math.max(.35,length*t.n.amount/G.TREE.cuts),start=full?-.16:.18;if(along>=start&&along<=end&&Math.hypot(...off)<(full&&along>length*.5?.62:.23))return{x:t.x,y:t.y};}const u=rx*dx+rz*dz,v=-rx*dz+rz*dx;if((t.hasLoot??Object.values(t.n.loot||{}).some(v=>v>0))&&u>=.08&&u<=2.0&&Math.abs(v)<.88&&dy<.27)return{x:t.x,y:t.y};if(Math.hypot(p[0]-t.x,p[2]-t.y)<.22&&dy<.22)return{x:t.x,y:t.y};}return null;}
/** Render one tree, including branching trunks and climate-specific foliage. */
function tree(m,x,z,b,seed){const y=height(x,z),h=1.45+G.hash(x|0,z|0,77)*.95;m.shadow(x,z,.58,.55);const top=[x+.10,y+h*.78,z-.03];m.rod([x,y,z],top,.115,.045,WOOD,7);if(b==='desert'){for(let i=0;i<7;i++){const a=i*TAU/7,p=[x+Math.cos(a)*.62,y+h*.66,z+Math.sin(a)*.62],q=[x+Math.cos(a)*.24,y+h*.95,z+Math.sin(a)*.24],r=[p[0]+Math.sin(a)*.13,p[1],p[2]-Math.cos(a)*.13];m.tri(top,q,p,rgb('738342'));m.tri(q,r,p,rgb('52733b'));}return;}const col=b==='jungle'?rgb('356044'):LEAF;for(let i=0;i<4;i++){const a=i*TAU/4+seed*.1,xx=x+Math.sin(a)*.32,zz=z+Math.cos(a)*.32,yy=y+h*.66+(i%2)*.22;m.rod([x,y+h*.45,z],[xx,yy,zz],.05,.018,WOOD,6);m.blob(xx,yy+.23,zz,.49,.43,.48,shade(col,.87+i*.08),7,3,seed+i);}m.blob(x+.04,y+h*.94,z,.48,.46,.49,shade(col,1.1),8,4,seed);}
/** Draw a finite resource node. */
function resource(m,x,z,c){const y=height(x,z),n=c.node,b=G.biome(x,z);if(!n.amount){if(n.type==='tree')m.rod([x,y,z],[x,y+.12,z],.13,.14,WOOD);return;}if(n.type==='tree')tree(m,x,z,b,x+z);if(n.type==='rock'){m.shadow(x,z,.5,.5);m.blob(x,y+.22,z,.44,.37,.38,STONE,7,4,x+z);m.blob(x+.32,y+.10,z+.18,.20,.16,.22,shade(STONE,.82),6,3,x);}if(n.type==='bush'){m.blob(x,y+.20,z,.31,.28,.30,rgb('526b34'),7,3,x+z);for(let i=0;i<4;i++)m.blob(x+.19*Math.sin(i*2),y+.24,z+.19*Math.cos(i*2),.045,.045,.045,rgb('a75440'),5,2,i);}}
/** Build a plank platform, wall, roof or functional station from individual components. */
/** Shared fire-station body and flame geometry for native CPU and WebGL renderers. */
function fireStructure(m,x,z,c){
 const y=height(x,z),id=c.structure,f=c.fire,stone=rgb('77736a'),wood=rgb('61442d'),ash=rgb('292622'),brick=rgb('925b43');
 const box=(xx,yy,zz,w,h,d,col,rot=0)=>m.box(x+xx,y+yy,z+zz,w,h,d,col,rot);
 if(id==='torch'){
  box(0,.52,0,.07,1.04,.07,wood);box(0,1.03,0,.17,.14,.17,ash);
 }else if(id==='oven'){
  box(0,.36,0,.85,.72,.75,brick);box(0,.33,.386,.30,.29,.025,ash);box(.19,.85,-.16,.19,.28,.21,brick);
 }else{
  const h=id==='hearth'?.32:.13;
  for(let i=0;i<8;i++){const a=i*TAU/8;box(Math.cos(a)*.35,h/2,Math.sin(a)*.35,.25,h,.25,shade(stone,.85+i%3*.09),a);}
  box(0,.055,0,.48,.10,.48,ash);box(0,.13,0,.43,.09,.09,wood,.65);box(0,.14,0,.40,.09,.09,wood,-.65);
 }
 if(f?.fuel){const damp=f.moisture>G.Fire.DRY_LIMIT?rgb('454a47'):wood;for(let i=0;i<Math.min(3,f.fuel);i++)box(.36,.09+i*.07,-.32,.27,.065,.09,damp);}
 if(!f?.lit)return;
 const prior=m.material;if(prior!==undefined)m.material=13;
 const flameY=id==='torch'?1.12:id==='oven'?.23:id==='hearth'?.19:.16,flameZ=id==='oven'?.40:0;
 const scale=Math.max(.15,Math.ceil(f.heat/20)/5)*(id==='torch'?.55:id==='oven'?.48:1);
 for(let i=0;i<3;i++){const a=i*Math.PI*2/3,dx=Math.cos(a)*.09*scale,dz=Math.sin(a)*.09*scale;
  const b=[x+dx,y+flameY,z+flameZ+dz],tip=[b[0]+.035*scale,y+flameY+.48*scale,b[2]];
  m.tri([b[0]-.12*scale,b[1],b[2]],[b[0]+.12*scale,b[1],b[2]],tip,rgb('f19738'));
  m.tri([b[0],b[1],b[2]-.10*scale],[b[0],b[1],b[2]+.10*scale],tip,rgb('ffcc55'));
  m.tri([b[0]-.045*scale,b[1]+.025,b[2]],[b[0]+.045*scale,b[1]+.025,b[2]],[b[0],b[1]+.23*scale,b[2]],rgb('ffec91'));
 }
 if(prior!==undefined)m.material=prior;
}
function structure(m,x,z,c){const y=height(x,z),rot=(c.rot||0)*Math.PI/2;const box=(xx,yy,zz,w,h,d,col,rr=0)=>m.box(x+xx,y+yy,z+zz,w,h,d,col,rr);if(c.dug&&!c.structure)box(0,.01,0,.75,.035,.75,rgb('735239'));if(c.floor){for(let i=0;i<7;i++)box(0,.055,(i-3)*.14,.99,.10,.135,shade(BOARD,.84+i%3*.08));}switch(c.structure){case'wall':case'door':case'stonewall':case'fence':{const st=c.structure,base=st==='stonewall'?STONE:WOOD,h=st==='fence'?.46:1.04;const local=(a,b)=>[a*Math.cos(rot)+b*Math.sin(rot),-a*Math.sin(rot)+b*Math.cos(rot)];for(const off of [-.44,.44]){const [xx,zz]=local(off,0);box(xx,h/2,zz,.095,h,.095,shade(base,.72));}if(st==='stonewall'){for(let j=0;j<4;j++)for(let i=0;i<3;i++){const [xx,zz]=local((i-1)*.30,0);box(xx,.13+j*.25,zz,.29,.238,.17,shade(STONE,.83+(i+j)%3*.1),rot);}}else if(st==='door'){box(0,.98,0,.95,.12,.12,WOOD,rot);const [xx,zz]=local(-.38,0);box(xx,.48,zz,.14,.95,.13,BOARD,rot);}else if(st==='fence'){for(const yy of [.17,.39])box(0,yy,0,.99,.09,.07,BOARD,rot);}else {for(let j=0;j<7;j++)box(0,.095+j*.136,0,.87,.13,.09,shade(BOARD,.86+(j%3)*.08),rot);}break;}
 case'field':{box(0,.024,0,.92,.035,.90,rgb(c.raked?'52371e':'65452c'));for(let i=0;i<4;i++)box((i-1.5)*.22,.052,0,.15,.06,.84,shade(rgb('805739'),.9+i%2*.12));break;}
 case'storage':{m.shadow(x,z,.56,.52);box(0,.26,0,.72,.44,.66,WOOD);for(const off of [-.27,.27])box(off,.29,0,.07,.5,.70,BOARD);box(0,.51,0,.76,.09,.70,BOARD);box(0,.31,.34,.12,.15,.035,IRON);break;}
 case'bed':box(0,.10,0,.63,.18,.91,WOOD);box(0,.23,0,.57,.10,.82,rgb('c3b28a'));box(0,.29,-.29,.50,.10,.19,rgb('e4d7b6'));break;
 case'well':{m.shadow(x,z,.52,.52);for(let j=0;j<3;j++)for(let i=0;i<10;i++){const a=(i+j*.5)*TAU/10;box(Math.sin(a)*.31,.08+j*.14,Math.cos(a)*.31,.20,.13,.14,shade(STONE,.83+(i%3)*.09),a);}m.rod([x,y+.035,z],[x,y+.05,z],.27,.27,rgb('416b70'),12);for(const off of [-.35,.35])box(off,.62,0,.08,1.14,.08,WOOD);box(0,1.17,0,.86,.10,.13,BOARD);m.rod([x,y+.97,z-.015],[x,y+.46,z-.015],.012,.012,rgb('c4ac75'),5);break;}
 case'market':{m.shadow(x,z,.56,.52);for(const xx of [-.38,.38])for(const zz of [-.29,.29])box(xx,.47,zz,.07,.94,.07,WOOD);box(0,.43,0,.84,.09,.63,BOARD);box(0,.94,0,.89,.06,.75,rgb('b78d59'));for(let i=0;i<3;i++)box((i-1)*.23,.54,0,.19,.15,.25,shade(BOARD,.75+i*.1));break;}
 // Processing stations use the same static mesh pipeline in CPU, native WebGL and Głusza.
 case'foodtable':case'woodtable':{m.shadow(x,z,.56,.52);for(const xx of [-.34,.34])for(const zz of [-.26,.26])box(xx,.24,zz,.10,.48,.10,WOOD);for(let i=0;i<5;i++)box(0,.52,(i-2)*.14,.91,.10,.135,shade(BOARD,.85+i*.045));m.rod([x-.35,y+.66,z-.14],[x+.28,y+.66,z-.14],.09,.09,WOOD,8);for(let i=0;i<3;i++)box(-.12,.60+i*.035,.19,.51,.028,.13,shade(BOARD,1+i*.08));box(.25,.62,.18,.24,.035,.07,IRON);break;}
 case'stonetable':{m.shadow(x,z,.55,.55);for(const xx of [-.32,.32])box(xx,.23,0,.24,.46,.58,shade(STONE,.82));box(0,.49,0,.91,.16,.68,STONE);box(-.19,.64,.04,.32,.16,.30,rgb('b1ada1'));box(.28,.61,-.12,.14,.12,.19,IRON);box(.19,.62,.10,.07,.07,.34,WOOD);break;}
 case'furnace':{m.shadow(x,z,.56,.55);for(let i=0;i<4;i++)for(let j=0;j<10;j++){const a=(j+i*.5)*TAU/10;if(i<2&&Math.cos(a)>.55)continue;box(Math.sin(a)*.33,.115+i*.18,Math.cos(a)*.33,.22,.17,.18,shade(STONE,.68+(j%3)*.10),a);}box(0,.11,0,.44,.12,.48,rgb('503526'));box(0,.20,.16,.28,.10,.20,rgb('df732d'));box(0,.80,0,.49,.13,.49,STONE);box(0,1.01,-.13,.23,.33,.23,rgb('5b5248'));break;}
 case'waterfilter':{m.shadow(x,z,.56,.52);for(const xx of [-.32,.32])for(const zz of [-.24,.24])box(xx,.24,zz,.09,.48,.09,WOOD);box(0,.49,0,.86,.10,.64,BOARD);m.rod([x-.22,y+.54,z],[x-.22,y+.88,z],.20,.20,WOOD,10);m.rod([x-.22,y+.88,z],[x-.22,y+.90,z],.18,.18,rgb('638d99'),10);m.rod([x+.23,y+.55,z],[x+.23,y+.72,z],.19,.17,rgb('a89a7b'),10);box(-.02,.68,.01,.31,.05,.06,IRON);break;}
 case'campfire':case'hearth':case'torch':case'oven':fireStructure(m,x,z,c);break;
 case'workshop':{m.shadow(x,z,.56,.55);for(const xx of [-.33,.33])for(const zz of [-.26,.26])box(xx,.25,zz,.085,.48,.085,WOOD);box(0,.52,0,.88,.11,.73,BOARD);box(0,.64,0,.29,.16,.21,rgb('454b4d'));box(0,.75,0,.43,.07,.20,IRON);break;}
 case'pen':{for(const off of [-.44,.44]){box(off,.27,0,.06,.09,.91,BOARD);box(0,.27,off,.91,.09,.06,BOARD);}for(const xx of [-.44,.44])for(const zz of [-.44,.44])box(xx,.22,zz,.08,.42,.08,WOOD);box(.19,.10,.18,.30,.15,.25,WOOD);break;}}
 if(c.roof){const cy=y+1.12;const a=[x-.54,cy,z-.54],b=[x+.54,cy,z-.54],d=[x-.54,cy,z+.54],e=[x+.54,cy,z+.54],f=[x,cy+.36,z-.54],g=[x,cy+.36,z+.54];m.quad(a,d,g,f,rgb('81633c'));m.quad(f,g,e,b,rgb('9d7845'));m.tri(a,f,b,WOOD);m.tri(d,e,g,WOOD);for(let i=0;i<6;i++)m.rod([x-.55,cy,z-.48+i*.19],[x,cy+.37,z-.48+i*.19],.018,.018,rgb('c09a5a'),4);}}
/** Render crop growth as individual stems rather than a flat icon. */
function crops(m,x,z,c){const y=height(x,z)+.07,hh=.05+c.progress*.39,col=c.progress>.85?GOLD:rgb('69953d');for(let i=0;i<12;i++){const xx=x-.32+(i%4)*.21,zz=z-.29+Math.floor(i/4)*.28;const h=hh*(.8+G.hash(i,x,z)*.4);m.rod([xx,y,zz],[xx+.023,y+h,zz],.012,.006,col,4);m.blob(xx+.023,y+h,zz,.028,.05,.028,col,5,2,i);}}
/** Construct all static world objects from authoritative cells. */
function scene(s){const m=new Mesh();for(const [k,c] of Object.entries(s.cells)){const [x,z]=k.split(',').map(Number);if(c.node)resource(m,x,z,c);if(c.structure||c.floor||c.roof||c.dug)structure(m,x,z,c);if(c.crop)crops(m,x,z,c.crop);}return m;}
/** Position and orient a visible tool. Geometry is different for all six tools. */
function toolMesh(m,x,y,z,id,angle){const pos=(a,b,c)=>[x+a*Math.cos(angle)+c*Math.sin(angle),y+b,z-a*Math.sin(angle)+c*Math.cos(angle)];const rod=(a,b,r,col)=>m.rod(pos(...a),pos(...b),r,r,col,6);if(id==='bucket'){m.rod(pos(0,-.17,0),pos(0,.02,0),.09,.115,BOARD,9);m.rod(pos(0,.015,0),pos(0,.025,0),.10,.10,rgb('64777e'),10);rod([-.09,.02,0],[0,.14,0],.01,IRON);rod([0,.14,0],[.09,.02,0],.01,IRON);return;}rod([0,-.29,0],[0,.40,0],.025,BOARD);if(id==='axe'){m.box(...pos(.09,.30,0),.22,.21,.067,IRON,angle);m.box(...pos(.17,.30,0),.055,.23,.035,rgb('bec7c6'),angle);}if(id==='pick'){rod([-.24,.26,0],[0,.39,0],.032,IRON);rod([0,.39,0],[.24,.26,0],.032,IRON);}if(id==='shovel'){m.box(...pos(0,-.34,0),.20,.22,.045,IRON,angle);rod([-.08,.44,0],[.08,.44,0],.025,WOOD);}if(id==='hoe'){m.box(...pos(.10,-.27,0),.22,.06,.11,IRON,angle);}if(id==='rake'){m.box(...pos(0,-.30,0),.28,.05,.04,IRON,angle);for(let i=-3;i<=3;i++)rod([i*.04,-.30,0],[i*.04,-.39,0],.01,IRON);}}
/** Articulated actor with walking animation, equipment and visible cargo. */
function human(m,a,angle,time,tool,player=false){const x=a.x,z=a.y,y=height(x,z)+(a.lift||0),moving=a.walking||a.path?.length>0,phase=moving?Math.sin(time*12)*.15:0;const coat=player?rgb('70583e'):a.name==='Mira'?rgb('8b694a'):rgb('687557'),skin=rgb('bf9472'),pants=rgb('49443a'),hair=rgb('382b23');const p=(xx,yy,zz)=>[x+xx*Math.cos(angle)+zz*Math.sin(angle),y+yy,z-xx*Math.sin(angle)+zz*Math.cos(angle)];const link=(a,b,r,c)=>m.rod(p(...a),p(...b),r,r*.87,c,7);m.shadow(x,z,.22,.18);for(const i of [-1,1]){link([i*.074,.40,0],[i*.085,.13,i*phase],.058,pants);m.box(...p(i*.085,.06,i*phase+.035),.13,.11,.19,rgb('45352b'),angle);}
 m.box(...p(0,.54,0),.28,.29,.18,coat,angle);m.box(...p(0,.415,0),.29,.06,.19,rgb('503721'),angle);m.blob(...p(0,.79,0),.105,.13,.10,skin,8,4,4);m.blob(...p(0,.85,-.016),.108,.073,.105,hair,8,3,8);for(const i of [-1,1]){const d=i===1&&tool?.length?.valueOf()?-.02:i*phase;link([i*.16,.63,0],[i*.205,.47,d],.045,coat);link([i*.205,.47,d],[i*.205,.32,d+.055],.037,skin);}if(player){m.box(...p(0,.59,-.14),.25,.25,.13,rgb('6e4b31'),angle);m.rod(p(-.11,.71,-.19),p(.11,.47,-.19),.018,.018,rgb('bc9b61'),5);}if(tool){const q=p(.25,.36,.06);toolMesh(m,...q,tool,angle);}if(a.carry)m.box(...p(0,.47,.21),.24,.17,.18,BOARD,angle);}
/** Animal and character mesh; aiming is rendered only by the screen-space HUD. */
function animated(s,local,tool,heading,time,target,hideLocal=false){const m=new Mesh();for(const a of [...Object.values(s.players),...Object.values(s.npcs)]){if(hideLocal&&a.id===local)continue;const next=a.path?.[0],swing=a.swing&&s.time<a.swing.end?a.swing:null,facing=next?Math.atan2(next.x-a.x,next.y-a.y):swing?Math.atan2(swing.x-a.x,swing.y-a.y):a.task?Math.atan2(a.task.x-a.x,a.task.y-a.y):a.id===local?heading:a.facing||0,held=swing?(swing.tool||'axe'):a.id===local?tool:({gather:'axe',section:'axe',mine:'pick',plant:'hoe',water:'bucket',harvest:'rake'})[a.task?.type]||(!a.npc?a.equipped:null);human(m,swing?{...a,swingPhase:G.clamp((s.time-swing.start)/(swing.end-swing.start),0,1)}:a,facing,time,held,a.id===local);}for(const a of Object.values(s.players)){if(a.escort){const next=a.path?.[0],angle=next?Math.atan2(next.x-a.x,next.y-a.y):a.id===local?heading:0,xx=G.clamp(a.x-Math.sin(angle)*.72,0,G.W-1),zz=G.clamp(a.y-Math.cos(angle)*.72,0,G.H-1);human(m,{x:xx,y:zz,name:a.escort.name,path:a.path,npc:true},angle,time,null);}}for(const [k,c] of Object.entries(s.cells)){const [x,z]=k.split(',').map(Number);if(c.wanderer)human(m,{x,y:z,name:c.wanderer.name||'Wędrowiec',path:[]},1,time,null);if(c.trainee)human(m,{x:x+.27,y:z+.18,name:c.trainee.name,path:[],npc:true},1,time,null);if(c.pen){for(let i=0;i<3;i++){const xx=x+Math.sin(time*.7+i*2)*.25,zz=z+Math.cos(time*.5+i*2)*.25,y=height(xx,zz);m.blob(xx,y+.15,zz,.11,.11,.14,rgb('d8c6a5'),7,3,i);m.blob(xx,y+.23,zz+.09,.07,.08,.07,rgb('e6d6ba'),6,3,i);m.blob(xx,y+.30,zz+.09,.025,.04,.025,rgb('b44035'),5,2,i);}}}return m;}
/** Link shader sources and report useful errors rather than silently failing. */
function program(gl,vert,frag){const make=(type,src)=>{const s=gl.createShader(type);gl.shaderSource(s,src);gl.compileShader(s);if(!gl.getShaderParameter(s,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(s));return s;};const p=gl.createProgram();gl.attachShader(p,make(gl.VERTEX_SHADER,vert));gl.attachShader(p,make(gl.FRAGMENT_SHADER,frag));gl.linkProgram(p);if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(p));return p;}
/** Perspective renderer with CPU-generated geometry and GPU lighting/fog. */
class View3D {
 constructor(canvas){this.canvas=canvas;const gl=this.gl=canvas.getContext('webgl',{antialias:true,alpha:true,preserveDrawingBuffer:true});if(!gl)throw Error('WebGL nie jest dostępny. Włącz akcelerację sprzętową przeglądarki.');this.p=program(gl,`attribute vec3 p,n,c;uniform vec3 eye,right,up,forward;uniform vec2 lens;varying vec3 color;varying float depth;varying vec3 world;void main(){vec3 d=p-eye;float z=dot(d,forward);gl_Position=vec4(dot(d,right)*lens.x,dot(d,up)*lens.y,z*1.003-.160,z);float sun=max(0.,dot(normalize(n),normalize(vec3(-.6,.88,.48))));color=c*(.60+.48*sun);depth=z;world=p;}`,`precision mediump float;varying vec3 color;varying float depth;varying vec3 world;uniform vec3 fog;uniform float light;void main(){float haze=1.-exp(-max(0.,depth-7.)*.035);vec3 col=color*light;gl_FragColor=vec4(mix(col,fog,min(.92,haze)),1.);}`);gl.useProgram(this.p);this.attrs=['p','n','c'].map(n=>gl.getAttribLocation(this.p,n));this.unis=Object.fromEntries(['eye','right','up','forward','lens','fog','light'].map(n=>[n,gl.getUniformLocation(this.p,n)]));this.buffers=[gl.createBuffer(),gl.createBuffer(),gl.createBuffer()];this.counts=[0,0,0];this.upload(0,landscape(),gl.STATIC_DRAW);gl.enable(gl.DEPTH_TEST);gl.disable(gl.CULL_FACE);this.yaw=0;this.pitch=.28;this.distance=3.45;this.lastScene=-999;}
 /** Upload a mesh once; buffers are reused throughout the game. */
 upload(i,m,usage){const gl=this.gl;gl.bindBuffer(gl.ARRAY_BUFFER,this.buffers[i]);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(m.a),usage);this.counts[i]=m.a.length/9;}
 /** Build an orthonormal camera basis from player position, orbit and pitch. */
 camera(a){const forward=[Math.sin(this.yaw),0,-Math.cos(this.yaw)],center=[a.x,height(a.x,a.y)+.65,a.y];const eye=V.add(V.sub(center,V.mul(forward,this.distance)),[0,1.10+this.distance*this.pitch,0]);const look=V.add(center,V.add(V.mul(forward,1.55),[0,.13,0]));const f=V.unit(V.sub(look,eye)),r=V.unit(V.cross(f,[0,1,0])),u=V.cross(r,f);const lens=1/Math.tan(54*Math.PI/360);this.cam={eye,forward:f,right:r,up:u,lens:[lens/(this.canvas.width/this.canvas.height),lens]};return this.cam;}
 /** Render static terrain, mutable constructions and animated actors. */
 draw(s,id,tool,heading,t,target){const gl=this.gl,cv=this.canvas;const dpr=Math.min(devicePixelRatio||1,1.5),w=Math.max(1,Math.round(cv.clientWidth*dpr)),h=Math.max(1,Math.round(cv.clientHeight*dpr));if(cv.width!==w||cv.height!==h){cv.width=w;cv.height=h;}const a=s.players[id];if(!a)return;this.camera(a);if(t-this.lastScene>.7||this.dirty){this.upload(1,scene(s),gl.DYNAMIC_DRAW);this.lastScene=t;this.dirty=false;}this.upload(2,animated(s,id,tool,heading,t,target),gl.DYNAMIC_DRAW);gl.viewport(0,0,w,h);gl.clearColor(0,0,0,0);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);for(const k of ['eye','forward','right','up'])gl.uniform3fv(this.unis[k],this.cam[k]);gl.uniform2fv(this.unis.lens,this.cam.lens);const wet=s.weather==='rain'||s.weather==='cloud';gl.uniform3fv(this.unis.fog,wet?[.55,.61,.59]:[.70,.73,.65]);gl.uniform1f(this.unis.light,wet?.83:1.06);for(let i=0;i<3;i++){gl.bindBuffer(gl.ARRAY_BUFFER,this.buffers[i]);this.attrs.forEach((v,j)=>{gl.enableVertexAttribArray(v);gl.vertexAttribPointer(v,3,gl.FLOAT,false,36,j*12);});gl.drawArrays(gl.TRIANGLES,0,this.counts[i]);}}
 /** Project a world point onto the canvas in CSS pixels. */
 project(p){if(!this.cam)return null;const c=this.cam,d=V.sub(p,c.eye),z=V.dot(d,c.forward);if(z<.1)return null;return{x:(.5+.5*V.dot(d,c.right)*c.lens[0]/z)*this.canvas.clientWidth,y:(.5-.5*V.dot(d,c.up)*c.lens[1]/z)*this.canvas.clientHeight,z};}
 /** Ray march through actual world geometry; build mode deliberately targets the terrain. */
 pick(px,py,s,ground=false){if(!this.cam)return null;const c=this.cam,nx=px/this.canvas.clientWidth*2-1,ny=1-py/this.canvas.clientHeight*2;const ray=V.unit(V.add(c.forward,V.add(V.mul(c.right,nx/c.lens[0]),V.mul(c.up,ny/c.lens[1]))));const forestry=ground?[]:forestryPickTargets(s),rocks=ground?[]:rockPickTargets(s);for(let t=.25;t<50;t+=.065){const p=V.add(c.eye,V.mul(ray,t)),x=Math.round(p[0]),y=Math.round(p[2]);if(!ground){const hit=forestryPick(p,forestry,s)||rockPick(p,rocks);if(hit)return hit;}if(!G.inside(x,y))continue;const cell=G.cell(s,x,y),dy=p[1]-height(p[0],p[2]),d=Math.hypot(p[0]-x,p[2]-y);if(!ground&&d<.48&&dy>.02){const top=cell.site?(['gate','return','cave'].includes(cell.site.type)?1.5:.32):cell.node?.amount?(cell.node.type==='tree'?(G.treeStage(cell.node)==='standing'?G.treeLength(x,y)+.35:0):cell.node.type==='rock'?.65:.55):cell.roof?1.55:cell.structure?({field:.4,well:1.2,storage:.6,woodtable:.78,stonetable:.78,furnace:1.2,waterfilter:.95,workshop:.8,pen:.5,bed:.4}[cell.structure]||1.05):cell.wanderer?.95:0;if(dy<top)return{x,y};}if(dy<=.035)return{x,y};}return null;}
}

/** A portable software 3D renderer for browsers without WebGL. It uses the same
 * world meshes, perspective, near clipping, lighting and picking as the GPU path. */
class SoftwareView {
 constructor(canvas){this.canvas=canvas;this.ctx=canvas.getContext('2d',{alpha:true});if(!this.ctx)throw Error('Brak obsługi Canvas 2D.');this.gl=null;this.yaw=0;this.pitch=.28;this.distance=3.45;this.lastScene=-999;this.lastDraw=-999;this.terrain=landscape();this.model=null;this.backend='Canvas 3D';}
 /** Render the same real triangles with depth sorting, clipping and Lambert lighting. */
 draw(s,id,tool,heading,t,target){const cv=this.canvas,w=Math.max(1,Math.round(cv.clientWidth)),h=Math.max(1,Math.round(cv.clientHeight));if(cv.width!==w||cv.height!==h){cv.width=w;cv.height=h;this.lastDraw=-999;}const a=s.players[id];if(!a)return;if(t-this.lastDraw<.085&&!this.dirty)return;this.lastDraw=t;this.camera(a);if(!this.model||t-this.lastScene>.7||this.dirty){this.model=scene(s);this.lastScene=t;this.dirty=false;}const c=this.cam,ctx=this.ctx,triangles=[],wet=s.weather==='rain'||s.weather==='cloud',fog=wet?[.55,.61,.59]:[.70,.73,.65],light=wet?.83:1.06,sun=V.unit([-.6,.88,.48]),sx=w*.5,sy=h*.5,lx=sx*c.lens[0],ly=sy*c.lens[1];
  /** Convert one mesh vertex from world to eye space. */
  const eye=(arr,i)=>{const dx=arr[i]-c.eye[0],dy=arr[i+1]-c.eye[1],dz=arr[i+2]-c.eye[2];return [dx*c.right[0]+dy*c.right[1]+dz*c.right[2],dx*c.up[0]+dy*c.up[1]+dz*c.up[2],dx*c.forward[0]+dy*c.forward[1]+dz*c.forward[2]];};
  /** Clip a polygon against the near plane before perspective division. */
  const clip=pts=>{const out=[];for(let i=0;i<pts.length;i++){const a=pts[i],b=pts[(i+1)%pts.length],ia=a[2]>=.09,ib=b[2]>=.09;if(ia)out.push(a);if(ia!==ib){const f=(.09-a[2])/(b[2]-a[2]);out.push([a[0]+f*(b[0]-a[0]),a[1]+f*(b[1]-a[1]),.09]);}}return out;};
  /** Collect visible triangles with precomputed flat shading and fog. */
  const collect=mesh=>{const m=mesh.a;for(let i=0;i<m.length;i+=27){let p=eye(m,i),q=eye(m,i+9),r=eye(m,i+18);if(p[2]<.09&&q[2]<.09&&r[2]<.09)continue;const depth=(p[2]+q[2]+r[2])/3;if(depth>80)continue;let pts=p[2]<.09||q[2]<.09||r[2]<.09?clip([p,q,r]):[p,q,r];if(pts.length<3)continue;pts=pts.map(v=>[sx+v[0]*lx/v[2],sy-v[1]*ly/v[2]]);if(pts.every(v=>v[0]<0)||pts.every(v=>v[0]>w)||pts.every(v=>v[1]<0)||pts.every(v=>v[1]>h))continue;const area=Math.abs((pts[1][0]-pts[0][0])*(pts[2][1]-pts[0][1])-(pts[1][1]-pts[0][1])*(pts[2][0]-pts[0][0]));if(area<.09)continue;const lambert=(.60+.48*Math.max(0,m[i+3]*sun[0]+m[i+4]*sun[1]+m[i+5]*sun[2]))*light,haze=Math.min(.92,1-Math.exp(-Math.max(0,depth-7)*.035));const col=[0,1,2].map(k=>Math.round(G.clamp(m[i+6+k]*lambert*(1-haze)+fog[k]*haze,0,1)*255));triangles.push({pts,depth,color:`rgb(${col.join(',')})`});}};
  collect(this.terrain);collect(this.model);collect(animated(s,id,tool,heading,t,target));triangles.sort((a,b)=>b.depth-a.depth);ctx.clearRect(0,0,w,h);ctx.lineWidth=.5;ctx.lineJoin='round';for(const tri of triangles){ctx.fillStyle=ctx.strokeStyle=tri.color;ctx.beginPath();ctx.moveTo(...tri.pts[0]);for(let i=1;i<tri.pts.length;i++)ctx.lineTo(...tri.pts[i]);ctx.closePath();ctx.fill();ctx.stroke();}this.visibleTriangles=triangles.length;
 }
 /** Reuse the identical camera, projection and ray-marching interaction logic. */
 camera(a){return View3D.prototype.camera.call(this,a);}
 project(p){return View3D.prototype.project.call(this,p);}
 pick(px,py,s,ground=false){return View3D.prototype.pick.call(this,px,py,s,ground);}
}
/** Prefer GPU acceleration, falling back to CPU rendering when unavailable. */
function createView(canvas){try{const v=new View3D(canvas);v.backend='WebGL';return v;}catch(e){if(canvas.getContext('webgl'))throw e;return new SoftwareView(canvas);}}
