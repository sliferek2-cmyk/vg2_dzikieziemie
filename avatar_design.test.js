/* Verify real mesh deformation, mask separation, validated presets and tool size. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),A=require('./tools/avatar-design.js');
const neutral={body:0,face:0,jaw:0,nose:0,haircut:0};
test('smooth anatomical weights are continuous and bounded',()=>{
 assert.equal(A.smooth(0,1,-1),0);assert.equal(A.smooth(0,1,.5),.5);assert.equal(A.smooth(0,1,2),1);
});
test('all body, face, jaw, nose and hair choices actually deform the relevant bind mesh',()=>{
 const check=(field,point,count)=>{const a=A.shape(...point,neutral);for(let n=1;n<count;n++){const b=A.shape(...point,{...neutral,[field]:n});assert(b.slice(0,3).some((v,i)=>Math.abs(v-a[i])>.001),field+' '+n);}};
 check('body',[.20,1.2,.12],4);check('face',[.09,1.58,.12],3);
 check('jaw',[.08,1.53,.1],3);check('nose',[.008,1.575,.15],3);check('haircut',[.10,1.73,.11],4);
 // The actual palm and neck stay compatible with the original skeleton.
 assert.deepEqual(A.shape(-.55,.8,.02,{...neutral,body:3}).slice(0,3),[-.55,.8,.02]);
});
test('atlas masks distinguish skin, brown curls, olive cloth and metal',()=>{
 assert(A.masks(0,1.57,.14,220,140,91)[0]>.7);
 assert(A.masks(.1,1.7,.04,98,42,12)[1]>.6);
 assert(A.masks(.2,1.32,.08,78,79,22)[2]>.5);
 assert(A.masks(.1,1.2,.1,142,146,150).every(x=>x<.1));
 assert.deepEqual(A.pixel(new Uint8Array([5,6,7,255,1,2,3,255]),2,1,1,0),[1,2,3]);
});
test('look key changes for each actual field but ignores legacy unsupported fields',()=>{
 const a=A.key(neutral);for(const field of A.fields)assert.notEqual(A.key({...neutral,[field]:1}),a);
 assert.equal(A.key({...neutral,beard:2}),a);
});
test('tint preserves linear-light ratios and clamps extremes',()=>{
 class Color{constructor(hex){const v=parseInt(hex.slice(1),16);this.r=((v>>16)&255)/255;this.g=((v>>8)&255)/255;this.b=(v&255)/255;}}
 assert.deepEqual(A.tint({Color},'806040','806040'),[1,1,1]);
 assert(A.tint({Color},'ffffff','000000').every(x=>x===5));
});
test('tool head is reduced to human proportions with unit-length transformed normals',()=>{
 assert(.56*A.toolScale('pick')[0]<.25);
 const mesh={a:[.28,.4,.02,1,1,0,1,1,1]};
 A.scaleTool(mesh,A.toolScale('pick'));
 assert(mesh.a[0]<.13&&mesh.a[1]<.26);
 assert(Math.abs(Math.hypot(...mesh.a.slice(3,6))-1)<1e-10);
});

test('hair regions exclude the center of the face and target the crown',()=>{
 assert(A.regions(.03,1.59,.13)[1]<.01);
 assert(A.regions(.04,1.72,.07)[1]>.95);
 assert(A.regions(.12,1.62,-.09)[1]>.45);
});
test('idle copies cached bone position and quaternion independently',()=>{
 const bone={position:{copy(v){this.value=v;}},quaternion:{copy(v){this.value=v;}}};
 A.applyIdle([{bone,position:[1,2,3],rotation:[0,0,0,1]}]);
 assert.deepEqual(bone.position.value,[1,2,3]);assert.deepEqual(bone.quaternion.value,[0,0,0,1]);
});
