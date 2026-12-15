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
  hour:((night?18:6)+within*12/PHASE_SECONDS)%24,snow,...seasonalSurface(season.id,within,index,snow),remainingSeconds:Math.max(0,PHASE_SECONDS-within)};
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
 const melt=profile.season==='spring'&&snow>0?.6*snow:0;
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
function visualProfile(time){
 const p=at(time),q=v=>Math.round(v*10)/10,snow=q(p.snow),puddle=q(p.puddle),junglePool=q(p.junglePool),desertPool=q(p.desertPool),bloom=q(p.bloom);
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
const api={PHASE_SECONDS,DAY_SECONDS,SNOW_SECONDS,SEASONS,WEATHER,at,basinShape,seasonalSurface,site,surface,local,clampWetness,snowWetRate,wetClothing,wetStatus,visualProfile,tint,countdown};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.Climate=api;
})(typeof globalThis!=='undefined'?globalThis:this);
