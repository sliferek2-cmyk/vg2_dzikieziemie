/* Unit and integration checks for the imported CC0 mesh pipeline. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm'),fs=require('node:fs'),path=require('node:path');
/** Load real vendored Three.js, packed models and the actual simulation. */
function context(){
 const ctx=vm.createContext({Game:require('./engine.js'),console,atob,TextDecoder,TextEncoder,setTimeout,clearTimeout});
 for(const name of ['vendor/three.js','vendor/tree-pine.js','vendor/tree-broadleaf.js','vendor/tree-palm.js','tree_models.js','renderer.js','visuals.js','native_renderer.js']){
  vm.runInContext(fs.readFileSync(path.join(__dirname,name),'utf8'),ctx,{filename:name});
 }
 return ctx;
}
const ctx=context();
/** Evaluate tests against the same source embedded in the HTML. */
function run(source){return JSON.parse(JSON.stringify(vm.runInContext(source,ctx)));}
test('three original assets contain complete indexed positions, normals, UVs and embedded maps',()=>{
 const v=run(`TreeModels.assets.map(a=>({name:a.name,parts:a.parts.map(p=>{const g=TreeModels.geometry(GluszaThree,p);return [g.attributes.position.count,g.index.count/3,g.attributes.uv.count,g.attributes.normal.count];}),min:a.radius>0&&a.rootRadius>0,maps:a.leaf.startsWith('data:image/png;base64,')&&a.bark.startsWith('data:image/jpeg;base64,'),sources:a.sources.every(s=>/^[a-f0-9]{40}$/.test(s.sha))}))`);
 assert.deepEqual(v.map(a=>a.name),['Pine_4','CommonTree_5','PalmTree_1']);
 assert.deepEqual(v.map(a=>a.parts.map(p=>p[1])),[[2160,1210],[1882,1300],[184,288]]);
 assert.ok(v.every(a=>a.min&&a.maps&&a.sources&&a.parts.every(p=>p[0]===p[2]&&p[0]===p[3])));
});
test('all imported model heights start at the cut origin and end at one',()=>{
 const v=run(`TreeModels.assets.map(a=>{let lo=Infinity,hi=-Infinity;for(const p of a.parts){const data=TreeModels.unpack(p.position,'float');for(let i=1;i<data.length;i+=3){lo=Math.min(lo,data[i]);hi=Math.max(hi,data[i]);}}return [lo,hi];})`);
 assert.ok(v.every(([a,b])=>Math.abs(a)<1e-6&&Math.abs(b-1)<1e-6));
});
test('biomes select deterministic distinct assets and preserve the original length',()=>{
 const v=run(`(()=>{const s=G.createWorld({demo:true}),counts={};for(const [k,c] of Object.entries(s.cells)){if(c.node?.type!=='tree')continue;const [x,z]=k.split(',').map(Number),a=TreeModels.assetFor(x,z),d=TreeModels.dimensions(a,G.treeLength(x,z));if(a!==TreeModels.assetFor(x,z)||d.length!==G.treeLength(x,z)||a.radius*d.horizontal>.680001||d.rootRadius<.035)return false;counts[a.key]=(counts[a.key]||0)+1;}return counts;})()`);
 assert.ok(v.pine>0&&v.broadleaf>0&&v.palm>0);
});
test('full mesh is present only for standing falling or unsectioned fallen trees',()=>{
 assert.deepEqual(run(`['standing','falling','fallen','debris','stump'].map(stage=>TreeModels.fullTree({type:'tree',stage,amount:G.TREE.cuts}))`),[true,true,true,false,false]);
 assert.equal(run(`TreeModels.fullTree({type:'tree',stage:'fallen',amount:G.TREE.cuts-1})`),false);
});
test('real Three.js transform follows authoritative pivot and axis during fall',()=>{
 const v=run(`(()=>{const s=G.createWorld({demo:true}),p=G.join(s,'local'),c=G.cell(s,13,14),a=TreeModels.assetFor(13,14),T=GluszaThree,d=new T.Object3D(),h=new T.Object3D(),len=G.treeLength(13,14),verify=()=>{const m=TreeModels.transform(T,d,h,a,13,14,c.node),pose=G.treePose(13,14,c.node),base=new T.Vector3(0,0,0).applyMatrix4(m),top=new T.Vector3(0,1,0).applyMatrix4(m);return Math.max(base.distanceTo(new T.Vector3(...pose.base)),top.distanceTo(new T.Vector3(...pose.base).addScaledVector(new T.Vector3(...pose.axis),len)));};const standing=verify();G.beginTreeFall(s,p,13,14,c.node);let err=standing;for(let i=0;i<25;i++){G.tick(s,.1);err=Math.max(err,verify());}return [err,G.treeStage(c.node)];})()`);
 assert.ok(v[0]<1e-7,JSON.stringify(v));
});
test('native path keeps the complete tree; imported path suppresses only duplicate geometry',()=>{
 const v=run(`(()=>{const s=G.createWorld({demo:true}),p=G.join(s,'local'),c=G.cell(s,13,14),m=new NativeMesh(),e=new NativeMesh(),r=TreeModels.dimensions(TreeModels.assetFor(13,14),G.treeLength(13,14)).rootRadius;nativeCell(m,13,14,c);nativeCell(e,13,14,c,r);const standing=m.tags.length>e.tags.length&&m.tags.includes(3)&&!e.tags.includes(3);G.beginTreeFall(s,p,13,14,c.node);const before=JSON.stringify(s),a=nativeActors(s,'local',null,0,0),b=nativeActors(s,'local',null,0,0,null,null,'third',true);return [standing,a.tags.length>b.tags.length,before===JSON.stringify(s),e.a.every(Number.isFinite)];})()`);
 assert.deepEqual(v,[true,true,true,true]);
});

test('each authored trunk is split into matching contours with no cap in the live bark mesh',()=>{
 const v=run(`TreeModels.assets.map(asset=>{
  const T=GluszaThree,s=TreeModels.sections(T,asset),a=s.root.attributes.position.array,b=s.upper.attributes.position.array;
  const edge=g=>{const p=g.attributes.position.array,uv=g.attributes.uv.array,result=new Map();
   for(let i=0;i<p.length;i+=3)if(Math.abs(p[i+1])<1e-6){
    const key=[p[i],p[i+2]].map(n=>Math.round(n*1e5)).join(',');
    result.set(key,[uv[i/3*2],uv[i/3*2+1]]);
   }return result;
  };
  const lower=edge(s.root),upper=edge(s.upper),same=lower.size===upper.size&&[...lower.keys()].every(k=>upper.has(k)&&Math.hypot(...lower.get(k).map((u,i)=>u-upper.get(k)[i]))<1e-5);
  const clip=TreeModels.clipTriangle([[0,0,0,1,0,0,0,0],[1,.12,0,1,0,0,1,0],[0,.12,1,1,0,0,0,1]],true);
  const cap=s.cap.attributes.position.array;
  return {name:asset.name,lower:lower.size,upper:upper.size,same,rootY:a.filter((_,i)=>i%3===1).every(y=>y<=1e-6),
   upperY:b.filter((_,i)=>i%3===1).every(y=>y>=-1e-6),clip:clip.length,cut:TreeModels.intersection([0,0,0],[1,.12,0]),cap:cap.filter((_,i)=>i%3===1).every(y=>y===0),capTriangles:cap.length/9};
 })`);
 assert.ok(v.every(a=>a.same&&a.lower>=16&&a.rootY&&a.upperY&&a.clip===4&&a.cut[1]===.06&&a.cap&&a.capTriangles>0),JSON.stringify(v));
});
test('lower trunk follows the terrain at the identical standing cut pivot',()=>{
 const v=run(`(()=>{const T=GluszaThree,d=new T.Object3D(),h=new T.Object3D(),s=G.createWorld({demo:true});let maxError=0,minDepth=Infinity;
 for(const [k,c] of Object.entries(s.cells)){if(G.treeStage(c.node)!=='standing')continue;
  const [x,z]=k.split(',').map(Number),a=TreeModels.assetFor(x,z),m=TreeModels.rootTransform(T,d,a,x,z).clone(),upper=TreeModels.transform(T,d,h,a,x,z,c.node);
  const a0=new T.Vector3(.025,0,-.013).applyMatrix4(m),b0=new T.Vector3(.025,0,-.013).applyMatrix4(upper);
  maxError=Math.max(maxError,a0.distanceTo(b0));minDepth=Math.min(minDepth,G.terrainHeight(x,z)-new T.Vector3(0,-1,0).applyMatrix4(m).y);
 }
 return [maxError,minDepth,TreeModels.hasRoot({node:{type:'tree',stage:'standing',amount:3}}),TreeModels.hasRoot({node:{type:'tree',stage:'stump',amount:0},floor:true}),TreeModels.hasRoot({node:{type:'tree',stage:'stump',amount:0}})];})()`);
 assert.ok(v[0]<1e-7&&v[1]>.04);assert.deepEqual(v.slice(2),[true,false,true]);
});
test('the imported renderer does not emit a duplicate native stump for any standing or cut stage',()=>{
 const v=run(`(()=>{const stages=['standing','falling','fallen','debris','stump'],r=.12;return stages.map(stage=>{
  const m=new NativeMesh();nativeForestryCell(m,13,14,{node:{type:'tree',stage,amount:stage==='standing'?G.TREE.hits:stage==='fallen'?G.TREE.cuts:0,dir:[1,0],loot:{}}},r);return m.tags.length;
 });})()`);
 assert.deepEqual(v,[0,0,0,0,0]);
});
test('rounded stone surfaces have shared outward unit normals, broad shoulders and deterministic variation',()=>{
 const v=run(`(()=>{const a=new NativeMesh(),b=new NativeMesh(),c=new NativeMesh();stoneShard(a,0,0,0,.42,.39,.39,21);stoneShard(b,0,0,0,.42,.39,.39,21);stoneShard(c,0,0,0,.42,.39,.39,22);
 let error=0,degenerate=0,outward=true,shoulders=0;const top=new Set();
 for(let i=0;i<a.a.length;i+=9){const p=a.a.slice(i,i+3),n=a.a.slice(i+3,i+6);error=Math.max(error,Math.abs(Math.hypot(...n)-1));outward&&=V.dot(p,n)>0;if(p[1]>.23)top.add(p.join(','));}
 for(let i=0;i<a.a.length;i+=27)if(Math.hypot(...V.cross(V.sub(a.a.slice(i+9,i+12),a.a.slice(i,i+3)),V.sub(a.a.slice(i+18,i+21),a.a.slice(i,i+3))))<1e-10)degenerate++;
 return [a.tags.length,top.size,error,degenerate,outward,a.a.every((v,i)=>v===b.a[i]),a.a.some((v,i)=>v!==c.a[i]),a.tags.every(t=>t===5)];})()`);
 assert.ok(v[0]>=100&&v[1]>10&&v[2]<1e-8&&v[3]===0&&v.slice(4).every(Boolean),JSON.stringify(v));
});
test('shrub leaves are folded and pointed; harvesting shrinks and removes the shrub',()=>{
 const v=run(`(()=>{const leaf=new NativeMesh();leaf.material=MATERIAL.shrub;shrubLeaf(leaf,[0,0,0],[.1,.025,.02],.035,[.3,.5,.2]);
 const a=new NativeMesh(),b=new NativeMesh(),c=new NativeMesh();nativeBush(a,20,16,{amount:2});nativeBush(b,20,16,{amount:1});nativeBush(c,20,16,{amount:0});
 const top=m=>Math.max(...m.a.filter((_,i)=>i%9===1)),radius=m=>Math.max(...m.a.filter((_,i)=>i%9===0).map(x=>Math.abs(x-20)));
 return [leaf.tags.length,leaf.a.every(Number.isFinite),a.tags.filter(t=>t===11).length,a.tags.includes(4),a.a.every(Number.isFinite),top(a)>top(b),radius(a)>radius(b),c.tags.length,cellVisualKey({node:{type:'bush',amount:1}})!==cellVisualKey({node:{type:'bush',amount:2}})];})()`);
 assert.ok(v[0]===4&&v[1]&&v[2]>=600&&v[3]&&v[4]&&v[5]&&v[6]&&v[7]===0&&v[8],JSON.stringify(v));
});
