'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const G=require('./engine'),N=require('./nature');
test('seeded expeditions vary resources and wildlife, preserve destinations and accessible starter materials',()=>{
 const first=G.newExpedition(301),other=G.newExpedition(302);
 assert.deepEqual(G.newExpedition(301),first);
 assert.notDeepEqual(first.expedition.sites,other.expedition.sites);
 const animals=s=>N.patches(G,s,G.START).filter(p=>p.animal).map(p=>[p.x,p.z]);
 assert.notDeepEqual(animals(first),animals(other));
 for(const seed of [1,2,14,301,302,4294967295]){
  const s=G.newExpedition(seed);
  assert.equal(new Set(s.expedition.sites).size,28);
  assert.equal(G.cell(s,33,3).site.type,'return');
  const starter=new Set(),pages=[];
  for(const key of s.expedition.sites){
   const [x,y]=key.split(',').map(Number),site=G.cell(s,x,y).site;
   if(site.type==='cave')pages.push(site.page);
   if(x>=31&&y<=5)continue;
   const path=G.pathfind(s,G.START,x,y);
   assert.ok(path,key);
   if(path.length<=3)starter.add(site.type);
  }
  assert.deepEqual(pages,[0,1,2]);
  assert.ok(starter.has('wood')&&starter.has('stone'));
  assert.equal(G.upgradeWorld(JSON.parse(JSON.stringify(s))).seed,seed);
 }
});
test('solo admin uses the same actor, saves real inventory and never grants itself from JSON or multiplayer',()=>{
 const s=G.newExpedition(),a=G.join(s,'local','Lech');
 a.pack.wood=8;
 assert.ok(G.toggleAdmin(s,true));assert.equal(s.players.local,a);
 assert.equal(a.pack.wood,1000);assert.equal(G.build(s,a,18,13,'stonewall',0),'');
 const restored=G.upgradeWorld(JSON.parse(JSON.stringify(G.snapshot(s))));
 assert.equal(restored.players.local.pack.wood,8);
 assert.ok(!G.admin(restored,restored.players.local));
 assert.ok(G.toggleAdmin(s,false));assert.equal(a.pack.wood,8);
 assert.equal(G.cell(s,18,13).structure,'stonewall');
 G.join(s,'remote');assert.equal(G.toggleAdmin(s,true),false);
});
test('testing weather survives a forecast transition without skipping production time',()=>{
 const s=G.newExpedition();G.join(s,'local');
 assert.equal(G.setClimate(s,30,0,'rain'),false);
 G.toggleAdmin(s,true);
 assert.equal(G.setClimate(s,1440,1,'sun'),false);
 assert.ok(G.setClimate(s,1410,0,'heat'));
 for(let i=0;i<80;i++)G.tick(s,.5);
 assert.equal(G.clock(s),'23:30');assert.equal(s.time,40);assert.equal(s.weather,'heat');
 assert.ok(G.setClimate(s,1439,60,'auto'));
 G.tick(s,.5);G.tick(s,.5);assert.equal(G.clock(s),'00:29');
 G.toggleAdmin(s,false);assert.equal(G.climate(s).speed,1);
});
