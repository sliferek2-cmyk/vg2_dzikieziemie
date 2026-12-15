/* Unit and integration tests for the isolated Admin/Test world. */
'use strict';
const {walkToRange}=require('./test_walk.cjs');
const test=require('node:test'),assert=require('node:assert/strict');
const G=require('./engine.js'),L=G.L,R=G.Processing;
const {createServer}=require('./server.js');
/** Create a real local test world and return its sole authoritative actor. */
function fixture(){const s=G.newAdminWorld();return{s,a:s.players.local};}
/** Round-trip the exact JSON used by the local save system. */
function copy(s){return JSON.parse(JSON.stringify(s));}
/** Explicitly approach and perform a real local action. */
function act(s,a,mode,item,x,y){
 walkToRange(s,a,x,y);
 assert.equal(G.command(s,a.id,{type:'act',mode,item,x,y}),'');
 assert.equal(a.pending,null);assert.equal(a.lastError,'');
}
/** Use the same HTTP request as a regular LAN client. */
async function request(base,route,body,token){
 const r=await fetch(base+route,{method:body===undefined?'GET':'POST',headers:{...(body===undefined?{}:{'Content-Type':'application/json'}),...(token?{Authorization:'Bearer '+token}:{})},body:body===undefined?undefined:JSON.stringify(body)});
 return{status:r.status,data:await r.json()};
}
test('Admin starts with every material, all tools, sufficient building level and normal world rules',()=>{
 const {s,a}=fixture();
 assert.ok(G.admin(s,a));assert.ok(G.survival(s));assert.ok(s.expedition);
 assert.equal(s.adminSandbox,true);assert.equal(Object.keys(s.players).length,1);
 assert.deepEqual(Object.keys(a.pack).sort(),Object.keys(L.WEIGHTS).sort());
 for(const key of Object.keys(L.WEIGHTS))assert.equal(a.pack[key],G.ADMIN_STOCK,key);
 assert.deepEqual(a.tools,Object.keys(G.TOOLS));
 assert.ok(Object.values(G.BUILD).every(b=>G.level(a.xp)>=b.level));
 assert.equal(G.packLimit(s,a),Infinity);assert.match(G.packLimitLabel(s,a),/bez limitu/);
 assert.equal(G.stores(s).length,0);assert.equal(Object.keys(s.npcs).length,0);
 assert.equal(a.bucket,0);assert.ok(Object.values(s.stock).every(v=>v===0));
 const normal=G.newExpedition(),n=G.join(normal,'local');
 assert.ok(!G.admin(normal,n));assert.equal(L.weight(n.pack),0);assert.deepEqual(n.tools,[]);
 assert.equal(G.packLimit(normal,n),600);assert.equal(G.packLimitLabel(normal,n),'60.0 kg');
});
test('refill is explicit, bounded by the stock floor, preserves larger quantities and does not change tools or time',()=>{
 const {s,a}=fixture();a.pack.wood=3;a.pack.plank=1234;a.tools=['axe'];a.bucket=1;a.xp=10;
 const time=s.time;
 assert.equal(G.command(s,'local',{type:'admin-restock',amount:999999999,item:'unknown'}),'');
 assert.equal(a.pack.wood,G.ADMIN_STOCK);assert.equal(a.pack.plank,1234);
 assert.deepEqual(a.tools,['axe']);assert.equal(a.bucket,1);assert.equal(a.xp,10);assert.equal(s.time,time);
 const old=copy(a.pack);assert.equal(G.restockAdmin(s,a),'');assert.deepEqual(a.pack,old);
 a.pack.wood=-1;assert.match(G.restockAdmin(s,a),/Nieprawidłowy/);assert.equal(a.pack.wood,-1);
});
test('runtime capability cannot be forged by JSON, a copied actor, ordinary join or a second actor',()=>{
 const {s,a}=fixture();
 assert.ok(!G.admin(s,{...a}));assert.ok(!G.admin(null,a));
 const forged=G.upgradeWorld(copy(s)),f=forged.players.local;
 assert.equal(forged.adminSandbox,true);assert.equal(G.packLimit(forged,f),L.PACK_LIMIT);
 assert.match(G.command(forged,'local',{type:'admin-restock'}),/solo/);
 const n=G.newExpedition(),p=G.join(n,'local');n.adminSandbox=true;p.admin=true;p.pack.wood=1;
 assert.match(G.command(n,'local',{type:'admin-restock'}),/solo/);assert.equal(p.pack.wood,1);
 const q=G.join(s,'other');assert.ok(!G.admin(s,q));assert.ok(!G.admin(s,a));
 assert.match(G.restockAdmin(s,a),/solo/);
});
test('explicit admin resume preserves consumed resources, world and tools; invalid or survival saves cannot activate',()=>{
 const {s,a}=fixture();act(s,a,'build','woodtable',17,14);
 a.pack.wood=12;a.tools=['axe'];a.bucket=2;
 const saved=copy(s),r=G.resumeAdminWorld(saved),p=r.players.local;
 assert.ok(G.admin(r,p));assert.equal(p.pack.wood,12);assert.deepEqual(p.tools,['axe']);assert.equal(p.bucket,2);
 assert.equal(G.cell(r,17,14).structure,'woodtable');
 assert.equal(G.resumeAdminWorld(null),null);
 const normal=G.newExpedition();G.join(normal,'local');
 assert.equal(G.resumeAdminWorld(copy(normal)),null);
 const wrong=copy(s);wrong.players.local.id='p1';assert.equal(G.resumeAdminWorld(wrong),null);
 const bad=copy(s);bad.players.local.pack.wood=-1;assert.equal(G.resumeAdminWorld(bad),null);
 const mixed=copy(s);mixed.players.other=copy(a);assert.equal(G.resumeAdminWorld(mixed),null);
});
test('E2E: unlocked construction and real FIFO consume resources, keep obstacles and respect station access',()=>{
 const {s,a}=fixture();
 act(s,a,'build','woodtable',17,14);
 assert.equal(a.pack.wood,G.ADMIN_STOCK-3);assert.equal(a.pack.stone,G.ADMIN_STOCK-2);
 const before=a.pack.wood,plank=a.pack.plank;
 assert.equal(R.queueMax(G,s,a,17,14,'boards'),R.LIMIT);
 assert.equal(G.command(s,'local',{type:'production-add',x:17,y:14,recipe:'boards',count:2}),'');
 G.tick(s,.5);assert.equal(a.pack.wood,before);assert.equal(a.pack.plank,plank);
 for(let i=0;i<7;i++)G.tick(s,.5);
 assert.equal(G.command(s,a.id,{type:'production-take',x:17,y:14}),'');
 assert.equal(a.pack.wood,before-2);assert.equal(a.pack.plank,plank+6);assert.equal(R.orders(a).length,0);
 act(s,a,'build','stonewall',18,13);
 assert.equal(G.cell(s,18,13).structure,'stonewall');
 assert.match(G.build(s,a,17,12,'floor'),/przeszkodę/);
 assert.match(G.build(s,a,17,14,'wall'),/zajęte/);
 assert.match(G.build(s,a,0,-1,'wall'),/budować/);
 a.pack.wood=0;assert.match(G.build(s,a,16,14,'floor'),/Brak surowców/);
 assert.equal(G.command(s,'local',{type:'admin-restock'}),'');
 assert.equal(a.pack.wood,G.ADMIN_STOCK);
 a.x=0;a.y=0;assert.match(R.process(G,s,a,17,14,'boards'),/Podejdź/);
});
test('Admin unlimited carrying is consistent for withdrawals, collection, trade and weight-growing recipes; stores stay limited',()=>{
 const {s,a}=fixture();
 assert.ok(G.canCarry(s,a,{kind:'wood',amount:20}));assert.ok(G.receive(s,a,{kind:'wood',amount:20}));
 assert.equal(a.pack.wood,G.ADMIN_STOCK+20);
 act(s,a,'build','storage',17,14);
 const stock=G.cell(s,17,14).inventory;
 assert.match(G.transferStock(s,a,17,14,'deposit','wood',1000),/miejsca/);
 assert.equal(G.transferStock(s,a,17,14,'deposit','wood',5),'');assert.equal(stock.wood,5);
 assert.equal(G.transferStock(s,a,17,14,'withdraw','wood',5),'');assert.equal(stock.wood,0);
 act(s,a,'build','market',18,13);
 const coins=a.pack.coin;assert.equal(G.command(s,'local',{type:'sell',grade:3}),'');assert.equal(a.pack.coin,coins+G.PRICES[3]);
 assert.equal(G.command(s,'local',{type:'buy',item:'food'}),'');
 // Actual water filter recipe has positive carrying-weight growth when pouring.
 const t={x:17,y:15};assert.equal(G.build(s,a,t.x,t.y,'waterfilter'),'');
 a.x=18;a.y=15;a.bucket=3;
 assert.equal(R.queueMax(G,s,a,t.x,t.y,'pour'),3);
 assert.equal(G.command(s,'local',{type:'production-add',...t,recipe:'pour',count:1}),'');
 const water=a.pack.raw_water;G.tick(s,.5);G.tick(s,.5);
 assert.equal(G.command(s,a.id,{type:'production-take',...t}),'');
 assert.equal(a.pack.raw_water,water+1);assert.equal(a.bucket,2);
 const normal=G.newExpedition(),n=G.join(normal,'local');n.pack.coin=L.PACK_LIMIT;
 assert.equal(G.canCarry(normal,n,{kind:'wood',amount:1}),false);
 assert.equal(G.receive(normal,n,{kind:'wood',amount:1}),false);
});
test('E2E real HTTP LAN refuses forged admin join, flags and restock commands',async()=>{
 const {server,world}=createServer();
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 const base='http://127.0.0.1:'+server.address().port;
 try{
  const {status,data}=await request(base,'/api/join',{id:'local',name:'Admin?',admin:true,adminSandbox:true,mode:'admin',pack:{wood:1000}});
  assert.equal(status,200);assert.notEqual(data.id,'local');
  const p=world.players[data.id];assert.equal(G.admin(world,p),false);assert.equal(L.weight(p.pack),0);
  for(const body of [{type:'admin-restock'},{type:'admin-restock',admin:true,id:'local',amount:1000},{type:'set-mode',mode:'admin'}]){
   assert.equal((await request(base,'/api/action',body,data.token)).status,400);
  }
  assert.equal(L.weight(p.pack),0);assert.equal(G.packLimit(world,p),600);
  const state=(await request(base,'/api/state',undefined,data.token)).data;
  assert.equal(state.adminSandbox,undefined);assert.equal(state.players[data.id].pack.wood,0);
 }finally{await new Promise(resolve=>server.close(resolve));}
});

test('placement preview and actual authority give identical errors without consuming materials or changing terrain',()=>{
 const {s,a}=fixture(),before=JSON.stringify(s);
 for(const [x,y,id] of [[17,12,'floor'],[17,13,'wall'],[17,14,'roof'],[-1,0,'wall'],[17,14,'unknown']]){
  const error=G.buildError(s,a,x,y,id);assert.ok(error,[x,y,id].join(','));
  assert.equal(G.build(s,a,x,y,id),error);
 }
 assert.equal(JSON.stringify(s),before);
 assert.equal(G.buildError(s,a,17,14,'woodtable'),'');
 a.pack.wood=0;assert.match(G.buildError(s,a,17,14,'woodtable'),/Brak surowców/);
 assert.equal(G.restockAdmin(s,a),'');assert.equal(G.build(s,a,17,14,'woodtable'),'');
 assert.match(G.buildError(s,a,17,14,'woodtable'),/zajęte/);
 assert.equal(G.buildError(s,a,17,14,'roof'),'');
 const n=G.newExpedition(),p=G.join(n,'local');assert.match(G.buildError(n,p,18,13,'stonewall'),/poziom/);
});

test('all nineteen new crafting recipes accept Admin stock, use real input/output, and advance specialty practice',()=>{
 assert.equal(Object.keys(R.MOD_RECIPES).length,19);
 for(const [id,r] of Object.entries(R.MOD_RECIPES)){
  const {s,a}=fixture(),station=Object.keys(R.STATIONS).find(k=>R.STATIONS[k].recipes.includes(id));
  G.editCell(s,17,14).structure=station;
  assert.ok(R.queueMax(G,s,a,17,14,id)>=1,id);
  const old=copy(a.pack);
  assert.equal(G.command(s,'local',{type:'production-add',x:17,y:14,recipe:id,count:1}),'',id);
  for(let i=0;i<500&&R.orders(a).length;i++)G.tick(s,.5);
  assert.equal(G.command(s,a.id,{type:'production-take',x:17,y:14}),'');
 assert.equal(R.orders(a).length,0,id);
  for(const [k,n] of Object.entries(r.input))assert.equal(a.pack[k],old[k]-n+(r.output[k]||0),id+' input '+k);
  for(const [k,n] of Object.entries(r.output))assert.equal(a.pack[k],old[k]+n-(r.input[k]||0),id+' output '+k);
  assert.equal(a.practice[r.discipline],1,id);
 }
});
test('freshness, hydration and quality trade remain active in Admin; expired supplies can be replenished',()=>{
 const {s,a}=fixture();
 assert.equal(a.thirst,100);
 assert.ok(Object.keys(R.PERISHABLE).every(k=>a.freshUntil[k]>s.time));
 const before=a.freshUntil.fish;a.pack.fish=50;assert.equal(G.restockAdmin(s,a),'');
 assert.equal(a.pack.fish,G.ADMIN_STOCK);assert.equal(a.freshUntil.fish,before);
 s.time=before+.1;R.ageWorld(G,s);assert.equal(a.pack.fish,0);assert.ok(a.pack.spoiled_food>G.ADMIN_STOCK);
 assert.equal(G.restockAdmin(s,a),'');assert.equal(a.pack.fish,G.ADMIN_STOCK);assert.ok(a.freshUntil.fish>s.time);
 a.thirst=20;const water=a.pack.clean_water;
 assert.equal(G.command(s,'local',{type:'drink',item:'clean_water'}),'');assert.equal(a.thirst,55);assert.equal(a.pack.clean_water,water-1);
 act(s,a,'build','market',18,13);
 const coins=a.pack.coin,rope=a.pack.rope_q2;
 assert.equal(G.command(s,'local',{type:'sell-crafted',item:'rope_q2'}),'');
 assert.equal(a.pack.rope_q2,rope-1);assert.equal(a.pack.coin,coins+R.CRAFT_PRICES.rope*3);
});
