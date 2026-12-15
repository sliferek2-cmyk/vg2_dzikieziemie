/* Unit and integration tests for real puddle topography and wet clothing. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),P=require('./tree_physics.js'),G=require('./engine.js'),C=G.Climate;
/** Select an actual unobstructed forest depression from the generated world. */
function findBasin(s){for(let y=1;y<G.H-1;y++)for(let x=1;x<G.W-1;x++){const b=P.basin(x,y);if(b&&G.biome(x,y)==='forest'&&G.walkable(s,x,y)&&!G.cell(s,x,y).node&&!G.cell(s,x,y).structure)return b;}throw Error('No forest basin');}
/** Numerical comparison for shared ground/water coordinates. */
function close(a,b,tol=1e-8){assert.ok(Math.abs(a-b)<=tol,a+' != '+b);}
test('potential basin floor is below all eight rim vertices; initial summer is dry',()=>{
 const s=G.createWorld({climateMode:'trial'}),b=findBasin(s);close(P.terrainVertex(b.x,b.z),b.floor);close(P.terrainHeight(b.x,b.z),b.floor);assert.ok(b.floor<P.baseTerrainHeight(b.x,b.z));assert.ok(b.capacity>=.09);
 assert.equal(P.basin(b.x,b.z),b);assert.equal(P.basin(17,13),null);assert.equal(P.terrainTriangles(b.x,b.z).length,8);
 for(const tri of P.terrainTriangles(b.x,b.z)){const x=tri.reduce((n,p)=>n+p[0],0)/3,y=tri.reduce((n,p)=>n+p[1],0)/3,z=tri.reduce((n,p)=>n+p[2],0)/3;close(P.terrainHeight(x,z),y);}
 assert.equal(G.environment(s,b.x,b.z).waterLevel,null);assert.equal(G.terrainBasin(b.x,b.z,G.climateProfile(s).basinShape),null);
});
test('real horizontal water clipped inside the dry basin expands as it fills and cannot overflow',()=>{
 const b=findBasin(G.createWorld({climateMode:'trial'})),small=P.puddleTriangles(b.x,b.z,b.floor+.02),big=P.puddleTriangles(b.x,b.z,b.floor+.08);
 /** Compute projected water area of a triangulated polygon. */
 const area=ts=>ts.reduce((n,[a,c,d])=>n+Math.abs((c[0]-a[0])*(d[2]-a[2])-(c[2]-a[2])*(d[0]-a[0]))/2,0);
 assert.ok(small.length&&big.length);assert.ok(area(big)>area(small));assert.equal(P.puddleTriangles(b.x,b.z,b.floor).length,0);
 for(const p of big.flat()){close(p[1],b.floor+.08);assert.ok(P.terrainHeight(p[0],p[2])<=p[1]+1e-8);}
 for(const p of P.puddleTriangles(b.x,b.z,b.rim+100).flat())close(p[1],b.rim);
});
test('only actual liquid contact wets clothing instantly; rain and shelter change wetness over time',()=>{
 const dry={weather:'sun',night:false,sheltered:false,frozen:false};assert.equal(C.clampWetness(NaN),0);assert.equal(C.clampWetness(120),100);
 assert.equal(C.wetStatus(0),'Suche');assert.equal(C.wetStatus(5),'Wilgotne');assert.equal(C.wetStatus(25),'Mokre');assert.equal(C.wetStatus(70),'Przemoczone');
 assert.ok(C.wetClothing(0,dry,.06,.1)>=25);assert.equal(C.wetClothing(0,dry,0,.1),0);
 close(C.wetClothing(0,{...dry,weather:'rain'},0,1),1.8);close(C.wetClothing(50,{...dry,weather:'rain',sheltered:true},0,1),47.8);
 assert.equal(C.wetClothing(99,dry,.12,1),100);assert.equal(C.wetClothing(1,dry,0,1),0);
});
test('continuous contact is zero on the rim and positive below the same water plane',()=>{
 const s=G.createWorld({climateMode:'trial'}),b=findBasin(s);s.time=450;G.syncClimate(s,false);const e=G.environment(s,b.x,b.z);
 assert.ok(e.puddleDepth>0&&e.waterLevel<=b.rim);close(G.waterContact(s,b.x,b.z),e.puddleDepth);
 assert.equal(G.waterContact(s,b.x-.5,b.z-.5),0);
 G.editCell(s,b.x,b.z).floor=true;assert.equal(G.waterContact(s,b.x,b.z),0);assert.equal(G.environment(s,b.x,b.z).waterLevel,null);close(P.terrainHeight(b.x,b.z),b.floor);
});
test('authoritative player and NPC movement respects snow, drift, shelter and crouch',()=>{
 const s=G.createWorld({climateMode:'trial'});let p;for(let y=1;y<G.H-1;y++)for(let x=11;x<24;x++)if(G.walkable(s,x,y)&&G.walkable(s,x-1,y)&&G.environment(s,x,y).snow===0&&C.site(x,y).drift>.7)p={x,y};assert.ok(p);
 const a={x:p.x-.2,y:p.y,path:[p],npc:false},n={...a,npc:true,path:[p]},c={...a,crouching:true,path:[p]};
 const dry=G.movementSpeed(s,a,p);s.time=750;G.syncClimate(s,false);const snow=G.movementSpeed(s,a,p);
 assert.ok(snow<dry*.65);close(G.movementSpeed(s,n,p)/snow,2.45/4.7);close(G.movementSpeed(s,c,p)/snow,1.95/4.7);
 G.advance(s,a,.02);close(a.x,p.x-.2+snow*.02);assert.ok(G.movementSpeed(s,a,p)<dry);
 G.editCell(s,p.x,p.y).roof=true;close(G.movementSpeed(s,a,p),dry);
});
test('E2E: route into puddle after rain, wet player and NPC, save and dry under shelter',()=>{
 const s=G.createWorld({climateMode:'trial'}),b=findBasin(s),a=G.join(s,'p'),n=G.actor('n','NPC',b.x,b.z,true);s.npcs={n};s.time=975;G.syncClimate(s,false);
 a.x=b.x-.49;a.y=b.z;n.priorities={};a.path=[{x:b.x,y:b.z}];G.tick(s,.25);assert.equal(a.x,b.x);assert.ok(a.clothingWetness>=25);assert.ok(n.clothingWetness>=25);
 const saved=G.upgradeWorld(JSON.parse(JSON.stringify(s)));close(saved.players.p.clothingWetness,a.clothingWetness);close(saved.npcs.n.clothingWetness,n.clothingWetness);
 const old=JSON.parse(JSON.stringify(s));delete old.players.p.clothingWetness;delete old.npcs.n.clothingWetness;G.upgradeWorld(old);assert.equal(old.players.p.clothingWetness,0);assert.equal(old.npcs.n.clothingWetness,0);
 G.editCell(s,b.x,b.z).roof=true;const wet=a.clothingWetness;for(let i=0;i<200;i++)G.tick(s,.25);assert.ok(wet>0);assert.equal(a.clothingWetness,0);
});
test('E2E LAN: server publishes authoritative wetness and rejects a client spoofing it',async()=>{
 const {server,world}=require('./server.js').createServer({climateMode:'trial'});await new Promise(r=>server.listen(0,'127.0.0.1',r));const base='http://127.0.0.1:'+server.address().port;
 try{const joined=await (await fetch(base+'/api/join',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({name:'Tester'})})).json(),b=findBasin(world),a=world.players[joined.id],headers={Authorization:'Bearer '+joined.token,'Content-Type':'application/json'};world.time=975;a.x=b.x;a.y=b.z;G.tick(world,.25);
 const reject=await fetch(base+'/api/action',{method:'POST',headers,body:JSON.stringify({type:'wetness',clothingWetness:0})});assert.equal(reject.status,400);
 const saved=await (await fetch(base+'/api/state',{headers})).json();assert.ok(saved.players[joined.id].clothingWetness>=25);assert.ok(G.waterContact(saved,b.x,b.z)>0);
 }finally{await new Promise(r=>server.close(r));}
});
