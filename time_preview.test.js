/* Offline calendar acceleration: actual engine ticks, jump boundaries and persistence. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),G=require('./engine.js'),C=G.Climate;
/** Compare floating point time and moisture. */
function close(a,b,tol=1e-7){assert.ok(Math.abs(a-b)<=tol,a+' != '+b);}
/** Set up an isolated world without autonomous NPC side effects. */
function fixture(){const s=G.createWorld({demo:true}),p=G.join(s,'p');s.npcs={};return {s,p};}
test('only supported rates are accepted and the server-default tick remains normal',()=>{
 assert.deepEqual(G.CALENDAR_RATES,[0,1,10,60,600,3600]);
 for(const r of G.CALENDAR_RATES)assert.equal(G.calendarRate(r),r);
 for(const r of [-1,2,Infinity,NaN,'3600',null,undefined])assert.equal(G.calendarRate(r),1);
 const {s}=fixture();G.tick(s,.5);close(s.time,.5);close(s.calendarOffset,0);
});
test('accelerated ticks progress calendar only; ×3600 gives one day each active second',()=>{
 const {s,p}=fixture(),hunger=p.hunger;p.swing={end:1000};const crop=G.editCell(s,19,13);crop.structure='field';crop.crop=G.makeCrop('wheat',19,13);
 for(let i=0;i<20;i++)G.tick(s,.5,3600);
 close(s.time,10);assert.equal(s.climate.season,'autumn');assert.equal(s.climate.dayNumber,11);assert.equal(G.clock(s),'06:00');
 close(s.time+s.calendarOffset,36000);close(p.hunger,hunger-.035*10);assert.equal(p.swing.end,1000);assert.ok(crop.crop.progress<1);
 for(let i=0;i<60;i++)G.tick(s,.5,3600);close(s.time,40);assert.equal(s.climate.year,2);assert.equal(s.climate.season,'summer');assert.equal(s.climate.seasonDay,1);
});
test('calendar pause holds date and soil water but actor simulation continues',()=>{
 const {s,p}=fixture(),c=G.editCell(s,19,13);c.structure='field';c.crop=G.makeCrop('wheat',19,13);const moist=c.crop.moist,h=p.hunger;
 G.tick(s,.5,0);G.tick(s,.5,0);close(s.time,1);close(s.calendarOffset,-1);assert.equal(G.clock(s),'06:00');close(c.crop.moist,moist);assert.ok(p.hunger<h);assert.ok(c.crop.progress>0);
 G.tick(s,.5,1);close(s.time+s.calendarOffset,.5);
});
test('jump boundaries are exact, preserve inventory and unrelated timers, and survive save/load',()=>{
 const {s,p}=fixture();const pack=JSON.stringify(s.stock);p.swing={end:1000};assert.equal(G.calendarJumpSeconds(s,'day'),3600);assert.equal(G.calendarJumpSeconds(s,'weather'),900);assert.equal(G.calendarJumpSeconds(s,'season'),36000);
 assert.equal(G.jumpCalendar(s,'weather'),true);assert.equal(G.clock(s),'12:00');assert.equal(G.calendarJumpSeconds(s,'day'),2700);assert.equal(G.jumpCalendar(s,'day'),true);assert.equal(s.climate.dayNumber,2);
 assert.equal(G.jumpCalendar(s,'season'),true);assert.equal(s.climate.season,'autumn');assert.equal(s.climate.dayNumber,11);assert.equal(s.time,0);assert.equal(p.swing.end,1000);assert.equal(JSON.stringify(s.stock),pack);
 const copy=G.upgradeWorld(JSON.parse(JSON.stringify(s)));assert.equal(copy.calendarOffset,s.calendarOffset);assert.deepEqual(G.climateProfile(copy),G.climateProfile(s));assert.equal(G.jumpCalendar(copy,'season'),true);assert.equal(copy.climate.season,'winter');
});
test('integrating skipped weather hydrates field without growing the crop; snow reserves and thaw persist',()=>{
 const {s}=fixture(),c=G.editCell(s,19,13);c.structure='field';c.crop=G.makeCrop('wheat',19,13);c.crop.moist=0;
 let rain=40;while(C.weatherForSlot(rain)!=='rain')rain++;
 assert.ok(G.advanceCalendar(s,rain*C.WEATHER_SECONDS));c.crop.moist=0;assert.ok(G.integrateCalendarWater(s,450));assert.ok(c.crop.moist>0);assert.equal(c.crop.progress,0);assert.equal(s.climate.weather,'rain');
 let snow=80;while(C.weatherForSlot(snow)!=='snow')snow++;
 assert.ok(G.advanceCalendar(s,snow*C.WEATHER_SECONDS-s.calendarOffset));assert.ok(G.advanceCalendar(s,900));assert.ok(c.crop.snowWater>0);assert.equal(c.crop.progress,0);
 assert.ok(G.advanceCalendar(s,31*3600-s.calendarOffset));assert.equal(s.climate.season,'spring');assert.ok(c.crop.snowWater<100);assert.equal(c.crop.progress,0);
});
test('invalid jumps are no-ops; trial and LAN command paths do not grant time control',()=>{
 const {s,p}=fixture(),before=JSON.stringify(s);for(const v of [-1,0,Infinity,NaN,144001])assert.equal(G.advanceCalendar(s,v),false);
 assert.equal(G.jumpCalendar(s,'unknown'),false);assert.equal(JSON.stringify(s),before);
 assert.match(G.command(s,p.id,{type:'calendar',speed:3600}),/Nieznane/);assert.equal(s.calendarOffset,0);
 const trial=G.createWorld({climateMode:'trial'});assert.equal(G.jumpCalendar(trial,'season'),false);G.tick(trial,.5,3600);close(trial.time,.5);assert.equal(trial.calendarOffset,0);
});
test('E2E LAN: attempts to change time through public commands are rejected',async()=>{
 const {server,world}=require('./server.js').createServer();await new Promise(r=>server.listen(0,'127.0.0.1',r));const base='http://127.0.0.1:'+server.address().port;
 try{const a=await (await fetch(base+'/api/join',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({name:'Tester'})})).json();
 const r=await fetch(base+'/api/action',{method:'POST',headers:{Authorization:'Bearer '+a.token,'Content-Type':'application/json'},body:JSON.stringify({type:'calendar',speed:3600,target:'season'})});assert.equal(r.status,400);assert.equal(world.calendarOffset,0);assert.equal(world.climate.season,'summer');
 }finally{await new Promise(r=>server.close(r));}
});
