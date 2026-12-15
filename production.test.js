'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),G=require('./engine.js'),R=G.Processing;
/** Set up an adjacent real station. */
function fixture(){const s=G.createWorld(),a=G.join(s,'p');a.x=17;a.y=13;G.editCell(s,17,12).structure='woodtable';a.pack.wood=5;return{s,a};}
/** Issue an authoritative production command. */
function add(s,a,count,mode='exact',target=0){return G.command(s,a.id,{type:'production-add',x:17,y:12,recipe:'boards',count,mode,target});}
test('FIFO reservation, cancellation and target stock',()=>{const {s,a}=fixture();assert.equal(add(s,a,2),'');assert.equal(R.queueMax(G,s,a,17,12,'boards'),3);assert.equal(R.targetBatches(G,s,a,'boards',9),1);assert.equal(add(s,a,0,'target',9),'');assert.equal(a.pack.wood,5);assert.equal(R.cancel(a,R.orders(a)[1].id),'');assert.equal(R.queueMax(G,s,a,17,12,'boards'),3);});
test('E2E time, pause, persistence and completion',()=>{let {s,a}=fixture();assert.equal(add(s,a,2),'');G.tick(s,.5);assert.equal(a.pack.plank,0);a.productionPaused=true;G.tick(s,.5);assert.equal(R.orders(a)[0].elapsed,.5);a.productionPaused=false;s=G.upgradeWorld(JSON.parse(JSON.stringify(s)));a=s.players.p;for(let i=0;i<7;i++)G.tick(s,.5);assert.equal(a.pack.plank,6);assert.equal(a.pack.wood,3);assert.equal(R.orders(a).length,0);});
test('food conversion uses actual ledger and station',()=>{const {s,a}=fixture();G.editCell(s,17,12).structure='foodtable';a.pack.fish=2;assert.equal(R.enqueue(G,s,a,17,12,'fillet',2),'');for(let i=0;i<8;i++)G.tick(s,.5);assert.equal(a.pack.fish,0);assert.equal(a.pack.fillet,4);});
