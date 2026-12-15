/* Resource-processing rules shared by offline and LAN simulation. */
(function(root){
'use strict';

/** Prototype MOD: recipes, material masses (0.1 kg), and discipline-specific product grades. */
const DISCIPLINES=Object.freeze({ceramics:'Ceramika',textiles:'Włókiennictwo',cooking:'Kulinaria'});
const GRADES=Object.freeze(['Zwykła','Dobra','Doskonała']);
const MATERIALS=Object.freeze({
 clay_paste:['Glina przygotowana',14],green_brick:['Mokra cegła',13],dry_brick:['Sucha cegła',12],
 green_pot:['Mokre naczynie',24],dry_pot:['Suche naczynie',22],
 brick:['Cegła wypalona',11],ceramic:['Naczynie ceramiczne',20],
 prepared_fiber:['Oczyszczone włókno',2],thread:['Przędza',3],rope:['Lina',8],cloth:['Tkanina',11],
 fish_meal:['Pieczona ryba',4],meat_meal:['Pieczone mięso',4],plant_meal:['Potrawa roślinna',4],bread_meal:['Placek',4],
 dried_fish:['Suszona ryba',3],dried_meat:['Suszone mięso',3],preserved_plant:['Susz spożywczy',2],hardtack:['Suchar',3],
 spoiled_food:['Zepsuta żywność',1]
});
const CRAFT_PRICES=Object.freeze({brick:2,ceramic:5,rope:3,cloth:5});
/** Each food defines shelf life, satiety and protein/carbohydrate/plant nutrition. */
const MEALS=Object.freeze({
 fish_meal:[180,35,32,5,0],meat_meal:[180,40,36,4,0],plant_meal:[180,28,5,8,36],bread_meal:[240,35,3,36,3],
 dried_fish:[1200,25,24,3,0],dried_meat:[1200,30,28,3,0],preserved_plant:[1200,18,3,5,26],hardtack:[1800,28,2,28,0]
});
const GRADED=Object.freeze([...Object.keys(CRAFT_PRICES),...Object.keys(MEALS)]);
/** Generate distinct stable item IDs; grade zero is the ordinary un-suffixed item. */
function gradeKey(kind,grade){return grade===0?kind:kind+'_q'+grade;}
/** Resolve a valid product family and grade without accepting forged identifiers. */
function productInfo(kind){
 if(typeof kind!=='string')return null;
 const match=/^(.+)_q([12])$/.exec(kind),base=match?match[1]:kind;
 return GRADED.includes(base)?{kind:base,grade:match?Number(match[2]):0}:null;
}
/** Build the graded catalog with identical mass across grades. */
function itemCatalog(){
 const items={},weights={};
 for(const [k,[name,w]] of Object.entries(MATERIALS)){items[k]=name;weights[k]=w;}
 for(const k of GRADED)for(let grade=1;grade<=2;grade++){const id=gradeKey(k,grade);items[id]=MATERIALS[k][0]+' · '+GRADES[grade];weights[id]=MATERIALS[k][1];}
 return {items,weights};
}
const MOD_CATALOG=itemCatalog();
const PERISHABLE=Object.freeze({
 fish:90,meat:120,fillet:75,cut_meat:90,
 ...Object.fromEntries(Object.entries(MEALS).flatMap(([k,[life]])=>[0,1,2].map(g=>[gradeKey(k,g),life])))
});
/** Define one immutable new recipe, with quality only on selected finished products. */
function modRecipe(name,input,output,icon,discipline,seconds,quality=false){return {name,input,output,icon,discipline,seconds,quality};}
const MOD_RECIPES={
 'prepare-clay':modRecipe('Wyrabianie gliny',{clay:2,raw_water:1},{clay_paste:2},'clay_paste','ceramics',3),
 'shape-brick':modRecipe('Formowanie cegieł',{clay_paste:2},{green_brick:2},'green_brick','ceramics',3),
 'dry-brick':modRecipe('Suszenie cegieł',{green_brick:2},{dry_brick:2},'dry_brick','ceramics',6),
 'fire-brick':modRecipe('Wypalanie cegieł',{dry_brick:2,firewood:1},{brick:2},'brick','ceramics',8,true),
 'shape-pot':modRecipe('Lepienie naczynia',{clay_paste:2},{green_pot:1},'green_pot','ceramics',4),
 'dry-pot':modRecipe('Suszenie naczynia',{green_pot:1},{dry_pot:1},'dry_pot','ceramics',6),
 'fire-pot':modRecipe('Wypalanie ceramiki',{dry_pot:1,firewood:1},{ceramic:1},'ceramic','ceramics',9,true),
 'clean-fiber':modRecipe('Czyszczenie włókien',{fiber:4},{prepared_fiber:3},'prepared_fiber','textiles',3),
 'spin-thread':modRecipe('Przędzenie',{prepared_fiber:3},{thread:2},'thread','textiles',4),
 'twist-rope':modRecipe('Skręcanie liny',{thread:3},{rope:1},'rope','textiles',4,true),
 'weave-cloth':modRecipe('Tkanie',{thread:4},{cloth:1},'cloth','textiles',6,true),
 'meal-fish':modRecipe('Potrawa z ryby',{fillet:1,firewood:1},{fish_meal:1},'fish_meal','cooking',4,true),
 'meal-meat':modRecipe('Potrawa mięsna',{cut_meat:1,firewood:1},{meat_meal:1},'meat_meal','cooking',4,true),
 'meal-plants':modRecipe('Potrawa roślinna',{dried_plant:4,firewood:1},{plant_meal:1},'plant_meal','cooking',4,true),
 'meal-bread':modRecipe('Placek z mąki',{flour:2,firewood:1},{bread_meal:1},'bread_meal','cooking',4,true),
 'preserve-fish':modRecipe('Suszenie ryby',{fillet:1,firewood:1},{dried_fish:1},'dried_fish','cooking',8,true),
 'preserve-meat':modRecipe('Suszenie mięsa',{cut_meat:1,firewood:1},{dried_meat:1},'dried_meat','cooking',8,true),
 'preserve-plants':modRecipe('Konserwacja roślin',{dried_plant:4,firewood:1},{preserved_plant:1},'preserved_plant','cooking',6,true),
 'bake-hardtack':modRecipe('Wypiekanie sucharów',{flour:2,firewood:1},{hardtack:1},'hardtack','cooking',7,true)
};
const MOD_STATIONS={
 woodtable:{items:['fiber','prepared_fiber','thread','rope','cloth'],recipes:['clean-fiber','spin-thread','twist-rope','weave-cloth']},
 stonetable:{items:['clay','raw_water','clay_paste','green_brick','dry_brick','green_pot','dry_pot'],recipes:['prepare-clay','shape-brick','dry-brick','shape-pot','dry-pot']},
 furnace:{items:['dry_brick','brick','dry_pot','ceramic'],recipes:['fire-brick','fire-pot']},
 foodtable:{items:Object.keys(MEALS),recipes:['meal-fish','meal-meat','meal-plants','meal-bread','preserve-fish','preserve-meat','preserve-plants','bake-hardtack']}
};
/** Return every quality ID for a finished product (or the original item). */
function familyKeys(kind){return GRADED.includes(kind)?[0,1,2].map(g=>gradeKey(kind,g)):[kind];}
/** Expand the existing physical station panels without introducing unrendered buildings. */
function extendStation(id,station){
 const extra=MOD_STATIONS[id];if(!extra)return station;
 return {...station,items:[...new Set([...station.items,...extra.items.flatMap(familyKeys)])],recipes:[...station.recipes,...extra.recipes]};
}
/** Fill missing save fields and reject invalid stored specializations. */
function initNeeds(a){
 a.thirst=Number.isFinite(a.thirst)?Math.max(0,Math.min(100,a.thirst)):100;
 a.nutrients=Object.fromEntries(['protein','carbs','plants'].map(k=>[k,Number.isFinite(a.nutrients?.[k])?Math.max(0,Math.min(100,a.nutrients[k])):75]));
 a.practice=Object.fromEntries(Object.keys(DISCIPLINES).map(k=>[k,Number.isSafeInteger(a.practice?.[k])?Math.max(0,a.practice[k]):0]));
 if(typeof a.specialty!=='string'||!Object.hasOwn(DISCIPLINES,a.specialty))a.specialty=null;
 if(!Number.isFinite(a.stomachUntil))a.stomachUntil=0;
 return a;
}
/** Specialize after three completed batches; switch only with no active production. */
function specialize(a,id){
 if(typeof id!=='string'||!Object.hasOwn(DISCIPLINES,id))return 'Nieznana specjalizacja.';
 if(orders(a).length)return 'Najpierw zakończ albo anuluj kolejkę.';
 initNeeds(a);
 if(a.practice[id]<3)return 'Ukończ 3 partie w tej dziedzinie.';
 a.specialty=id;return '';
}
/** Quality depends on demonstrated practice before the current batch, not client input. */
function qualityFor(a,r){
 if(!r.quality||a.specialty!==r.discipline)return 0;
 const n=a.practice?.[r.discipline]||0;return n>=20?2:n>=8?1:0;
}
/** Resolve the actual output of one transaction, retaining the canonical recipe for mass checks. */
function outputBundle(a,r,count){
 const grade=qualityFor(a,r);
 return Object.fromEntries(Object.entries(r.output).map(([k,v])=>[grade&&GRADED.includes(k)?gradeKey(k,grade):k,v*count]));
}
/** Practice is earned only for successfully completed work. */
function recordPractice(a,r,count){
 if(!r.discipline)return;
 initNeeds(a);a.practice[r.discipline]=Math.min(1000000,a.practice[r.discipline]+count);
}
/** Resolve the saved freshness owner for a player's actual inventory. */
function freshnessOwner(G,s,a){return G.survival(s)&&!a.npc?a:s;}
/** Conservative oldest-deadline stack policy: mixing cannot refresh old stock. Expired stock becomes waste. */
function syncFreshness(s,ledger,holder,ceilings={}){
 if(!ledger)return false;
 if(!holder.freshUntil||typeof holder.freshUntil!=='object'||Array.isArray(holder.freshUntil))holder.freshUntil={};
 let spoiled=0;
 for(const [k,life] of Object.entries(PERISHABLE)){
  if(!(ledger[k]>0)){delete holder.freshUntil[k];continue;}
  let until=holder.freshUntil[k];
  if(!Number.isFinite(until))until=s.time+life;
  if(Number.isFinite(ceilings[k]))until=Math.min(until,ceilings[k]);
  if(until<=s.time){spoiled+=ledger[k];ledger[k]=0;delete holder.freshUntil[k];}
  else holder.freshUntil[k]=until;
 }
 if(spoiled)ledger.spoiled_food=(ledger.spoiled_food||0)+spoiled;
 return spoiled>0;
}
/** Preserve the source deadline on successful physical storage transfers. */
function transferFresh(G,s,source,sourceOwner,dest,destOwner,kind,count,limit){
 syncFreshness(s,source,sourceOwner);syncFreshness(s,dest,destOwner);
 const deadline=sourceOwner.freshUntil?.[kind];
 if(!G.L.transfer(source,dest,{[kind]:count},limit))return false;
 syncFreshness(s,source,sourceOwner);syncFreshness(s,dest,destOwner,{[kind]:deadline});
 return true;
}
/** Track all saved food stocks, including warehouse food while nobody stands nearby. */
function ageWorld(G,s){
 for(const k in s.cells){
  const c=s.cells[k];
  if(c.products&&c.freshUntil)syncFreshness(s,c.products,c);
 }
 if(!G.survival(s)){syncFreshness(s,s.stock,s);return;}
 for(const a of Object.values(s.players))syncFreshness(s,a.pack,a);
 let changed=false;
 for(const t of G.stores(s))changed=syncFreshness(s,t.c.inventory,t.c)||changed;
 if(changed)G.syncStock(s);
}
/** Thirst and three food groups slowly decay in simulation time; heat raises thirst. */
function tickNeeds(a,s,dt){
 if(!Number.isFinite(a.thirst)||!a.nutrients)initNeeds(a);
 a.thirst=Math.max(0,a.thirst-dt*(s.weather==='heat'?.09:.045));
 for(const k of ['protein','carbs','plants'])a.nutrients[k]=Math.max(0,a.nutrients[k]-dt*.008);
 if(a.stomachUntil>s.time)a.hunger=Math.max(0,a.hunger-dt*.12);
}
/** Very low hydration or nutrition slows active manual production without soft-locking survival. */
function workRate(a){
 return (Number.isFinite(a.thirst)&&a.thirst<15?.5:1)*(a.nutrients&&Math.min(...Object.values(a.nutrients))<15?.75:1);
}
/** Drink one actual portion; raw water causes a bounded digestive penalty. */
function drink(G,s,a,kind){
 if(!['clean_water','raw_water','bucket'].includes(kind))return 'Nieznany napój.';
 initNeeds(a);
 if(a.thirst>=100)return 'Pragnienie jest już zaspokojone.';
 if(kind==='bucket'){
  if(!a.tools?.includes('bucket')||!Number.isInteger(a.bucket)||a.bucket<1||a.bucket>3)return 'Brak wody w wiadrze.';
  a.bucket--;
 }else if(!G.actorSpend(s,a,{[kind]:1}))return 'Brak wody.';
 const clean=kind==='clean_water';a.thirst=Math.min(100,a.thirst+(clean?35:20));
 if(!clean)a.stomachUntil=Math.max(a.stomachUntil,s.time+45);
 return '';
}
/** Add bounded nutrition to the three independent food groups. */
function nourish(a,protein,carbs,plants){
 initNeeds(a);for(const [k,v] of Object.entries({protein,carbs,plants}))a.nutrients[k]=Math.min(100,a.nutrients[k]+v);
}
/** Eat an actual non-expired meal; higher quality grants extra satiety/nutrition, not extra units. */
function eatMeal(G,s,a,kind){
 const info=productInfo(kind),meal=info&&MEALS[info.kind];if(!meal)return 'Nieznany posiłek.';
 const ledger=G.carried(s,a),owner=freshnessOwner(G,s,a);
 syncFreshness(s,ledger,owner);
 if(!G.actorSpend(s,a,{[kind]:1}))return 'Brak świeżego posiłku.';
 initNeeds(a);const bonus=1+info.grade*.15;
 a.hunger=Math.min(100,a.hunger+meal[1]*bonus);
 nourish(a,meal[2]*bonus,meal[3]*bonus,meal[4]*bonus);
 syncFreshness(s,ledger,owner);return '';
}
/** Sell exactly one finished non-food item at a physical market; quality raises its price. */
function sellCraft(G,s,a,kind){
 const info=productInfo(kind),price=info&&CRAFT_PRICES[info.kind];
 if(!price)return 'Nieznany wyrób.';
 if(!G.nearMarket(s,a))return 'Podejdź do kramu handlowego.';
 const ledger=G.carried(s,a),next={...ledger},coins=price*(info.grade+1);
 if(!G.L.remove(next,{[kind]:1})||!G.L.add(next,{coin:coins},G.survival(s)?G.packLimit(s,a):Infinity))return 'Brak wyrobu lub miejsca.';
 Object.assign(ledger,next);return '';
}
/** Remove waste, never convert spoiled food back into edible stock. */
function discardWaste(G,s,a){const ledger=G.carried(s,a);if(!ledger.spoiled_food)return 'Brak odpadów.';ledger.spoiled_food=0;return '';}

const ITEMS=Object.freeze({
 ...MOD_CATALOG.items,
 fish:'Surowa ryba',meat:'Surowe mięso',fillet:'Filet rybny',cut_meat:'Porcja mięsa',dried_plant:'Suszone rośliny',flour:'Mąka',
 branch:'Gałęzie z liśćmi',plank:'Deski',firewood:'Opał',stoneblock:'Bloki kamienne',gravel:'Żwir',slab:'Płyty kamienne',
 copper_ingot:'Sztabki miedzi',iron_ingot:'Sztabki żelaza',raw_water:'Woda surowa',clean_water:'Woda oczyszczona'
});
const WEIGHTS=Object.freeze({...MOD_CATALOG.weights,fish:12,meat:12,fillet:5,cut_meat:5,dried_plant:1,flour:3,branch:7,plank:7,firewood:6,stoneblock:27,gravel:5,slab:14,copper_ingot:17,iron_ingot:20,raw_water:10,clean_water:10});
const LIMIT=100;
const STATIONS=Object.freeze(Object.fromEntries(Object.entries({
 woodtable:{name:'Stół drwala',subtitle:'Obróbka drewna',description:'Przetwarzaj kłody i gałęzie na gotowe materiały.',icon:'wood',items:['wood','bark','branch','stick','leaf','plank','firewood'],cost:{wood:3,stone:2},level:1,recipes:['boards','fuel','sort']},
 stonetable:{name:'Stół kamieniarza',subtitle:'Obróbka kamienia',description:'Rozbijaj i obrabiaj kamień na materiały budowlane.',icon:'stone',items:['stone','stoneblock','gravel','slab'],cost:{plank:3,stone:4},level:1,recipes:['blocks','gravel','slabs']},
 furnace:{name:'Piec hutniczy',subtitle:'Obróbka metali',description:'Przetapiaj rudę ze złóż, zużywając opał.',icon:'firewood',items:['copper','iron','firewood','copper_ingot','iron_ingot'],cost:{stoneblock:2,clay:3,plank:2},level:2,recipes:['copper-ingot','iron-ingot']},
 waterfilter:{name:'Stanowisko oczyszczania wody',subtitle:'Obróbka wody',description:'Przelewaj wodę z wiadra i oczyszczaj ją przy użyciu piasku oraz opału.',icon:'clean_water',items:['raw_water','clean_water','sand','firewood'],cost:{plank:3,stoneblock:1,sand:2},level:1,recipes:['pour','purify']},
 foodtable:{name:'Stół obróbki żywności',subtitle:'Ryby, mięso i rośliny',description:'Przygotuj żywność z połowu, hodowli i upraw.',icon:'food',items:['fish','meat','fillet','cut_meat','leaf','dried_plant','grain0','grain1','grain2','grain3','flour','firewood','food'],cost:{wood:3,stone:2},level:1,recipes:['fillet','butcher','dry-leaves','mill0','mill1','mill2','mill3','cook-fish','cook-meat','cook-plants','bake']},
 ...Object.fromEntries(Object.entries({
  campfire:['Ognisko',{stone:3,stick:2}],torch:['Pochodnia stojąca',{stick:2,fiber:1}],
  hearth:['Palenisko otwarte',{stone:6,clay:2}],oven:['Piec zamknięty',{stone:8,clay:4}]
 }).map(([id,[name,cost]])=>[id,{name,cost,level:1,subtitle:'Ogień',description:'Dach chroni opał i płomień przed deszczem i śniegiem.',icon:'firewood',items:['wood','egg','clay'],recipes:[]}])),
 workshop:{name:'Warsztat',subtitle:'Narzędzia i zlecenia',description:'Wykonaj narzędzia lub zleć pracę mieszkańcom.',icon:'plank',items:['wood','stone','clay','tool'],recipes:[]},
 pen:{name:'Zagroda',subtitle:'Hodowla',description:'Zbierz jaja, nakarm zagrodę lub pozyskaj mięso.',icon:'meat',items:['egg','food','meat'],recipes:[]},
 source:{name:'Ujęcie wody',subtitle:'Pobieranie wody',description:'Napełnij wiadro przy studni lub brzegu i przelej wodę do zapasów.',icon:'raw_water',items:['raw_water','clean_water','fish'],recipes:['fill','pour','catch-fish']}
}).map(([id,t])=>[id,extendStation(id,t)])));
const RECIPES=Object.freeze({
 ...MOD_RECIPES,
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
const WOOD_RECIPES=Object.freeze(Object.fromEntries(['boards','fuel','sort'].map(k=>[k,RECIPES[k]])));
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
 if(!a||a.npc||!G.inside(x,y)||!Number.isFinite(a.x)||!Number.isFinite(a.y)||Math.hypot(a.x-x,a.y-y)>1.01)return 'Podejdź do stanowiska.';
 if(!station||stationAt(G,s,x,y)!==station)return 'Stanowisko nie istnieje lub zostało zmienione.';
 if(s.expedition&&G.pathfind(s,a,x,y,true)===null)return 'Stanowisko jest niedostępne.';
 return '';
}
const SLOT_COUNT=10, STACK_SIZE=100, BACKGROUND=Symbol('queued');
const FULL='Brak miejsca. Odbierz produkty ze stanowiska.';
/** Stacks are derived from item counts so grades never mix. */
function slots(items={}){
 const result=[];
 for(const [item,n] of Object.entries(items)){
  for(let left=n;left>0&&result.length<=SLOT_COUNT;left-=STACK_SIZE)
   result.push({item,count:Math.min(left,STACK_SIZE)});
 }
 return result;
}
/** Check every output together before charging any input. */
function canDeposit(c,output){
 const next={...c.products};
 for(const [k,n] of Object.entries(output))next[k]=(next[k]||0)+n;
 return slots(next).length<=SLOT_COUNT;
}
/** Claim one stack or all available products up to the actor’s carrying limit. */
function take(G,s,a,x,y,item,amount=STACK_SIZE){
 if(!Number.isSafeInteger(amount)||amount<1||amount>STACK_SIZE)return 'Niepoprawna liczba sztuk.';
 const err=access(G,s,a,x,y,stationAt(G,s,x,y));if(err)return err;
 const c=G.cell(s,x,y),ledger=G.carried(s,a),owner=freshnessOwner(G,s,a);
 if(!c.products||!c.structure)return 'Brak produktów.';
 syncFreshness(s,c.products,c);syncFreshness(s,ledger,owner);
 const limit=G.survival(s)?G.packLimit(s,a):Infinity;
 let moved=0;
 for(const stack of slots(c.products)){
  if(item!==undefined&&item!==stack.item)continue;
  const weight=G.L.WEIGHTS[stack.item];
  const count=Math.min(stack.count,amount,weight?Math.floor((limit-G.L.weight(ledger))/weight):stack.count);
  if(count>0&&transferFresh(G,s,c.products,c,ledger,owner,stack.item,count,limit))moved+=count;
  if(item!==undefined)break;
 }
 return moved?'':'Brak produktu lub miejsca w plecaku.';
}
/** Resolve the maximum safe number of batches from input, bucket and net weight. */
function maxBatches(G,s,a,x,y,id,queued=false){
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
 if(G.survival(s)&&!(queued&&G.cell(s,x,y).structure)){
  const delta=G.L.weight(r.output)-G.L.weight(r.input),weight=G.L.weight(ledger),capacity=G.packLimit(s,a);
  if(delta>0)max=Math.min(max,Math.floor((capacity-weight)/delta));
  else if(weight+max*delta>capacity)return 0;
 }
 return Math.max(0,max);
}
/** Validate the exact requested batch, independently of client button state. */
function validate(G,s,a,x,y,id,count=1,expected=null,mode=null){
 const station=stationAt(G,s,x,y);
 if(mode!==BACKGROUND){const err=access(G,s,a,x,y,expected||station);if(err)return err;}
 else if(!station||station!==expected)return 'Brak stanowiska.';
 if(typeof id!=='string'||!Object.hasOwn(RECIPES,id)||!STATIONS[station].recipes.includes(id)||!Number.isSafeInteger(count)||count<1||count>LIMIT)return 'Nieprawidłowa receptura lub liczba partii.';
 const r=RECIPES[id],ledger=G.carried(s,a);
 if(r.shore&&(!G.water(x,y)||count!==1))return 'Połów pojedynczej ryby tylko przy brzegu.';
 if(r.tool&&!a.tools?.includes(r.tool))return 'Wykonaj wiadro w zakładce Wyprawa.';
 if(r.bucketFill){if(count!==1)return 'Napełniaj jedno wiadro naraz.';if(a.bucket>=3)return 'Wiadro jest już pełne.';return '';}
 if(r.bucketUse&&(!Number.isInteger(a.bucket)||a.bucket>3||a.bucket<r.bucketUse*count))return 'Brak wody w wiadrze.';
 const input=bundle(r.input,count),output=bundle(r.output,count);
 if(!ledger||!G.L.has(ledger,input))return 'Brak surowców w ekwipunku.';
 if(mode&&G.cell(s,x,y).structure)return mode===BACKGROUND&&!canDeposit(G.cell(s,x,y),outputBundle(a,r,count))?FULL:'';
 if(G.survival(s)&&G.L.weight(ledger)-G.L.weight(input)+G.L.weight(output)>G.packLimit(s,a))return 'Za mało miejsca w plecaku.';
 return '';
}
/** Commit a validated exchange atomically; bucket charges and inventory cannot duplicate. */
function process(G,s,a,x,y,id,count=1,expected=null,mode=null){
 if(mode!==BACKGROUND){const denied=access(G,s,a,x,y,expected||stationAt(G,s,x,y));if(denied)return denied;}
 const ledger=G.carried(s,a),owner=freshnessOwner(G,s,a);
 syncFreshness(s,ledger,owner);
 const error=validate(G,s,a,x,y,id,count,expected,mode);if(error)return error;
 const r=RECIPES[id];
 if(r.bucketFill)return G.useTool(s,a,x,y,'bucket');
 const next={...ledger},output=outputBundle(a,r,count),ceilings={};
 if(id==='fillet')ceilings.fillet=owner.freshUntil.fish;
 if(id==='butcher')ceilings.cut_meat=owner.freshUntil.meat;
 const c=G.cell(s,x,y),store=mode===BACKGROUND&&c.structure;
 if(!G.L.remove(next,bundle(r.input,count)))return 'Brak składników.';
 if(store){
  if(!G.L.add(c.products??={},output,Infinity))return 'Nie można odłożyć produktów.';
  syncFreshness(s,c.products,c,ceilings);
 }else if(!G.L.add(next,output,G.survival(s)?G.packLimit(s,a):Infinity))return 'Nie można ukończyć obróbki.';
 Object.assign(ledger,next);
 syncFreshness(s,ledger,owner,store?{}:ceilings);recordPractice(a,r,count);
 if(r.bucketUse)a.bucket-=r.bucketUse*count;
 if(id!=='pour')G.gain(a,'craft',2*count);
 G.log(s,a.name+': '+r.name+' × '+count+'.');
 return '';
}
/** Backward-compatible wood-only validation. */
function woodError(G,s,a,x,y,id,count=1){return Object.hasOwn(WOOD_RECIPES,id)?validate(G,s,a,x,y,id,count,'woodtable'):'Nieprawidłowa receptura drewna.';}
/** Backward-compatible wood exchange. */
function woodProcess(G,s,a,x,y,id,count=1){const err=woodError(G,s,a,x,y,id,count);return err||process(G,s,a,x,y,id,count,'woodtable');}

/** Return saved orders without mutating old saves. */
function orders(a){return Array.isArray(a.production)?a.production:[];}
/** Duration in simulation seconds for one batch. */
function duration(id){return RECIPES[id]?.seconds||({'catch-fish':8,fill:1,pour:1,purify:5,'iron-ingot':6,'copper-ingot':5,'dry-leaves':4})[id]||2;}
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
 let n=maxBatches(proxy,s,shadow,x,y,id,true);
 if(n&&G.cell(s,x,y).structure)return n;
 // Respect current real carrying weight, including all pending output growth.
 if(G.survival(s)){const growth=G.L.weight(r.output)-G.L.weight(r.input);
 const pending=orders(a).reduce((sum,j)=>{const t=RECIPES[j.recipe];return sum+(t?Math.max(0,G.L.weight(t.output)-G.L.weight(t.input))*j.left:0)},0);
 if(growth>0)n=Math.min(n,Math.max(0,Math.floor((G.packLimit(s,a)-G.L.weight(G.carried(s,a))-pending)/growth)));}
 return n;
}
/** Count batches needed for the primary product, including pending production. */
function targetBatches(G,s,a,id,target,x,y){
 const r=Object.hasOwn(RECIPES,id)?RECIPES[id]:null,k=r&&Object.keys(r.output)[0];
 if(!k||!Number.isSafeInteger(target)||target<1||target>1000000)return 0;
 const pending=orders(a).reduce((n,j)=>n+((RECIPES[j.recipe]?.output[k]||0)-(RECIPES[j.recipe]?.input[k]||0))*j.left,0);
 const ledger=G.carried(s,a),ready=G.cell(s,x,y).products||{},stock=familyKeys(k).reduce((n,id)=>n+(ledger[id]||0)+(ready[id]||0),0);
 return Math.max(0,Math.ceil((target-stock-pending)/r.output[k]));
}
/** Queue a bounded authoritative order; no materials are consumed before completion. */
function enqueue(G,s,a,x,y,id,count,mode='exact',target=0){
 if(!Object.hasOwn(RECIPES,id)||!['exact','max','target'].includes(mode))return 'Nieprawidłowe zlecenie.';
 if(orders(a).length>=20)return 'Kolejka pełna.';
 const max=queueMax(G,s,a,x,y,id);
 if(mode==='max')count=max;
 if(mode==='target'){count=Math.min(max,targetBatches(G,s,a,id,target,x,y));}
 if(!Number.isSafeInteger(count)||count<1||count>max)return 'Brak dostępnych surowców lub miejsca.';
 a.production=orders(a);a.productionSeq=(a.productionSeq||0)+1;
 a.production.push({id:a.productionSeq,x,y,station:stationAt(G,s,x,y),recipe:id,left:count,total:count,elapsed:0,status:'waiting'});
 return '';
}
/** Cancel an outstanding order owned by the requesting actor. */
function cancel(a,id){const i=orders(a).findIndex(j=>j.id===id);if(i<0)return 'Nie ma takiego zlecenia.';a.production.splice(i,1);return '';}
/** Advance FIFO, while the world runs, even after leaving a built station. */
function advanceQueue(G,s,a,dt){
 const j=orders(a)[0];if(!j)return;
 if(a.productionPaused){j.status='paused';return;}
 if(stationAt(G,s,j.x,j.y)!==j.station){cancel(a,j.id);return;}
 const mode=G.cell(s,j.x,j.y).structure?BACKGROUND:null;
 const error=validate(G,s,a,j.x,j.y,j.recipe,1,j.station,mode);
 if(error){j.status=error;return;}
 j.status='running';j.elapsed=Math.min(duration(j.recipe),j.elapsed+dt*workRate(a));
 if(j.elapsed+1e-8<duration(j.recipe))return;
 const result=process(G,s,a,j.x,j.y,j.recipe,1,j.station,mode);
 if(result){j.status=result;return;}
 j.left--;j.elapsed=0;if(!j.left)cancel(a,j.id);
}

const api={SLOT_COUNT,STACK_SIZE,slots,canDeposit,take,DISCIPLINES,GRADES,MEALS,CRAFT_PRICES,PERISHABLE,MOD_RECIPES,gradeKey,productInfo,familyKeys,itemCatalog,modRecipe,extendStation,initNeeds,specialize,qualityFor,outputBundle,recordPractice,freshnessOwner,syncFreshness,transferFresh,ageWorld,tickNeeds,workRate,drink,nourish,eatMeal,sellCraft,discardWaste,orders,duration,projected,queueMax,targetBatches,enqueue,cancel,advanceQueue,ITEMS,WEIGHTS,STATIONS,RECIPES,WOOD_RECIPES,LIMIT,stationAt,buildings,bundle,access,maxBatches,validate,process,woodError,woodProcess};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.Processing=api;
})(typeof globalThis!=='undefined'?globalThis:this);
