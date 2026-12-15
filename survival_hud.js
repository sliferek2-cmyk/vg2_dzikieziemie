/* Pure presentation helpers; never mutate the authoritative world. */
(function(root){
'use strict';
const TAB_KEYS=Object.freeze({tab:'storage',i:'storage',b:'build',j:'quest',o:'settle',u:'farm',k:'player',l:'forestry'});
/** Resolve a panel shortcut, falling back to settlement in a non-expedition world. */
function shortcut(key,questAvailable=true){
 const tab=Object.hasOwn(TAB_KEYS,String(key).toLowerCase())?TAB_KEYS[String(key).toLowerCase()]:null;
 return tab==='quest'&&!questAvailable?'settle':tab;
}
/** Suppress repetitive ground names in ordinary exploration, not in work modes. */
function targetLabel(text,mode,item){
 if(!text)return '';
 const groundMode=['build','gate','demolish','plant'].includes(mode)||(mode==='tool'&&['hoe','shovel'].includes(item));
 return text.startsWith('Ziemia ·')&&!groundMode?'':text;
}
/** Describe real hotbar tools; empty slots can never be active. */
function toolSlots(tools,owned,mode,item){
 return tools.map(([id,name,description],index)=>{
  const available=Array.isArray(owned)&&owned.includes(id);
  return {id,name,description,key:index+1,available,active:available&&mode==='tool'&&item===id};
 });
}
/** List positive, named resource stacks for the optional panel. */
function resources(ledger,names){
 return Object.entries(ledger||{}).filter(([key,count])=>Object.hasOwn(names,key)&&Number.isFinite(count)&&count>0)
  .map(([key,count])=>({name:names[key],count}));
}
/** Compact quest progress without duplicating journal rules. */
function questProgress(expedition){
 return expedition?'Zwoje '+expedition.pages.length+'/3 · Portal '+expedition.stage+'/3':'';
}
/** Validate the terrain and the actor's reachable approach using the real engine rules. */
function placementError(G,s,a,target,id){
 if(!target)return 'Nie wskazano ziemi. Wybierz pole kursorem lub na siatce budowy.';
 return G.buildError(s,a,target.x,target.y,id)||(G.pathfind(s,a,target.x,target.y,true)===null?'Brak dostępnej drogi.':'');
}
const api={shortcut,targetLabel,toolSlots,resources,questProgress,placementError};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.SurvivalHUD=api;
})(typeof globalThis!=='undefined'?globalThis:this);
