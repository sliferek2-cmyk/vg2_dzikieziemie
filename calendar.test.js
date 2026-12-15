/* Production calendar, independent weather episodes, retention and save/LAN integration. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),G=require('./engine.js'),C=G.Climate,D=C.DAY_SECONDS;
/** Convert a zero-based game day and hour to elapsed simulation seconds, starting at dawn. */
function time(day,hour=6){return day*D+((hour-6+24)%24)*D/24;}
/** Compare numeric quantities with floating point tolerance. */
function close(a,b,tol=1e-8){assert.ok(Math.abs(a-b)<=tol,a+' != '+b);}
test('calendar: exactly ten days per season, dawn transitions, forty-day year',()=>{
 assert.equal(C.SEASON_DAYS,10);assert.equal(C.SEASON_SECONDS,28800);assert.equal(C.YEAR_DAYS,40);
 const boundaries=[[0,'summer',1,1],[10,'autumn',1,11],[20,'winter',1,21],[30,'spring',1,31],[40,'summer',2,1],[50,'autumn',2,11]];
 for(const [d,season,year,day] of boundaries){const p=C.at(time(d));assert.deepEqual([p.season,p.year,p.dayInYear+1,p.seasonDay,p.seasonDays,p.hour],[season,year,day,1,10,6]);assert.equal(p.remainingSeconds,28800);}
 for(const [d,season] of [[10,'summer'],[20,'autumn'],[30,'winter'],[40,'spring']]){const p=C.at(time(d)-.01);assert.equal(p.season,season);assert.equal(p.seasonDay,10);}
 assert.equal(C.calendarDate(39).dayInYear,39);assert.equal(C.calendarDate(40).year,2);
 assert.equal(C.at(time(10)-.25).remainingSeconds,.25);assert.equal(C.seasonCountdown(C.at(0)),'10 d 0 h świata');
});
test('weather varies within seasons; dry days and snow episodes are reproducible and independent of night',()=>{
 for(let cycle=0;cycle<2;cycle++){
  const start=cycle*40;for(const [a,b] of [[0,10],[10,20],[20,30],[30,40]]){
   const types=new Set();for(let day=start+a;day<start+b;day++){const daily=[];for(let part=0;part<4;part++){const slot=day*4+part,w=C.weatherForSlot(slot);daily.push(w);types.add(w);assert.equal(w,C.weatherForSlot(slot));}
    assert.ok(daily.some(w=>['sun','cloud','wind','heat'].includes(w)));if(a===20)assert.ok(daily.includes('snow'));
   }assert.ok(types.size>=4);
  }
 }
 assert.equal(C.weatherHash(123,5),C.weatherHash(123,5));assert.notEqual(C.weatherHash(123,5),C.weatherHash(124,5));
 assert.equal(C.at(0).weather,'sun');assert.equal(C.at(1800).weather,'sun');assert.equal(C.at(0).night,false);assert.equal(C.at(1800).night,true);
});
test('snow builds in snowy episodes, remains during dry frozen episodes, and melts into spring pools',()=>{
 const zero={snow:0,puddle:0,junglePool:0,desertPool:0,basinShape:0},one=C.advanceSurface(zero,'snow','winter');
 close(one.snow,.25);close(C.advanceSurface(one,'sun','winter').snow,.25);assert.equal(one.junglePool,1);
 const full=C.at(time(26,12)),thaw=C.at(time(31,12)),later=C.at(time(34,12));assert.equal(full.snow,1);assert.ok(thaw.snow>0&&thaw.snow<1);assert.equal(later.snow,0);
 const winter=C.local(full,'forest',22),jungle=C.local({...full,weather:'snow'},'jungle',29),desert=C.local({...full,weather:'snow'},'desert',35);assert.ok(winter.frozen&&winter.movement<=.65);assert.equal(jungle.weather,'rain');assert.equal(desert.weather,'wind');
 const half=C.calendarSurface(26*4+2,.5);assert.ok(half.snow>=0&&half.snow<=1);
});
test('dry summer drainage precedes terrain leveling; year boundary is continuous',()=>{
 const saturated={snow:0,puddle:1,junglePool:1,desertPool:1,basinShape:1},first=C.advanceSurface(saturated,'sun','summer'),second=C.advanceSurface(first,'sun','summer'),third=C.advanceSurface(second,'sun','summer'),fourth=C.advanceSurface(third,'sun','summer');
 assert.ok(first.puddle>0);assert.equal(second.puddle,0);assert.equal(second.basinShape,1);close(third.basinShape,.5);close(fourth.basinShape,0);
 for(const key of ['snow','puddle','junglePool','desertPool','basinShape'])close(C.at(time(40)-.001)[key],C.at(time(40))[key],1e-5);
 for(let slot=1;slot<320;slot++){const a=C.calendarSurface(slot-1,1),b=C.calendarSurface(slot,0);for(const k of ['snow','puddle','junglePool','desertPool','basinShape'])close(a[k],b[k]);}
 for(let year=100;year>=1;year--){const a=C.calendarSurface(year*160-1,1),b=C.calendarSurface(year*160,0);for(const k of ['snow','puddle','junglePool','desertPool','basinShape'])close(a[k],b[k]);}
 const yearEnd=C.calendarSurface(3*160-1,1);const yearStart=C.calendarSurface(3*160,0);close(yearEnd.basinShape,yearStart.basinShape);
});
test('E2E LAN: clients see the same production date, weather and season after a boundary',async()=>{
 const {server,world}=require('./server.js').createServer();await new Promise(r=>server.listen(0,'127.0.0.1',r));const base='http://127.0.0.1:'+server.address().port;
 try{const join=async name=>(await (await fetch(base+'/api/join',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({name})})).json()),a=await join('A'),b=await join('B');
  world.time=time(20)-120-.25;G.tick(world,.25);const state=async p=>(await (await fetch(base+'/api/state',{headers:{Authorization:'Bearer '+p.token}})).json());
  const one=await state(a),two=await state(b);one.climate=G.climateProfile(one);two.climate=G.climateProfile(two);assert.equal(one.climate.mode,'calendar');assert.equal(one.climate.dayNumber,21);assert.equal(two.climate.season,'winter');assert.equal(one.climate.weatherIndex,two.climate.weatherIndex);assert.equal(C.dateLabel(one.climate),C.dateLabel(two.climate));assert.equal(G.clock(one),G.clock(two));
 }finally{await new Promise(r=>server.close(r));}
});
test('admin snow, save and thaw, crop freeze and clothing exposure',()=>{
 const s=G.newExpedition(),a=G.join(s,'local');
 assert.ok(G.toggleAdmin(s,true));
 const c=G.editCell(s,17,14);c.structure='field';c.crop=G.makeCrop('wheat',17,14);
 assert.equal(G.setClimate(s,720,1,'snow','bogus'),false);
 assert.ok(G.setClimate(s,720,1,'snow','winter'));
 for(let i=0;i<20;i++)G.tick(s,.5);
 assert.equal(G.environment(s,17,13).weather,'snow');assert.equal(G.environment(s,31,13).weather,'rain');
 assert.equal(G.environment(s,5,13).weather,'wind');assert.ok(a.clothingWetness>0);
 assert.ok(G.environment(s,17,13).movement<1);assert.equal(c.crop.progress,0);assert.ok(c.crop.snowWater>0);
 const saved=G.upgradeWorld(JSON.parse(JSON.stringify(G.snapshot(s))));
 assert.equal(G.climateProfile(saved).season,'winter');assert.equal(G.climate(saved).weather,'auto');
 assert.equal(saved.players.local.clothingWetness,a.clothingWetness);
 assert.ok(G.setClimate(s,720,1,'sun','spring'));
 G.editCell(s,17,13).roof=true;const wet=a.clothingWetness,reserve=c.crop.snowWater;
 G.tick(s,.5);assert.ok(c.crop.progress>0);assert.ok(c.crop.snowWater<reserve);assert.ok(a.clothingWetness<wet);
 assert.equal(s.time,10.5);assert.equal(G.clock(s),'12:00');
});
test('weather extinguishes open fires while sheltered fuel and thermal orders survive',()=>{
 for(const id of ['torch','campfire','oven','hearth']){
  const s=G.newAdminWorld(),a=s.players.local,x=17,y=14;
  assert.equal(G.build(s,a,x,y,id),'');
  const c=G.cell(s,x,y),fire=(action,recipe)=>G.command(s,a.id,{type:'fire',action,recipe,x,y});
  assert.equal(fire('fuel'),'');assert.equal(fire('ignite'),'');
  assert.ok(G.setClimate(s,720,1,'rain','autumn'));
  if(id==='hearth')c.roof=true;
  const exposed=id==='torch'||id==='campfire';
  assert.equal(fire('fuel'),'');assert.equal(c.fire.moisture>15,exposed);
  if(!exposed)assert.equal(fire('produce','roast'),'');
  a.x=20;assert.ok(fire('fuel'));
  for(let i=0;i<60;i++)G.tick(s,.5);
  assert.equal(c.fire.lit,!exposed);
  if(!exposed){
   assert.equal(c.products.food,2);assert.equal(c.fire.job,null);
   a.x=17;assert.equal(G.command(s,a.id,{type:'production-take',x,y}),'');assert.equal(c.products.food,0);
  }
 }
});
test('a paused building preview cannot mutate weather or clothing',()=>{
 const s=G.newAdminWorld(),before=JSON.stringify(s);
 for(const dt of [0,-1,NaN])G.tick(s,dt);
 assert.equal(JSON.stringify(s),before);
});
