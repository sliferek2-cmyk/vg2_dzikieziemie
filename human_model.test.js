/* Test the actual shared renderer, not a simplified replacement or image. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm'),fs=require('node:fs'),path=require('node:path');
const ctx=vm.createContext({Game:require('./engine.js'),console});
for(const f of ['renderer.js','visuals.js','native_renderer.js'])vm.runInContext(fs.readFileSync(path.join(__dirname,f),'utf8'),ctx,{filename:f});
/** Evaluate the same functions embedded in the portable game. */
function run(source){return JSON.parse(JSON.stringify(vm.runInContext(source,ctx)));}
test('body presets change shoulder, waist, hip and depth independently; invalid input is neutral',()=>{
 const b=run('Array.from({length:5},(_,i)=>humanBuild(i))');
 assert(b[1].shoulder<b[0].shoulder&&b[2].shoulder>b[0].shoulder&&b[3].waist>b[0].waist);
 assert.deepEqual(b[4],b[0]);
});
test('bounded cubic cross sections interpolate their knots without overshooting',()=>{
 const a=run('Array.from({length:21},(_,i)=>humanProfile([[0,1,3],[1,2,2],[2,1,4]],i/10))');
 assert.deepEqual(a[0],[1,3]);assert.deepEqual(a[10],[2,2]);assert.deepEqual(a[20],[1,4]);
 assert(a.every(([x,y])=>x>=1&&x<=2&&y>=2&&y<=4));
});
test('loft produces smooth outward unit normals, material IDs and matching vertex data',()=>{
 const r=run('(()=>{const m=new NativeMesh();m.material=9;humanLoft(m,[[0,0,0,.1,.2],[1,0,0,.1,.2]],rgb("aabbcc"),20,8);return {tri:m.tags.length,finite:m.a.every(Number.isFinite),match:m.a.length===m.tags.length*27,unit:m.a.filter((_,i)=>i%9===3).every((_,j)=>Math.abs(Math.hypot(...m.a.slice(j*9+3,j*9+6))-1)<1e-8),normal:m.a.slice(3,6)}})()');
 assert.equal(r.tri,320);assert(r.finite&&r.match&&r.unit);assert(r.normal[2]>.99);
});
test('face profiles alter width and sculpt nasal bridge and sockets into the same surface',()=>{
 const r=run('(()=>{const a=humanHeadSection(.82,0),b=humanHeadSection(.82,1),c=humanHeadSection(.82,2);return {width:[a[0],b[0],c[0]],nose:humanFaceZ(0,.847,0),side:humanFaceZ(.027,.847,0),sample:humanHeadPoint(.847,0,0),detail:humanFaceDetail(0,.847,0),back:humanHeadPoint(.847,Math.PI,0)}})()');
 assert(r.width[1]>r.width[0]&&r.width[2]<r.width[0]);assert(r.nose>r.side&&r.detail>0&&r.back[2]<0);assert(Math.abs(r.nose-r.sample[2])<1e-9);
});
test('eyes and lips follow the face, hair styles create different geometry, bald has no cap',()=>{
 const r=run('(()=>{const p=new NativeMesh();humanFacePatch(p,0,.027,.875,.012,.004,rgb("ffffff"));const h=Array.from({length:4},(_,style)=>{const m=new NativeMesh();humanHair(m,{style,face:0},rgb("503427"),false);return {n:m.tags.length,first:m.a.slice(0,9),finite:m.a.every(Number.isFinite)}});return {patch:p.tags.length,h}})()');
 assert(r.patch>0);assert(r.h.every(x=>x.finite));assert.equal(r.h[3].n,0);assert(r.h[2].n>r.h[1].n);assert.notDeepEqual(r.h[0].first,r.h[1].first);
});
test('clothing trim follows the torso, belt and sleeves remain finite at all body presets',()=>{
 const r=run('(()=>{return Array.from({length:4},(_,i)=>{const b=humanBuild(i),rows=humanTorsoRows(b),m=new NativeMesh();humanTorso(m,b,rgb("9b5137"),rgb("d99b75"),rgb("453326"),true,false);const p=humanTorsoPoint(rows,.65,0);return {p,n:m.tags.length,finite:m.a.every(Number.isFinite)}})})()');
 assert(r.every(v=>v.finite&&v.n>100&&v.p[2]>0));assert(r[3].p[2]>r[1].p[2]);
});
test('body variants, crouch, jump, walking, tool swing and all hair styles generate valid geometry',()=>{
 const r=run('(()=>{const out=[];for(let i=0;i<4;i++){for(const pose of [{},{bend:1},{lift:.25},{path:[{}],swingPhase:.5}]){const m=new NativeMesh();nativeHuman(m,{x:17,y:13,look:{body:i,style:i,face:i%3,beard:i%3},...pose},.6,.18,"pick",true);let max=0;for(let k=0;k<m.a.length;k+=9)max=Math.max(max,Math.abs(Math.hypot(...m.a.slice(k+3,k+6))-1));out.push({n:m.tags.length,finite:m.a.every(Number.isFinite),match:m.a.length===m.tags.length*27,normal:max})}}return out})()');
 assert(r.every(x=>x.finite&&x.match&&x.n>2000&&x.n<12000&&x.normal<.00001),JSON.stringify(r));
});
test('tool head is proportionate and grip is below the eyes; yaw transforms normals correctly',()=>{
 const r=run('(()=>{const m=new NativeMesh();nativeTool(m,0,0,0,"pick");humanToolScale(m,"pick");let min=Infinity,max=-Infinity;for(let i=0;i<m.a.length;i+=9){min=Math.min(min,m.a[i]);max=Math.max(max,m.a[i])}const h=new NativeMesh();humanHeldTool(h,[.16,.355,0],"pick");let top=-Infinity;for(let i=0;i<h.a.length;i+=9)top=Math.max(top,h.a[i+1]);const a=new NativeMesh(),b=new NativeMesh();a.tri([1,0,0],[1,1,0],[1,0,1],rgb("888888"),[1,0,0]);humanCopy(b,a,2,3,4,Math.PI/2);return {width:max-min,top,first:b.a.slice(0,6)}})()');
 assert(r.width<.26&&r.top<.70);assert(Math.abs(r.first[0]-2)<1e-8&&Math.abs(r.first[1]-3)<1e-8&&Math.abs(r.first[2]-3)<1e-8&&Math.abs(r.first[5]+1)<1e-8);
});
test('static and idle geometry caches reuse local meshes; rendering never mutates actor data',()=>{
 const r=run('(()=>{const a={x:17,y:13,look:{body:2,style:1}},before=JSON.stringify(a),m=new NativeMesh();nativeHuman(m,a,0,0,null,true);const s=HUMAN_STATIC_CACHE.size,p=HUMAN_POSE_CACHE.size;nativeHuman(new NativeMesh(),a,1,0,null,true);return [JSON.stringify(a)===before,s===HUMAN_STATIC_CACHE.size,p===HUMAN_POSE_CACHE.size,s<=16,p<=16]})()');
 assert.deepEqual(r,[true,true,true,true,true]);
});
