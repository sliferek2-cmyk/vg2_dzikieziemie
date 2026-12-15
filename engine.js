/* Wilds & Hearth: deterministic, server-authoritative gameplay rules. No browser dependencies. */
(function(root){
'use strict';
const P=typeof module!=='undefined'&&module.exports?require('./tree_physics.js'):root.TreePhysics;
const L=typeof module!=='undefined'&&module.exports?require('./logistics.js'):root.Logistics;
const Climate=typeof module!=='undefined'&&module.exports?require('./climate.js'):root.Climate;
const Fire=typeof module!=='undefined'&&module.exports?require('./fire.js'):root.Fire;
const W=36,H=26, START={x:17,y:13};
const RES={wood:'Kłody',bark:'Kora',stick:'Patyki',leaf:'Liście',stone:'Kamień',fiber:'Włókno',seed:'Nasiona',food:'Żywność',grain:'Zboże',egg:'Jaja',coin:'Monety',tool:'Narzędzia',clay:'Glina',brick:'Cegły'};
const DAY_SECONDS=Climate.DAY_SECONDS, ROCK={hits:3,fragments:9,gravity:4.9,regrowSeconds:60};
const TREE={hits:3,cuts:3,regrowSeconds:100,perCut:{wood:1,bark:1,stick:2,leaf:3}};
const TOOLS={axe:{name:'Siekiera'},pick:{name:'Kilof'},shovel:{name:'Łopata'},hoe:{name:'Motyka'},rake:{name:'Grabie'},bucket:{name:'Wiadro'}};
const SKILLS={gather:'Zbieractwo',mine:'Górnictwo',farm:'Rolnictwo',craft:'Rzemiosło',build:'Budowanie',herd:'Hodowla'};
const JOBS={gather:'Leśnictwo',mine:'Górnictwo',farm:'Rolnictwo',herd:'Hodowla',craft:'Warsztat'};
const BIOMES={desert:{name:'Pustynia',temp:35,soil:40,moist:22},forest:{name:'Las',temp:22,soil:78,moist:65},jungle:{name:'Dżungla',temp:29,soil:88,moist:88}};
const WEATHER=Climate.WEATHER;
const CROPS={wheat:{name:'Pszenica',temp:22,moist:65,seconds:28,yield:7},date:{name:'Daktyle',temp:35,moist:38,seconds:32,yield:6},taro:{name:'Taro',temp:29,moist:86,seconds:29,yield:8}};
const QUAL=['Niska','Zwykła','Dobra','Doskonała'];
const PRICES=[3,6,10,16];
const BUILD={floor:{name:'Podłoga',cost:{wood:3},layer:'floor',level:1},wall:{name:'Ściana',cost:{wood:4},layer:'structure',solid:true,level:1},door:{name:'Drzwi',cost:{wood:4},layer:'structure',level:1},roof:{name:'Dach',cost:{wood:4},layer:'roof',level:1},fence:{name:'Płot',cost:{wood:2},layer:'structure',solid:true,level:1},stonewall:{name:'Kamienny mur',cost:{stone:5},layer:'structure',solid:true,level:3},field:{name:'Pole uprawne',cost:{wood:2},layer:'structure',level:1},storage:{name:'Magazyn',cost:{wood:7,stone:2},layer:'structure',solid:true,level:1},bed:{name:'Posłanie',cost:{wood:3,fiber:2},layer:'structure',level:1},well:{name:'Studnia',cost:{wood:3,stone:7},layer:'structure',solid:true,level:1},market:{name:'Kram handlowy',cost:{wood:5,stone:2},layer:'structure',solid:true,level:2},workshop:{name:'Warsztat',cost:{wood:8,stone:4},layer:'structure',solid:true,level:2},pen:{name:'Zagroda',cost:{wood:8,fiber:2},layer:'structure',solid:true,level:2},campfire:{name:'Ognisko',cost:{stone:3,stick:2},layer:'structure',solid:true,level:1},torch:{name:'Pochodnia stojąca',cost:{stick:2,fiber:1},layer:'structure',solid:true,level:1},hearth:{name:'Palenisko otwarte',cost:{stone:6,clay:2},layer:'structure',solid:true,level:1},oven:{name:'Piec zamknięty',cost:{stone:8,clay:4},layer:'structure',solid:true,level:1}};
/** Clamp a number to a closed interval. */
function clamp(v,min,max){return Math.max(min,Math.min(max,v));}
/** Stable grid key. */
function key(x,y){return `${x},${y}`;}
/** Deterministic pseudo-random value in [0,1). */
function hash(x,y,n=0){let a=Math.imul(x+231,374761393)+Math.imul(y+719,668265263)+Math.imul(n+13,1274126177);a=Math.imul(a^(a>>>13),1274126177);return ((a^(a>>>16))>>>0)/4294967296;}
/** Test whether a coordinate lies on the world grid. */
function inside(x,y){return Number.isInteger(x)&&Number.isInteger(y)&&x>=0&&y>=0&&x<W&&y<H;}
/** Region follows irregular climatic borders. */
function biome(x,y){const bend=Math.sin(y*.34)*1.5;return x<10+bend?'desert':x>25+bend?'jungle':'forest';}
/** Water tiles form a small lake; the starting clearing remains dry. */
function water(x,y){return (x-7)**2/12+(y-20)**2/7<1;}
/** Read a cell without mutating state. */
function cell(s,x,y){return s.cells[key(x,y)]||{};}
/** Create a cell when first modified. */
function editCell(s,x,y){return s.cells[key(x,y)]||(s.cells[key(x,y)]={});}
/** Compute Euclidean actor distance. */
function dist(a,b){return Math.hypot(a.x-b.x,a.y-b.y);}
/** Get the level associated with accumulated experience. */
function level(xp){return 1+Math.floor(Math.sqrt(Math.max(0,xp)/12));}
/** Convert accumulated skill experience into a bounded skill score. */
function skill(a,name){return clamp(Math.floor(Math.sqrt(a.skills[name]||0)*6),0,100);}
/** Grant personal experience, independent of market pricing. */
function gain(a,name,amount=3){a.skills[name]=(a.skills[name]||0)+amount;a.xp+=amount;}
/** Add a message to the bounded shared event history. */
function log(s,text){s.events.unshift({time:s.time,text});s.events.length=Math.min(18,s.events.length);}
/** Create a skill-capable actor. */
function actor(id,name,x,y,npc=false){return {id,name,x,y,xp:0,skills:{gather:0,mine:0,farm:0,craft:0,build:0,herd:0},talents:{},tools:Object.keys(TOOLS),equipped:'axe',bucket:0,clothingWetness:0,hunger:100,energy:100,path:[],task:null,carry:null,npc,priorities:{gather:2,mine:3,farm:1,herd:2,craft:3},status:'Odpoczywa',lastError:''};}
/** Create the shared world with a clearing, starter supplies, and varied resources. */
function createWorld({demo=false,climateMode='calendar'}={}){climateMode=climateMode==='trial'?'trial':'calendar';const s={version:4,treeRevision:0,time:0,climateMode,calendarOffset:0,climate:Climate.at(0,climateMode),weather:'sun',weatherIndex:0,cells:{},stock:{wood:42,bark:0,stick:0,leaf:0,stone:24,fiber:14,seed:12,food:32,egg:0,coin:25,tool:0,clay:0,brick:0},grain:[0,0,0,0],players:{},npcs:{},orders:0,events:[],nextNpc:3};
 for(let y=0;y<H;y++)for(let x=0;x<W;x++){if(water(x,y)||Math.hypot(x-17,y-13)<4.4)continue;const b=biome(x,y),r=hash(x,y,1);const tree=b==='desert'?.055:b==='forest'?.18:.26;const rock=b==='desert'?.12:.07; if(r<tree)editCell(s,x,y).node={type:'tree',amount:3,regen:0};else if(r<tree+rock)editCell(s,x,y).node={type:'rock',amount:3,regen:0};else if(r<tree+rock+.08)editCell(s,x,y).node={type:'bush',amount:2,regen:0};}
 if(!demo){s.scenario='survival';s.version=5;s.stock=Object.fromEntries(Object.keys(RES).map(k=>[k,0]));s.nextNpc=1;
  for(const [x,y,name,job] of [[5,8,'Namar','mine'],[18,3,'Mira','farm'],[31,18,'Borin','gather'],[28,5,'Eira','herd']]){const e=editCell(s,x,y);delete e.node;e.encounter=true;e.wanderer={id:'wild-'+x+'-'+y,name,job,x,y};}
  for(const [x,y,type] of [[18,9,'tree'],[13,14,'tree'],[21,15,'rock'],[20,16,'bush']])editCell(s,x,y).node={type,amount:type==='bush'?2:3,regen:0};
  log(s,'Zaczynasz sam. Zbierz materiały, wybuduj magazyn i znajdź ludzi poza osadą.');return s;}
 s.scenario='demo';
 editCell(s,17,11).structure='storage';editCell(s,17,11).floor=true;editCell(s,15,12).structure='bed';editCell(s,16,11).structure='well';
 const f=editCell(s,19,12);f.structure='field';f.crop=makeCrop('wheat',19,12);f.crop.progress=.78;f.crop.sum=.78*.92;f.crop.weight=.78;editCell(s,19,13).structure='field';
 editCell(s,20,11).structure='pen';editCell(s,20,11).pen={feed:65,progress:.25,eggs:0};editCell(s,18,11).structure='workshop';
 s.npcs.n1=actor('n1','Mira',16,13,true);s.npcs.n1.skills.farm=35;s.npcs.n1.priorities={gather:3,mine:4,farm:1,herd:2,craft:3};
 s.npcs.n2=actor('n2','Borin',18,14,true);s.npcs.n2.skills.gather=35;s.npcs.n2.priorities={gather:1,mine:2,farm:3,herd:3,craft:4};
 editCell(s,22,17).wanderer=true;
 // A small demonstration shed and reachable resource nodes frame the clearing.
 for(const x of [14,15]){const e=editCell(s,x,10);e.floor=true;e.roof=true;e.structure=x===14?'wall':'door';e.rot=0;}
 editCell(s,18,9).node={type:'tree',amount:TREE.hits,regen:0};editCell(s,13,14).node={type:'tree',amount:3,regen:0};editCell(s,21,15).node={type:'rock',amount:3,regen:0};log(s,'Założono obóz. Mira i Borin są gotowi do pracy.');return s;}
/** Join the shared world; a reconnect preserves the original actor. */
function join(s,id,name='Wędrowiec'){if(!s.players[id]){if(Object.keys(s.players).length>=10)return null;const p=actor(id,String(name).slice(0,22),START.x,START.y);if(s.scenario==='survival'){p.pack=L.empty();Object.assign(p.pack,{food:6,seed:4,coin:5});}s.players[id]=p;log(s,`${p.name} wkracza do świata.`);}return s.players[id];}
/** Whether the world uses the survival inventory and capture contract. */
function survival(s){return s.scenario==='survival';}
/** List constructed storage containers with their physical coordinates. */
function stores(s){return Object.entries(s.cells).filter(([,c])=>c.structure==='storage').map(([k,c])=>{const [x,y]=k.split(',').map(Number);return{x,y,c};});}
/** Refresh shared settlement totals from real containers; never include player backpacks. */
function syncStock(s){if(!survival(s))return;const total=L.aggregate(stores(s).map(t=>t.c.inventory||{}));for(const k of Object.keys(RES))s.stock[k]=total[k]||0;for(let i=0;i<4;i++)s.grain[i]=total['grain'+i];}
/** Get the player's carried items, or legacy fixture stock. */
function carried(s,a){return survival(s)&&!a.npc?a.pack:s.stock;}
/** Consume the complete bill from the player's pack or actual settlement warehouses for workers. */
function actorSpend(s,a,items){return survival(s)&&!a.npc?L.remove(a.pack,items):spend(s,items);}
/** Check if a bundle fits a player before changing any world object. */
function canCarry(s,a,p){return !survival(s)||a.npc||L.fits(a.pack,L.cargo(p),L.PACK_LIMIT);}
/** Credit collected goods to a personal pack; legacy fixtures retain their original semantics. */
function receive(s,a,p){if(!p)return false;if(survival(s)&&!a.npc)return L.add(a.pack,L.cargo(p),L.PACK_LIMIT);deposit(s,p);return true;}
/** All material movements require a real, nearby storage building. */
function transferStock(s,a,x,y,direction,kind,amount){if(!survival(s)||!inside(x,y)||Math.abs(a.x-x)+Math.abs(a.y-y)>1.01)return 'Podejdź do magazynu.';const c=cell(s,x,y);if(c.structure!=='storage'||!c.inventory)return 'Najpierw wybuduj magazyn.';if(!Object.hasOwn(L.WEIGHTS,kind)||!Number.isSafeInteger(amount)||amount<1||amount>1000000||!['deposit','withdraw'].includes(direction))return 'Nieprawidłowy transfer.';const out=direction==='deposit';if(!L.transfer(out?a.pack:c.inventory,out?c.inventory:a.pack,{[kind]:amount},out?L.STORE_LIMIT:L.PACK_LIMIT))return 'Brak materiałów lub wolnego miejsca.';syncStock(s);return '';}
/** Deposit NPC cargo only into its actual destination, retaining cargo when full. */
function deliverCargo(s,c,p){if(c.structure!=='storage')return false;if(!survival(s)){deposit(s,p);return true;}if(!L.add(c.inventory,L.cargo(p),L.STORE_LIMIT))return false;syncStock(s);return true;}
/** Capture a remote encounter once, keeping it outside the active worker roster. */
function capture(s,a,c,x,y){if(Math.abs(a.x-x)+Math.abs(a.y-y)>1.01)return 'Podejdź do NPC.';if(!c.wanderer||typeof c.wanderer!=='object'||dist({x,y},START)<7)return 'NPC trzeba schwytać poza obozem.';if(a.escort)return 'Możesz prowadzić tylko jednego jeńca.';if(Object.keys(s.npcs).length+Object.values(s.cells).filter(v=>v.trainee).length+Object.values(s.players).filter(v=>v.escort).length>=12)return 'Limit 12 mieszkańców i jeńców.';a.escort={...c.wanderer};delete c.wanderer;log(s,`${a.name}: schwytano ${a.escort.name}. Sprowadź do przygotowanego posłania.`);return '';}
/** Return an escorted encounter to its origin when a LAN player disconnects. */
function releaseEscort(s,a){if(!a?.escort)return;const e=a.escort;editCell(s,e.x,e.y).wanderer={...e};delete a.escort;}
/** Start a timed training process at an unoccupied bed close to a built warehouse. */
function beginTraining(s,a,c,x,y){if(Math.abs(a.x-x)+Math.abs(a.y-y)>1.01)return 'Podejdź do posłania.';if(!a.escort)return 'Najpierw schwyć NPC poza osadą.';if(c.structure!=='bed'||c.trainee||Object.values(s.npcs).some(n=>n.home?.x===x&&n.home?.y===y))return 'Potrzebne wolne, wybudowane posłanie.';const t=stores(s).find(t=>dist(t,{x,y})<=5&&L.has(t.c.inventory,{food:4}));if(!t)return 'Potrzebujesz magazynu w promieniu 5 pól z 4 żywności.';L.remove(t.c.inventory,{food:4});syncStock(s);c.trainee={...a.escort,remaining:30};delete a.escort;log(s,`${c.trainee.name}: rozpoczęto przyuczenie (30 s).`);return '';}
/** Only a completed training process creates an autonomous, skill-capable worker. */
function updateTraining(s,c,x,y,dt){if(!c.trainee||!stores(s).some(t=>dist(t,{x,y})<=5))return;c.trainee.remaining=Math.max(0,c.trainee.remaining-dt);if(c.trainee.remaining>1e-8)return;const e=c.trainee,id='n'+s.nextNpc++;delete editCell(s,e.x,e.y).encounter;const n=actor(id,e.name,x,y,true);n.home={x,y};n.origin=e.id;n.skills[e.job]=35;n.priorities[e.job]=1;s.npcs[id]=n;delete c.trainee;log(s,`${n.name} jest gotów do pracy.`);}
/** Check that all requested stock is available. */
function afford(s,cost){return Object.entries(cost).every(([k,v])=>(s.stock[k]||0)>=v);}
/** Apply an atomic resource transaction. */
function spend(s,cost){if(!afford(s,cost))return false;if(survival(s)){for(const [k,v] of Object.entries(cost)){let left=v;for(const t of stores(s)){const n=Math.min(left,t.c.inventory[k]||0);if(n)L.remove(t.c.inventory,{[k]:n});left-=n;if(!left)break;}}syncStock(s);return true;}for(const [k,v] of Object.entries(cost))s.stock[k]-=v;return true;}
/** Determine if movement is physically possible. */
function walkable(s,x,y){if(!inside(x,y)||water(x,y))return false;const c=cell(s,x,y);return !(c.node&&c.node.amount>0&&c.node.type!=='bush'&&!(c.node.type==='tree'&&treeStage(c.node)==='fallen'))&&!BUILD[c.structure]?.solid;}
/** Compute a shortest orthogonal path, optionally to an adjacent tile. */
function pathfind(s,from,tx,ty,near=false){if(!inside(tx,ty))return null;const sx=clamp(Math.round(from.x),0,W-1),sy=clamp(Math.round(from.y),0,H-1);const done=(x,y)=>near?Math.abs(x-tx)+Math.abs(y-ty)<=1:x===tx&&y===ty;if(done(sx,sy))return [];const q=[[sx,sy]],seen=new Map([[key(sx,sy),null]]);let end=null;for(let i=0;i<q.length;i++){const [x,y]=q[i];for(const [dx,dy] of [[1,0],[0,1],[-1,0],[0,-1]]){const nx=x+dx,ny=y+dy,k=key(nx,ny);if(seen.has(k)||!walkable(s,nx,ny))continue;seen.set(k,[x,y]);if(done(nx,ny)){end=[nx,ny];break;}q.push([nx,ny]);}if(end)break;}if(!end)return null;const path=[];while(end&&!(end[0]===sx&&end[1]===sy)){path.unshift({x:end[0],y:end[1]});end=seen.get(key(...end));}return path;}
/** Move an actor along its current path using continuous positions. */
/** Sample actual terrain and puddle depth at a continuous position; lakes remain non-walkable. */
function waterContact(s,x,y,profile=climateProfile(s)){
 const e=environment(s,x,y,profile),floor=P.terrainHeight(x,y,profile.basinShape),tileX=Math.round(x),tileY=Math.round(y);
 const level=water(tileX,tileY)?-.16:e.waterLevel;
 return Number.isFinite(level)?Math.max(0,level-floor):0;
}
/** Apply wetting/drying along the travelled segment, including stationary time at its end. */
function updateWetness(s,a,dt,from={x:a.x,y:a.y},travelTime=0){
 if(!Number.isFinite(dt)||dt<=0)return;
 const profile=climateProfile(s),distance=dist(from,a),duration=clamp(travelTime,0,dt);
 const sample=(x,y,h)=>{const e=environment(s,x,y,profile);a.clothingWetness=Climate.wetClothing(a.clothingWetness,e,waterContact(s,x,y,profile),h);};
 if(duration>0&&distance>0){const count=Math.max(1,Math.ceil(distance/.06),Math.ceil(duration/.1));for(let i=0;i<count;i++){const t=(i+.5)/count;sample(from.x+(a.x-from.x)*t,from.y+(a.y-from.y)*t,duration/count);}}
 if(dt>duration||distance===0)sample(a.x,a.y,distance===0?dt:dt-duration);
}
/** Calculate movement from the slowest of the current and destination terrain, including crouching. */
function movementSpeed(s,a,t){
 const current=environment(s,a.x,a.y),next=environment(s,t.x,t.y),base=a.npc?2.45:a.crouching?1.95:4.7;
 return base*Math.min(current.movement,next.movement);
}
/** Move one authoritative route segment and integrate clothing state even when stationary. */
function advance(s,a,dt){
 if(!Number.isFinite(dt)||dt<=0)return;
 const from={x:a.x,y:a.y},t=a.path[0];
 if(!t){updateWetness(s,a,dt);return;}
 if(!walkable(s,t.x,t.y)){a.path=[];if(a.npc)a.task=null;else a.pending=null;updateWetness(s,a,dt);return;}
 const d=dist(a,t),speed=movementSpeed(s,a,t),step=dt*speed;
 if(d<=step){a.x=t.x;a.y=t.y;a.path.shift();}else{a.x+=(t.x-a.x)/d*step;a.y+=(t.y-a.y)/d*step;}
 updateWetness(s,a,dt,from,Math.min(dt,d/speed));
}
/** Schedule a move without performing its future work prematurely. */
function route(s,a,x,y,near){const p=pathfind(s,a,x,y,near);if(p===null)return false;const anchor={x:Math.round(a.x),y:Math.round(a.y)};if(dist(a,anchor)>.001&&walkable(s,anchor.x,anchor.y))p.unshift(anchor);a.path=p;return true;}
/** Create a crop with local soil and moisture. */
function makeCrop(type,x,y){const b=BIOMES[biome(x,y)];return {type,moist:b.moist,soil:b.soil,progress:0,sum:0,weight:0};}
/** Compute current environmental suitability; no biome is an absolute lock. */
function suitability(c,b,w){const spec=CROPS[c.type],t=clamp(1-Math.abs(b.temp+w.heat-spec.temp)/30,.15,1),m=clamp(1-Math.abs(c.moist-spec.moist)/75,.05,1);return clamp(t*.40+m*.42+(c.soil/100)*.18,.05,1);}
/** Integrate growth and historical stress for an individual crop. */
/** Snow water equivalent is stored while frozen, then slowly infiltrates the soil during thaw. */
function hydrateSoil(soil,b,w,dt){
 if(!Number.isFinite(dt)||dt<=0)return;
 dt*=w.mode==='calendar'?Climate.TRIAL_DAY_SECONDS/Climate.DAY_SECONDS:1;
 let reserve=Number.isFinite(soil.snowWater)?clamp(soil.snowWater,0,100):0;
 if(w.weather==='snow'&&!w.sheltered){reserve=clamp(reserve+dt,0,100);soil.snowWater=reserve;}
 if(w.frozen)return;
 const released=Math.min(reserve,1.6*dt);
 if(reserve>0)soil.snowWater=reserve-released;
 const evap=Math.max(0,b.temp+(w.heat||0))*.025+(w.evaporation||0);
 soil.moist=clamp((Number.isFinite(soil.moist)?soil.moist:b.moist)+((w.rain||0)-evap)*dt+released,0,100);
}
/** Update water even when ripe; frost pauses biological growth, not snow retention. */
function grow(c,b,w,dt,waterDt=dt){hydrateSoil(c,b,w,waterDt);if(c.progress>=1||w.frozen)return;const q=suitability(c,b,w),inc=Math.min(1-c.progress,dt*q*(w.growth??1)/CROPS[c.type].seconds);c.progress+=inc;c.sum+=inc*q;c.weight+=inc;}
/** Unplanted fields retain their moisture and snow reserve for the next sowing. */
function updateFieldWater(s,c,x,y,dt,waterDt=dt){
 const b=BIOMES[biome(x,y)],w=environment(s,x,y);
 if(c.crop)grow(c.crop,b,w,dt,waterDt);
 else if(c.structure==='field'){c.fieldWater=c.fieldWater||{moist:b.moist};hydrateSoil(c.fieldWater,b,w,waterDt);}
}
/** Supported offline test rates; invalid inputs cannot alter the calendar. */
const CALENDAR_RATES=Object.freeze([0,1,10,60,600,3600]);
/** Resolve an explicit test rate, defaulting to normal speed. */
function calendarRate(value){return CALENDAR_RATES.includes(value)?value:1;}
/** Update soil water and fire exposure during a calendar jump, splitting intervals at weather boundaries.
 * Plant growth, NPCs, clothing, fuel burn and thermal production timers remain untouched.
 */
function integrateCalendarWater(s,seconds){
 if(s.climateMode!=='calendar'||!Number.isFinite(seconds)||seconds<=0||seconds>Climate.YEAR_DAYS*Climate.DAY_SECONDS)return false;
 const fields=Object.entries(s.cells).filter(([,c])=>c.crop||c.structure==='field').map(([k,c])=>{
  const [x,y]=k.split(',').map(Number),b=BIOMES[biome(x,y)];
  if(!c.crop&&!c.fieldWater)c.fieldWater={moist:b.moist};
  return {x,y,c,b,soil:c.crop||c.fieldWater};
 });
 const fires=fireStations(s);
 if(!fields.length&&!fires.length)return true;
 const offset=Number.isFinite(s.calendarOffset)?s.calendarOffset:0,start=Math.max(0,s.time+offset);
 let cursor=0;
 while(seconds-cursor>1e-8){
  const absolute=start+cursor,untilWeather=(Math.floor(absolute/Climate.WEATHER_SECONDS)+1)*Climate.WEATHER_SECONDS-absolute;
  const span=Math.min(seconds-cursor,150,Math.max(1e-7,untilWeather));
  const p=Climate.at(s.time,'calendar',offset+cursor+span/2);
  for(const f of fields)hydrateSoil(f.soil,f.b,environment(s,f.x,f.y,p),span);
  for(const t of fires){const lit=t.c.fire.lit;Fire.weatherStep(t.c.structure,t.c.fire,environment(s,t.x,t.y,p),span);if(lit&&!t.c.fire.lit)log(s,BUILD[t.c.structure].name+' — ogień zgasł podczas zmiany pogody.');}
  cursor+=span;
 }
 return true;
}
/** Advance a local calendar without advancing the simulation clock or executing game actions.
 * This API is deliberately not exposed through command() or the LAN HTTP interface.
 */
function advanceCalendar(s,seconds){
 if(!integrateCalendarWater(s,seconds))return false;
 s.calendarOffset=(Number.isFinite(s.calendarOffset)?s.calendarOffset:0)+seconds;
 syncClimate(s);return true;
}
/** Calculate time until the next dawn, weather period or season. At a boundary, jump to the following one. */
function calendarJumpSeconds(s,target){
 if(s.climateMode!=='calendar')return 0;
 const p=climateProfile(s);
 if(target==='weather')return p.weatherRemainingSeconds;
 if(target==='season')return p.remainingSeconds;
 if(target==='day')return Climate.DAY_SECONDS-Math.max(0,p.elapsed+p.calendarOffset)%Climate.DAY_SECONDS;
 return 0;
}
/** Apply one whitelisted calendar jump and preserve independent gameplay timers. */
function jumpCalendar(s,target){return advanceCalendar(s,calendarJumpSeconds(s,target));}
/** Explain why manual watering is unnecessary; precipitation must actually reach the plot. */
function irrigationReason(s,c,x,y){
 const w=environment(s,x,y);
 if(w.frozen)return 'Zamarznięta gleba — rośliny czekają na odwilż.';
 if(w.naturalIrrigation||(c.crop?.snowWater||0)>0)return 'Naturalne nawodnienie — podlewanie niepotrzebne.';
 return '';
}
/** Store soil water independently of a harvested plant. */
function retainFieldWater(c){c.fieldWater={moist:c.crop.moist,snowWater:c.crop.snowWater||0};}
/** Determine yield and grade from history and the harvester's farming skill. */
function harvestResult(c,a){const q=clamp((c.weight?c.sum/c.weight:0)*.82+skill(a,'farm')/100*.18+(a.talents.farm?.05:0),0,1);return {kind:'grain',grade:q>=.90?3:q>=.74?2:q>=.51?1:0,amount:Math.max(1,Math.round(CROPS[c.type].yield*(.45+q*.75)))};}
/** Deposit a physical cargo into the settlement's stock. */
function deposit(s,p){if(!p)return false;if(survival(s)){const t=stores(s).find(t=>L.fits(t.c.inventory,L.cargo(p),L.STORE_LIMIT));return t?deliverCargo(s,t.c,p):false;}if(p.items){for(const [kind,amount] of Object.entries(p.items))s.stock[kind]=(s.stock[kind]||0)+amount;return;}if(p.kind==='grain')s.grain[p.grade]+=p.amount;else s.stock[p.kind]=(s.stock[p.kind]||0)+p.amount;}
/** Gather finite resources and schedule their regrowth. */
function gather(s,a,c){if(!c.node||c.node.type!=='bush'||c.node.amount<=0)return null;const n=c.node;n.amount--;if(!n.amount)n.regen=s.time+32;gain(a,'gather',4);return {kind:'fiber',amount:3+Math.floor(skill(a,'gather')/35)};}
/** Derive a tree's lifecycle, including compatibility with older saves. */
function treeStage(n){return n?.type==='tree'?(n.stage||(n.amount>0?'standing':'stump')):null;}
/** True while a tree or its uncollected materials occupy the origin tile. */
function treeOccupied(c){const stage=treeStage(c.node);return !!stage&&stage!=='stump';}
/** Determine if a tree can be processed or gathered by a forestry worker. */
function forestryTarget(c){return ['standing','fallen','debris'].includes(treeStage(c.node));}
/** Mark changed tree geometry for both native renderers and the LAN client. */
function touchTree(s){s.treeRevision=(s.treeRevision||0)+1;}
/** Choose a cardinal fall direction away from the cutter, favoring a clear landing strip. */
function fallDirection(s,a,x,y){const away={x:x-a.x,y:y-a.y};const dirs=[[1,0],[-1,0],[0,1],[0,-1]];const score=([dx,dy])=>{let v=dx*away.x+dy*away.y;for(let i=1;i<=3;i++){const xx=x+dx*i,yy=y+dy*i,c=cell(s,xx,yy);if(!inside(xx,yy)||water(xx,yy))v-=50;else if(c.structure||c.floor||c.roof||c.node?.amount||treeOccupied(c))v-=8;}return v;};return dirs.sort((p,q)=>score(q)-score(p))[0];}
/** Determine the length of the tree model, shared by simulation and graphics. */
function treeLength(x,y){return 1.8+hash(x,y,77)*1.3;}
/** Build a shared physical pose from authoritative state, with a static legacy fallback. */
function treePose(x,y,n,shape=1){if(n.physics)return P.pose(n.physics);const dir=n.dir||[1,0],angle=treeStage(n)==='standing'?0:Math.PI/2;return {base:[x,P.terrainHeight(x,y,shape)+P.CUT,y],axis:[dir[0]*Math.sin(angle),Math.cos(angle),dir[1]*Math.sin(angle)],dir,angle};}
/** Initialise a cut tree with gravity, angular velocity and a stump hinge. */
function beginTreeFall(s,a,x,y,n){n.stage='falling';n.fallStart=s.time;n.dir=fallDirection(s,a,x,y);n.amount=TREE.cuts;n.loot={};n.physics=P.create(x,y,n.dir,treeLength(x,y),terrainFor(s));}
/** Convert a legacy animation into a valid physics snapshot, preserving loot and lifecycle. */
function migrateTree(s,x,y,n){const stage=treeStage(n);if(n.physics||!['falling','fallen','debris'].includes(stage))return;n.dir=n.dir||[1,0];n.physics=P.create(x,y,n.dir,treeLength(x,y),terrainFor(s));if(stage==='falling'){let elapsed=clamp(s.time-(n.fallStart??s.time),0,10);while(elapsed>1e-8&&n.physics.phase!=='rest'){const dt=Math.min(.5,elapsed);P.advance(n.physics,dt,terrainFor(s));elapsed-=dt;}if(n.physics.phase==='rest')n.stage='fallen';}else{for(let i=0;i<40&&n.physics.phase!=='rest';i++)P.advance(n.physics,.5,terrainFor(s));}}
/** Determine a ground-based loot anchor from the settled trunk's actual base. */
function treeLootOrigin(x,y,n){const p=treePose(x,y,n);return [p.base[0],p.base[2]];}
/** Record a short swing for animated feedback, shared across clients. */
function markSwing(s,a,x,y,tool='axe'){a.swing={start:s.time,end:s.time+.48,x,y,tool};}
/** Cut a standing tree or section a fallen trunk, never crediting stock before pickup. */
function chopTree(s,a,x,y){const n=cell(s,x,y).node,stage=treeStage(n);if(!stage||stage==='stump')return 'Siekiera wymaga drzewa lub powalonego pnia.';if(!a.tools?.includes('axe'))return 'Brak siekiery.';if(stage==='falling')return 'Drzewo jeszcze upada — zaczekaj.';if(stage==='debris')return 'Kłody i pozostałe surowce zbierz wolnymi rękami (0 lub F).';if(a.swing?.end>s.time)return 'Poczekaj na zakończenie uderzenia.';markSwing(s,a,x,y);gain(a,'gather',2);
 if(stage==='standing'){n.amount=Math.max(0,n.amount-1);if(n.amount===0){beginTreeFall(s,a,x,y,n);log(s,`${a.name}: drzewo upada!`);}else log(s,`${a.name}: cięcie pnia — pozostało ${n.amount}.`);}
 else {n.amount--;n.loot=n.loot||{};for(const [kind,amount] of Object.entries(TREE.perCut))n.loot[kind]=(n.loot[kind]||0)+amount;if(n.amount===0)n.stage='debris';log(s,`${a.name}: odcięto kłodę, korę, patyki i liście (${TREE.cuts-n.amount}/${TREE.cuts}).`);}
 touchTree(s);return '';}
/** Collect the actual pile; clearing it prevents duplicate pickup by other players. */
function takeTreeLoot(s,a,c){const n=c.node;if(!n||!Object.values(n.loot||{}).some(v=>v>0))return null;const cargo={items:{...n.loot}};n.loot={};if(treeStage(n)==='debris'){n.stage='stump';n.regen=s.time+TREE.regrowSeconds;delete n.dir;delete n.fallStart;delete n.physics;}gain(a,'gather',2);touchTree(s);return cargo;}
/** Complete falling and regrowth as authoritative state transitions. */
function updateTree(s,c,x,y,dt){const n=c.node,stage=treeStage(n);if(stage==='falling'){if(!n.physics)migrateTree(s,x,y,n);P.advance(n.physics,dt,terrainFor(s));if(n.physics.phase==='rest'){n.stage='fallen';touchTree(s);}}else if(stage==='stump'&&n.regen<=s.time&&!c.structure&&!c.floor&&!c.roof){c.node={type:'tree',amount:TREE.hits,regen:0};touchTree(s);}}
/** Rock lifecycle, compatible with intact and exhausted nodes from older saves. */
function rockStage(n){return n?.type==='rock'?(n.stage||(n.amount>0?'solid':'depleted')):null;}
/** Prevent construction while uncollected stone remains at the mining site. */
function rockOccupied(c){const stage=rockStage(c.node);return !!stage&&stage!=='depleted';}
/** Deterministic radial debris velocities, one fragment for every recoverable stone unit. */
function makeRockFragments(x,y,terrain=P.terrainHeight){return Array.from({length:ROCK.fragments},(_,i)=>{const a=i*2.399963+hash(x,y,91)*6.283185,r=.09+hash(i,x,y)*.12,xx=x+Math.cos(a)*r,yy=y+Math.sin(a)*r,size=.075+hash(i,y,x)*.055;return{x:xx,y:yy,z:terrain(xx,yy)+.25+hash(i,x,7)*.15,vx:Math.cos(a)*(.32+hash(i,x,11)*.40),vy:Math.sin(a)*(.32+hash(i,y,12)*.40),vz:.55+hash(i,y,13)*.75,size,angle:a,spin:(hash(i,x,14)-.5)*9,rest:false};});}
/** Integrate each fragment with gravity, ground restitution, friction and an explicit sleep condition. */
function advanceRockFragment(f,dt,terrain=P.terrainHeight){if(f.rest)return;let left=dt;while(left>1e-8&&!f.rest){const h=Math.min(left,1/120);left-=h;f.vz-=ROCK.gravity*h;f.x=clamp(f.x+f.vx*h,0,W-1);f.y=clamp(f.y+f.vy*h,0,H-1);f.z+=f.vz*h;f.angle+=f.spin*h;const floor=terrain(f.x,f.y)+f.size*.72;if(f.z<=floor){f.z=floor;f.vz=f.vz<-.22?-f.vz*.24:0;f.vx*=.72;f.vy*=.72;f.spin*=.64;if(Math.hypot(f.vx,f.vy,f.vz)<.12){f.vx=f.vy=f.vz=f.spin=0;f.rest=true;}}}}
/** Hit rock without granting inventory; the last hit releases physical fragments. */
function strikeRock(s,a,x,y){const n=cell(s,x,y).node;if(rockStage(n)!=='solid')return 'Kilof wymaga całej skały; odłamki zbierz rękami (F).';if(!a.tools?.includes('pick'))return 'Brak kilofa.';if(a.swing?.end>s.time)return 'Poczekaj na zakończenie uderzenia.';markSwing(s,a,x,y,'pick');gain(a,'mine',4);n.amount=Math.max(0,n.amount-1);if(n.amount===0){n.stage='breaking';n.fragments=makeRockFragments(x,y,terrainFor(s));log(s,`${a.name}: skała rozpada się na odłamki.`);}else log(s,`${a.name}: skała pęka (${ROCK.hits-n.amount}/${ROCK.hits}).`);touchTree(s);return '';}
/** Atomically collect settled debris; a second player cannot collect it again. */
function takeRockLoot(s,a,c){const n=c.node;if(rockStage(n)!=='rubble')return null;const amount=n.fragments.length;n.fragments=[];n.stage='depleted';n.regen=s.time+ROCK.regrowSeconds;gain(a,'mine',2);touchTree(s);return {kind:'stone',amount};}
/** Keep fragment motion authoritative and regenerate the site only after collection. */
function updateRock(s,c,x,y,dt){const n=c.node,stage=rockStage(n);if(stage==='breaking'){const terrain=terrainFor(s);for(const f of n.fragments)advanceRockFragment(f,dt,terrain);if(n.fragments.every(f=>f.rest)){n.stage='rubble';touchTree(s);}}else if(stage==='depleted'&&n.regen<=s.time&&!c.structure&&!c.floor&&!c.roof){c.node={type:'rock',amount:ROCK.hits,regen:0};touchTree(s);}}
/** Return a climate profile derived from authoritative simulation time, even in migrated saves. */
function climateProfile(s){const mode=s.climateMode==='trial'?'trial':'calendar',offset=mode==='trial'?0:(Number.isFinite(s.calendarOffset)?s.calendarOffset:0);return s.climate&&s.climate.elapsed===s.time&&s.climate.mode===mode&&s.climate.calendarOffset===offset&&Number.isFinite(s.climate.basinShape)&&Number.isFinite(s.climate.puddle)?s.climate:Climate.at(s.time,mode,offset);}
/** Use the same calendar and offset for renderer cache keys as the authority. */
function visualProfile(s){return Climate.visualProfile(climateProfile(s));}
/** Publish the common calendar and notify players when season or weather changes. */
function syncClimate(s,announce=true){
 const old=s.climate,p=climateProfile(s),seasonChanged=old?.index!==p.index||old?.season!==p.season,weatherChanged=s.weather!==p.weather,oldShape=old?.basinShape??1;
 s.climate=p;s.weatherIndex=p.weatherIndex;s.weather=p.weather;
 if(oldShape!==p.basinShape)alignClimateBodies(s);
 if(announce&&(seasonChanged||weatherChanged))log(s,seasonChanged?`Pora roku: ${p.seasonName}. Pogoda: ${WEATHER[p.weather].name.toLowerCase()}.`:`Pogoda: ${WEATHER[p.weather].name.toLowerCase()}.`);return p;
}
/** Capture a world-specific terrain sampler for physics; no mutable global state in the engine. */
function terrainFor(s){const shape=climateProfile(s).basinShape;return (x,y)=>P.terrainHeight(x,y,shape);}
/** Keep settled trees and stone fragments supported during small terrain changes. */
function alignClimateBodies(s){
 const terrain=terrainFor(s);let changed=false;
 for(const c of Object.values(s.cells||{})){
  const n=c.node;if(n?.physics?.phase==='rest'){P.alignResting(n.physics,terrain);changed=true;}
  for(const f of n?.fragments||[])if(f.rest){f.z=terrain(f.x,f.y)+f.size*.72;changed=true;}
 }
 if(changed)touchTree(s);
}
/** Compute the environment of one cell; shelter and biome affect the local result. */
function environment(s,x,y,profile=climateProfile(s)){
 x=Math.round(x);y=Math.round(y);const b=biome(x,y),basin=P.basin(x,y,profile.basinShape),site=Climate.site(x,y,P.baseTerrainHeight);
 return Climate.local(profile,b,BIOMES[b].temp,cell(s,x,y),{...site,pool:basin?1:0,capacity:basin?.capacity??0,floor:basin?.floor},water(x,y));
}
/** The visual sun and HUD share the authoritative clock in either calendar mode. */
function dayHour(s){return climateProfile(s).hour;}
/** Preserve old inventories and initialise the new schema when loading a previous world. */
function upgradeWorld(s){s.scenario=s.scenario||'demo';delete s.dayOffset;if(!s.climateMode){s.climateMode='calendar';s.calendarOffset=s.climate?.season?Climate.legacyCalendarOffset(s.time):0;}s.climateMode=s.climateMode==='trial'?'trial':'calendar';if(!Number.isFinite(s.calendarOffset))s.calendarOffset=0;for(const a of [...Object.values(s.players||{}),...Object.values(s.npcs||{})])a.clothingWetness=Climate.clampWetness(a.clothingWetness);for(const a of Object.values(s.players||{}))if(!Object.hasOwn(a,'equipped'))a.equipped='axe';for(const k of ['bark','stick','leaf','brick'])s.stock[k]=s.stock[k]||0;for(const [k,c] of Object.entries(s.cells)){if(c.node?.type==='tree'){const [x,y]=k.split(',').map(Number);migrateTree(s,x,y,c.node);}if(Fire.type(c.structure))c.fire=Fire.normalize(c.structure,c.fire);}s.version=survival(s)?5:4;s.treeRevision=s.treeRevision||0;if(survival(s)){for(const a of Object.values(s.players))a.pack=a.pack||L.empty();for(const t of stores(s))t.c.inventory=t.c.inventory||L.empty();syncStock(s);}syncClimate(s,false);return s;}
/** List actual fire stations; no implicit fire objects are created by the renderer. */
function fireStations(s){return Object.entries(s.cells).filter(([,c])=>Fire.type(c.structure)&&c.fire).map(([k,c])=>{const [x,y]=k.split(',').map(Number);return{x,y,c};});}
/** Apply a fire action at a reachable adjacent construction, charging and crediting the ledger once. */
function fireAction(s,a,cmd){
 const {x,y,action}=cmd;if(!inside(x,y)||Math.abs(a.x-x)+Math.abs(a.y-y)>1.01)return 'Podejdź do paleniska.';
 const c=cell(s,x,y),id=c.structure;if(!Fire.type(id)||!c.fire)return 'Najpierw zbuduj źródło ognia.';
 const f=c.fire,e=environment(s,x,y);
 switch(action){
  case'fuel':
   if(f.fuel>=Fire.MAX_FUEL)return 'Zapas opału pełny.';
   if(!actorSpend(s,a,{wood:1}))return 'Potrzebujesz jednej kłody.';
   Fire.addFuel(f,Fire.incomingMoisture(id,e));return '';
  case'ignite':return Fire.ignite(id,f,e);
  case'extinguish':Fire.extinguish(f);return '';
  case'unload':
   if(!f.fuel)return 'Brak zapasu opału.';
   if(f.moisture>Fire.DRY_LIMIT)return 'Mokry opał — wysusz go przed odzyskaniem.';
   if(!receive(s,a,{items:{wood:1}}))return 'Ekwipunek pełny.';
   f.fuel--;if(!f.fuel)f.moisture=0;return '';
  case'discard':
   if(!f.fuel)return 'Brak zapasu opału.';
   f.fuel=0;f.moisture=0;return '';
  case'produce':{
   const recipe=Fire.recipeFor(id,cmd.recipe);if(!recipe)return 'Nieznana receptura.';
   if(f.job)return 'Najpierw odbierz poprzedni produkt.';
   if(!actorSpend(s,a,recipe.input))return 'Brak składników.';
   f.job={recipe:cmd.recipe,progress:0};return '';
  }
  case'collect':{
   const items=Fire.output(f);if(!items)return 'Produkcja jeszcze trwa.';
   if(!receive(s,a,{items}))return 'Ekwipunek pełny.';
   f.job=null;gain(a,'craft',5);return '';
  }
  case'cancel':
   if(!f.job)return 'Brak zadania.';
   if(f.job.progress>0)return 'Rozpoczęty proces wymaga dokończenia.';
   if(!receive(s,a,{items:Fire.RECIPES[f.job.recipe].input}))return 'Ekwipunek pełny.';
   f.job=null;return '';
  default:return 'Nieznana czynność paleniska.';
 }
}
/** Tick actual combustion and log an extinguishing transition once. */
function updateFire(s,c,x,y,dt,weatherDt=dt){
 if(!Fire.type(c.structure)||!c.fire)return;
 const f=c.fire,e=environment(s,x,y),wasLit=f.lit;
 Fire.weatherStep(c.structure,f,e,weatherDt);Fire.burnStep(c.structure,f,e,dt);
 if(wasLit&&!f.lit)log(s,BUILD[c.structure].name+' — ogień zgasł.');
}
/** Validate and place a single modular construction component. */
function build(s,a,x,y,id,rot=0){const def=Object.hasOwn(BUILD,id)?BUILD[id]:null;if(!def||!inside(x,y)||water(x,y))return 'Nie można budować w tym miejscu.';const c=cell(s,x,y);if(level(a.xp)<def.level)return `Wymagany poziom ${def.level}.`;if(c.node?.amount||treeOccupied(c)||rockOccupied(c)||c.wanderer||c.encounter)return 'Najpierw usuń przeszkodę.';if(c[def.layer])return 'To miejsce jest już zajęte.';if(id==='roof'&&!c.floor&&!c.structure)return 'Dach wymaga elementu podparcia.';if(def.solid&&[...Object.values(s.players),...Object.values(s.npcs)].some(p=>dist(p,{x,y})<.65))return 'Ktoś stoi w miejscu budowy.';if(!actorSpend(s,a,def.cost))return 'Brak surowców w ekwipunku.';const e=editCell(s,x,y);e[def.layer]=def.layer==='structure'?id:true;if(def.layer==='structure')e.rot=rot%2;if(id==='storage'&&survival(s)){e.inventory=L.empty();syncStock(s);}if(id==='pen')e.pen={feed:survival(s)?0:55,progress:0,eggs:0};if(Fire.type(id))e.fire=Fire.normalize(id);gain(a,'build',5);log(s,`${a.name}: ${def.name} — zbudowano.`);return '';}
/** Remove the topmost built layer and refund part of its material cost. */
function demolish(s,a,x,y){const c=cell(s,x,y);const id=c.roof?'roof':c.structure|| (c.floor?'floor':null);if(!id)return 'Brak konstrukcji.';if(Fire.type(id)&&Fire.occupied(c.fire))return 'Najpierw zgaś ogień, opróżnij opał i zakończ produkcję.';const d=BUILD[id];const refund=Object.fromEntries(Object.entries(d.cost).map(([k,v])=>[k,Math.floor(v/2)]));if(survival(s)){if(id==='storage'&&L.weight(c.inventory)>0)return 'Opróżnij magazyn przed rozbiórką.';if(id==='bed'&&(c.trainee||Object.values(s.npcs).some(n=>n.home?.x===x&&n.home?.y===y)))return 'To posłanie jest zajęte.';if(!canCarry(s,a,{items:refund}))return 'Za mało miejsca na odzyskane materiały.';}delete c[d.layer];if(d.layer==='structure'){delete c.crop;delete c.fieldWater;delete c.pen;delete c.rot;delete c.soilBonus;delete c.fire;}if(survival(s)){if(id==='storage')delete c.inventory;receive(s,a,{items:refund});syncStock(s);}else for(const [k,v] of Object.entries(d.cost))s.stock[k]+=Math.floor(v/2);log(s,`${a.name}: rozebrano ${d.name.toLowerCase()}.`);return '';}
/** Plant a selected species in a prepared field. */
function plant(s,a,c,x,y,type){if(c.structure!=='field'||c.crop)return 'Wybierz puste pole.';if(!Object.hasOwn(CROPS,type))return 'Nieznana roślina.';if(!actorSpend(s,a,{seed:1}))return 'Brak nasion.';c.crop=makeCrop(type,x,y);if(c.fieldWater){c.crop.moist=clamp(c.fieldWater.moist,0,100);c.crop.snowWater=clamp(c.fieldWater.snowWater||0,0,100);delete c.fieldWater;}c.crop.soil=clamp(c.crop.soil+(c.soilBonus||0),0,100);gain(a,'farm',3);return '';}
/** Irrigate using water drawn from a nearby constructed well. */
function irrigate(s,a,c,x,y){if(!c.crop)return 'Nie ma tu roślin.';const reason=irrigationReason(s,c,x,y);if(reason)return reason;const wells=targets(s,t=>t.structure==='well');if(!wells.some(t=>dist(t,{x,y})<=8))return 'Potrzebna studnia w promieniu 8 pól.';c.crop.moist=clamp(c.crop.moist+(a.talents.farm?36:28),0,100);gain(a,'farm',1);return '';}
/** Harvest mature crops, returning their cargo and a seed. */
function reap(s,a,c){if(!c.crop||c.crop.progress<.99999)return null;const result=harvestResult(c.crop,a);if(survival(s)){const bundle={items:{['grain'+result.grade]:result.amount,seed:1}};if(!canCarry(s,a,bundle))return null;retainFieldWater(c);delete c.crop;gain(a,'farm',6);return {...result,items:bundle.items};}retainFieldWater(c);delete c.crop;s.stock.seed++;gain(a,'farm',6);return result;}
/** Enumerate actual cells that satisfy a predicate. */
function targets(s,pred){return Object.entries(s.cells).map(([k,v])=>{const [x,y]=k.split(',').map(Number);return{x,y,v};}).filter(t=>pred(t.v,t.x,t.y)).map(({x,y})=>({x,y}));}
/** Find an available, reachable target by distance. */
function closest(s,a,filter,reserved=new Set()){return targets(s,filter).filter(t=>!reserved.has(key(t.x,t.y))).sort((p,q)=>dist(a,p)-dist(a,q)).find(t=>pathfind(s,a,t.x,t.y,true)!==null);}
/** Claim a task only when a route actually exists. */
function assign(s,a,type,t,seconds=1.2){if(!t||!route(s,a,t.x,t.y,true))return false;a.task={type,x:t.x,y:t.y,remaining:seconds};a.status=({gather:'Ścina drzewo',section:'Rozrąbuje pień',collectTree:'Zbiera kłody i gałęzie',mine:'Rozbija skałę',collectRock:'Zbiera odłamki',harvest:'Zbiera plony',plant:'Sadzenie',water:'Nawadnia',feed:'Karmi zwierzęta',eggs:'Zbiera jaja',craft:'Wytwarza narzędzia',deliver:'Niesie towary',eat:'Idzie na posiłek',rest:'Odpoczywa'})[type];return true;}
/** NPCs choose work using priorities, real needs, stock and reservations. */
function chooseTask(s,a){const reserved=new Set(Object.values(s.npcs).filter(n=>n.id!==a.id&&n.task&&!['deliver','eat','rest'].includes(n.task.type)).map(n=>key(n.task.x,n.task.y)));const storage=()=>closest(s,a,c=>c.structure==='storage'&&(!survival(s)||!a.carry||L.fits(c.inventory,L.cargo(a.carry),L.STORE_LIMIT)));const find=p=>closest(s,a,p,reserved);
 if(a.carry){if(!assign(s,a,'deliver',storage(),.4))a.status='Brak dostępnego magazynu';return;}
 if(survival(s)&&!stores(s).length){a.status='Najpierw zbuduj magazyn';return;}
 if(a.hunger<40&&s.stock.food>0&&assign(s,a,'eat',survival(s)?closest(s,a,c=>c.structure==='storage'&&L.has(c.inventory,{food:1})):storage(),.8))return;
 if(a.energy<28&&assign(s,a,'rest',closest(s,a,(c,x,y)=>c.structure==='bed'&&(!survival(s)||!a.home||(a.home.x===x&&a.home.y===y))),3))return;
 if(survival(s)&&(a.hunger<=0||a.energy<=0)){a.status=a.hunger<=0?'Brak żywności':'Brak posłania';return;}
 const jobs=Object.keys(JOBS).filter(j=>a.priorities[j]>0).sort((j,k)=>a.priorities[j]-a.priorities[k]);
 for(const j of jobs){if(j==='gather'&&a.tools?.includes('axe')){if(assign(s,a,'collectTree',find(c=>treeStage(c.node)==='debris'),.6))return;if(assign(s,a,'section',find(c=>treeStage(c.node)==='fallen'),1.1))return;if(s.stock.wood<95&&assign(s,a,'gather',find(c=>treeStage(c.node)==='standing'),1.1))return;}
 if(j==='mine'&&a.tools?.includes('pick')){if(assign(s,a,'collectRock',find(c=>rockStage(c.node)==='rubble'),.6))return;if(s.stock.stone<65&&assign(s,a,'mine',find(c=>rockStage(c.node)==='solid'),1.7))return;}
 if(j==='farm'){if(assign(s,a,'harvest',find(c=>c.crop?.progress>=.99999),1))return;if(s.stock.seed>0&&assign(s,a,'plant',find(c=>c.structure==='field'&&!c.crop),.8))return;if(assign(s,a,'water',find((c,x,y)=>c.crop&&!irrigationReason(s,c,x,y)&&c.crop.moist<Math.max(10,CROPS[c.crop.type].moist-23)&&targets(s,v=>v.structure==='well').some(w=>dist(w,{x,y})<=8)),.7))return;}
 if(j==='herd'){if(assign(s,a,'eggs',find(c=>c.pen?.eggs>0),1))return;if(s.stock.food>0&&assign(s,a,'feed',find(c=>c.pen&&c.pen.feed<30),.8))return;}
 if(j==='craft'&&s.orders>0&&afford(s,{wood:3,stone:2})&&assign(s,a,'craft',find(c=>c.structure==='workshop'),2))return;}
 a.status='Czas wolny';if(hash(Math.floor(s.time),Number(a.id.slice(1))||1,4)>.6){const tx=START.x+Math.floor(hash(Math.floor(s.time),a.x|0,8)*7)-3,ty=START.y+Math.floor(hash(Math.floor(s.time),a.y|0,9)*7)-3;route(s,a,tx,ty,false);}}
/** Complete one reserved NPC task; real stock changes happen here, not on assignment. */
function finishTask(s,a){const t=a.task,c=cell(s,t.x,t.y);let cargo=null;switch(t.type){case'gather':case'section':chopTree(s,a,t.x,t.y);break;case'collectTree':cargo=takeTreeLoot(s,a,c);break;case'mine':strikeRock(s,a,t.x,t.y);break;case'collectRock':cargo=takeRockLoot(s,a,c);break;case'harvest':cargo=reap(s,a,c);break;case'plant':plant(s,a,c,t.x,t.y,biome(t.x,t.y)==='desert'?'date':biome(t.x,t.y)==='jungle'?'taro':'wheat');break;case'water':irrigate(s,a,c,t.x,t.y);break;case'feed':if(c.pen&&spend(s,{food:1})){c.pen.feed=clamp(c.pen.feed+50,0,100);gain(a,'herd',3);}break;case'eggs':if(c.pen?.eggs){cargo={kind:'egg',amount:c.pen.eggs};c.pen.eggs=0;gain(a,'herd',4);}break;case'craft':if(c.structure==='workshop'&&s.orders>0&&spend(s,{wood:3,stone:2})){s.orders--;cargo={kind:'tool',amount:1};gain(a,'craft',5);}break;case'deliver':if(c.structure==='storage'&&a.carry&&deliverCargo(s,c,a.carry))a.carry=null;break;case'eat':if(c.structure==='storage'){if(survival(s)){if(L.remove(c.inventory,{food:1})){a.hunger=100;syncStock(s);}}else if(spend(s,{food:1}))a.hunger=100;}break;case'rest':if(c.structure==='bed')a.energy=100;break;}if(cargo)a.carry=cargo;a.task=null;a.status='Wybiera zadanie';}
 /** Is the actor beside a constructed trade stand? */
function nearMarket(s,a){return targets(s,c=>c.structure==='market').some(t=>Math.abs(a.x-t.x)+Math.abs(a.y-t.y)<=1.01);}
/** Buy or sell against a quality-only price schedule. */
function market(s,mode,grade){if(!Number.isInteger(grade)||grade<0||grade>3)return 'Niepoprawna jakość.';if(mode==='sell'){if(s.grain[grade]<1)return 'Brak plonów tej jakości.';s.grain[grade]--;s.stock.coin+=PRICES[grade];return '';}return 'Nieznana transakcja.';}
/** Perform a tool-specific action; each successful action changes authoritative world state. */
function useTool(s,a,x,y,id){
 if(!inside(x,y)||!Object.hasOwn(TOOLS,id)||!a.tools?.includes(id))return 'Nie masz tego narzędzia.';
 const c=cell(s,x,y),empty=!water(x,y)&&!c.node?.amount&&!treeOccupied(c)&&!rockOccupied(c)&&!c.structure&&!c.floor&&!c.roof&&!c.wanderer&&!c.encounter;
 switch(id){
 case'axe':return chopTree(s,a,x,y);
 case'pick':{
  return strikeRock(s,a,x,y);
 }
 case'shovel':{
  if(!empty)return 'Łopata: wybierz wolny fragment ziemi.';
  if(c.dug)return 'To miejsce zostało już przekopane.';
  const e=editCell(s,x,y);e.dug=true;e.soilBonus=5;if(!receive(s,a,{kind:'clay',amount:2})){delete e.dug;delete e.soilBonus;return 'Ekwipunek jest pełny.';}gain(a,'gather',3);log(s,`${a.name}: wykopano 2 gliny.`);return '';
 }
 case'hoe':{
  if(!empty)return 'Motyka: potrzebny wolny teren.';
  const e=editCell(s,x,y);e.structure='field';gain(a,'farm',4);log(s,`${a.name}: przygotowano pole.`);return '';
 }
 case'rake':{
  if(c.structure!=='field')return 'Grabie: wybierz pole uprawne.';
  if(c.raked)return 'Pole jest już zagrabione.';
  c.raked=true;c.soilBonus=(c.soilBonus||0)+10;if(c.crop)c.crop.soil=clamp(c.crop.soil+10,0,100);gain(a,'farm',2);return '';
 }
 case'bucket':{
  if(c.structure==='well'||water(x,y)){a.bucket=3;log(s,`${a.name}: napełniono wiadro.`);return '';}
  if(!c.crop)return 'Wiadro: wybierz studnię, wodę lub roślinę.';
  const reason=irrigationReason(s,c,x,y);if(reason)return reason;
  if(!a.bucket)return 'Wiadro jest puste. Napełnij je przy studni.';
  if(c.crop.moist>=99)return 'Gleba jest już nasiąknięta.';
  a.bucket--;c.crop.moist=clamp(c.crop.moist+(a.talents.farm?36:28),0,100);gain(a,'farm',1);return '';
 }
 default:return 'Nieznane narzędzie.';
 }
}
/** Execute an interaction after the player reaches the target tile. */
function perform(s,a,cmd){const {x,y}=cmd,c=cell(s,x,y);switch(cmd.mode){case'tool':{const err=useTool(s,a,x,y,cmd.item);if(!err&&!['axe','pick'].includes(cmd.item))markSwing(s,a,x,y,cmd.item);return err;}case'build':return build(s,a,x,y,cmd.item,cmd.rot);case'demolish':return demolish(s,a,x,y);case'plant':return plant(s,a,c,x,y,cmd.item);case'water':return useTool(s,a,x,y,'bucket');case'interact':{let p;if(survival(s)){if(c.wanderer)return capture(s,a,c,x,y);if(c.structure==='bed'&&a.escort)return beginTraining(s,a,c,x,y);if(c.structure==='storage')return ''; }if(rockOccupied(c)){if(rockStage(c.node)==='rubble'&&!canCarry(s,a,{kind:'stone',amount:c.node.fragments.length}))return 'Ekwipunek pełny — odłamki pozostają na ziemi.';p=takeRockLoot(s,a,c);if(!p)return rockStage(c.node)==='breaking'?'Odłamki jeszcze spadają.':'Użyj kilofa, aby rozbić skałę.';receive(s,a,p);log(s,`${a.name}: zebrano ${p.amount} kamienia.`);return '';}if(treeOccupied(c)){if(!canCarry(s,a,{items:c.node.loot||{}}))return 'Ekwipunek pełny — materiały pozostają na ziemi.';p=takeTreeLoot(s,a,c);if(!p)return treeStage(c.node)==='falling'?'Drzewo jeszcze upada.':'Użyj siekiery, aby pozyskać surowce.';receive(s,a,p);log(s,`${a.name}: zebrano ${Object.entries(p.items).map(([k,v])=>v+' '+RES[k].toLowerCase()).join(', ')}.`);return '';}if(c.node?.amount>0){if(c.node.type==='tree'||c.node.type==='rock')return 'Użyj odpowiedniego narzędzia: siekiery lub kilofa.';if(survival(s)){const nextSkill=clamp(Math.floor(Math.sqrt((a.skills.gather||0)+4)*6),0,100),items={fiber:3+Math.floor(nextSkill/35),food:2,seed:1};if(!canCarry(s,a,{items}))return 'Ekwipunek pełny.';gather(s,a,c);receive(s,a,{items});return '';}p=gather(s,a,c);deposit(s,p);return '';}if(c.crop){p=reap(s,a,c);if(!p)return c.crop?.progress>=.99999?'Ekwipunek pełny.':'Roślina jeszcze rośnie.';receive(s,a,p);log(s,`${a.name}: zbiory ${p.amount} (${QUAL[p.grade].toLowerCase()}).`);return '';}if(c.pen){if(c.pen.eggs){if(!receive(s,a,{kind:'egg',amount:c.pen.eggs}))return 'Ekwipunek pełny.';c.pen.eggs=0;gain(a,'herd',4);return '';}if(actorSpend(s,a,{food:1})){c.pen.feed=clamp(c.pen.feed+50,0,100);gain(a,'herd',3);return '';}return 'Brak karmy.';}if(c.wanderer){if(Object.keys(s.npcs).length>=12)return 'Limit 12 mieszkańców w demo.';if(!spend(s,{food:4}))return 'Potrzebujesz 4 żywności, by przyjąć wędrowca.';delete c.wanderer;const id='n'+s.nextNpc++;s.npcs[id]=actor(id,'Eira '+(s.nextNpc-3),x,y,true);log(s,'Nowy mieszkaniec dołącza do osady.');return '';}if(c.structure==='workshop'){if(s.orders>=20)return 'Kolejka pełna.';s.orders++;return '';}return '';}default:return 'Nieznana czynność.';}}
/** Validate commands at the authority boundary, including roles and resource amounts. */
function command(s,id,cmd){const a=s.players[id];if(!a||!cmd||typeof cmd!=='object')return 'Brak gracza.';let error='';switch(cmd.type){case'move':case'act':{if(!inside(cmd.x,cmd.y))return 'Poza mapą.';const near=cmd.type==='act';if(near&&!['build','demolish','plant','water','interact','tool'].includes(cmd.mode))return 'Nieznana akcja.';if(!route(s,a,cmd.x,cmd.y,near))return 'Brak dostępnej drogi.';a.pending=near?{mode:cmd.mode,item:cmd.item,x:cmd.x,y:cmd.y,rot:cmd.rot===1?1:0}:null;break;}case'equip':if(cmd.tool!==null&&(!Object.hasOwn(TOOLS,cmd.tool)||!a.tools.includes(cmd.tool)))return 'Nieprawidłowe narzędzie.';a.equipped=cmd.tool;break;case'priority':{const n=s.npcs[cmd.npc];if(!n||!Object.hasOwn(JOBS,cmd.job)||!Number.isInteger(cmd.value)||cmd.value<0||cmd.value>4)return 'Nieprawidłowy priorytet.';n.priorities[cmd.job]=cmd.value;break;}case'talent':if(cmd.skill!=='farm'||skill(a,'farm')<15||a.talents.farm)return 'Talent dostępny od rolnictwa 15.';a.talents.farm=true;break;case'fire':error=fireAction(s,a,cmd);break;case'transfer':error=transferStock(s,a,cmd.x,cmd.y,cmd.direction,cmd.kind,cmd.amount);break;case'sell':if(survival(s)){if(!nearMarket(s,a)){error='Wybuduj kram handlowy i podejdź do niego.';break;}if(!Number.isInteger(cmd.grade)||cmd.grade<0||cmd.grade>3)error='Niepoprawna jakość.';else{const k='grain'+cmd.grade,coins={coin:PRICES[cmd.grade]};if(!L.has(a.pack,{[k]:1})||L.weight(a.pack)-L.WEIGHTS[k]+L.weight(coins)>L.PACK_LIMIT)error='Brak plonu lub miejsca.';else{L.remove(a.pack,{[k]:1});L.add(a.pack,coins,L.PACK_LIMIT);}}}else error=market(s,'sell',cmd.grade);break;case'buy':if(survival(s)){if(!nearMarket(s,a)){error='Wybuduj kram handlowy i podejdź do niego.';break;}const deal=cmd.item==='seed'?{coin:3,item:{seed:3}}:cmd.item==='food'?{coin:4,item:{food:4}}:null;if(!deal)error='Nieznany towar.';else if(!L.has(a.pack,{coin:deal.coin})||L.weight(a.pack)-deal.coin*L.WEIGHTS.coin+L.weight(deal.item)>L.PACK_LIMIT)error='Brak monet lub miejsca.';else{L.remove(a.pack,{coin:deal.coin});L.add(a.pack,deal.item,L.PACK_LIMIT);}break;}if(cmd.item==='seed'){if(spend(s,{coin:3}))s.stock.seed+=3;else error='Brak monet.';}else if(cmd.item==='food'){if(spend(s,{coin:4}))s.stock.food+=4;else error='Brak monet.';}else error='Nieznany towar.';break;case'eat':if(actorSpend(s,a,{food:1}))a.hunger=100;else error='Brak żywności.';break;case'order':if(survival(s)&&!targets(s,c=>c.structure==='workshop').length)error='Najpierw wybuduj warsztat.';else if(s.orders<20)s.orders++;else error='Kolejka pełna.';break;default:error='Nieznane polecenie.';}a.lastError=error;return error;}
/** Advance the authoritative simulation by a bounded delta in seconds. */
function tick(s,dt,climateSpeed=1){dt=Number.isFinite(dt)?clamp(dt,0,.5):0;const rate=s.climateMode==='calendar'?calendarRate(climateSpeed):1;if(rate!==1){integrateCalendarWater(s,dt*rate);s.calendarOffset=(Number.isFinite(s.calendarOffset)?s.calendarOffset:0)+dt*(rate-1);}s.time+=dt;syncClimate(s);for(const [k,c] of Object.entries(s.cells)){const [x,y]=k.split(',').map(Number);if(c.node?.type==='tree')updateTree(s,c,x,y,dt);else if(c.node?.type==='rock')updateRock(s,c,x,y,dt);else if(c.node&&!c.node.amount&&c.node.regen<=s.time&&!c.structure&&!c.floor){c.node.amount=c.node.type==='bush'?2:3;}if(c.crop||c.structure==='field')updateFieldWater(s,c,x,y,dt,rate===1?dt:0);if(c.fire)updateFire(s,c,x,y,dt,rate>1?0:dt);if(c.trainee)updateTraining(s,c,x,y,dt);if(c.pen){c.pen.feed=clamp(c.pen.feed-dt*.42,0,100);if(c.pen.feed>0&&c.pen.eggs<5){c.pen.progress+=dt/18;if(c.pen.progress>=1){c.pen.progress-=1;c.pen.eggs++;}}}}
 for(const a of Object.values(s.players)){a.hunger=clamp(a.hunger-dt*.035,0,100);advance(s,a,dt);if(!a.path.length&&a.pending){const p=a.pending;a.pending=null;if(Math.abs(a.x-p.x)+Math.abs(a.y-p.y)<=1.01)a.lastError=perform(s,a,p);}}
 for(const a of Object.values(s.npcs)){a.hunger=clamp(a.hunger-dt*.16,0,100);a.energy=clamp(a.energy-dt*(a.task?.type==='rest'?0:.22),0,100);advance(s,a,dt);if(a.path.length)continue;if(a.task){if(Math.abs(a.x-a.task.x)+Math.abs(a.y-a.task.y)>1.01){a.task=null;continue;}a.task.remaining-=dt;if(a.task.remaining<=0)finishTask(s,a);}else chooseTask(s,a);}}
/** A compact time-of-day display; each new world starts at 06:00. */
function clock(s){const m=Math.floor(dayHour(s)*60+1e-8)%1440;return `${String(Math.floor(m/60)).padStart(2,'0')}:${String(m%60).padStart(2,'0')}`;}
const api={L,Climate,Fire,fireStations,fireAction,updateFire,CALENDAR_RATES,calendarRate,integrateCalendarWater,advanceCalendar,calendarJumpSeconds,jumpCalendar,climateProfile,visualProfile,syncClimate,terrainFor,alignClimateBodies,environment,waterContact,updateWetness,movementSpeed,nearMarket,survival,stores,syncStock,carried,actorSpend,canCarry,receive,transferStock,deliverCargo,capture,releaseEscort,beginTraining,updateTraining,W,H,START,RES,TREE,ROCK,DAY_SECONDS,dayHour,rockStage,rockOccupied,makeRockFragments,advanceRockFragment,strikeRock,takeRockLoot,updateRock,treeStage,treeOccupied,forestryTarget,touchTree,fallDirection,treeLength,treePose,treeLootOrigin,beginTreeFall,migrateTree,terrainHeight:P.terrainHeight,terrainBasin:P.basin,terrainTriangles:P.terrainTriangles,puddleTriangles:P.puddleTriangles,markSwing,chopTree,takeTreeLoot,updateTree,upgradeWorld,TOOLS,SKILLS,JOBS,BIOMES,WEATHER,CROPS,QUAL,PRICES,BUILD,clamp,key,hash,inside,biome,water,cell,editCell,dist,level,skill,gain,log,actor,createWorld,join,afford,spend,walkable,pathfind,advance,route,makeCrop,suitability,hydrateSoil,grow,updateFieldWater,irrigationReason,retainFieldWater,harvestResult,deposit,gather,build,demolish,plant,irrigate,reap,targets,closest,assign,chooseTask,finishTask,market,useTool,perform,command,tick,clock};if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.Game=api;
})(typeof globalThis!=='undefined'?globalThis:this);
