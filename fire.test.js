/* Weather-driven fire, fuel, exact production progress and authoritative inventory. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),G=require('./engine.js'),F=G.Fire,C=G.Climate;
/** Compare numeric state within floating-point tolerance. */
function close(a,b,tol=1e-7){assert.ok(Math.abs(a-b)<=tol,a+' != '+b);}
/** Construct a paid fire with a dry log. */
function burning(id){const f=F.normalize(id);assert.ok(F.addFuel(f,0));assert.equal(F.ignite(id,f,{weather:'sun'}),'');return f;}
/** Place a fixture station on an empty forest cell with an adjacent player. */
function fixture(id='campfire',roof=false){
 const s=G.createWorld({climateMode:'trial'}),a=G.join(s,'p');s.npcs={};a.x=17;a.y=13;const c=G.editCell(s,18,13);delete c.node;c.structure=id;c.roof=roof;c.fire=F.normalize(id);
 Object.assign(a.pack,{wood:8,egg:3,clay:4});return {s,a,c,x:18,y:13};
}
/** Use the real public game command route. */
function cmd(f,action,recipe){return G.command(f.s,f.a.id,{type:'fire',x:f.x,y:f.y,action,recipe});}
/** Advance ordinary simulation ticks without advancing unrelated test clocks manually. */
function step(s,seconds,rate=1){for(let left=seconds;left>1e-8;left-=.25)G.tick(s,Math.min(.25,left),rate);}
test('fire definitions, normalization, bounded fuel and safe recipes',()=>{
 assert.equal(F.type('toString'),null);assert.equal(F.recipeFor('torch','roast'),null);assert.equal(F.recipeFor('oven','brick').seconds,45);
 assert.deepEqual(F.normalize('campfire'),{fuel:0,moisture:0,lit:false,burnLeft:0,heat:0,job:null});
 const f=F.normalize('campfire',{fuel:99,moisture:120,lit:true,burnLeft:-5,job:{recipe:'brick',progress:99}});
 assert.equal(f.fuel,8);assert.equal(f.moisture,100);assert.equal(f.lit,false);assert.equal(f.job,null);assert.equal(F.addFuel(f,0),false);
 assert.equal(F.limit(Infinity,100),0);assert.equal(F.occupied(f),true);assert.equal(F.status(f),'Zgaszone');
});
test('rain extinguishes by type, snow slower, roof and enclosed oven protect',()=>{
 for(const [id,seconds] of [['torch',10],['campfire',25],['hearth',40]]){
  const rain=burning(id),snow=burning(id),roof=burning(id);
  F.weatherStep(id,rain,{weather:'rain'},seconds-.25);assert.equal(rain.lit,true);F.weatherStep(id,rain,{weather:'rain'},.25);assert.equal(rain.lit,false);
  F.weatherStep(id,snow,{weather:'snow',frozen:true},seconds);assert.equal(snow.lit,true);F.weatherStep(id,roof,{weather:'rain',sheltered:true},seconds*4);assert.equal(roof.heat,100);
 }
 const oven=burning('oven');F.weatherStep('oven',oven,{weather:'rain'},600);assert.equal(oven.heat,100);assert.equal(F.exposed('oven',{weather:'rain'}),false);
});
test('wet fuel cannot ignite; roof drying and mixing are deterministic; wind prevents open ignition',()=>{
 const f=F.normalize('campfire');assert.equal(F.incomingMoisture('campfire',{weather:'rain'}),80);assert.equal(F.incomingMoisture('campfire',{weather:'snow'}),35);
 assert.equal(F.incomingMoisture('oven',{weather:'rain'}),0);
 F.addFuel(f,0);F.weatherStep('campfire',f,{weather:'rain'},10);close(f.moisture,40);assert.match(F.ignite('campfire',f,{weather:'rain'}),/Mokry/);assert.equal(f.fuel,1);
 F.addFuel(f,80);close(f.moisture,60);F.weatherStep('campfire',f,{weather:'rain',sheltered:true},18);close(f.moisture,15);
 assert.match(F.ignitionReason('campfire',f,{weather:'wind'}),/wiatr/);assert.equal(F.ignite('campfire',f,{weather:'wind',sheltered:true}),'');assert.equal(f.fuel,1);assert.equal(F.status(f),'Płonie');
});
test('fuel burn is exact, weak heat pauses production, dry next log only when needed',()=>{
 const f=burning('torch');F.addFuel(f,0);F.burnStep('torch',f,{weather:'sun'},60.5);close(f.burnLeft,59.5);assert.equal(f.fuel,0);
 F.burnStep('torch',f,{weather:'wind'},47.6);assert.equal(f.lit,false);
 const hearth=burning('hearth');hearth.job={recipe:'brick',progress:0};hearth.heat=29;F.burnStep('hearth',hearth,{weather:'sun'},5);assert.equal(hearth.job.progress,0);
 hearth.heat=100;F.burnStep('hearth',hearth,{weather:'sun'},45);assert.deepEqual(F.output(hearth),{brick:2});F.extinguish(hearth);assert.equal(hearth.job.progress,45);
});
test('actual engine: exposed campfire extinguishes, covered oven continues, save migration resumes paid job',()=>{
 const f=fixture(),{s,a,c}=f;assert.equal(cmd(f,'fuel'),'');assert.equal(a.pack.wood,7);assert.equal(cmd(f,'ignite'),'');assert.equal(cmd(f,'produce','roast'),'');assert.equal(a.pack.egg,2);
 step(s,5);const progress=c.fire.job.progress;assert.equal(progress,5);
 s.time=330;G.syncClimate(s,false);step(s,26);assert.equal(c.fire.lit,false);assert.ok(c.fire.job.progress>=progress&&c.fire.job.progress<20);const stopped=c.fire.job.progress;step(s,5);close(c.fire.job.progress,stopped);
 const loaded=G.upgradeWorld(JSON.parse(JSON.stringify(s)));assert.equal(G.cell(loaded,18,13).fire.job.progress,stopped);
 c.roof=true;assert.equal(cmd(f,'fuel'),'');assert.equal(cmd(f,'ignite'),'');step(s,20);assert.deepEqual(F.output(c.fire),{food:2});const food=a.pack.food;assert.equal(cmd(f,'collect'),'');assert.equal(a.pack.food,food+2);assert.notEqual(cmd(f,'collect'),'');
 const o=fixture('oven');assert.equal(cmd(o,'fuel'),'');assert.equal(cmd(o,'ignite'),'');assert.equal(cmd(o,'produce','brick'),'');o.s.time=330;G.syncClimate(o.s,false);step(o.s,45);assert.deepEqual(F.output(o.c.fire),{brick:2});assert.equal(o.c.fire.lit,true);
});
test('commands reject distant actors, invalid recipes, duplicate payment and unsafe demolition',()=>{
 const f=fixture(),{s,a,c}=f;const before=a.pack.wood;a.x=0;assert.match(cmd(f,'fuel'),/Podejdź/);assert.equal(a.pack.wood,before);a.x=17;
 assert.notEqual(cmd(f,'produce','toString'),'');assert.equal(cmd(f,'produce','roast'),'');assert.notEqual(cmd(f,'produce','roast'),'');assert.equal(a.pack.egg,2);
 assert.match(G.demolish(s,a,18,13),/Najpierw/);assert.equal(cmd(f,'cancel'),'');assert.equal(a.pack.egg,3);
 assert.equal(cmd(f,'fuel'),'');assert.equal(cmd(f,'unload'),'');assert.equal(a.pack.wood,before);assert.equal(G.demolish(s,a,18,13),'');assert.equal(c.fire,undefined);
});
test('calendar jumps apply weather to fire but do not consume fuel or advance production',()=>{
 const s=G.createWorld(),a=G.join(s,'p');s.npcs={};a.x=17;a.y=13;const c=G.editCell(s,18,13);delete c.node;c.structure='campfire';c.fire=burning('campfire');c.fire.job={recipe:'roast',progress:4};
 let rain=40;while(C.weatherForSlot(rain)!=='rain')rain++;
 assert.ok(G.advanceCalendar(s,rain*C.WEATHER_SECONDS+30));assert.equal(s.time,0);assert.equal(c.fire.lit,false);assert.equal(c.fire.job.progress,4);
 c.structure='oven';c.fire=burning('oven');c.fire.job={recipe:'brick',progress:7};assert.ok(G.advanceCalendar(s,3600));assert.equal(c.fire.burnLeft,180);assert.equal(c.fire.job.progress,7);assert.equal(c.fire.lit,true);
});
test('build creates a fire and legacy world upgrades without giving free fuel',()=>{
 const f=fixture();delete f.c.structure;delete f.c.fire;Object.assign(f.a.pack,{stone:3,stick:2});
 assert.equal(G.build(f.s,f.a,18,13,'campfire'),'');assert.deepEqual(f.c.fire,F.normalize('campfire'));delete f.c.fire;
 G.upgradeWorld(f.s);assert.deepEqual(f.c.fire,F.normalize('campfire'));assert.equal(f.a.pack.wood,8);
});
test('E2E LAN: fire actions share fuel and extinguishing across clients',async()=>{
 const {server,world}=require('./server.js').createServer({climateMode:'trial'});await new Promise(r=>server.listen(0,'127.0.0.1',r));const base='http://127.0.0.1:'+server.address().port;
 try{
  const join=async name=>(await(await fetch(base+'/api/join',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({name})})).json()),a=await join('A'),b=await join('B');
  const player=world.players[a.id];player.x=17;player.y=13;player.pack.wood=1;world.npcs={};const c=G.editCell(world,18,13);delete c.node;c.structure='campfire';c.fire=F.normalize('campfire');
  const send=async action=>fetch(base+'/api/action',{method:'POST',headers:{Authorization:'Bearer '+a.token,'Content-Type':'application/json'},body:JSON.stringify({type:'fire',action,x:18,y:13})});
  assert.equal((await send('fuel')).status,200);assert.equal((await send('ignite')).status,200);assert.equal(player.pack.wood,0);
  world.time=330;G.syncClimate(world,false);step(world,26);
  const state=async p=>(await(await fetch(base+'/api/state',{headers:{Authorization:'Bearer '+p.token}})).json());
  assert.equal((await state(a)).cells['18,13'].fire.lit,false);assert.deepEqual((await state(a)).cells['18,13'].fire,(await state(b)).cells['18,13'].fire);
 }finally{await new Promise(r=>server.close(r));}
});
