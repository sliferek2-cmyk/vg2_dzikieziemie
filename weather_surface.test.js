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
test('world movement and migration use deterministic local surface values',()=>{
 const s=G.createWorld({demo:true,climateMode:'trial'});s.npcs={};G.join(s,'p');s.time=750;G.syncClimate(s,false);
 let spot;for(let y=1;y<G.H-1;y++)for(let x=11;x<24;x++)if(G.walkable(s,x,y)&&G.environment(s,x,y).driftHeight>.35)spot={x,y};
 assert.ok(spot);const e=G.environment(s,spot.x,spot.y);assert.ok(e.movement<.65);
 const a={x:spot.x-.5,y:spot.y,path:[spot],npc:false};G.advance(s,a,.05);assert.ok(Math.abs((a.x-(spot.x-.5))-.05*4.7*e.movement)<1e-9);
 const copy=JSON.parse(JSON.stringify(s));delete copy.climate.puddle;G.upgradeWorld(copy);assert.deepEqual(G.environment(copy,spot.x,spot.y),e);
 G.editCell(s,spot.x,spot.y).floor=true;assert.equal(G.environment(s,spot.x,spot.y).driftHeight,0);assert.equal(G.environment(s,spot.x,spot.y).movement,1);
});
test('E2E simulation: 4800 ticks reproduce phases and deterministic second client',()=>{
 const s=G.createWorld({climateMode:'trial'});s.npcs={};let phases=[],counts={puddles:0,drifts:0,plants:0};
 for(let i=0;i<4800;i++){const before=s.weatherIndex;G.tick(s,.25);if(s.weatherIndex!==before)phases.push(s.time);if(i%300===299){
  const copy=JSON.parse(JSON.stringify(s));for(let y=0;y<G.H;y++)for(let x=0;x<G.W;x++){const e=G.environment(s,x,y);assert.deepEqual(e,G.environment(copy,x,y));if(e.puddleDepth>.008)counts.puddles++;if(e.driftHeight>.045)counts.drifts++;if(e.vegetation>.1)counts.plants++;}
 }}
 assert.deepEqual(phases,[300,600,900,1200]);assert.ok(Object.values(counts).every(v=>v>0));
});
test('shared CPU/GPU geometry: pools, tall drift, flowers, material tags and chunk cache',()=>{
 const vm=require('node:vm'),fs=require('node:fs'),path=require('node:path'),ctx=vm.createContext({Game:G,console});
 for(const name of ['renderer.js','visuals.js','native_renderer.js'])vm.runInContext(fs.readFileSync(path.join(__dirname,name),'utf8'),ctx);
 const r=vm.runInContext(`(()=>{const a=new NativeMesh(),b=new NativeMesh(),c=new NativeMesh();let spot;for(let z=1;z<G.H-1;z++)for(let x=1;x<G.W-1;x++){const p=G.terrainBasin(x,z);if(p)spot=p;}nativePuddle(a,spot.x,spot.z,spot.floor+.06,1);nativeDrift(b,17,13,1.05);nativeBloom(c,17,13,1);const merged=mergeWeatherMesh(compileNative(a),compileNative(b)),base=G.createWorld({climateMode:'trial'});base.cells={};base.time=750;const cache=new NativeChunks(),one=cache.refresh(base),two=cache.refresh(base),drifts=one.reduce((n,m)=>n+m.surfaceCounts.drifts,0);base.time=1055;const spring=cache.refresh(base),plants=spring.reduce((n,m)=>n+m.surfaceCounts.plants,0);return {water:a.tags.length>0&&a.tags.every(t=>t===2),height:Math.max(...b.a.filter((_,i)=>i%9===1)),flowers:c.tags.includes(6),merged:merged.tags.length===a.tags.length+b.tags.length,packed:gpuVertices(merged).length===merged.a.length/9*10,stable:one.every((m,i)=>m===two[i]),drifts,plants};})()`,ctx);
 assert.ok(r.water&&r.flowers&&r.merged&&r.packed&&r.stable);assert.ok(r.height>=1.04);assert.ok(r.drifts>0&&r.plants>0);
});
