/* Production calendar, independent weather episodes, retention and save/LAN integration. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),G=require('./engine.js'),C=G.Climate,D=C.DAY_SECONDS;
/** Convert a zero-based game day and hour to elapsed simulation seconds, starting at dawn. */
function time(day,hour=6){return day*D+((hour-6+24)%24)*D/24;}
/** Compare numeric quantities with floating point tolerance. */
function close(a,b,tol=1e-8){assert.ok(Math.abs(a-b)<=tol,a+' != '+b);}
/** Move to an exact calendar date without advancing unrelated game timers. */
function setTime(s,t){s.time=t;G.syncClimate(s,false);return G.climateProfile(s);}
test('one hour of simulation equals one day, with independent day/night and real clock minutes',()=>{
 const s=G.createWorld();assert.equal(s.climateMode,'calendar');assert.equal(D,3600);assert.equal(G.clock(s),'06:00');assert.equal(C.dateLabel(G.climateProfile(s)),'Dzień 1/40 · rok 1 · sezon 1/10');
 assert.equal(C.at(150).hour,7);assert.equal(C.at(900).hour,12);assert.equal(C.at(1800).hour,18);assert.equal(C.at(1800).night,true);
 assert.equal(C.at(2700).hour,0);assert.equal(C.at(2700).dayNumber,1);assert.equal(C.at(3600).hour,6);assert.equal(C.at(3600).dayNumber,2);assert.equal(C.at(3600).night,false);
 assert.equal(C.at(0).weatherRemainingSeconds,900);assert.equal(C.at(899.9).weatherIndex,0);assert.equal(C.at(900).weatherIndex,1);
});
test('calendar: exactly ten days per season, dawn transitions, forty-day year',()=>{
 assert.equal(C.SEASON_DAYS,10);assert.equal(C.SEASON_SECONDS,36000);assert.equal(C.YEAR_DAYS,40);
 const boundaries=[[0,'summer',1,1],[10,'autumn',1,11],[20,'winter',1,21],[30,'spring',1,31],[40,'summer',2,1],[50,'autumn',2,11]];
 for(const [d,season,year,day] of boundaries){const p=C.at(time(d));assert.deepEqual([p.season,p.year,p.dayInYear+1,p.seasonDay,p.seasonDays,p.hour],[season,year,day,1,10,6]);assert.equal(p.remainingSeconds,36000);}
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
test('migration preserves old season/hour and independent gameplay timers; visual profile matches the world',()=>{
 const old=G.createWorld({climateMode:'trial'});old.time=750;G.syncClimate(old,false);G.join(old,'p');old.players.p.swing={end:751};old.players.p.clothingWetness=37;delete old.climateMode;delete old.calendarOffset;
 const copy=G.upgradeWorld(JSON.parse(JSON.stringify(old)));assert.equal(copy.time,750);assert.equal(copy.climateMode,'calendar');assert.equal(copy.climate.season,'winter');assert.equal(G.clock(copy),'12:00');assert.equal(copy.players.p.swing.end,751);assert.equal(copy.players.p.clothingWetness,37);
 close(copy.calendarOffset,C.legacyCalendarOffset(750));assert.equal(G.visualProfile(copy).basinShape,G.climateProfile(copy).basinShape);const again=JSON.stringify(copy);G.upgradeWorld(copy);assert.equal(JSON.stringify(copy),again);
 const trial=G.createWorld({climateMode:'trial'});trial.time=750;G.syncClimate(trial,false);G.upgradeWorld(trial);assert.equal(trial.climateMode,'trial');assert.equal(trial.climate.season,'winter');
});
test('calendar engine crosses midnight and seasons through ordinary ticks without changing timers',()=>{
 const s=G.createWorld();s.npcs={};G.join(s,'p');setTime(s,time(10)-.25);const before=s.events.length;G.tick(s,.25);
 assert.equal(s.climate.season,'autumn');assert.equal(G.clock(s),'06:00');assert.equal(s.climate.dayNumber,11);assert.equal(s.events.length,before+1);
 G.tick(s,.25);assert.equal(s.events.length,before+1);
 const p=G.climateProfile(s);assert.equal(G.visualProfile(s).mode,'calendar');assert.equal(G.visualProfile(s).weather,p.weather);
 const saved=G.upgradeWorld(JSON.parse(JSON.stringify(s)));assert.deepEqual(G.climateProfile(saved),G.climateProfile(s));
});
test('calendar soil water rates are scaled, snowfall stores reserve and rainfall does not require the bucket',()=>{
 const soil={moist:20},trial={...C.local(C.trialAt(450),'forest',22)},calendar={...trial,mode:'calendar'},a={...soil},b={...soil};
 G.hydrateSoil(a,G.BIOMES.forest,trial,6);G.hydrateSoil(b,G.BIOMES.forest,calendar,6);close(a.moist-20,(b.moist-20)*6);
 const s=G.createWorld({demo:true}),p=G.join(s,'p'),field=G.editCell(s,19,13);field.crop=G.makeCrop('wheat',19,13);p.bucket=3;
 let rain;for(let i=10*4;i<20*4;i++)if(C.weatherForSlot(i)==='rain'){rain=i;break;}assert.ok(rain);setTime(s,rain*C.WEATHER_SECONDS+450);
 const before=field.crop.moist;G.tick(s,.25);assert.ok(field.crop.moist>before);assert.match(G.useTool(s,p,19,13,'bucket'),/Naturalne nawodnienie/);assert.equal(p.bucket,3);
 let snow;for(let i=20*4;i<30*4;i++)if(C.weatherForSlot(i)==='snow'){snow=i;break;}assert.ok(snow);setTime(s,snow*C.WEATHER_SECONDS+450);const progress=field.crop.progress;
 G.tick(s,.25);assert.ok(field.crop.snowWater>0);assert.equal(field.crop.progress,progress);
});
test('E2E LAN: clients see the same production date, weather and season after a boundary',async()=>{
 const {server,world}=require('./server.js').createServer();await new Promise(r=>server.listen(0,'127.0.0.1',r));const base='http://127.0.0.1:'+server.address().port;
 try{const join=async name=>(await (await fetch(base+'/api/join',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({name})})).json()),a=await join('A'),b=await join('B');
  setTime(world,time(20)-.25);G.tick(world,.25);const state=async p=>(await (await fetch(base+'/api/state',{headers:{Authorization:'Bearer '+p.token}})).json());
  const one=await state(a),two=await state(b);assert.equal(one.climate.mode,'calendar');assert.equal(one.climate.dayNumber,21);assert.equal(two.climate.season,'winter');assert.equal(one.climate.weatherIndex,two.climate.weatherIndex);assert.equal(C.dateLabel(one.climate),C.dateLabel(two.climate));assert.equal(G.clock(one),G.clock(two));
 }finally{await new Promise(r=>server.close(r));}
});
