/* Unit tests for framing, validation and the actual studio control handlers. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const S=require('./creator_studio.js');
/** Create a small DOM contract for testing without a browser. */
function mock(){
 const controls=Object.fromEntries(['portrait','rotate','creatorAngle','creatorBody','creatorFace','creatorFront','creatorProfile','creatorBack','creatorModelNote','options','creatorRandom','creatorReset'].map(id=>[id,{value:'0',attributes:{},setAttribute(k,v){this.attributes[k]=v;},setPointerCapture(){},querySelectorAll(){return this.children||[];}}]));
 controls.options.children=[{},{}];
 global.document={getElementById:id=>controls[id]};
 global.G={LOOK:{face:['a','b','c'],skin:['a','b']}};
 return controls;
}
test('normalizeAngle handles finite wrapping, endpoints and invalid values',()=>{
 assert.deepEqual([-360,-181,-180,0,180,181,360,NaN].map(S.normalizeAngle),[0,179,-180,0,180,-179,0,0]);
});
test('camera fits a full .95-unit actor and uses a closer view of the head',()=>{
 mock();S.bind(()=>{});
 const body=S.camera();assert.equal(body.mode,'body');assert.equal(body.centerY,.48);assert(body.scale*.95<600);
 S.setMode('face');const face=S.camera();assert.equal(face.mode,'face');assert(face.centerY>.8&&face.scale>body.scale*2);
 S.setMode('unknown');assert.equal(S.camera().mode,'body');
});
test('randomLook produces only valid indexes and handles endpoint random sources',()=>{
 assert.deepEqual(S.randomLook({a:[1,2],b:[3]},()=>0),{a:0,b:0});
 assert.deepEqual(S.randomLook({a:[1,2],b:[3]},()=>1),{a:1,b:0});
});
test('bind wires actual controls, drag, arrows, random/restore and fixed appearance capability',()=>{
 const c=mock();let draws=0;let look={face:2,skin:1};
 S.bind(()=>draws++,{getLook:()=>look,setLook:v=>{look=v;draws++;}});
 c.creatorFace.onclick();assert.equal(c.creatorFace.attributes['aria-pressed'],'true');
 c.rotate.value='175';c.rotate.oninput();assert.equal(c.creatorAngle.value,'175°');
 c.portrait.onkeydown({key:'ArrowRight',preventDefault(){}});assert.equal(c.rotate.value,'-170');
 c.portrait.onpointerdown({button:0,pointerId:1,clientX:10});
 c.portrait.onpointermove({pointerId:1,clientX:60});assert.equal(c.rotate.value,'-130');
 c.portrait.onpointercancel();c.portrait.onpointermove({pointerId:1,clientX:100});assert.equal(c.rotate.value,'-130');
 look={face:0,skin:0};S.restore();assert.deepEqual(look,{face:2,skin:1});
 S.randomize();assert(look.face>=0&&look.face<3&&look.skin>=0&&look.skin<2);
 S.setAppearanceEditable(false,'Fixed model');assert.equal(c.creatorModelNote.hidden,false);
 assert(c.options.children.every(x=>x.disabled));assert(c.creatorRandom.disabled&&c.creatorReset.disabled);
 const frozen=look;S.randomize();S.restore();assert.equal(look,frozen);
 S.setAppearanceEditable(true);assert(c.creatorModelNote.hidden);assert(!c.creatorReset.disabled);
 assert(draws>=6);
 delete global.document;delete global.G;
});

test('preset controls track both signed profiles and rear endpoints without modifying appearance',()=>{
 const c=mock(),look={face:2,skin:1};let draws=0;
 S.bind(()=>draws++,{getLook:()=>look,setLook:()=>assert.fail('camera cannot modify appearance')});
 assert.equal(c.creatorFront.attributes['aria-pressed'],'true');
 c.creatorProfile.onclick();assert.equal(c.rotate.value,'90');assert.equal(c.creatorProfile.attributes['aria-pressed'],'true');
 S.setAngle(-90);assert.equal(c.creatorProfile.attributes['aria-pressed'],'true');
 c.creatorBack.onclick();assert.equal(c.rotate.value,'180');assert.equal(c.creatorBack.attributes['aria-pressed'],'true');
 S.setAngle(-180);assert.equal(c.creatorBack.attributes['aria-pressed'],'true');
 S.setAngle(42);assert([c.creatorFront,c.creatorProfile,c.creatorBack].every(x=>x.attributes['aria-pressed']==='false'));
 c.creatorFront.onclick();assert.equal(c.creatorAngle.value,'0°');assert.equal(draws,6);
 delete global.document;delete global.G;
});
