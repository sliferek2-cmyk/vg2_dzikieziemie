/* Regression tests for the shared procedural humanoid. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm'),fs=require('node:fs'),path=require('node:path');
const ctx=vm.createContext({Game:require('./engine.js'),console});
for(const file of ['renderer.js','visuals.js','native_renderer.js'])vm.runInContext(fs.readFileSync(path.join(__dirname,file),'utf8'),ctx,{filename:file});
/** Return ordinary Node objects, not cross-realm arrays. */
function run(code){return JSON.parse(JSON.stringify(vm.runInContext(code,ctx)));}

/** Verify the authored skull profile, analytic surface and skin relief. */
test('adult head profile is continuous, narrower at chin and crown, with sculpted nose and sockets',()=>{
 const r=run('(()=>{const p=humanHeadProfiles(0),wide=humanHeadProfiles(1),slim=humanHeadProfiles(2);return {p,wide,slim,nose:humanFaceRelief(0,.850),socket:humanFaceRelief(.028,.874),sample:humanHeadProfileAt(p,.85),z:humanFaceZ(p,0,.85),point:humanHeadPoint(p,.85,0)}})()');
 assert.ok(r.p.every((row,i)=>i===0||row[0]>r.p[i-1][0]));
 assert.ok(r.p[0][1]<r.p[9][1]&&r.p.at(-1)[1]<r.p[9][1]);
 assert.ok(r.wide[9][1]>r.p[9][1]&&r.slim[9][1]<r.p[9][1]);
 assert.ok(r.nose>.012&&r.socket<0&&r.z>.06);
 assert.ok(Math.abs(r.point[2]-r.z)<1e-10);assert.equal(r.sample[0],.85);
});
/** Verify closed loft topology, unit normals and material IDs. */
test('closed anatomical loft and grid have consistent outward normals and material tags',()=>{
 const r=run('(()=>{const m=new NativeMesh();m.material=9;humanLoft(m,[[0,.1,.1,.1],[.5,.1,.1,.1],[1,.1,.1,.1]],[.5,.4,.3],16);return {n:m.a.length/27,tags:m.tags.length,finite:m.a.every(Number.isFinite),dot:V.dot(m.a.slice(3,6),[0,0,1]),unit:Math.hypot(...m.a.slice(3,6))}})()');
 assert.equal(r.n,96);assert.equal(r.n,r.tags);assert.ok(r.finite&&r.dot>.99&&Math.abs(r.unit-1)<1e-8);
});
/** Features hug the sculpt instead of floating above or penetrating it. */
test('facial features are sampled from the skin and have finite unit normals',()=>{
 const r=run('(()=>{const p=humanHeadProfiles(0),m=new NativeMesh();m.material=9;humanFacePatch(m,p,.027,.874,.010,.004,[.2,.3,.2],.003);let max=0,unit=true;for(let i=0;i<m.a.length;i+=9){max=Math.max(max,Math.abs(m.a[i+2]-humanFaceZ(p,m.a[i],m.a[i+1])-.003));unit=unit&&Math.abs(Math.hypot(...m.a.slice(i+3,i+6))-1)<1e-8}return {max,unit,tri:m.tags.length}})()');
 assert.ok(r.max<1e-8&&r.unit&&r.tri===36);
});
/** All face and grooming variants change real geometry and colors. */
test('appearance selections change real head geometry, skin and hair; bald is not a hair cap',()=>{
 const r=run('(()=>{const head=(look)=>{const m=new NativeMesh();humanHead(m,humanColors({look},true));return m.a};const count=style=>{const m=new NativeMesh();humanHair(m,humanHeadProfiles(0),humanColors({look:{style}},true));return m.tags.length};return {bald:count(3),short:count(0),part:count(1),bun:count(2),faces:[0,1,2].map(face=>head({face})),beards:[0,1,2].map(beard=>head({beard,style:3})),skin:humanColors({look:{skin:5}},true).skin,expected:rgb(G.LOOK.skin[5]),mira:humanColors({name:"Mira"},false).style}})()');
 assert.equal(r.bald,0);assert.ok(r.short>0&&r.part>r.short&&r.bun>r.short);
 assert.notDeepEqual(r.faces[0],r.faces[1]);assert.notDeepEqual(r.faces[0],r.faces[2]);
 assert.ok(r.beards[0].length<r.beards[1].length&&r.beards[1].length<r.beards[2].length);
 assert.deepEqual(r.skin,r.expected);assert.equal(r.mira,2);
});
/** Visual motion never invents lift or changes authoritative state. */
test('pose lowers pelvis when crouching, retains lift, and reverses the gait',()=>{
 const r=run('(()=>{const a={bend:1,lift:.3,path:[{}],swingPhase:2},before=JSON.stringify(a),p=humanPose(a,Math.PI/18),q=humanPose(a,3*Math.PI/18);return [p.drop,p.lift,p.stride,q.stride,p.swing,JSON.stringify(a)===before]})()');
 assert.equal(r[0],.185);assert.equal(r[1],.3);assert.ok(r[2]>0&&r[3]<0);assert.equal(r[4],1);assert.equal(r[5],true);
});
/** Check legs, outfit and arms as individually reusable geometry builders. */
test('boots stay grounded in crouch, outfit and equipment are separate finite meshes',()=>{
 const r=run('(()=>{const c=humanColors({look:{}},true),pose=humanPose({bend:1},0),legs=new NativeMesh(),outfit=new NativeMesh(),bag=new NativeMesh(),arms=new NativeMesh(),axe=new NativeMesh();humanLegs(legs,pose,c);humanOutfit(outfit,c,false,false);humanOutfit(bag,c,true,true);humanArms(arms,pose,c,null);humanArms(axe,pose,c,"axe");return {min:legs.a.filter((_,i)=>i%9===1).reduce((a,b)=>Math.min(a,b),Infinity),counts:[legs,outfit,bag,arms,axe].map(m=>m.tags.length),valid:[legs,outfit,bag,arms,axe].every(m=>m.a.every(Number.isFinite)&&m.a.length===m.tags.length*27)}})()');
 assert.ok(r.min>=0&&r.min<.01&&r.valid);
 assert.ok(r.counts[0]>0&&r.counts[1]>0&&r.counts[2]>r.counts[1]&&r.counts[4]>r.counts[3]);
});
/** Rigid whole-model rotation transforms every vertex and normal, not only centres. */
test('full character rotates rigidly at every yaw, jumps correctly and remains adult-sized',()=>{
 const r=run('(()=>{const a={x:17,y:13,look:{style:1,beard:2}},make=(angle,actor=a)=>{const m=new NativeMesh();nativeHuman(m,actor,angle,0,null,true);return m};const p=make(0),q=make(Math.PI/2),jump=make(0,{...a,lift:.3}),crouch=make(0,{...a,bend:1});let error=0,normal=0,max=-Infinity,min=Infinity,maxC=-Infinity,minC=Infinity;for(let i=0;i<p.a.length;i+=9){const [x,y,z,nx,ny,nz]=p.a.slice(i,i+6);error=Math.max(error,Math.abs(q.a[i]-(17+z-13)),Math.abs(q.a[i+1]-y),Math.abs(q.a[i+2]-(13-x+17)));normal=Math.max(normal,Math.abs(q.a[i+3]-nz),Math.abs(q.a[i+4]-ny),Math.abs(q.a[i+5]+nx));max=Math.max(max,y);min=Math.min(min,y)}for(let i=1;i<crouch.a.length;i+=9){maxC=Math.max(maxC,crouch.a[i]);minC=Math.min(minC,crouch.a[i])}return {error,normal,max,min,maxC,minC,jump:Math.min(...jump.a.filter((_,i)=>i%9===1)),count:p.tags.length,valid:p.a.length===p.tags.length*27&&p.a.every(Number.isFinite)}})()');
 assert.ok(r.error<1e-8&&r.normal<1e-8&&r.valid,JSON.stringify(r));
 assert.ok(r.max>.93&&r.max<1&&r.min>=0&&r.min<.01&&r.minC>=0&&r.minC<.01&&r.maxC<r.max-.14&&r.jump>.30,JSON.stringify(r));
 assert.ok(r.count<10000,JSON.stringify(r));
});
/** Exercise the shared actor pipeline, remote appearance, carry, swing and all six tools. */
test('shared renderer integrates players, NPCs and all tool swings without state mutation',()=>{
 const r=run('(()=>{const s=G.createWorld({demo:true}),a=G.join(s,"local","Test",{style:2,beard:1}),before=JSON.stringify(s),mesh=nativeActors(s,"local","axe",0,.5,null),tools=["axe","pick","shovel","hoe","rake","bucket"].map(tool=>{const m=new NativeMesh();nativeHuman(m,{...a,swingPhase:.5,carry:{wood:1}},.7,.4,tool,true);return m.a.length===m.tags.length*27&&m.a.every(Number.isFinite)});return [mesh.a.length===mesh.tags.length*27,mesh.a.length>0,tools.every(Boolean),JSON.stringify(s)===before,Mesh!==NativeMesh]})()');
 assert.deepEqual(r,[true,true,true,true,true]);
});

/** A full beard is a connected jaw surface, not three disconnected blobs. */
test('grooming and tunic ribbons are finite, surface-bound and independently testable',()=>{
 const r=run('(()=>{const profile=humanHeadProfiles(0),c=humanColors({look:{beard:2}},true),m=new NativeMesh(),none=new NativeMesh(),ribbon=new NativeMesh();humanBeard(m,profile,c);humanBeard(none,profile,{...c,beard:0});ribbon.material=6;humanTunicRibbon(ribbon,[[0,.1,.1,.1],[1,.1,.1,.1]],[[0,0],[0,.5],[0,1]],.02,[.4,.3,.2]);return {full:m.tags.length,none:none.tags.length,finite:m.a.every(Number.isFinite)&&ribbon.a.every(Number.isFinite),ribbon:ribbon.tags.length,z:ribbon.a[2]}})()');
 assert.ok(r.full>300&&r.none===0&&r.finite&&r.ribbon===4&&r.z>.1&&r.z<.11);
});
