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


test('fixed-length two-bone solution handles reachable, overextended and coincident targets',()=>{
 const r=run('(()=>{const l=(a,b)=>Math.hypot(...V.sub(a,b));return [[0,.5,.1],[0,2,0],[0,0,0],[.4,0,0]].map(t=>{const c=humanJoint([0,0,0],t,.31,.29,[0,0,1]);return {a:l(c.start,c.joint),b:l(c.joint,c.end),finite:[...c.joint,...c.end].every(Number.isFinite)}})})()');
 assert(r.every(v=>v.finite&&Math.abs(v.a-.31)<1e-9&&Math.abs(v.b-.29)<1e-9));
});
test('limb basis and sampled chain retain orientation and exact landmark positions',()=>{
 const r=run('(()=>{const a=humanLimbBasis([.2,.7,-.5]),dot=(v,w)=>v.reduce((s,n,i)=>s+n*w[i],0),c=humanJoint([0,.7,0],[.1,.4,.03],.164,.149,[1,0,-1]);return {unit:a.every(v=>Math.abs(Math.hypot(...v)-1)<1e-9),orthogonal:Math.abs(dot(a[0],a[1]))+Math.abs(dot(a[1],a[2]))+Math.abs(dot(a[2],a[0])),points:[humanChainPoint(c,0),humanChainPoint(c,.5),humanChainPoint(c,1)],expected:[c.end,c.joint,c.start]}})()');
 assert(r.unit&&r.orthogonal<1e-9);
 assert.deepEqual(r.points,r.expected);
});
test('hips and belt produce longer adult legs; arm/leg lengths stay fixed across all builds and motion',()=>{
 const r=run('(()=>{const L=HUMAN_LIMBS,out=[],dist=(a,b)=>Math.hypot(...V.sub(a,b));for(let i=0;i<4;i++){const b=humanBuild(i);for(const side of [-1,1])for(const bend of [0,.5,1])for(const air of [0,1])for(const step of [-L.stride,0,L.stride]){const leg=humanLegPose(side,b,bend,air,step);const k=side*step*(1-bend*.65)-.055*air,expected=L.ankle+.225*bend+Math.max(0,k)*.19+.052*air*(1-bend);out.push(Math.abs(dist(leg.start,leg.joint)-L.thigh),Math.abs(dist(leg.joint,leg.end)-L.shin),Math.abs(leg.end[1]-expected));for(const phase of [undefined,0,.25,.5,.75,1]){const arm=humanArmPose(side,b,step,"pick",phase);out.push(Math.abs(dist(arm.start,arm.joint)-L.upperArm),Math.abs(dist(arm.joint,arm.end)-L.forearm));}}}const idle=humanLegPose(1,humanBuild(0),0,0,0);return {error:Math.max(...out),count:out.length,hip:L.hip,hem:humanTorsoRows(humanBuild(0))[0][0],knee:idle.joint,ankle:idle.end}})()');
 assert(r.count>1000&&r.error<1e-8);
 assert(r.hip>.50&&r.hem>.45&&r.knee[1]>.26&&r.knee[1]<.30&&r.knee[2]<.032);
});
test('swept limbs produce finite unit normals; palm grip follows the wrist in rest and swing',()=>{
 const r=run('(()=>{const b=humanBuild(0),skin=rgb("d99b75"),out=[];for(const phase of [undefined,.5]){const chain=humanArmPose(1,b,0,"pick",phase),hand=new NativeMesh(),grip=humanHand(hand,chain,1,skin,1,false),arm=new NativeMesh(),actual=humanArm(arm,1,b,rgb("3b695b"),skin,rgb("453326"),0,"pick",phase,false),leg=new NativeMesh();humanLeg(leg,1,b,0,0,0,rgb("4e493d"),rgb("453326"),false);const mesh=new NativeMesh();humanLimb(mesh,chain,[[0,.02,.02],[.5,.025,.02],[1,.03,.03]],skin,12,8);out.push({grip:Math.hypot(...V.sub(grip,chain.end)),same:Math.hypot(...V.sub(grip,actual)),tri:mesh.tags.length,valid:[hand,arm,leg,mesh].every(m=>m.a.length===m.tags.length*27&&m.a.every(Number.isFinite)&&m.tags.length>0&&m.a.filter((_,k)=>k%9===3).every((_,j)=>Math.abs(Math.hypot(...m.a.slice(j*9+3,j*9+6))-1)<1e-8))});}return out})()');
 assert(r.every(v=>v.valid&&v.tri===192&&v.grip>.030&&v.grip<.032&&v.same<1e-9));
});
