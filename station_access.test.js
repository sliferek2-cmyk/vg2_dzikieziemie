'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const G=require('./engine.js');
test('workshop craft targets the active station and spends the player inventory once',()=>{
 const s=G.newExpedition(),a=G.join(s,'local');
 a.pack.wood=3;a.pack.stone=2;
 G.editCell(s,17,14).structure='workshop';
 const craft=(x,y)=>G.command(s,a.id,{type:'craftNearby',x,y});
 assert.ok(craft(18,13));assert.ok(craft(17,18));
 assert.equal(a.pack.wood,3);
 assert.equal(craft(17,14),'');
 assert.equal(a.pack.tool,1);assert.equal(a.pack.wood,0);assert.equal(a.pack.stone,0);
 assert.ok(craft(17,14));assert.equal(a.pack.tool,1);
});
test('a different station of the same kind cannot complete an existing job',()=>{
 const s=G.newExpedition(),a=G.join(s,'local');
 for(const x of [17,21])G.editCell(s,x,14).structure='woodtable';
 a.pack.wood=1;
 assert.equal(G.command(s,a.id,{type:'production-add',recipe:'boards',x:17,y:14,count:1}),'');
 a.x=21;
 for(let i=0;i<8;i++)G.tick(s,.5);
 assert.equal(a.pack.wood,1);assert.equal(a.pack.plank,0);
 a.x=17;
 for(let i=0;i<8;i++)G.tick(s,.5);
 assert.equal(a.pack.wood,0);assert.equal(a.pack.plank,3);
});
