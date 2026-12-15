'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const G=require('./engine.js'),N=require('./nature.js');
test('ghost uses the actual layer and rejects occupied, distant and unaffordable placements',()=>{
 const s=G.newAdminWorld(),a=s.players.local,snap=JSON.stringify(s);
 assert.equal(N.plan(G,s,a,null,'wall',0),null);
 assert.equal(N.plan(G,s,a,a,'invalid',0),null);
 assert.match(N.plan(G,s,a,a,'wall',0).error,/Ktoś/);
 assert.match(N.plan(G,s,a,{x:15,y:13},'wall',0).error,/WASD/);
 for(const [id,d] of Object.entries(G.BUILD)){
  const p=N.plan(G,s,a,{x:18,y:13},id,1);
  assert.equal(p.cell[d.layer],d.layer==='structure'?id:true);
  assert.equal(p.cell.rot,1);
  assert.equal(p.error,G.buildError(s,a,18,13,id));
 }
 assert.equal(JSON.stringify(s),snap);
 const world=G.newExpedition();G.join(world,'local','Test');
 assert.match(N.plan(G,world,world.players.local,{x:18,y:13},'wall',0).error,/surowców/);
});
test('wildlife follows the world clock and avoids sites, water and occupied tiles',()=>{
 const s=G.newAdminWorld();
 for(const x of [5,17,30]){
  const a={x,y:13},list=N.patches(G,s,a);
  assert.deepEqual(list,N.patches(G,s,a));
  assert.ok(list.some(p=>p.animal&&p.biome===G.biome(x,13)));
  assert.ok(list.some(p=>p.flower&&p.biome===G.biome(x,13)));
  for(const p of list)assert.ok(N.clear(G,s,p.x,p.z));
 }
 assert.equal(N.clear(G,s,7,20),false);
 s.cells['15,10']={floor:true};assert.ok(!N.clear(G,s,15,10));
 assert.deepEqual(N.motion(1),N.motion(11));
 assert.equal(N.motion(5).offset,1);
});
test('every real building produces finite geometry without changing world data',()=>{
 const ctx=vm.createContext({Game:G,console});
 for(const name of ['renderer','visuals','native_renderer','nature'])vm.runInContext(fs.readFileSync(name+'.js','utf8'),ctx);
 vm.runInContext(`
 const s=G.newAdminWorld(),a=s.players.local,old=JSON.stringify(s);
 for(const id of Object.keys(G.BUILD)){
  const m=new NativeMesh();Nature.draw(m,s,a,Nature.plan(G,s,a,{x:18,y:13},id,1));
  if(!m.tags.includes(12)||m.tags.length*27!==m.a.length||!m.a.every(Number.isFinite)||JSON.stringify(s)!==old)throw Error(id);
 }
 for(const x of [4,17,31]){
  const m=new NativeMesh();Nature.draw(m,s,{x,y:13});
  if(!m.a.length||!m.a.every(Number.isFinite))throw Error('flora '+x);
 }`,ctx);
});
