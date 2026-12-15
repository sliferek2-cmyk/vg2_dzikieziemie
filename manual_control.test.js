'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),G=require('./engine.js'),{createServer}=require('./server.js');
/** Create an isolated Admin world with materials, tools and normal action rules. */
function fixture(){const s=G.newAdminWorld();return {s,a:s.players.local};}
/** Advance a real world through several seconds without wall-clock delay. */
function tick(s,n=20){for(let i=0;i<n;i++)G.tick(s,.1);}
test('manual reach: bounds, fractional position, region and radial reach',()=>{
 const {s,a}=fixture();assert.equal(G.actionRangeError(s,a,17,14),'');
 assert.match(G.actionRangeError(s,a,18,14),/WASD/);assert.match(G.actionRangeError(s,a,-1,0),/mapą/);
 assert.match(G.actionRangeError(s,a,33,3),/urwisko/);a.x=17.02;assert.equal(G.actionRangeError(s,a,17,14),'');a.x=17.2;
 assert.match(G.actionRangeError(s,a,17,14),/WASD/);
 assert.match(G.actionRangeError(s,null,17,14),/gracza/);
});
test('remote tools, construction and interaction do not move, queue or spend',()=>{
 const {s,a}=fixture(),pos=[a.x,a.y],pack={...a.pack},target={x:20,y:14};
 for(const cmd of [{mode:'tool',item:'axe'},{mode:'build',item:'woodtable'},{mode:'interact'},{mode:'plant',item:'wheat'},{mode:'gate'}]){
  assert.match(G.command(s,a.id,{type:'act',...target,...cmd}),/WASD/);
  assert.deepEqual(a.path,[]);assert.equal(a.pending,null);
 }
 tick(s);assert.deepEqual([a.x,a.y],pos);assert.deepEqual(a.pack,pack);
 assert.equal(G.cell(s,target.x,target.y).structure,undefined);
 assert.match(G.manualAction(s,a,{mode:'invalid',x:17,y:14}),/Nieznana/);
});
test('manual step is one orthogonal walkable tile with no detour or queued destination',()=>{
 const {s,a}=fixture();assert.match(G.manualStep(s,a,20,13),/sąsiedniego/);
 assert.match(G.manualStep(s,a,18,14),/sąsiedniego/);
 assert.match(G.manualStep(s,a,-1,0),/mapą/);
 G.editCell(s,16,13).structure='stonewall';assert.match(G.manualStep(s,a,16,13),/Przeszkoda/);
 assert.equal(G.command(s,a.id,{type:'move',x:18,y:13}),'');
 assert.deepEqual(a.path,[{x:18,y:13}]);assert.match(G.manualStep(s,a,17,14),/krok/);
 tick(s);assert.deepEqual([a.x,a.y],[18,13]);assert.deepEqual(a.path,[]);
 tick(s);assert.deepEqual([a.x,a.y],[18,13]);
});
test('nearby construction is immediate and does not change player coordinates',()=>{
 const {s,a}=fixture(),before=a.pack.wood;
 assert.equal(G.manualAction(s,a,{mode:'build',item:'woodtable',x:17,y:14}),'');
 assert.equal(a.pack.wood,before-3);assert.equal(G.cell(s,17,14).structure,'woodtable');
 assert.deepEqual([a.x,a.y],[17,13]);assert.deepEqual(a.path,[]);assert.equal(a.pending,null);
});
test('loading a legacy routed action clears player path and pending without touching NPC travel or resources',()=>{
 const {s,a}=fixture();a.path=[{x:18,y:13}];a.pending={mode:'build',item:'woodtable',x:18,y:14};
 const npc=G.actor('n','NPC',10,10,true);npc.path=[{x:10,y:11}];s.npcs.n=npc;
 const saved=G.upgradeWorld(JSON.parse(JSON.stringify(s))),p=saved.players.local;
 assert.deepEqual(p.path,[]);assert.equal(p.pending,null);assert.deepEqual([p.x,p.y],[17,13]);
 assert.deepEqual(saved.npcs.n.path,npc.path);assert.equal(p.pack.wood,a.pack.wood);
 tick(saved);assert.equal(G.cell(saved,18,14).structure,undefined);
});
test('LAN rejects remote actions and long movement, accepts one step then nearby actions',async t=>{
 const {server,world}=createServer();await new Promise(r=>server.listen(0,'127.0.0.1',r));t.after(()=>server.close());
 const base='http://127.0.0.1:'+server.address().port+'/api/';
 /** Send the exact authenticated HTTP action used by the LAN client. */
 async function post(path,data,token){return fetch(base+path,{method:'POST',headers:{'Content-Type':'application/json',...(token?{Authorization:'Bearer '+token}:{})},body:JSON.stringify(data)});}
 const join=await post('join',{name:'Tester'}),player=await join.json(),a=world.players[player.id];
 assert.equal((await post('action',{type:'act',mode:'interact',x:18,y:12},player.token)).status,400);
 assert.equal((await post('action',{type:'move',x:20,y:13},player.token)).status,400);
 assert.deepEqual(a.path,[]);
 assert.equal((await post('action',{type:'move',x:18,y:13},player.token)).status,200);tick(world,5);
 assert.equal((await post('action',{type:'act',mode:'interact',x:18,y:12},player.token)).status,200);
 assert.deepEqual([a.x,a.y],[18,13]);assert.deepEqual(a.path,[]);assert.ok(a.pack.stone>0);
});

/** Verify the unmodified map used by the browser's real WASD construction scenario. */
test('real Admin map: east resource sites are blocked, west approach changes only reach',()=>{
 const {s,a}=fixture(),before=a.pack.wood;
 for(const [x,y] of [[19,13],[18,14]])assert.match(G.buildError(s,a,x,y,'woodtable'),/przeszkod/);
 assert.equal(G.buildError(s,a,15,13,'woodtable'),'');
 assert.equal(G.walkable(s,16,13),true);
 assert.match(G.manualAction(s,a,{mode:'build',item:'woodtable',x:15,y:13}),/WASD/);
 assert.equal(a.pack.wood,before);assert.deepEqual(a.path,[]);assert.equal(a.pending,null);
 assert.equal(G.manualStep(s,a,16,13),'');tick(s);
 assert.deepEqual([a.x,a.y],[16,13]);
 assert.equal(G.actionRangeError(s,a,15,13),'');
 assert.equal(G.manualAction(s,a,{mode:'build',item:'woodtable',x:15,y:13}),'');
 assert.equal(a.pack.wood,before-3);assert.equal(G.cell(s,15,13).structure,'woodtable');
 assert.deepEqual([a.x,a.y],[16,13]);assert.deepEqual(a.path,[]);
});
