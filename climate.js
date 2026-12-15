/* Deterministic trial climate: simulation time is authoritative offline and in LAN. */
(function(root){
'use strict';
const PHASE_SECONDS=300,DAY_SECONDS=2*PHASE_SECONDS,SNOW_SECONDS=75;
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
/** Derive calendar, clock and snow cover without accumulated rounding or random state. */
function at(time){
 const elapsed=Number.isFinite(time)?Math.max(0,time):0;
 const index=Math.floor((elapsed+1e-8)/PHASE_SECONDS);
 const within=Math.max(0,elapsed-index*PHASE_SECONDS),season=SEASONS[index%SEASONS.length],night=index%2===1;
 const snow=season.id==='winter'?unit(within/SNOW_SECONDS):season.id==='spring'?unit(1-within/SNOW_SECONDS):0;
 return {elapsed,index,season:season.id,seasonName:season.name,weather:season.weather,night,
  hour:((night?18:6)+within*12/PHASE_SECONDS)%24,snow,remainingSeconds:Math.max(0,PHASE_SECONDS-within)};
}
/** Resolve local biome, shelter, frost, crop growth and traversability from a shared calendar. */
function local(profile,biome,baseTemperature,cell={}){
 const season=SEASONS[profile.index%SEASONS.length];
 const weather=profile.weather==='snow'&&biome!=='forest'?(biome==='jungle'?'rain':'wind'):profile.weather;
 const w=WEATHER[weather],sheltered=Boolean(cell.roof),snow=biome==='forest'&&!sheltered?profile.snow:0;
 const heat=(season.offset[biome]??0)+w.heat-(profile.night?3:0);
 const temperature=baseTemperature+heat,frozen=temperature<=0;
 const melt=profile.season==='spring'&&snow>0?.6*snow:0;
 const rain=sheltered||frozen?0:w.rain+melt;
 const growth=frozen?0:(profile.night?.55:1)*(weather==='rain'?.8:1);
 const groundPenalty=sheltered||cell.floor?0:Math.max(.35*snow,weather==='rain'?.15:0);
 const windPenalty=!sheltered&&weather==='wind'?.10:0;
 return {...profile,...w,weather,heat,temperature,frozen,snow,sheltered,rain,
  evaporation:sheltered?0:w.evaporation,growth,movement:(1-groundPenalty)*(1-windPenalty)};
}
/** Quantize visual snow only; gameplay always uses the continuous cover fraction. */
function visualProfile(time){
 const p=at(time),snow=Math.round(p.snow*10)/10;
 return {...p,snow,key:p.season+':'+snow};
}
/** Interpolate RGB channels without mutating their original material. */
function mix(color,target,amount){return color.map((v,i)=>v+(target[i]-v)*amount);}
/** Tint only temperate vegetation and ground; preserve water, structures and warm biomes. */
function tint(color,p,biome,tag){
 if(biome!=='forest'||![1,3,8].includes(tag))return color;
 let result=color;
 if(p.season==='spring')result=mix(result,[.34,.57,.20],.24);
 if(p.season==='autumn')result=mix(result,[.59,.34,.15],tag===3?.65:.40);
 if(p.season==='winter')result=mix(result,[.53,.52,.45],.35);
 if(p.snow>0)result=mix(result,[.91,.95,.98],p.snow*(tag===3?.73:.97));
 return result;
}
/** Format a nonnegative remaining duration for the HUD. */
function countdown(seconds){const n=Math.max(0,Math.ceil(seconds-1e-8));return String(Math.floor(n/60)).padStart(2,'0')+':'+String(n%60).padStart(2,'0');}
const api={PHASE_SECONDS,DAY_SECONDS,SNOW_SECONDS,SEASONS,WEATHER,at,local,visualProfile,tint,countdown};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.Climate=api;
})(typeof globalThis!=='undefined'?globalThis:this);
