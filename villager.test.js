/* Tests run against the same validation and pose helpers used by the game. */
'use strict';
const assert=require('node:assert/strict'),test=require('node:test');
const V=require('./tools/villager-runtime.js'),{inspectGLB}=require('./tools/villager-build.cjs');
/** Make a minimal structural GLB fixture, not a purported visual model. */
function fixture(extra={}){
 const json={asset:{version:'2.0'},skins:[{}],animations:[{name:'Walk'}],meshes:[{primitives:[{indices:0}]}],accessors:[{count:12}],...extra};
 const raw=Buffer.from(JSON.stringify(json)),n=(raw.length+3)&~3,b=Buffer.alloc(20+n,32);
 b.writeUInt32LE(0x46546c67,0);b.writeUInt32LE(2,4);b.writeUInt32LE(b.length,8);b.writeUInt32LE(n,12);b.writeUInt32LE(0x4e4f534a,16);raw.copy(b,20);return b;
}
test('validate only bounded self-contained rigged GLBs',()=>{
 assert.equal(inspectGLB(fixture()).triangles,4);
 assert.throws(()=>inspectGLB(fixture({skins:[]})),/rig/);
 assert.throws(()=>inspectGLB(fixture({animations:[{name:'Run'}]})),/walk/);
 assert.throws(()=>inspectGLB(fixture({images:[{uri:'https://example.org/a.png'}]})),/External/);
 assert.throws(()=>inspectGLB(fixture({accessors:[{count:360003}]})),/Optimize/);
 assert.throws(()=>inspectGLB(Buffer.alloc(20)),/header/);
});
test('choose the genuine walk and the right wrist, not fingers',()=>{
 const walk={name:'Walking'},bones=[{isBone:true,name:'mixamorigRightHandIndex1'},{isBone:true,name:'hand.R'}];
 assert.equal(V.walking([{name:'Run'},walk]),walk);assert.equal(V.walking([]),null);
 assert.equal(V.rightHand({traverse:f=>bones.forEach(f)}),bones[1]);
});
test('remove only horizontal root motion and leave source intact',()=>{
 const hips={name:'mixamorigHips.position',values:[1,2,3,4,5,6],getValueSize:()=>3};
 const clip={clone:()=>({tracks:[{...hips,values:[...hips.values]}]})};
 assert.deepEqual(V.inPlace(clip).tracks[0].values,[1,2,3,1,5,3]);
 assert.deepEqual(hips.values,[1,2,3,4,5,6]);
});
test('pose follows actor ground, jump, crouch and motion without mutation',()=>{
 const a={x:2,y:3,lift:.4,bend:1,path:[{}]},before=JSON.stringify(a);
 assert.deepEqual(V.pose(a,.7,2.5,1),{x:2,y:1.4,z:3,angle:.7,bend:1,moving:true,phase:2.5});
 assert.equal(V.pose({x:0,y:0,bend:5},0,0,0).bend,1);
 assert.equal(JSON.stringify(a),before);
});
test('only actual players use the imported model',()=>{
 const ids=new Set(['p']);assert.equal(V.eligible(ids,{id:'p'}),true);
 assert.equal(V.eligible(ids,{id:'p',npc:true}),false);assert.equal(V.eligible(ids,{}),false);
});
test('fit maintains original proportions and grounds the model',()=>{
 const fit=V.fit({x:1,y:2,z:.4},{x:.2,z:.3},-.4);
 assert.equal(fit.scale,.475);assert.deepEqual(fit.offset,[-.2,.4,-.3]);
 assert.throws(()=>V.fit({x:1,y:0,z:.4},{x:0,z:0},0),/bounds/);
});
test('embedded release contains the actual optimized rig, and all clips and texture bytes',()=>{
 const fs=require('node:fs'),asset=fs.readFileSync('vendor/villager-rigged.glb'),summary=inspectGLB(asset);
 assert.ok(summary.triangles>1000&&summary.skins>0&&summary.animations.some(n=>/walk/i.test(n)));
 const page=fs.readFileSync('Dzikie_Ziemie_Native.html','utf8');
 assert.ok(page.includes('const VillagerPack='+JSON.stringify(asset.toString('base64'))));
 assert.ok(page.includes('const VillagerVisual=class'));
 assert.ok(Buffer.byteLength(page)<32*1024*1024);
});
