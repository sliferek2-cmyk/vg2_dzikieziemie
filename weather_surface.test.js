/* Deterministic surface effects, shared mesh integration and simulation regression. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),G=require('./engine.js'),C=G.Climate;
const full={pool:1,drift:1,plants:1};
/** Resolve a fully exposed reference tile. */
function local(t,b='forest',c={},site=full,water=false){return C.local(C.trialAt(t),b,G.BIOMES[b].temp,c,site,water);}
test('rain accumulates and drains; tropical winter remains rainy, desert dries quickly',()=>{
 assert.equal(C.trialAt(300).puddle,0);assert.equal(C.trialAt(345).puddle,.5);assert.equal(C.trialAt(390).puddle,1);
 assert.equal(local(390).puddleDepth,.12);assert.equal(local(750).puddleDepth,0);assert.equal(local(750,'jungle').puddleDepth,.12);
 assert.ok(local(600,'desert').puddleDepth>0);assert.equal(local(645,'desert').puddleDepth,0);
 assert.equal(local(975).puddleDepth,.12);assert.ok(local(1075).puddleDepth>0);assert.ok(local(1200).puddleDepth>0);assert.equal(local(1290).puddleDepth,0);
});
test('drifts grow and melt and reduce movement without becoming an impassable wall',()=>{
 assert.equal(local(600).driftHeight,0);assert.equal(local(637.5).driftHeight,.525);assert.equal(local(675).driftHeight,1.05);
 assert.equal(local(900).driftHeight,1.05);assert.equal(local(937.5).driftHeight,.525);assert.equal(local(975).driftHeight,0);
 assert.ok(Math.abs(local(675).movement-.65*.85)<1e-10);assert.ok(Math.abs(local(900).movement-.65*.9*.85)<1e-10);
 assert.equal(local(675,'jungle').driftHeight,0);assert.equal(local(675,'desert').driftHeight,0);
});
test('spring plants emerge after thaw, persist into summer and do not grow in desert',()=>{
 assert.equal(local(900).vegetation,0);assert.ok(local(975).vegetation>0);assert.equal(local(1055).vegetation,1);
 assert.equal(local(1200).vegetation,1);assert.equal(local(1290).vegetation,0);assert.equal(local(1055,'desert').vegetation,0);
 assert.ok(C.tint([.3,.4,.2],C.visualProfile(C.trialAt(1055)),'forest',3)[1]>.5);
});
test('surface location is stable and drainage favors level ground; cache keys track each effect',()=>{
 const a=C.site(13,11),b=C.site(13,11);assert.deepEqual(a,b);assert.ok(Object.values(a).every(v=>v>=0&&v<=1));
 assert.ok(C.site(13,11,()=>0).pool>=C.site(13,11,(x,y)=>x).pool);
 assert.notEqual(C.visualProfile(C.trialAt(310)).key,C.visualProfile(C.trialAt(390)).key);assert.notEqual(C.visualProfile(C.trialAt(1000)).key,C.visualProfile(C.trialAt(1055)).key);
});
test('water, construction, floors, crops and occupied nodes exclude new surface geometry',()=>{
 for(const c of [{roof:true},{floor:true},{structure:'wall'},{crop:{}},{node:{type:'rock',amount:3}}]){
  for(const t of [450,750,1055]){const e=local(t,'forest',c);assert.equal(e.puddleDepth+e.driftHeight+e.vegetation,0);}
 }
 assert.equal(local(450,'forest',{},full,true).puddleDepth,0);assert.equal(local(450,'forest',{roof:true}).movement,1);
});
