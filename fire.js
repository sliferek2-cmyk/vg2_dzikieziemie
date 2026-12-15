/* Deterministic combustion, precipitation, drying and thermal production. */
(function(root){
'use strict';
const TYPES={
 campfire:{name:'Ognisko',seconds:120,rain:4,snow:1,recipes:['roast']},
 torch:{name:'Pochodnia stojąca',seconds:60,rain:10,snow:2.5,recipes:[]},
 hearth:{name:'Palenisko otwarte',seconds:150,rain:2.5,snow:.65,recipes:['roast','brick']},
 oven:{name:'Piec zamknięty',seconds:180,rain:0,snow:0,enclosed:true,recipes:['roast','brick']}
};
const RECIPES={
 roast:{name:'Pieczone jajko',input:{egg:1},output:{food:2},seconds:20},
 brick:{name:'Wypalanie cegieł',input:{clay:2},output:{brick:2},seconds:45}
};
const MAX_FUEL=8,DRY_LIMIT=15,MIN_HEAT=30;
/** Resolve a fire type without accepting inherited object keys. */
function type(id){return Object.hasOwn(TYPES,id)?TYPES[id]:null;}
/** Limit finite state values and replace invalid saved numbers with zero. */
function limit(n,max){return Number.isFinite(n)?Math.min(max,Math.max(0,n)):0;}
/** Initialise or migrate a fire station without granting fuel or completed production. */
function normalize(id,raw){
 const t=type(id);if(!t)return null;const f=raw||{},fuel=Math.floor(limit(f.fuel,MAX_FUEL)),burnLeft=limit(f.burnLeft,t.seconds),lit=f.lit===true&&burnLeft>0&&limit(f.heat,100)>0;
 const job=f.job&&t.recipes.includes(f.job.recipe)?{recipe:f.job.recipe,progress:limit(f.job.progress,RECIPES[f.job.recipe].seconds)}:null;
 return {fuel,moisture:fuel?limit(f.moisture,100):0,lit,burnLeft:lit?burnLeft:0,heat:lit?limit(f.heat,100):0,job};
}
/** A roof or closed oven protects the fuel and flame from local precipitation and wind. */
function exposed(id,e){return Boolean(type(id)&&!type(id).enclosed&&!e.sheltered);}
/** Initial moisture of a log placed in the station during precipitation. */
function incomingMoisture(id,e){return exposed(id,e)?e.weather==='rain'?80:e.weather==='snow'?35:0:0;}
/** Add one already-paid log to a bounded fuel bin, combining moisture by fuel mass. */
function addFuel(f,moisture){if(f.fuel>=MAX_FUEL)return false;f.moisture=(f.moisture*f.fuel+limit(moisture,100))/(f.fuel+1);f.fuel++;return true;}
/** Explain why ignition is not possible before consuming anything. */
function ignitionReason(id,f,e){
 if(!type(id))return 'Brak paleniska.';
 if(f.lit)return 'Ogień już płonie.';
 if(f.fuel<1)return 'Dołóż opał.';
 if(f.moisture>DRY_LIMIT)return 'Mokry opał — poczekaj aż wyschnie.';
 if(exposed(id,e)&&e.weather==='wind')return 'Silny wiatr utrudnia rozpalenie. Zbuduj dach.';
 return '';
}
/** Start one fuel unit; subsequent units are consumed only when needed. */
function startUnit(id,f){if(f.fuel<1||f.moisture>DRY_LIMIT)return false;f.fuel--;f.burnLeft=type(id).seconds;if(!f.fuel)f.moisture=0;return true;}
/** Light a dry fuel unit, without creating or replacing production orders. */
function ignite(id,f,e){const reason=ignitionReason(id,f,e);if(reason)return reason;if(!startUnit(id,f))return 'Brak suchego opału.';f.lit=true;f.heat=100;return '';}
/** Stop the active log and retain unburned stock and exact production progress. */
function extinguish(f){f.lit=false;f.heat=0;f.burnLeft=0;}
/** Apply only weather exposure, not fuel consumption or production time. */
function weatherStep(id,f,e,dt){
 const t=type(id);if(!t||!Number.isFinite(dt)||dt<=0)return;
 const open=exposed(id,e),rain=open&&e.weather==='rain',snow=open&&e.weather==='snow',wind=open&&e.weather==='wind';
 if(f.fuel){
  const wet=rain?4:snow?1.2:0,dry=e.frozen?.20:!open?2.5:wind?3.5:e.night?.4:1.6;
  f.moisture=limit(f.moisture+(wet||-dry)*dt,100);
 }else f.moisture=0;
 if(!f.lit)return;
 const loss=rain?t.rain:snow?t.snow:wind?.8:0;
 f.heat=limit(f.heat+(loss?-loss:8)*dt,100);
 if(f.heat<=0)extinguish(f);
}
/** Whether production can currently use the heat source. */
function hot(f){return Boolean(f.lit&&f.heat>=MIN_HEAT&&f.burnLeft>0);}
/** Advance paid fuel and a single thermal order for actual active gameplay seconds. */
function burnStep(id,f,e,dt){
 const t=type(id);if(!t||!Number.isFinite(dt)||dt<=0||!f.lit)return;
 const rate=exposed(id,e)&&e.weather==='wind'?1.25:1;
 let remaining=dt;
 while(remaining>1e-8&&f.lit){
  const span=Math.min(remaining,f.burnLeft/rate);
  if(hot(f)&&f.job){const recipe=RECIPES[f.job.recipe];f.job.progress=Math.min(recipe.seconds,f.job.progress+span);}
  f.burnLeft=Math.max(0,f.burnLeft-span*rate);remaining-=span;
  if(f.burnLeft<=1e-8){if(!startUnit(id,f))extinguish(f);}
 }
}
/** Validate one production request before the engine charges the materials. */
function recipeFor(id,recipe){const t=type(id);return t?.recipes.includes(recipe)?RECIPES[recipe]:null;}
/** Return completed goods, never an unfinished order. */
function output(f){const r=f.job&&RECIPES[f.job.recipe];return r&&f.job.progress>=r.seconds?{...r.output}:null;}
/** A station must be emptied before demolition to avoid silent loss. */
function occupied(f){return !!(f&&(f.lit||f.fuel||f.job));}
/** Localized status for target hints and the station panel. */
function status(f){return f.lit?(hot(f)?'Płonie':'Słaby ogień'):'Zgaszone';}
const api={TYPES,RECIPES,MAX_FUEL,DRY_LIMIT,MIN_HEAT,type,limit,normalize,exposed,incomingMoisture,addFuel,ignitionReason,startUnit,ignite,extinguish,weatherStep,hot,burnStep,recipeFor,output,occupied,status};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.Fire=api;
})(typeof globalThis!=='undefined'?globalThis:this);
