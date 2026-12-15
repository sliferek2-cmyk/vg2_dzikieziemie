/* Geometry and simulation integration tests for organic native graphics. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm'),fs=require('node:fs'),path=require('node:path');
/** Load exactly the renderer scripts used in the offline HTML. */
function context(){
 const ctx=vm.createContext({Game:require('./engine.js'),console});
 for(const name of ['renderer.js','visuals.js','native_renderer.js'])vm.runInContext(fs.readFileSync(path.join(__dirname,name),'utf8'),ctx,{filename:name});
 return ctx;
}
const ctx=context();
/** Evaluate a geometry assertion inside the common CPU/GPU namespace. */
function run(source){return JSON.parse(JSON.stringify(vm.runInContext(source,ctx)));}
test('ground palette is deterministic and continuous across integer biome boundaries',()=>{
 const v=run(`(()=>{let jump=0;for(let z=0;z<G.H;z++)for(let x=1;x<G.W;x++){const a=nativeGround(x-1e-5,z),b=nativeGround(x+1e-5,z);jump=Math.max(jump,Math.hypot(...V.sub(a,b)));}return {jump,stable:JSON.stringify(nativeGround(9.7,4.2))===JSON.stringify(nativeGround(9.7,4.2)),distinct:Math.hypot(...V.sub(nativeGround(2,3),nativeGround(29,3)))>.12};})()`);
 assert.ok(v.jump<.001&&v.stable&&v.distinct);
});
test('lake clips crossing triangles identically in both edge directions',()=>{
 const v=run(`(()=>{const a=[7,-.16,20],b=[11,-.16,20],c=[7,-.16,21],p=nativeWaterPolygon([a,b,c]),q=nativeWaterPolygon([c,b,a]);const key=ps=>ps.map(v=>v.join(',')).sort().join('|');return [p.length,key(p)===key(q),nativeWaterPolygon([[0,0,0],[1,0,0],[1,0,1]]).length,p.every(v=>v[1]===-.16)];})()`);
 assert.deepEqual(v,[4,true,0,true]);
});
test('rounded lake stays inside the continuous footprint and approximates its area',()=>{
 const v=run(`(()=>{const m=new NativeMesh();nativeLake(m);let area=0,edge=0,outer=0;for(let i=0;i<m.a.length;i+=9){const x=m.a[i],z=m.a[i+2];outer=Math.max(outer,(x-7)**2/12+(z-20)**2/7);if(Math.abs(x*2-Math.round(x*2))>1e-4||Math.abs(z*2-Math.round(z*2))>1e-4)edge++;}for(let i=0;i<m.a.length;i+=27)area+=Math.hypot(...V.cross(V.sub(m.a.slice(i+9,i+12),m.a.slice(i,i+3)),V.sub(m.a.slice(i+18,i+21),m.a.slice(i,i+3))))/2;return {area,edge,outer,material:m.tags.every(t=>t===MATERIAL.water)};})()`);
 assert.ok(v.material&&v.edge>30&&v.outer<1.001&&Math.abs(v.area-Math.PI*Math.sqrt(84))<.5);
});
test('curved grass blade has a tapered silhouette and material normals',()=>{
 const v=run(`(()=>{const m=new NativeMesh();m.material=MATERIAL.grass;nativeGrassBlade(m,[0,0,0],.2,0,.02,[.4,.6,.2]);const p=m.a.filter((_,i)=>i%9===1);return {tri:m.tags.length,tip:p.includes(.2),lean:m.a.some((x,i)=>i%9===0&&x>.1),tags:m.tags.every(t=>t===8)};})()`);
 assert.deepEqual(v,{tri:3,tip:true,lean:true,tags:true});
});
test('tapered tube shares adjacent rings and uses outward unit normals',()=>{
 const v=run(`(()=>{const m=new NativeMesh();m.material=4;treeTube(m,[[0,0,0],[0,.5,0],[.04,1,0]],[.12,.08,.02],[.4,.3,.2],19,8);let error=0,outward=true;for(let i=0;i<32*27;i+=9){const p=m.a.slice(i,i+3),n=m.a.slice(i+3,i+6);error=Math.max(error,Math.abs(Math.hypot(...n)-1));const center=p[1]<.5?0:.04*(p[1]-.5)/.5;outward&&=V.dot([p[0]-center,0,p[2]],n)>0;}return {tri:m.tags.length,error,outward,finite:m.a.every(Number.isFinite),same:m.a.slice(18,21).every((x,i)=>x===m.a[36+i])};})()`);
 assert.equal(v.tri,48);assert.ok(v.error<1e-8&&v.outward&&v.finite&&v.same);
});
test('trunk layout uses authoritative cut origin and length, with deterministic variation',()=>{
 const v=run(`(()=>{const a=treeLayout(13,14,27),b=treeLayout(13,14,27),c=treeLayout(13,14,28),pose=G.treePose(13,14,{type:'tree',amount:G.TREE.hits});return {same:JSON.stringify(a)===JSON.stringify(b),different:JSON.stringify(a.points)!==JSON.stringify(c.points),base:a.base,pose:pose.base,len:a.h,last:treeAxisPoint(a,1),first:treeAxisPoint(a,-1),clamped:treeAxisPoint(a,2),taper:a.radii.every((r,i)=>i===0||r<a.radii[i-1])};})()`);
 assert.ok(v.same&&v.different&&v.taper);assert.deepEqual(v.base,v.pose);assert.deepEqual(v.first,v.base);assert.deepEqual(v.last,v.clamped);assert.ok(Math.abs(v.last[1]-v.base[1]-v.len)<1e-8);
});
test('root flare extends into local terrain but never above its cut plane',()=>{
 const v=run(`(()=>{const l=treeLayout(13,14,27),m=new NativeMesh();treeBase(m,l,rgb('715038'));let root=false,max=-Infinity;for(let i=0;i<m.a.length;i+=9){const [x,y,z]=m.a.slice(i,i+3);max=Math.max(max,y);if(Math.hypot(x-13,z-14)>.16&&y<=height(x,z)+.02)root=true;}return {root,max,cut:l.base[1],tags:m.tags.every(t=>t===4)};})()`);
 assert.ok(v.root&&v.tags&&v.max<v.cut+.04);
});
test('pointed leaves and needle sprays have nondegenerate triangles, not square cards',()=>{
 const v=run(`(()=>{const a=new NativeMesh(),b=new NativeMesh();a.material=3;treeLeaf(a,[0,0,0],[.2,.03,.01],.04,[.4,.6,.2]);treeSpray(b,[0,0,0],[.4,-.05,.02],.10,7,[.3,.5,.2]);const valid=m=>{for(let i=0;i<m.a.length;i+=27)if(Math.hypot(...V.cross(V.sub(m.a.slice(i+9,i+12),m.a.slice(i,i+3)),V.sub(m.a.slice(i+18,i+21),m.a.slice(i,i+3))))<1e-10)return false;return true;};return [a.tags.length,b.tags.length,valid(a),valid(b),b.tags.every(t=>t===3)];})()`);
 assert.deepEqual(v,[4,20,true,true,true]);
});
test('conifer whorl is a closed scalloped volume; broadleaf clump has pointed leaf details',()=>{
 const v=run(`(()=>{const l=treeLayout(18,9,27),a=new NativeMesh(),b=new NativeMesh();treeConiferTier(a,l,.43,.45,9,[.3,.5,.2]);treeLeafClump(b,[0,0,0],.25,.18,.22,13,[.3,.5,.2]);const edges=new Map();for(let i=0;i<a.a.length;i+=27){const p=[0,9,18].map(j=>a.a.slice(i+j,i+j+3).join(','));for(let j=0;j<3;j++){const k=[p[j],p[(j+1)%3]].sort().join('|');edges.set(k,(edges.get(k)||0)+1);}}return [a.tags.length,[...edges.values()].every(n=>n===2),b.tags.length,b.tags.every(t=>t===3),a.a.every(Number.isFinite)&&b.a.every(Number.isFinite)];})()`);
 assert.deepEqual(v,[56,true,56,true,true]);
});
test('three species use distinct crown construction with both wood and leaf materials',()=>{
 const v=run(`(()=>{const l=treeLayout(18,9,27),a=new NativeMesh(),b=new NativeMesh(),c=new NativeMesh(),wood=rgb('715038'),green=rgb('4b7138');treeConifer(a,l,wood,green);treeBroadleaf(b,l,wood,green);treePalm(c,l,green);return [a.tags.includes(4)&&a.tags.includes(3),b.tags.includes(4)&&b.tags.includes(3),c.tags.every(t=>t===3),new Set([a.tags.length,b.tags.length,c.tags.length]).size===3,[a,b,c].every(m=>m.a.every(Number.isFinite))];})()`);
 assert.deepEqual(v,[true,true,true,true,true]);
});
test('cut end bands cover exactly one disc and have no coplanar overlap',()=>{
 const v=run(`(()=>{const m=new NativeMesh(),r=.112;cutEnd(m,[0,0,0],[0,1,0],r);let area=0;const colors=new Set();for(let i=0;i<m.a.length;i+=27){area+=Math.hypot(...V.cross(V.sub(m.a.slice(i+9,i+12),m.a.slice(i,i+3)),V.sub(m.a.slice(i+18,i+21),m.a.slice(i,i+3))))/2;colors.add(m.a.slice(i+6,i+9).join(','));}return [area,6*r*r*Math.sin(TAU/12),colors.size,m.tags.every(t=>t===6)];})()`);
 assert.ok(Math.abs(v[0]-v[1])<1e-8);assert.equal(v[2],6);assert.ok(v[3]);
});
test('all generated trees have finite unit normals, realistic crown bounds and bounded geometry',()=>{
 const v=run(`(()=>{const s=G.createWorld(),count={forest:0,jungle:0,desert:0};let triangles=0,maxRadius=0,maxHeight=0,normal=0,degenerate=0;for(const [key,c] of Object.entries(s.cells)){if(c.node?.type!=='tree')continue;const [x,z]=key.split(',').map(Number),b=G.biome(x,z),m=new NativeMesh(),l=treeLayout(x,z,x+z);nativeTree(m,x,z,b,x+z,false);count[b]++;triangles+=m.tags.length;if(m.a.length!==27*m.tags.length||!m.a.every(Number.isFinite))return {invalid:true};for(let i=0;i<m.a.length;i+=9){maxRadius=Math.max(maxRadius,Math.hypot(m.a[i]-x,m.a[i+2]-z));maxHeight=Math.max(maxHeight,m.a[i+1]-l.base[1]-l.h);normal=Math.max(normal,Math.abs(Math.hypot(...m.a.slice(i+3,i+6))-1));}for(let i=0;i<m.a.length;i+=27)if(Math.hypot(...V.cross(V.sub(m.a.slice(i+9,i+12),m.a.slice(i,i+3)),V.sub(m.a.slice(i+18,i+21),m.a.slice(i,i+3))))<1e-10)degenerate++;}return {count,triangles,maxRadius,maxHeight,normal,degenerate};})()`);
 assert.deepEqual(v.count,{forest:62,jungle:60,desert:11});assert.ok(v.triangles<190000&&v.maxRadius<.68&&v.maxHeight<.26&&v.normal<1e-8&&v.degenerate===0,JSON.stringify(v));
});
test('E2E: standing, detached, falling and stump share their original cut geometry',()=>{
 const v=run(`(()=>{const s=G.createWorld(),p=G.join(s,'local'),x=13,z=14,c=G.cell(s,x,z),l=treeLayout(x,z,x+z),b=G.biome(x,z);s.npcs={};p.x=14;p.y=14;const stand=new NativeMesh(),detach=new NativeMesh(),roots=new NativeMesh(),cap=new NativeMesh(),stump=new NativeMesh();nativeTree(stand,x,z,b,x+z);nativeTree(detach,x,z,b,x+z,false);treeBase(roots,l,rgb('715038'));cutEnd(cap,l.base,[0,-1,0],l.radii[0]);nativeStump(stump,x,z);const common=detach.a.length-cap.a.length,above=stand.a.slice(0,common).every((q,i)=>q===detach.a[i]),below=stand.a.slice(common).every((q,i)=>q===roots.a[i]&&q===stump.a[i]);G.beginTreeFall(s,p,x,z,c.node);const before=JSON.stringify(s),a=new NativeMesh();nativeFallingTree(a,x,z,c.node);const unchanged=before===JSON.stringify(s);let n=0;while(G.treeStage(c.node)==='falling'&&n++<100)G.tick(s,.1);const after=new NativeMesh();nativeFallingTree(after,x,z,c.node);const pose=G.treePose(x,z,c.node),first=detach.a.slice(0,3),local=V.sub(first,l.base),along=local[0]*pose.dir[0]+local[2]*pose.dir[1],delta=along*(Math.cos(pose.angle)-1)+local[1]*Math.sin(pose.angle),expected=V.add(pose.base,[local[0]+pose.dir[0]*delta,local[1]*Math.cos(pose.angle)-along*Math.sin(pose.angle),local[2]+pose.dir[1]*delta]);return [above,below,unchanged,G.treeStage(c.node)==='fallen',a.tags.length===after.tags.length&&a.tags.length===detach.tags.length,Math.hypot(...V.sub(after.a.slice(0,3),expected))<1e-8,a.a.some((q,i)=>q!==after.a[i]),after.a.every(Number.isFinite)];})()`);
 assert.deepEqual(v,[true,true,true,true,true,true,true,true]);
});
test('terrain and native GPU interleaving preserve material data with a geometry budget',()=>{
 const v=run(`(()=>{const m=nativeLandscape(),c=compileNative(m),g=gpuVertices(c);return {tri:c.tags.length,valid:c.a.every(Number.isFinite),terrain:c.tags.includes(1),water:c.tags.includes(2),grass:c.tags.includes(8),stone:c.tags.includes(5),gpu:g.length===c.tags.length*30&&g[9]===c.tags[0]};})()`);
 assert.ok(v.tri<28000&&v.valid&&v.terrain&&v.water&&v.grass&&v.stone&&v.gpu);
});
