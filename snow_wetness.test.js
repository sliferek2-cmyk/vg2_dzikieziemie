/* Snow exposure, clothes moisture and authoritative weather integration. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),G=require('./engine.js'),C=G.Climate;
/** Compare numeric rates, tolerating floating point integration error. */
function close(a,b,tol=1e-8){assert.ok(Math.abs(a-b)<=tol,a+' != '+b);}
/** Evaluate a deterministic tile with full drift potential. */
function local(t,b='forest',cell={},drift=1){return C.local(C.trialAt(t),b,G.BIOMES[b].temp,cell,{drift,pool:1,capacity:.12,floor:0});}
test('snowfall starts slowly, deeper frozen drifts raise wetting and water is much faster',()=>{
 const start=local(600),plain=local(750,'forest',{},0),deep=local(750);
 close(C.snowWetRate(start),.20);close(C.snowWetRate(plain),.30);close(C.snowWetRate(deep),.60);
 close(C.wetClothing(0,deep,0,.1),.06);close(C.wetClothing(0,deep,0,10),6);
 assert.ok(C.wetClothing(0,deep,.12,.1)>C.wetClothing(0,deep,0,10));
 assert.ok(C.snowWetRate(deep)<1.8);
});
test('thawing snow moistens clothing even after snowfall stops, without stacking water rate',()=>{
 const thaw=local(900),half=local(937.5),clear=local(975);
 close(C.snowWetRate(thaw),.77);close(C.snowWetRate(half),.385);close(C.snowWetRate(clear),0);
 assert.ok(C.snowWetRate(thaw)>C.snowWetRate(local(750)));
 close(C.wetClothing(10,thaw,0,10),17.7);
 close(C.wetClothing(0,thaw,.12,.1),54);
 close(C.wetClothing(0,{...thaw,weather:'rain'},0,1),1.8);
});
test('roof blocks all snow exposure; floor blocks ground snow but not falling flakes',()=>{
 const roof=local(750,'forest',{roof:true}),floor=local(750,'forest',{floor:true}),springFloor=local(900,'forest',{floor:true});
 close(C.snowWetRate(roof),0);assert.ok(C.wetClothing(50,roof,0,1)<50);
 close(C.snowWetRate(floor),.2);close(C.snowWetRate(springFloor),0);assert.equal(floor.groundSnow,0);
 for(const biome of ['desert','jungle'])close(C.snowWetRate(local(750,biome)),0);
 assert.equal(C.wetClothing(99.9,local(750),0,1),100);assert.equal(C.wetClothing(0,local(750),0,0),0);
});
