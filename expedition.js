/* Shared expedition rules. Runs in the offline build and on the LAN authority. */
(function(root){
'use strict';
const recipes={
 axe:{wood:1,stone:1},pick:{wood:2,stone:2},shovel:{wood:1,stone:1},
 hoe:{wood:2,stone:1},rake:{wood:2},bucket:{wood:2,clay:1}
};
const materials={copper:'Miedź',iron:'Żelazo',sand:'Piasek'};
const deposits={
 wood:['Suche gałęzie',3],stone:['Otoczaki',3],clay:['Glina',3,'shovel'],
 sand:['Piasek',4,'shovel'],copper:['Miedź rodzima',3,'pick'],iron:['Żelazo',3,'pick'],
 food:['Dzikie owoce',5],seed:['Dzikie nasiona',4]
};
const scrolls=[
 ['Grota Korzeni','Fundament','W ziemię pod bramą wbij cztery belki. Zwiąż kamień gliną i zasyp szczeliny piaskiem.',{wood:4,stone:3,clay:3,sand:4}],
 ['Jaskinia Słońca','Łuk','Wznieś kamienne filary. Żelazne klamry utrzymają ciężar zwornika.',{stone:4,iron:3}],
 ['Grota Deszczu','Pieczęć','Zamknij obwód miedzią. Gdy znaki rozbłysną, droga do doliny znów stanie otworem.',{copper:3,iron:2}]
];
const camps=[
 ['wood',17,12],['stone',18,12],['wood',16,13],['stone',16,11],
 ['food',18,14],['seed',19,13],['clay',15,14],['wood',19,11],
 ['wood',14,8],['food',13,17],['stone',20,8],['clay',11,18],
 ['sand',7,13],['sand',4,7],['copper',6,11],['copper',9,16],
 ['iron',28,11],['iron',30,14],['iron',27,7],['wood',26,15],['food',29,10],
 ['cave',17,6,0],['cave',4,11,1],['cave',31,9,2],['return',33,3],['iron',32,1],['copper',34,2],['food',35,4]
];
/** Keep the far basin isolated until a portal is opened. */
function valley(x,y){return x>=31&&y<=5;}
/** Keep caves, the portal and starter supplies reachable within their original regions. */
function layout(G,s){
 if(!s.seed)return camps;
 const used=new Set(['17,13','33,3']),sites=[];
 for(const [type,x,y,page] of camps){
  if(type==='return'){sites.push([type,x,y]);continue;}
  const near=Math.hypot(x-17,y-13)<=3;
  const candidates=[];
  for(let i=0;i<G.W;i++)for(let j=0;j<G.H;j++){
   if(used.has(G.key(i,j))||G.water(i,j)||G.cell(s,i,j).encounter)continue;
   if(valley(i,j)!==valley(x,y)||G.biome(i,j)!==G.biome(x,y))continue;
   const d=Math.hypot(i-17,j-13);
   if(near?d>2.5:d<3.5)continue;
   candidates.push([i,j]);
  }
  const [i,j]=candidates[Math.floor(G.hash(x,y,s.seed)*candidates.length)];
  used.add(G.key(i,j));sites.push([type,i,j,page]);
 }
 return sites;
}
/** Convert a fresh procedural map into an uninhabited wilderness. */
function create(G,s){
 s.expedition={pages:[],stage:0,gate:null,sites:[],visits:[]};
 s.events=[];s.npcs={};s.nextNpc=1;
 s.stock=Object.fromEntries(Object.keys(G.RES).map(k=>[k,0]));
 for(const [key,c] of Object.entries(s.cells)){
  if(c.structure||c.floor||c.roof)delete s.cells[key];
 }
 for(const [type,x,y,page] of layout(G,s)){
  const key=G.key(x,y);
  s.cells[key]={site:{type,page,ready:0}};
  s.expedition.sites.push(key);
 }
 for(let x=31;x<G.W;x++)for(let y=0;y<=5;y++){
  if(!G.cell(s,x,y).site)delete s.cells[G.key(x,y)];
 }
 // A deposit can be surrounded by solid trees. Open a trail only for isolated sites.
 if(s.seed)for(const key of s.expedition.sites){
  const [x,y]=key.split(',').map(Number);
  if(valley(x,y)||G.pathfind(s,G.START,x,y))continue;
  const trail=G.pathfind({expedition:s.expedition,cells:{}},G.START,x,y);
  for(const p of trail)delete G.cell(s,p.x,p.y).node;
 }
 G.log(s,'Na polanie leżą gałęzie i otoczaki. Wybierz zakładkę Wyprawa.');
 return s;
}
/** Grant an empty personal pack on first entry, never a free tool. */
function start(s,a){
 if(!s.expedition)return;
 a.tools=[];a.equipped=null;
 a.pack=Object.fromEntries(Object.keys(a.pack).map(k=>[k,0]));
 a.seen={};a.regions=[];a.read=null;
}
/** Reveal nearby terrain only once per occupied map square. */
function explore(G,s,a){
 if(!s.expedition)return;
 const x=Math.round(a.x),y=Math.round(a.y),key=G.key(x,y);
 if(a.lastTile===key)return;
 a.lastTile=key;
 const region=valley(x,y)?'valley':G.biome(x,y);
 if(!a.regions.includes(region))a.regions.push(region);
 for(let i=x-5;i<=x+5;i++)for(let j=y-5;j<=y+5;j++){
  if(G.inside(i,j)&&Math.hypot(i-x,j-y)<=5&&valley(x,y)===valley(i,j))a.seen[G.key(i,j)]=true;
 }
}
/** Find a storage building in interaction range. */
function depot(G,s,a,radius=1.5){
 return G.targets(s,c=>c.structure==='storage').some(t=>G.dist(a,t)<=radius);
}
/** Craft personal tools using the server-side inventory. */
function command(G,s,a,cmd){
 if(!s.expedition||!a)return 'Brak wyprawy.';
 if(cmd.type==='make'){
  if(typeof cmd.tool!=='string'||!Object.hasOwn(recipes,cmd.tool)||a.tools.includes(cmd.tool))return 'Niedostępna receptura.';
  if(!G.actorSpend(s,a,recipes[cmd.tool]))return 'Zbierz wymagane materiały.';
  a.tools.push(cmd.tool);G.gain(a,'craft',4);
  return '';
 }
 return 'Nieznane działanie.';
}
/** Enforce the recipe order and debit each stage exactly once. */
function assemble(G,s,a,x,y){
 const e=s.expedition;
 if(e.stage>=3)return 'Portal już działa.';
 if(!e.pages.includes(e.stage))return 'Odszukaj kolejny zwój.';
 if(!e.gate){
  const c=G.cell(s,x,y);
  if(!depot(G,s,{x,y},4))return 'Wybierz teren do 4 pól od magazynu.';
  if(c.structure||c.floor||c.roof||c.site||c.node||c.wanderer||c.encounter||G.water(x,y))return 'Wybierz wolne pole.';
 }else if(e.gate.x!==x||e.gate.y!==y)return 'Dokończ istniejący portal.';
 if(!G.actorSpend(s,a,scrolls[e.stage][3]))return 'Brakuje materiałów na ten etap.';
 if(!e.gate){
  e.gate={x,y};G.editCell(s,x,y).site={type:'gate',ready:0};
  e.sites.push(G.key(x,y));
 }
 G.log(s,'Portal · '+scrolls[e.stage][1]);e.stage++;G.gain(a,'build',5);
 return '';
}
/** Resolve sites on arrival, including simultaneous mining and return travel. */
function interact(G,s,a,cmd,c){
 const {x,y}=cmd,e=s.expedition;
 if(valley(Math.round(a.x),Math.round(a.y))!==valley(x,y))return 'Dolinę oddziela urwisko.';
 if(cmd.mode==='gate')return assemble(G,s,a,x,y);
 const site=c.site;
 if(!site)return null;
 if(!['interact','tool'].includes(cmd.mode))return 'To pole jest częścią wyprawy.';
 if(site.type==='cave'){
  a.read=site.page;
  if(!e.pages.includes(site.page)){e.pages.push(site.page);G.log(s,'Odczytano zwój · '+scrolls[site.page][1]);}
  return '';
 }
 if(site.type==='gate'||site.type==='return'){
  if(e.stage<3)return assemble(G,s,a,x,y);
  const out=site.type==='gate';
  const destination=out?{x:33,y:3}:e.gate;
  a.x=destination.x;a.y=destination.y;a.path=[];a.pending=null;a.lift=0;a.vy=0;a.onRock=false;
  if(out&&!e.visits.includes(a.id)){e.visits.push(a.id);G.log(s,a.name+' odkrywa Dolinę Echa.');}
  explore(G,s,a);return '';
 }
 const [name,amount,tool]=deposits[site.type];
 if(site.ready>s.time)return 'To złoże jeszcze się odnawia.';
 if(tool&&!a.tools.includes(tool))return 'Wykonaj narzędzie · '+G.TOOLS[tool].name;
 if(!G.receive(s,a,{kind:site.type,amount}))return "Ekwipunek pełny.";if(tool)G.markSwing(s,a,x,y,tool);
 site.ready=s.time+32;
 G.gain(a,tool==='pick'?'mine':'gather',2);
 G.log(s,name+' · +'+amount);
 return '';
}
/** Local materials reinforce buildings in expedition worlds. */
function cost(s,id,base){
 if(!s.expedition)return base;
 const extra={workshop:{iron:2,copper:1},well:{clay:2},stonewall:{sand:2,clay:1}};
 return {...base,...extra[id]};
}
const api={cost,recipes,materials,deposits,scrolls,valley,create,start,explore,depot,command,interact};
if(typeof module!=='undefined'&&module.exports)module.exports=api;else root.Expedition=api;
})(globalThis);
