/* Resource-processing rules shared by offline and LAN simulation. */
(function(root){
'use strict';
const ITEMS=Object.freeze({
 fish:'Surowa ryba',meat:'Surowe mięso',fillet:'Filet rybny',cut_meat:'Porcja mięsa',dried_plant:'Suszone rośliny',flour:'Mąka',
 branch:'Gałęzie z liśćmi',plank:'Deski',firewood:'Opał',stoneblock:'Bloki kamienne',gravel:'Żwir',slab:'Płyty kamienne',
 copper_ingot:'Sztabki miedzi',iron_ingot:'Sztabki żelaza',raw_water:'Woda surowa',clean_water:'Woda oczyszczona'
});
const WEIGHTS=Object.freeze({fish:12,meat:12,fillet:5,cut_meat:5,dried_plant:1,flour:3,branch:7,plank:7,firewood:6,stoneblock:27,gravel:5,slab:14,copper_ingot:17,iron_ingot:20,raw_water:10,clean_water:10});
const LIMIT=100;
const STATIONS=Object.freeze({
 woodtable:{name:'Stół drwala',subtitle:'Obróbka drewna',description:'Przetwarzaj kłody i gałęzie na gotowe materiały.',icon:'wood',items:['wood','bark','branch','stick','leaf','plank','firewood'],cost:{wood:3,stone:2},level:1,recipes:['boards','fuel','sort']},
 stonetable:{name:'Stół kamieniarza',subtitle:'Obróbka kamienia',description:'Rozbijaj i obrabiaj kamień na materiały budowlane.',icon:'stone',items:['stone','stoneblock','gravel','slab'],cost:{plank:3,stone:4},level:1,recipes:['blocks','gravel','slabs']},
 furnace:{name:'Piec hutniczy',subtitle:'Obróbka metali',description:'Przetapiaj rudę ze złóż, zużywając opał.',icon:'firewood',items:['copper','iron','firewood','copper_ingot','iron_ingot'],cost:{stoneblock:2,clay:3,plank:2},level:2,recipes:['copper-ingot','iron-ingot']},
 waterfilter:{name:'Stanowisko oczyszczania wody',subtitle:'Obróbka wody',description:'Przelewaj wodę z wiadra i oczyszczaj ją przy użyciu piasku oraz opału.',icon:'clean_water',items:['raw_water','clean_water','sand','firewood'],cost:{plank:3,stoneblock:1,sand:2},level:1,recipes:['pour','purify']},
 foodtable:{name:'Stół obróbki żywności',subtitle:'Ryby, mięso i rośliny',description:'Przygotuj żywność z połowu, hodowli i upraw.',icon:'food',items:['fish','meat','fillet','cut_meat','leaf','dried_plant','grain0','grain1','grain2','grain3','flour','firewood','food'],cost:{wood:3,stone:2},level:1,recipes:['fillet','butcher','dry-leaves','mill0','mill1','mill2','mill3','cook-fish','cook-meat','cook-plants','bake']},
 pen:{name:'Zagroda',subtitle:'Hodowla',description:'Zbierz jaja, nakarm zagrodę lub pozyskaj mięso.',icon:'meat',items:['egg','food','meat'],recipes:[]},
 source:{name:'Ujęcie wody',subtitle:'Pobieranie wody',description:'Napełnij wiadro przy studni lub brzegu i przelej wodę do zapasów.',icon:'raw_water',items:['raw_water','clean_water','fish'],recipes:['fill','pour','catch-fish']}
});
const RECIPES=Object.freeze({
 'catch-fish':{name:'Połów ryb',input:{},output:{fish:1},icon:'fish',shore:true},
 fillet:{name:'Filetowanie',input:{fish:1},output:{fillet:2},icon:'fish'},
 butcher:{name:'Rozbiór mięsa',input:{meat:1},output:{cut_meat:2},icon:'meat'},
 'dry-leaves':{name:'Suszenie roślin',input:{leaf:2},output:{dried_plant:2},icon:'leaf'},
 ...Object.fromEntries([0,1,2,3].map(i=>['mill'+i,{name:'Mielenie zboża ('+(i+1)+')',input:{['grain'+i]:1},output:{flour:1},icon:'flour'}])),
 'cook-fish':{name:'Pieczenie ryby',input:{fillet:1,firewood:1},output:{food:1},icon:'fish'},
 'cook-meat':{name:'Pieczenie mięsa',input:{cut_meat:1,firewood:1},output:{food:1},icon:'meat'},
 'cook-plants':{name:'Gotowanie roślin',input:{dried_plant:4,firewood:1},output:{food:1},icon:'leaf'},
 bake:{name:'Pieczenie placka',input:{flour:2,firewood:1},output:{food:1},icon:'flour'},
 boards:{name:'Deski',input:{wood:1},output:{plank:3},icon:'plank'},
 fuel:{name:'Opał',input:{wood:1},output:{firewood:4},icon:'firewood'},
 sort:{name:'Patyki i liście',input:{branch:1},output:{stick:2,leaf:3},icon:'branch'},
 blocks:{name:'Bloki kamienne',input:{stone:2},output:{stoneblock:1},icon:'stoneblock'},
 gravel:{name:'Żwir',input:{stone:1},output:{gravel:3},icon:'gravel'},
 slabs:{name:'Płyty kamienne',input:{stone:2},output:{slab:2},icon:'slab'},
 'copper-ingot':{name:'Sztabki miedzi',input:{copper:2,firewood:1},output:{copper_ingot:2},icon:'copper_ingot'},
 'iron-ingot':{name:'Sztabki żelaza',input:{iron:2,firewood:2},output:{iron_ingot:2},icon:'iron_ingot'},
 fill:{name:'Napełnij wiadro',input:{},output:{},bucketFill:true,tool:'bucket',icon:'raw_water'},
 pour:{name:'Przelej wodę',input:{},output:{raw_water:1},bucketUse:1,tool:'bucket',icon:'raw_water'},
 purify:{name:'Woda oczyszczona',input:{raw_water:2,sand:1,firewood:1},output:{clean_water:2},icon:'clean_water'}
});
for(const r of Object.values(RECIPES)){Object.freeze(r.input);Object.freeze(r.output);Object.freeze(r);}
for(const t of Object.values(STATIONS)){Object.freeze(t.items);Object.freeze(t.recipes);if(t.cost)Object.freeze(t.cost);Object.freeze(t);}
const WOOD_RECIPES=Object.freeze(Object.fromEntries(STATIONS.woodtable.recipes.map(k=>[k,RECIPES[k]])));
/** Identify a physical workstation or source from authoritative map coordinates. */
function stationAt(G,s,x,y){
 if(!G.inside(x,y))return null;
 const c=G.cell(s,x,y);
 if(c.structure&&c.structure!=='source'&&Object.hasOwn(STATIONS,c.structure))return c.structure;
 return c.structure==='well'||G.water(x,y)?'source':null;
}
/** Build the solid station definitions without altering older construction recipes. */
function buildings(){return Object.fromEntries(Object.entries(STATIONS).filter(([,v])=>v.cost).map(([id,v])=>[id,{name:v.name,cost:{...v.cost},level:v.level,layer:'structure',solid:true}]));}
/** Scale the immutable per-batch bundle. */
function bundle(items,n){return Object.fromEntries(Object.entries(items).map(([k,v])=>[k,v*n]));}
/** Check station, distance, region and actor before a resource transaction. */
function access(G,s,a,x,y,station){
 if(!a||a.npc||!G.inside(x,y)||!Number.isFinite(a.x)||!Number.isFinite(a.y)||Math.abs(a.x-x)+Math.abs(a.y-y)>1.01)return 'Podejdź do stanowiska.';
 if(!station||stationAt(G,s,x,y)!==station)return 'Stanowisko nie istnieje lub zostało zmienione.';
 if(s.expedition&&G.pathfind(s,a,x,y,true)===null)return 'Stanowisko jest niedostępne.';
 return '';
}
/** Resolve the maximum safe number of batches from input, bucket and net weight. */
function maxBatches(G,s,a,x,y,id){
 const station=stationAt(G,s,x,y),r=typeof id==='string'&&Object.hasOwn(RECIPES,id)?RECIPES[id]:null;
 if(!r||!station||!STATIONS[station].recipes.includes(id)||access(G,s,a,x,y,station))return 0;
 if(r.shore&&!G.water(x,y))return 0;
 if(r.tool&&!a.tools?.includes(r.tool))return 0;
 const ledger=G.carried(s,a);if(!ledger)return 0;
 const bucket=Number.isInteger(a.bucket)&&a.bucket>=0&&a.bucket<=3?a.bucket:0;
 if(r.bucketFill)return bucket<3?1:0;
 let max=r.shore?1:LIMIT;
 for(const [k,v] of Object.entries(r.input))max=Math.min(max,Math.floor((ledger[k]||0)/v));
 if(r.bucketUse)max=Math.min(max,Math.floor(bucket/r.bucketUse));
 if(G.survival(s)){
  const delta=G.L.weight(r.output)-G.L.weight(r.input),weight=G.L.weight(ledger),capacity=G.packLimit(s,a);
  if(delta>0)max=Math.min(max,Math.floor((capacity-weight)/delta));
  else if(weight+max*delta>capacity)return 0;
 }
 return Math.max(0,max);
}
/** Validate the exact requested batch, independently of client button state. */
function validate(G,s,a,x,y,id,count=1,expected=null){
 const station=stationAt(G,s,x,y),err=access(G,s,a,x,y,expected||station);if(err)return err;
 if(typeof id!=='string'||!Object.hasOwn(RECIPES,id)||!STATIONS[station].recipes.includes(id)||!Number.isSafeInteger(count)||count<1||count>LIMIT)return 'Nieprawidłowa receptura lub liczba partii.';
 const r=RECIPES[id],ledger=G.carried(s,a);
 if(r.shore&&(!G.water(x,y)||count!==1))return 'Połów pojedynczej ryby tylko przy brzegu.';
 if(r.tool&&!a.tools?.includes(r.tool))return 'Wykonaj wiadro w zakładce Wyprawa.';
 if(r.bucketFill){if(count!==1)return 'Napełniaj jedno wiadro naraz.';if(a.bucket>=3)return 'Wiadro jest już pełne.';return '';}
 if(r.bucketUse&&(!Number.isInteger(a.bucket)||a.bucket>3||a.bucket<r.bucketUse*count))return 'Brak wody w wiadrze.';
 const input=bundle(r.input,count),output=bundle(r.output,count);
 if(!ledger||!G.L.has(ledger,input))return 'Brak surowców w ekwipunku.';
 if(G.survival(s)&&G.L.weight(ledger)-G.L.weight(input)+G.L.weight(output)>G.packLimit(s,a))return 'Za mało miejsca w plecaku.';
 return '';
}
/** Commit a validated exchange atomically; bucket charges and inventory cannot duplicate. */
function process(G,s,a,x,y,id,count=1,expected=null){
 const error=validate(G,s,a,x,y,id,count,expected);if(error)return error;
 const r=RECIPES[id];
 if(r.bucketFill)return G.useTool(s,a,x,y,'bucket');
 const ledger=G.carried(s,a),next={...ledger};
 if(!G.L.remove(next,bundle(r.input,count))||!G.L.add(next,bundle(r.output,count),G.survival(s)?G.packLimit(s,a):Infinity))return 'Nie można ukończyć obróbki.';
 Object.assign(ledger,next);
 if(r.bucketUse)a.bucket-=r.bucketUse*count;
 if(id!=='pour')G.gain(a,'craft',2*count);
 G.log(s,a.name+': '+r.name+' × '+count+'.');
 return '';
}
/** Backward-compatible wood-only validation. */
function woodError(G,s,a,x,y,id,count=1){return validate(G,s,a,x,y,id,count,'woodtable');}
/** Backward-compatible wood exchange. */
function woodProcess(G,s,a,x,y,id,count=1){return process(G,s,a,x,y,id,count,'woodtable');}

/** Return saved orders without mutating old saves. */
function orders(a){return Array.isArray(a.production)?a.production:[];}
/** Duration in simulation seconds for one batch. */
function duration(id){return ({'catch-fish':8,fill:1,pour:1,purify:5,'iron-ingot':6,'copper-ingot':5,'dry-leaves':4})[id]||2;}
/** Simulate pending transactions against a private copy of the current ledger. */
function projected(G,s,a){
 const ledger={...G.carried(s,a)};let bucket=a.bucket||0;
 for(const j of orders(a)){const r=RECIPES[j.recipe];if(!r)continue;
  // Do not count future output as available input; reserve each outstanding input.
  for(const [k,v] of Object.entries(r.input))ledger[k]=Math.max(0,(ledger[k]||0)-v*j.left);
  if(r.bucketUse)bucket=Math.max(0,bucket-r.bucketUse*j.left);
 }
 return {ledger,bucket};
}
/** Determine available batches after reservations, preserving authority range checks. */
function queueMax(G,s,a,x,y,id){
 const r=RECIPES[id];if(!r||!Object.hasOwn(RECIPES,id))return 0;
 const p=projected(G,s,a),shadow={...a,bucket:p.bucket},proxy={...G,carried:()=>p.ledger,packLimit:()=>G.packLimit(s,a)};
 if((r.bucketFill||r.shore)&&orders(a).some(j=>j.recipe===id))return 0;
 if(r.bucketUse&&orders(a).some(j=>RECIPES[j.recipe]?.bucketFill))return 0;
 let n=maxBatches(proxy,s,shadow,x,y,id);
 // Respect current real carrying weight, including all pending output growth.
 if(G.survival(s)){const growth=G.L.weight(r.output)-G.L.weight(r.input);
 const pending=orders(a).reduce((sum,j)=>{const t=RECIPES[j.recipe];return sum+(t?Math.max(0,G.L.weight(t.output)-G.L.weight(t.input))*j.left:0)},0);
 if(growth>0)n=Math.min(n,Math.max(0,Math.floor((G.packLimit(s,a)-G.L.weight(G.carried(s,a))-pending)/growth)));}
 return n;
}
/** Count batches needed for the primary product, including pending production. */
function targetBatches(G,s,a,id,target){
 const r=Object.hasOwn(RECIPES,id)?RECIPES[id]:null,k=r&&Object.keys(r.output)[0];
 if(!k||!Number.isSafeInteger(target)||target<1||target>1000000)return 0;
 const pending=orders(a).reduce((n,j)=>n+((RECIPES[j.recipe]?.output[k]||0)-(RECIPES[j.recipe]?.input[k]||0))*j.left,0);
 return Math.max(0,Math.ceil((target-(G.carried(s,a)[k]||0)-pending)/r.output[k]));
}
/** Queue a bounded authoritative order; no materials are consumed before completion. */
function enqueue(G,s,a,x,y,id,count,mode='exact',target=0){
 if(!Object.hasOwn(RECIPES,id)||!['exact','max','target'].includes(mode))return 'Nieprawidłowe zlecenie.';
 if(orders(a).length>=20)return 'Kolejka pełna.';
 const max=queueMax(G,s,a,x,y,id);
 if(mode==='max')count=max;
 if(mode==='target'){count=Math.min(max,targetBatches(G,s,a,id,target));}
 if(!Number.isSafeInteger(count)||count<1||count>max)return 'Brak dostępnych surowców lub miejsca.';
 a.production=orders(a);a.productionSeq=(a.productionSeq||0)+1;
 a.production.push({id:a.productionSeq,x,y,station:stationAt(G,s,x,y),recipe:id,left:count,total:count,elapsed:0,status:'waiting'});
 return '';
}
/** Cancel an outstanding order owned by the requesting actor. */
function cancel(a,id){const i=orders(a).findIndex(j=>j.id===id);if(i<0)return 'Nie ma takiego zlecenia.';a.production.splice(i,1);return '';}
/** Advance FIFO, pausing away from a station or when materials become unavailable. */
function advanceQueue(G,s,a,dt){
 const j=orders(a)[0];if(!j)return;
 if(a.productionPaused){j.status='paused';return;}
 if(stationAt(G,s,j.x,j.y)!==j.station){cancel(a,j.id);return;}
 const error=validate(G,s,a,j.x,j.y,j.recipe,1,j.station);
 if(error){j.status=error;return;}
 j.status='running';j.elapsed=Math.min(duration(j.recipe),j.elapsed+dt);
 if(j.elapsed+1e-8<duration(j.recipe))return;
 const result=process(G,s,a,j.x,j.y,j.recipe,1,j.station);
 if(result){j.status=result;return;}
 j.left--;j.elapsed=0;if(!j.left)cancel(a,j.id);
}

const api={orders,duration,projected,queueMax,targetBatches,enqueue,cancel,advanceQueue,ITEMS,WEIGHTS,STATIONS,RECIPES,WOOD_RECIPES,LIMIT,stationAt,buildings,bundle,access,maxBatches,validate,process,woodError,woodProcess};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.Processing=api;
})(typeof globalThis!=='undefined'?globalThis:this);
