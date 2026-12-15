/* Deterministic calendar and weather: simulation time is authoritative offline and in LAN. */
(function(root){
'use strict';
const DAY_SECONDS=2880,WEATHER_SECONDS=DAY_SECONDS/4,PHASE_SECONDS=300,TRIAL_DAY_SECONDS=600,SNOW_SECONDS=75;
const SEASON_DAYS=10,YEAR_DAYS=4*SEASON_DAYS,START_HOUR=6;
const SEASON_SECONDS=SEASON_DAYS*DAY_SECONDS;
const YEAR_SLOTS=YEAR_DAYS*4,yearPlans=new Map();
const SEASONS=[
 {id:'summer',name:'Lato',weather:'sun',offset:{forest:4,desert:5,jungle:3}},
 {id:'autumn',name:'Jesień',weather:'rain',offset:{forest:-8,desert:-5,jungle:-3}},
 {id:'winter',name:'Zima',weather:'snow',offset:{forest:-28,desert:-12,jungle:-12}},
 {id:'spring',name:'Wiosna',weather:'wind',offset:{forest:-2,desert:0,jungle:0}}
];
const WEATHER={
 sun:{name:'Słonecznie',rain:0,heat:2,wind:0,evaporation:0},
 rain:{name:'Deszcz',rain:1.9,heat:-4,wind:.25,evaporation:0},
 snow:{name:'Śnieg',rain:0,heat:-3,wind:.35,evaporation:0},
 wind:{name:'Silny wiatr',rain:0,heat:-1,wind:1,evaporation:.35},
 cloud:{name:'Pochmurno',rain:0,heat:-2,wind:0,evaporation:0},
 heat:{name:'Upał',rain:0,heat:7,wind:0,evaporation:.2}
};
/** Bound a fraction to [0,1]. */
function unit(v){return Math.max(0,Math.min(1,v));}
/** Preserve the original five-minute demo as an explicitly selected regression/test clock. */
function trialAt(time){
 const elapsed=Number.isFinite(time)?Math.max(0,time):0;
 const index=Math.floor((elapsed+1e-8)/PHASE_SECONDS);
 const within=Math.max(0,elapsed-index*PHASE_SECONDS),season=SEASONS[index%SEASONS.length],night=index%2===1;
 const snow=season.id==='winter'?unit(within/SNOW_SECONDS):season.id==='spring'?unit(1-within/SNOW_SECONDS):0;
 return {elapsed,index,mode:'trial',calendarOffset:0,weatherIndex:index,weatherRemainingSeconds:Math.max(0,PHASE_SECONDS-within),season:season.id,seasonName:season.name,weather:season.weather,night,
  hour:((night?18:6)+within*12/PHASE_SECONDS)%24,snow,...seasonalSurface(season.id,within,index,snow),remainingSeconds:Math.max(0,PHASE_SECONDS-within)};
}
/** Resolve an absolute day, counted from dawn on the first day of summer. */
function calendarDate(day){
 day=Number.isFinite(day)?Math.max(0,Math.floor(day)):0;
 const cycle=Math.floor(day/YEAR_DAYS),dayInYear=day%YEAR_DAYS,seasonPart=Math.floor(dayInYear/SEASON_DAYS);
 return {cycle,dayNumber:day+1,dayInYear,year:cycle+1,index:cycle*4+seasonPart,
  seasonPart,seasonDay:dayInYear%SEASON_DAYS+1,seasonDays:SEASON_DAYS};
}
/** Produce a reproducible pseudo-random fraction; never use Math.random or a wall clock. */
function weatherHash(n,salt=0){
 let h=(n^Math.imul(salt+1,0x9e3779b1))>>>0;
 h=Math.imul(h^(h>>>16),0x7feb352d);h=Math.imul(h^(h>>>15),0x846ca68b);
 return ((h^(h>>>16))>>>0)/4294967296;
}
/** Select a six-game-hour weather episode independently of daylight.
 * A daily dry interval prevents permanent precipitation; winter has at least one snow episode per day.
 * The first dry summer day clears any residual water and depressions within four episodes.
 */
function weatherForSlot(slot){
 slot=Number.isFinite(slot)?Math.max(0,Math.floor(slot)):0;const day=Math.floor(slot/4),part=slot%4,d=calendarDate(day);
 if(d.dayInYear===0)return 'sun';
 const drySlot=Math.floor(weatherHash(day,11)*4),pick=weatherHash(slot,23);
 if(d.seasonPart===0&&d.dayInYear%4===0)return pick<.22?'heat':'sun';
 if(d.seasonPart===2&&part===(drySlot+2)%4)return 'snow';
 if(part===drySlot)return pick<.55?'sun':pick<.85?'cloud':'wind';
 const choices=[
  [[.54,'sun'],[.72,'cloud'],[.89,'rain'],[.96,'heat'],[1,'wind']],
  [[.20,'sun'],[.43,'cloud'],[.83,'rain'],[1,'wind']],
  [[.17,'sun'],[.37,'cloud'],[.89,'snow'],[1,'wind']],
  [[.33,'sun'],[.54,'cloud'],[.84,'rain'],[1,'wind']]
 ][d.seasonPart];
 return choices.find(([limit])=>pick<limit)[1];
}
/** Evolve snow, biome water and eroded terrain for one complete weather episode.
 * Water drains before the basin is filled back in; all values are normalized to [0,1].
 */
function advanceSurface(previous,weather,season){
 const winter=season==='winter',summer=season==='summer';
 const snow=unit(previous.snow+(winter&&weather==='snow'?.25:!winter?-.125:0));
 const melt=Math.max(0,previous.snow-snow);
 const puddle=unit(previous.puddle+(weather==='rain'?.85:winter?-.60:melt>0?melt*3-.16:summer?-.72:-.40));
 const junglePool=unit(previous.junglePool+(['rain','snow'].includes(weather)?1:summer?-.65:-.48));
 const desertPool=unit(previous.desertPool+(weather==='rain'?.45:-.85));
 const wetBefore=Math.max(previous.puddle,previous.junglePool,previous.desertPool),wetAfter=Math.max(puddle,junglePool,desertPool);
 const wetting=weather==='rain'||weather==='snow'||melt>0;
 const basinShape=unit(previous.basinShape+(wetAfter>0?(wetting?.5:0):wetBefore>0||winter?0:summer?-.5:-.35));
 return {snow,puddle,junglePool,desertPool,basinShape};
}
/** Generate one year from the exact initial physical state; input surface is never mutated. */
function simulateYear(cycle,initial){
 const plan=[];let surface=initial;
 for(let i=0;i<YEAR_SLOTS;i++){
  const slot=cycle*YEAR_SLOTS+i,weather=weatherForSlot(slot),season=SEASONS[calendarDate(Math.floor(slot/4)).seasonPart].id;
  const next=advanceSurface(surface,weather,season);plan.push({weather,before:surface,after:next});surface=next;
 }
 return plan;
}
/** Cache three years. Compute the previous year's final state if it is not cached.
 * The guaranteed dry first summer day drains and levels all inherited water and basins.
 * Spring clears all winter snow before the next year. Therefore a previous year
 * simulated from a dry initial state has the correct final state without recursion.
 */
function yearPlan(cycle){
 if(yearPlans.has(cycle))return yearPlans.get(cycle);
 const zero={snow:0,puddle:0,junglePool:0,desertPool:0,basinShape:0};
 const prior=cycle>0?(yearPlans.get(cycle-1)||simulateYear(cycle-1,zero)):null;
 const plan=simulateYear(cycle,prior?prior[YEAR_SLOTS-1].after:zero);
 yearPlans.set(cycle,plan);if(yearPlans.size>3)yearPlans.delete(yearPlans.keys().next().value);return plan;
}
/** Interpolate the deterministic plan within the episode; no abrupt changes to water or snow at slot edges. */
function calendarSurface(slot,fraction){
 slot=Number.isFinite(slot)?Math.max(0,Math.floor(slot)):0;
 const cycle=Math.floor(slot/YEAR_SLOTS),entry=yearPlan(cycle)[slot%YEAR_SLOTS],f=Number.isFinite(fraction)?unit(fraction):0,surface={};
 for(const k of Object.keys(entry.before))surface[k]=entry.before[k]+(entry.after[k]-entry.before[k])*f;
 surface.basinShape=Math.round(surface.basinShape*20)/20;return {...surface,weather:entry.weather};
}
/** Resolve the 40-day calendar: every day and season starts at 06:00. */
function calendarAt(time,offset=0){
 const elapsed=Number.isFinite(time)?Math.max(0,time):0,calendarOffset=Number.isFinite(offset)?offset:0;
 const absolute=Math.max(0,elapsed+calendarOffset),day=Math.floor(absolute/DAY_SECONDS),within=absolute-day*DAY_SECONDS;
 const slot=Math.floor(absolute/WEATHER_SECONDS),slotTime=absolute-slot*WEATHER_SECONDS,d=calendarDate(day),season=SEASONS[d.seasonPart],hour=(START_HOUR+within*24/DAY_SECONDS)%24;
 const surface=calendarSurface(slot,slotTime/WEATHER_SECONDS),seasonElapsed=(d.seasonDay-1)*DAY_SECONDS+within;
 const bloom=season.id==='spring'?unit(seasonElapsed/(3*DAY_SECONDS)):season.id==='summer'&&d.cycle>0?unit(1-seasonElapsed/(2*DAY_SECONDS)):0;
 return {...d,...surface,elapsed,mode:'calendar',calendarOffset,weatherIndex:slot,
  season:season.id,seasonName:season.name,hour,night:hour<6||hour>=18,bloom,
  remainingSeconds:d.seasonDays*DAY_SECONDS-seasonElapsed,weatherRemainingSeconds:WEATHER_SECONDS-slotTime};
}
/** Public clock: production calendar by default, trial mode only when explicitly selected. */
function at(time,mode='calendar',offset=0){return mode==='trial'?trialAt(time):calendarAt(time,offset);}
/** Preserve an old trial save's season, approximate season progress and time of day without changing its timers. */
function legacyCalendarOffset(time){
 const old=trialAt(time),within=old.elapsed-old.index*PHASE_SECONDS;
 const day=old.index*SEASON_DAYS+Math.min(SEASON_DAYS-1,Math.floor(within/PHASE_SECONDS*SEASON_DAYS));
 return day*DAY_SECONDS+((old.hour-START_HOUR+24)%24)*DAY_SECONDS/24-old.elapsed;
}
/** Format a calendar date for the HUD; the trial clock remains visibly marked. */
function dateLabel(profile){return profile.mode==='trial'?'Tryb próbny':'Dzień '+(profile.dayInYear+1)+'/'+YEAR_DAYS+' · rok '+profile.year+' · sezon '+profile.seasonDay+'/'+SEASON_DAYS;}
/** Format time until the next season in game days/hours, or trial minutes/seconds. */
function seasonCountdown(profile){
 if(profile.mode==='trial')return countdown(profile.remainingSeconds);
 const hours=Math.ceil(profile.remainingSeconds*24/DAY_SECONDS-1e-8);
 return Math.floor(hours/24)+' d '+hours%24+' h świata';
}
/** Terrain recovery uses 5% steps so physics and cached renderer vertices agree exactly.
 * First summer starts flat; rain forms shallow basins, snow retains them, summer infiltration precedes leveling.
 */
function basinShape(season,t,index){
 const shape=season==='autumn'?unit(t/45):season==='summer'?(index===0?0:unit(1-Math.max(0,t-90)/60)):1;
 return Math.round(shape*20)/20;
}
/** Model rain accumulation, runoff, snowmelt and spring bloom without mutable per-tile state. */
function seasonalSurface(season,t,index,snow){
 const rain=unit(t/90),melt=unit(t/SNOW_SECONDS)*(1-.65*unit(Math.max(0,t-SNOW_SECONDS)/225));
 const summerPool=index>0?.35*unit(1-t/90):0;
 const puddle=season==='autumn'?rain:season==='spring'?melt:season==='summer'?summerPool:0;
 const junglePool=season==='winter'?1:season==='spring'?1-.65*unit(t/300):puddle;
 const desertPool=season==='autumn'?rain*.45:season==='winter'?unit(1-t/45)*.45:0;
 const bloom=season==='spring'?unit((t-35)/120):season==='summer'&&index>0?unit(1-t/90):0;
 return {puddle,junglePool,desertPool,bloom,basinShape:basinShape(season,t,index)};
}
/** Derive stable, spatially correlated pooling, drifting and plant patches from tile and terrain. */
function site(x,y,height=()=>0){
 x=Math.round(x);y=Math.round(y);
 const center=height(x,y),neighbors=[height(x-1,y),height(x+1,y),height(x,y-1),height(x,y+1)];
 const slope=Math.max(...neighbors.map(h=>Math.abs(h-center)));
 const low=unit(.64+(neighbors.reduce((a,b)=>a+b,0)/4-center)*4-slope*1.6);
 const wet=unit((Math.sin(x*.91+y*.67)+Math.cos(x*.53-y*.91)+.42)/1.8);
 const drift=unit((Math.sin(x*.81+y*.47)+Math.cos(y*.96-x*.28)-.12)/1.5);
 const plants=unit((Math.sin(x*.61-y*.54)+Math.cos(x*.47+y*.83)+.8)/2);
 return {pool:wet*low,drift,plants};
}
/** Resolve exposed surface effects, measured in world units; built and occupied tiles stay clear. */
function surface(profile,biome,cell={},location={},water=false){
 const clear=water||cell.roof||cell.floor||cell.structure||cell.crop||(cell.node?.amount>0&&cell.node.type!=='bush');
 if(clear)return {puddleDepth:0,waterLevel:null,driftHeight:0,vegetation:0};
 const wet=biome==='jungle'?profile.junglePool:biome==='desert'?profile.desertPool:profile.puddle;
 const puddleDepth=Math.min(.12,location.capacity??.12)*unit(wet||0)*unit(location.pool||0);
 return {puddleDepth,waterLevel:puddleDepth>0&&Number.isFinite(location.floor)?location.floor+puddleDepth:null,
  driftHeight:biome==='forest'?1.05*unit(profile.snow)*unit(location.drift||0):0,
  vegetation:biome==='desert'?0:unit(profile.bloom||0)*unit(location.plants||0)*(biome==='forest'?1-unit(profile.snow):1)};
}
/** Resolve local biome, shelter, frost, crop growth and traversability from a shared calendar. */
function local(profile,biome,baseTemperature,cell={},location={},water=false){
 const season=SEASONS[profile.index%SEASONS.length];
 const weather=profile.weather==='snow'&&biome!=='forest'?(biome==='jungle'?'rain':'wind'):profile.weather;
 const w=WEATHER[weather],sheltered=Boolean(cell.roof),snow=biome==='forest'&&!sheltered?profile.snow:0;
 const heat=(season.offset[biome]??0)+w.heat-(profile.night?3:0);
 const temperature=baseTemperature+heat,frozen=temperature<=0;
 const melt=profile.season==='spring'&&snow>0?(profile.mode==='calendar'?Math.max(0,temperature)*.025+w.evaporation+.5*snow:.6*snow):0;
 const rain=sheltered||frozen?0:w.rain+melt;
 const naturalIrrigation=!sheltered&&(weather==='rain'||weather==='snow'||snow>0);
 const growth=frozen?0:(profile.night?.55:1)*(weather==='rain'?.8:1);
 const groundPenalty=sheltered||cell.floor?0:Math.max(.35*snow,weather==='rain'?.15:0);
 const windPenalty=!sheltered&&weather==='wind'?.10:0,features=surface(profile,biome,cell,location,water);
 const localPenalty=Math.max(.12*features.puddleDepth/.12,.15*features.driftHeight/1.05);
 return {...profile,...w,...features,weather,heat,temperature,frozen,snow,groundSnow:cell.floor||water?0:snow,sheltered,rain,naturalIrrigation,
  evaporation:sheltered?0:w.evaporation,growth,movement:(1-groundPenalty)*(1-windPenalty)*(1-localPenalty)};
}
/** Validate a saved clothing wetness percentage. */
function clampWetness(value){return Number.isFinite(value)?100*unit(value/100):0;}
/** Net snow wetting in percentage points per simulated second, below liquid rain/water rates.
 * Snowflakes affect exposed clothing; snow cover and deeper drifts affect footwear even after snowfall.
 * Melting snow transfers more moisture than frozen snow. Floors remove ground contact, roofs both.
 */
function snowWetRate(e){
 if(e.sheltered)return 0;
 const snowfall=e.weather==='snow'?.20:0;
 const cover=unit(e.groundSnow??e.snow??0),drift=unit((e.driftHeight??0)/1.05);
 return snowfall+cover*(e.frozen?.10:.22)+drift*(e.frozen?.30:.55);
}
/** Resolve wetting or drying; liquid contact has priority and snow never causes an instant jump. */
function wetClothing(value,e,depth,dt){
 value=clampWetness(value);if(!Number.isFinite(dt)||dt<=0)return value;
 if(depth>.004)return clampWetness(Math.max(value,25+25*unit(depth/.12))+(12+28*unit(depth/.12))*dt);
 if(!e.sheltered&&e.weather==='rain')return clampWetness(value+1.8*dt);
 const snowRate=snowWetRate(e);if(snowRate>0)return clampWetness(value+snowRate*dt);
 const drying=e.frozen?.12:e.sheltered?2.2:e.weather==='wind'?2.4:e.night?.4:1.8;
 return clampWetness(value-drying*dt);
}
/** A stable player-facing clothing status derived from the authoritative percentage. */
function wetStatus(value){const n=clampWetness(value);return n>=70?'Przemoczone':n>=25?'Mokre':n>0?'Wilgotne':'Suche';}
/** Quantize visual surface fractions only; gameplay uses continuous values. */
function visualProfile(time,mode='calendar',offset=0){
 const p=typeof time==='object'&&time?time:at(time,mode,offset),q=v=>Math.round(v*10)/10,snow=q(p.snow),puddle=q(p.puddle),junglePool=q(p.junglePool),desertPool=q(p.desertPool),bloom=q(p.bloom);
 return {...p,snow,puddle,junglePool,desertPool,bloom,key:[p.season,snow,puddle,junglePool,desertPool,bloom,p.basinShape].join(':')};
}
/** Interpolate RGB channels without mutating their original material. */
function mix(color,target,amount){return color.map((v,i)=>v+(target[i]-v)*amount);}
/** Tint only temperate vegetation and ground; preserve water, structures and warm biomes. */
function tint(color,p,biome,tag){
 if(biome!=='forest'||![1,3,8].includes(tag))return color;
 let result=color;
 if(p.season==='spring'||p.bloom>0)result=mix(result,[.24,.64,.14],.20+.36*(p.bloom||0));
 if(p.season==='autumn')result=mix(result,[.59,.34,.15],tag===3?.65:.40);
 if(p.season==='winter')result=mix(result,[.53,.52,.45],.35);
 if(p.snow>0)result=mix(result,[.91,.95,.98],p.snow*(tag===3?.73:.97));
 return result;
}
/** Format a nonnegative remaining duration for the HUD. */
function countdown(seconds){const n=Math.max(0,Math.ceil(seconds-1e-8));return String(Math.floor(n/60)).padStart(2,'0')+':'+String(n%60).padStart(2,'0');}
const api={PHASE_SECONDS,DAY_SECONDS,TRIAL_DAY_SECONDS,WEATHER_SECONDS,SNOW_SECONDS,SEASON_DAYS,SEASON_SECONDS,YEAR_DAYS,SEASONS,WEATHER,at,trialAt,calendarAt,calendarDate,weatherHash,weatherForSlot,advanceSurface,calendarSurface,legacyCalendarOffset,dateLabel,seasonCountdown,basinShape,seasonalSurface,site,surface,local,clampWetness,snowWetRate,wetClothing,wetStatus,visualProfile,tint,countdown};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.Climate=api;
})(typeof globalThis!=='undefined'?globalThis:this);
