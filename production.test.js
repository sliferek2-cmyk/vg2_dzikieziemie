'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),G=require('./engine.js'),R=G.Processing;
/** Set up an adjacent real station. */
function fixture(){const s=G.createWorld(),a=G.join(s,'p');a.x=17;a.y=13;G.editCell(s,17,12).structure='woodtable';a.pack.wood=5;return{s,a};}
/** Issue an authoritative production command. */
function add(s,a,count,mode='exact',target=0){return G.command(s,a.id,{type:'production-add',x:17,y:12,recipe:'boards',count,mode,target});}
test('FIFO reservation, cancellation and target stock',()=>{const {s,a}=fixture();assert.equal(add(s,a,2),'');assert.equal(R.queueMax(G,s,a,17,12,'boards'),3);assert.equal(R.targetBatches(G,s,a,'boards',9),1);assert.equal(add(s,a,0,'target',9),'');assert.equal(a.pack.wood,5);assert.equal(R.cancel(a,R.orders(a)[1].id),'');assert.equal(R.queueMax(G,s,a,17,12,'boards'),3);});
test('E2E time, pause, persistence and completion',()=>{let {s,a}=fixture();assert.equal(add(s,a,2),'');G.tick(s,.5);assert.equal(a.pack.plank,0);a.productionPaused=true;G.tick(s,.5);assert.equal(R.orders(a)[0].elapsed,.5);a.productionPaused=false;s=G.upgradeWorld(JSON.parse(JSON.stringify(s)));a=s.players.p;for(let i=0;i<7;i++)G.tick(s,.5);assert.equal(a.pack.plank,0);assert.equal(G.cell(s,17,12).products.plank,6);assert.equal(a.pack.wood,3);assert.equal(R.orders(a).length,0);});
test('food conversion uses actual ledger and station',()=>{const {s,a}=fixture();G.editCell(s,17,12).structure='foodtable';a.pack.fish=2;assert.equal(R.enqueue(G,s,a,17,12,'fillet',2),'');for(let i=0;i<8;i++)G.tick(s,.5);assert.equal(a.pack.fish,0);assert.equal(G.cell(s,17,12).products.fillet,4);});
test('ten independent stacks, no partial deposit or spending, saved pause and automatic restart',()=>{
 let {s,a}=fixture();
 const c=G.cell(s,17,12);
 c.products={plank:998};
 assert.deepEqual(R.slots(c.products).map(v=>v.count),[100,100,100,100,100,100,100,100,100,98]);
 assert.ok(R.canDeposit(c,{plank:2}));
 assert.ok(!R.canDeposit(c,{plank:2,rope:1}));
 assert.ok(!R.canDeposit({products:{rope:901}},{rope_q1:1}));
 assert.equal(add(s,a,1),'');
 a.x=15;
 for(let i=0;i<8;i++)G.tick(s,.5);
 assert.match(a.production[0].status,/Brak miejsca/);
 assert.equal(a.pack.wood,5);assert.equal(c.products.plank,998);
 s=G.upgradeWorld(JSON.parse(JSON.stringify(s)));a=s.players.p;a.x=17;
 const take=count=>G.command(s,a.id,{type:'production-take',x:17,y:12,item:'plank',count});
 assert.ok(take(101));assert.ok(take(-1));assert.ok(take(0.5));
 assert.equal(take(1),'');
 for(let i=0;i<4;i++)G.tick(s,.5);
 assert.equal(a.pack.wood,4);assert.equal(a.pack.plank,1);
 assert.equal(G.cell(s,17,12).products.plank,1000);assert.equal(a.production.length,0);
 assert.match(G.command(s,a.id,{type:'act',mode:'demolish',x:17,y:12}),/Odbierz produkty/);
});
test('partial pickup respects weight and target includes local output',()=>{
 const {s,a}=fixture(),c=G.cell(s,17,12);
 c.products={plank:100};
 assert.equal(R.targetBatches(G,s,a,'boards',100,17,12),0);
 a.pack=G.L.empty();a.pack.coin=G.L.PACK_LIMIT-2*G.L.WEIGHTS.plank;
 const take=()=>G.command(s,a.id,{type:'production-take',x:17,y:12});
 assert.equal(take(),'');assert.equal(a.pack.plank,2);
 assert.ok(take());assert.equal(c.products.plank,98);
});
test('unclaimed fillets expire in the station and retain their original deadline',()=>{
 const {s,a}=fixture(),c=G.cell(s,17,12);
 c.structure='foodtable';a.pack.fish=1;R.ageWorld(G,s);
 const deadline=a.freshUntil.fish;s.time=30;
 assert.equal(R.enqueue(G,s,a,17,12,'fillet',1),'');
 for(let i=0;i<4;i++)G.tick(s,.5);
 assert.equal(c.freshUntil.fillet,deadline);
 s.time=deadline;R.ageWorld(G,s);
 assert.equal(c.products.fillet,0);assert.equal(c.products.spoiled_food,2);
});
