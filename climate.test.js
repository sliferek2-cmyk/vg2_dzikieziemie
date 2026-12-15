/* Unit and integration tests for deterministic climate. Run node --test climate.test.js. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),G=require('./engine.js'),C=G.Climate;
/** Build a climate profile and evaluate a specific biome without mutating the world. */
function local(time,b='forest',cell={}){return C.local(C.trialAt(time),b,G.BIOMES[b].temp,cell);}
test('calendar: exact five-minute boundaries, two day phases and complete year',()=>{
 assert.equal(C.PHASE_SECONDS,300);assert.equal(C.TRIAL_DAY_SECONDS,600);assert.equal(C.DAY_SECONDS,3600);
 const expected=[['summer','sun',false],['autumn','rain',true],['winter','snow',false],['spring','wind',true],['summer','sun',false]];
 for(let i=0;i<expected.length;i++){const p=C.trialAt(i*300);assert.deepEqual([p.season,p.weather,p.night],expected[i]);assert.equal(p.remainingSeconds,300);}
 assert.equal(C.trialAt(299.99).season,'summer');assert.equal(C.trialAt(150).hour,12);assert.equal(C.trialAt(450).hour,0);assert.equal(C.trialAt(-1).hour,6);assert.equal(C.trialAt(NaN).index,0);assert.equal(C.countdown(299.01),'05:00');assert.equal(C.countdown(0),'00:00');
});
test('snow accumulates, survives end of winter and melts on spring; visual quantization is separate',()=>{
 assert.equal(C.trialAt(600).snow,0);assert.equal(C.trialAt(637.5).snow,.5);assert.equal(C.trialAt(675).snow,1);
 assert.equal(C.trialAt(900).snow,1);assert.equal(C.trialAt(937.5).snow,.5);assert.equal(C.trialAt(975).snow,0);assert.equal(C.trialAt(1200).snow,0);
 assert.equal(C.visualProfile(C.trialAt(637)).snow,.5);assert.equal(C.visualProfile(C.trialAt(637)).key,C.visualProfile(C.trialAt(638)).key);assert.notEqual(C.visualProfile(C.trialAt(637)).key,C.visualProfile(C.trialAt(655)).key);
});
test('biomes, roofs, floor, snow, frost, rain, wind and melt resolve locally',()=>{
 const winter=local(750);assert.ok(winter.temperature<0);assert.equal(winter.weather,'snow');assert.equal(winter.growth,0);assert.equal(winter.movement,.65);
 assert.equal(local(750,'forest',{roof:true}).snow,0);assert.equal(local(750,'forest',{roof:true}).movement,1);
 assert.equal(local(750,'forest',{floor:true}).movement,1);
 assert.equal(local(750,'desert').weather,'wind');assert.equal(local(750,'desert').snow,0);assert.ok(local(750,'desert').temperature>0);
 assert.equal(local(750,'jungle').weather,'rain');assert.equal(local(750,'jungle').snow,0);
 assert.ok(local(450).rain>0);assert.equal(local(450).movement,.85);assert.equal(local(450,'forest',{roof:true}).rain,0);
 assert.equal(local(1000).movement,.9);assert.ok(local(1000).evaporation>0);assert.ok(local(925).rain>0);
 assert.ok(local(150).growth>local(450).growth);
});
test('color palette changes forest ground, grass and foliage, but preserves warm regions and water',()=>{
 const base=[.3,.4,.2],winter=C.visualProfile(C.trialAt(750)),autumn=C.visualProfile(C.trialAt(450)),summer=C.visualProfile(C.trialAt(150));
 for(const tag of [1,3,8]){const color=C.tint(base,winter,'forest',tag);assert.ok(color.every((v,i)=>v>base[i]));assert.ok(color.every(v=>v>=0&&v<=1));}
 assert.ok(C.tint(base,winter,'forest',1)[0]>.85);assert.ok(C.tint(base,autumn,'forest',3)[0]>base[0]);
 assert.deepEqual(C.tint(base,summer,'forest',1),base);assert.deepEqual(C.tint(base,winter,'desert',1),base);assert.deepEqual(C.tint(base,winter,'jungle',1),base);assert.deepEqual(C.tint(base,winter,'forest',2),base);assert.deepEqual(base,[.3,.4,.2]);
});
test('integration: authoritative tick transitions once and migration preserves world state',()=>{
 const s=G.createWorld({climateMode:'trial'});G.join(s,'p');assert.equal(s.climate.season,'summer');assert.equal(G.clock(s),'06:00');
 s.time=299.75;G.syncClimate(s,false);const before=s.events.length;G.tick(s,.25);
 assert.equal(s.weather,'rain');assert.equal(s.weatherIndex,1);assert.equal(s.climate.season,'autumn');assert.equal(G.clock(s),'18:00');assert.equal(s.events.length,before+1);
 G.tick(s,.25);assert.equal(s.events.length,before+1);
 s.time=750;G.tick(s,0);const snapshot=JSON.parse(JSON.stringify(s)),pack={...snapshot.players.p.pack};delete snapshot.climate;snapshot.weather='heat';snapshot.weatherIndex=0;
 G.upgradeWorld(snapshot);assert.equal(snapshot.time,750);assert.equal(snapshot.weather,'snow');assert.equal(G.environment(snapshot,17,13).snow,1);assert.deepEqual(snapshot.players.p.pack,pack);
});
test('integration: frost pauses crops, exposed rain hydrates and snow slows both actors',()=>{
 const s=G.createWorld({demo:true,climateMode:'trial'});s.npcs={};G.join(s,'p');const c=G.makeCrop('wheat',17,13),b=G.BIOMES.forest;
 s.time=750;G.syncClimate(s,false);const original={...c};G.grow(c,b,G.environment(s,17,13),1);assert.equal(c.progress,original.progress);assert.equal(c.moist,original.moist);assert.equal(c.snowWater,1);
 s.time=450;G.syncClimate(s,false);G.grow(c,b,G.environment(s,17,13),1);assert.ok(c.moist>original.moist);assert.ok(c.progress>0);
 const a={x:17,y:13,path:[{x:18,y:13}],npc:false},n={x:17,y:13,path:[{x:18,y:13}],npc:true};
 s.time=150;G.syncClimate(s,false);G.advance(s,a,.1);G.advance(s,n,.1);const dry=[a.x-17,n.x-17];
 a.x=n.x=17;a.path=[{x:18,y:13}];n.path=[{x:18,y:13}];s.time=750;G.syncClimate(s,false);G.advance(s,a,.1);G.advance(s,n,.1);
 const movement=Math.min(G.environment(s,17,13).movement,G.environment(s,18,13).movement);assert.ok(Math.abs((a.x-17)/dry[0]-movement)<1e-8);assert.ok(Math.abs((n.x-17)/dry[1]-movement)<1e-8);
});
test('integration: renderer recolors a mesh without changing position, normals, water or original colors',()=>{
 const vm=require('node:vm'),fs=require('node:fs'),path=require('node:path');
 const ctx=vm.createContext({Game:G,console});
 for(const name of ['renderer.js','visuals.js','native_renderer.js'])vm.runInContext(fs.readFileSync(path.join(__dirname,name),'utf8'),ctx,{filename:name});
 const result=vm.runInContext(`(()=>{const m=new NativeMesh();m.material=1;m.tri([17,0,13],[18,0,13],[17,0,14],[.3,.4,.2],[0,1,0]);m.material=2;m.tri([17,0,13],[18,0,13],[17,0,14],[.3,.4,.2],[0,1,0]);const base=compileNative(m),view={terrain:base},p=G.Climate.visualProfile(G.Climate.trialAt(750));const first=updateTerrainClimate(view,p),recolored=view.terrain,second=updateTerrainClimate(view,p);return {first,second,original:Array.from(base.a),colored:Array.from(recolored.a),tags:Array.from(recolored.tags)};})()`,ctx);
 assert.equal(result.first,true);assert.equal(result.second,false);assert.equal(result.tags[0],1);assert.equal(result.tags[1],2);
 assert.ok(result.colored[6]>.85);assert.ok(result.original[6]<.4);assert.deepEqual(Array.from(result.colored.slice(0,6)),Array.from(result.original.slice(0,6)));assert.deepEqual(Array.from(result.colored.slice(27)),Array.from(result.original.slice(27)));
});
test('E2E LAN: two real HTTP clients share weather, season, clock and snow after a phase boundary',async()=>{
 const {server,world}=require('./server.js').createServer({climateMode:'trial'});await new Promise(r=>server.listen(0,'127.0.0.1',r));const base='http://127.0.0.1:'+server.address().port;
 try{
  const join=async name=>(await fetch(base+'/api/join',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({name})})).json();
  const a=await join('A'),b=await join('B');world.time=599.75;G.tick(world,.25);world.time=675;G.tick(world,0);
  const state=async player=>(await fetch(base+'/api/state',{headers:{Authorization:'Bearer '+player.token}})).json();
  const one=await state(a),two=await state(b);
  assert.equal(one.weather,'snow');assert.equal(two.weather,'snow');assert.equal(one.climate.season,'winter');assert.equal(two.climate.snow,1);
  assert.equal(one.weatherIndex,two.weatherIndex);assert.ok(G.environment(one,17,13).movement<=.65);assert.deepEqual(G.environment(one,17,13),G.environment(two,17,13));
 }finally{await new Promise(r=>server.close(r));}
});
