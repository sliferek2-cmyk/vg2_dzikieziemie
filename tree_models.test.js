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
