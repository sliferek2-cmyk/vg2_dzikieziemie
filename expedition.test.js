'use strict';
const {walkToRange}=require('./test_walk.cjs');
const test=require('node:test'),assert=require('node:assert/strict');
const G=require('./engine'),E=require('./expedition'),{createServer}=require('./server');
/** Walk manually to a reachable tile, then execute the immediate action. */
function act(s,p,x,y,mode='interact',item){
 walkToRange(s,p,x,y);
 const error=G.command(s,p.id,{type:'act',mode,x,y,item});G.tick(s,.1);
 assert.equal(p.pending,null);return error;
}
test('from bare hands to the valley and back with real costs and no injected stock',()=>{
 const s=G.newExpedition(),a=G.join(s,'a'),b=G.join(s,'b');
 assert.deepEqual(a.tools,[]);assert.equal(a.equipped,null);
 assert.ok(Object.values(a.pack).every(v=>v===0));
 assert.equal(Object.keys(s.npcs).length,0);
 assert.equal(G.targets(s,c=>c.structure||c.floor||c.roof).length,0);
 assert.equal(G.pathfind(s,a,33,3,true),null);
 assert.equal(a.seen['4,11'],undefined);
 assert.ok(act(s,a,6,11));assert.equal(a.pack.copper,0);
 const get=(x,y)=>assert.equal(act(s,a,x,y),'',[x,y].join());
 get(17,12);assert.ok(act(s,b,17,12));assert.equal(b.pack.wood,0);
 get(18,12);get(16,13);get(16,11);get(19,11);
 for(const tool of ['axe','pick','shovel']){
  assert.equal(G.command(s,'a',{type:'make',tool}),'');
  assert.ok(G.command(s,'a',{type:'make',tool}));
 }
 get(14,8);get(20,8);
 assert.equal(act(s,a,17,11,'build','storage'),'');
 assert.equal(a.pack.wood,1);assert.equal(s.stock.wood,0);
 assert.equal(G.command(s,'a',{type:'transfer',kind:'wood',x:17,y:11,direction:'deposit',amount:1}),'');
 assert.equal(s.stock.wood,1);
 assert.equal(G.command(s,'a',{type:'transfer',kind:'wood',x:17,y:11,direction:'withdraw',amount:1}),'');
 assert.ok(act(s,a,18,11,'gate'));
 get(17,6);get(4,11);get(4,11);get(31,9);
 assert.deepEqual(s.expedition.pages,[0,1,2]);
 assert.ok(G.command(s,'a',{type:'transfer',kind:'wood',x:17,y:11,direction:'deposit',amount:1}));
 get(28,11);get(30,14);get(26,15);get(15,14);get(7,13);get(6,11);
 for(let i=0;i<65;i++)G.tick(s,.5);
 get(18,12);get(16,11);
 assert.equal(act(s,a,18,11,'gate'),'');
 get(18,11);get(18,11);assert.equal(s.expedition.stage,3);
 assert.equal(a.pack.copper,0);assert.equal(a.pack.iron,1);
 get(18,11);assert.equal(a.x,33);assert.ok(a.regions.includes('valley'));
 assert.equal(G.pathfind(s,a,30,5),null);
 const save=G.upgradeWorld(JSON.parse(JSON.stringify(s)));
 assert.equal(act(save,save.players.a,33,3),'');assert.equal(save.players.a.y,11);
 assert.equal(act(s,b,18,11),'');assert.equal(b.x,33);
});
test('expedition costs, original saves retain their tools',()=>{
 const s=G.newExpedition(),a=G.join(s,'a'),stock=s.stock;
 assert.equal(s.stock,stock);assert.equal(E.cost(s,'workshop',G.BUILD.workshop.cost).iron,2);
 assert.equal(G.L.add(a.pack,{wood:24},G.L.PACK_LIMIT),true);
 assert.match(act(s,a,18,12),/pełny/);assert.equal(G.cell(s,18,12).site.ready,0);
 const old=G.createWorld({demo:true});G.join(old,'a');assert.ok(G.upgradeWorld(old).players.a.tools.includes('pick'));
});
test('LAN: two independent empty packs, one claimed resource',async t=>{
 const {server,world}=createServer();
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 t.after(()=>server.close());
 const url='http://127.0.0.1:'+server.address().port+'/api/';
 const post=async(path,data,token)=>await (await fetch(url+path,{method:'POST',headers:{Authorization:'Bearer '+token},body:JSON.stringify(data)})).json();
 const players=await Promise.all(['Ada','Iga'].map(name=>post('join',{name})));
 for(const p of players)assert.deepEqual(p.state.players[p.id].tools,[]);
 await Promise.all(players.map(p=>post('action',{type:'act',mode:'interact',x:17,y:12},p.token)));
 G.tick(world,.1);
 assert.deepEqual(Object.values(world.players).map(a=>a.pack.wood).sort(),[0,3]);
});
