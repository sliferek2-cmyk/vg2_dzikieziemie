'use strict';
const test=require('node:test');
const assert=require('node:assert/strict');
const G=require('./engine.js');
const {createServer}=require('./server.js');

test('appearance validation and legacy save defaults',()=>{
 const s=G.createWorld({demo:true}),p=G.join(s,'a','Ada',{style:3,face:-2,coat:'1',skin:999});
 assert.deepEqual(p.look,{style:3,face:0,beard:0,coat:0,skin:0,hair:0,body:0,haircut:0,jaw:0,nose:0});
 for(const key of ['look','bend','lift','vy','gear'])delete p[key];
 G.upgradeWorld(s);
 assert.equal(p.look.face,0);
 assert.equal(p.gear,0);
 assert.equal(p.lift,0);
});

test('one jump per landing, crouch slows walking and blocks takeoff',()=>{
 const s=G.createWorld({demo:true}),p=G.join(s,'a');
 G.command(s,'a',{type:'jump'});
 G.tick(s,.3);
 assert(p.lift>.6);
 const v=p.vy;
 G.command(s,'a',{type:'jump'});
 assert.equal(p.vy,v);
 G.tick(s,.5);
 assert.equal(p.lift,0);
 G.command(s,'a',{type:'crouch',active:true});
 G.command(s,'a',{type:'jump'});
 G.command(s,'a',{type:'move',x:18,y:13});
 G.tick(s,.25);
 assert.equal(p.bend,1);
 assert.equal(p.lift,0);
 assert(p.x>17&&p.x<17.5);
});

test('one reservation per wanderer, save during taming, all jobs enabled',()=>{
 const s=G.createWorld({demo:true}),p=G.join(s,'a'),q=G.join(s,'b');
 s.npcs={};
 const food=s.stock.food,cmd={mode:'interact',x:22,y:17};
 assert.equal(G.perform(s,p,cmd),'');
 assert.match(G.perform(s,q,cmd),/oswajanie/);
 const copy=G.upgradeWorld(JSON.parse(JSON.stringify(s)));
 for(let i=0;i<9;i++)G.tick(copy,.5);
 assert.equal(copy.stock.food,food-4);
 assert.equal(Object.keys(copy.npcs).length,1);
 const recruit=Object.values(copy.npcs)[0];
 for(const job of Object.keys(G.JOBS))assert(recruit.priorities[job]>0);
});

test('workshop requires proximity, talent and gear do not alter crop prices',()=>{
 const s=G.createWorld({demo:true}),p=G.join(s,'a');
 const prices=[...G.PRICES];
 assert(G.command(s,'a',{type:'craftNearby'}));
 assert(G.command(s,'a',{type:'gear'}));
 p.x=18;p.y=12;
 G.gain(p,'craft',15);
 assert.equal(G.command(s,'a',{type:'talent',skill:'craft'}),'');
 const wood=s.stock.wood;
 assert.equal(G.command(s,'a',{type:'craftNearby'}),'');
 assert.equal(s.stock.wood,wood-2);
 assert.equal(s.stock.tool,1);
 assert.equal(G.command(s,'a',{type:'gear'}),'');
 assert.equal(p.gear,1);
 assert.deepEqual(G.PRICES,prices);
});

test('LAN transmits the selected face and motion to a second player',async()=>{
 const {server,world}=createServer({demo:true});
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 const base='http://127.0.0.1:'+server.address().port+'/api/';
 try{
  const a=await (await fetch(base+'join',{method:'POST',body:JSON.stringify({name:'Anna',look:{style:2}})})).json();
  const b=await (await fetch(base+'join',{method:'POST',body:'{}'})).json();
  await fetch(base+'action',{method:'POST',headers:{Authorization:'Bearer '+a.token},body:'{"type":"jump"}'});
  G.tick(world,.2);
  const state=await (await fetch(base+'state',{headers:{Authorization:'Bearer '+b.token}})).json();
  assert.equal(state.players[a.id].look.style,2);
  assert(state.players[a.id].lift>0);
 }finally{await new Promise(resolve=>server.close(resolve));}
});

test('new body, haircut, jaw and nose choices persist and invalid indexes migrate safely',()=>{
 const s=G.createWorld({demo:true}),p=G.join(s,'custom','Ada',{body:3,haircut:2,jaw:1,nose:2});
 assert.equal(p.look.body,3);assert.equal(p.look.haircut,2);assert.equal(p.look.jaw,1);assert.equal(p.look.nose,2);
 const copy=G.upgradeWorld(JSON.parse(JSON.stringify(s)));
 assert.deepEqual(copy.players.custom.look,p.look);
 assert.equal(G.appearance({body:9,haircut:-1,nose:1.5}).body,0);
 assert.equal(G.appearance({body:9,haircut:-1,nose:1.5}).haircut,0);
 assert.equal(G.appearance({body:9,haircut:-1,nose:1.5}).nose,0);
});
