'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const G=require('./engine.js'),{createServer}=require('./server.js');
/** Place a solid boulder one unit from spawn. */
function fixture(){
 const s=G.newExpedition(),a=G.join(s,'local'),c=G.editCell(s,18,13);
 c.node={type:'rock',amount:3};
 return {s,a,c};
}
/** Drive a bounded amount of simulation time with fresh input. */
function drive(s,dx,dy,dt){
 assert.equal(G.command(s,'local',{type:'steer',dx,dy}),'');
 G.tick(s,dt);
}
function near(x,y){assert.ok(Math.abs(x-y)<1e-7,x+' != '+y);}
test('sub-tile stop and normalized diagonal speed, invalid input and lost connection',()=>{
 const {s,a}=fixture();
 drive(s,-1,-1,.1);near(Math.hypot(a.x-17,a.y-13),.25);
 const x=a.x;drive(s,0,0,.2);near(a.x,x);assert.ok(!a.walking);
 assert.ok(G.command(s,'local',{type:'steer',dx:100,dy:NaN}));
 drive(s,-1,0,.2);G.tick(s,.5);G.tick(s,.1);near(a.x,x-1);
 G.command(s,'local',{type:'crouch',active:true});drive(s,-1,0,.2);near(a.x,x-1.25);
});
test('jump onto a rock, save and load there, crouch, jump again, walk off',()=>{
 const {s,a}=fixture();G.command(s,'local',{type:'jump'});
 drive(s,1,0,.4);drive(s,0,0,.3);near(a.x,18);near(a.lift,.521);assert.ok(a.onRock);
 const copy=G.upgradeWorld(JSON.parse(JSON.stringify(s))),p=copy.players.local;
 G.command(copy,'local',{type:'crouch',active:true});G.tick(copy,.3);near(p.bend,1);
 G.command(copy,'local',{type:'jump'});assert.equal(p.vy,0);
 G.command(copy,'local',{type:'crouch',active:false});G.command(copy,'local',{type:'jump'});
 G.tick(copy,.3);assert.ok(p.lift>1.1&&!p.onRock);
 G.tick(copy,.5);assert.ok(p.onRock);
 drive(copy,1,0,.4);drive(copy,0,0,.4);near(p.lift,0);assert.ok(!p.onRock);
});
test('a boulder stops walking, allows jumping from contact and loses support on break',()=>{
 const {s,a,c}=fixture();
 drive(s,1,0,.5);assert.ok(a.x>17.5&&a.x<17.6);near(a.lift,0);
 G.command(s,'local',{type:'jump'});drive(s,1,0,.34);drive(s,0,0,.38);assert.ok(a.onRock);
 a.tools=['pick'];c.node.amount=1;
 assert.equal(G.strikeRock(s,a,18,13),'');G.tick(s,.1);assert.ok(!a.onRock&&a.vy<0);
 G.tick(s,.5);assert.equal(a.lift,0);
});
test('low frame rates cannot tunnel through a wall or the portal boundary',()=>{
 const {s,a,c}=fixture();delete c.node;c.structure='wall';
 G.command(s,'local',{type:'jump'});drive(s,1,0,.5);assert.ok(a.x<17.5);
 a.x=30;a.y=3;drive(s,1,0,.5);assert.ok(a.x<30.5);
});
test('LAN sends directions only, both sessions see the authoritative landing',async t=>{
 const {server,world}=createServer();
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));t.after(()=>server.close());
 const url='http://127.0.0.1:'+server.address().port+'/api/';
 const request=(route,body,token)=>fetch(url+route,{method:body?'POST':'GET',headers:{Authorization:'Bearer '+token},body:JSON.stringify(body)});
 const one=await (await request('join',{name:'A'})).json(),two=await (await request('join',{name:'B'})).json();
 G.editCell(world,18,13).node={type:'rock',amount:3};
 assert.equal((await request('action',{type:'steer',dx:2,dy:1},one.token)).status,400);
 await request('action',{type:'jump'},one.token);
 await request('action',{type:'steer',dx:1,dy:0,x:35,dt:100},one.token);
 for(let i=0;i<10;i++)G.tick(world,.1);
 const result=await (await request('state',undefined,two.token)).json();
 near(result.players[one.id].x,18);assert.ok(result.players[one.id].onRock);
 near(result.players[two.id].x,17);
});
test('a zero-duration preview cannot change player pose or motion flags',()=>{
 const {s,a}=fixture(),before=JSON.stringify(a);G.movePlayer(s,a,0);assert.equal(JSON.stringify(a),before);
});
