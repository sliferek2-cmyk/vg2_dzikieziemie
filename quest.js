/** Select free hands on first entry and restore a saved tool on re-entry. */
function beginQuest(){
 $('questTab').hidden=!state.expedition;
 if(!state.expedition)return;
 $('side').scrollTop=0;
 tab='quest';item=me().equipped||'';mode=item?'tool':'interact';
 for(const b of $('tabs').children)b.classList.toggle('active',b.dataset.tab===tab);
}
/** Common map and aim label. */
function siteName(site){
 if(site.type==='cave')return Expedition.scrolls[site.page][0];
 if(site.type==='return')return 'Droga powrotna';
 if(site.type==='gate')return 'Zapomniane przejście';
 return Expedition.deposits[site.type][0];
}
/** Show quantities on hand next to each requirement. */
function costs(a,cost){
 return Object.entries(cost).map(([k,v])=>G.RES[k]+' '+a.pack[k]+'/'+v).join(' · ');
}
/** Draw the expedition journal from authoritative discoveries. */
function questHTML(a,s){
 const E=Expedition,e=s.expedition,step=E.scrolls[e.stage],depots=G.targets(s,c=>c.structure==='storage');
 const hint=!a.tools.length?'Zbierz gałęzie i otoczaki. Niżej, w Rzemiośle, wykonaj siekierę lub kilof.':
 !depots.length?'Załóż osadę. W zakładce Budowa wybierz magazyn.':
 !e.pages.includes(e.stage)&&step?['Szukaj groty na północ od polany.','Drugi zwój ukryto na zachodniej pustyni.','Przeszukaj wschodnią dżunglę.'][e.stage]:
 step?'Zgromadź materiały na kolejny etap bramy.':e.visits.includes(a.id)?'Dolina Echa odkryta. Przejście pozostaje otwarte.':'Przejdź przez bramę do Doliny Echa.';
 let html='<h2>Zapomniane przejście</h2><p class="folio"><b>Zwoje '+e.pages.length+'/3　·　Portal '+e.stage+'/3</b><br>'+hint+'</p>';
 if(!depots.length)html+='<button data-mode="build" data-item="storage">Magazyn · '+costs(a,G.BUILD.storage.cost)+'</button>';
 if(step&&e.pages.includes(e.stage))html+='<p>'+step[1]+' · '+costs(a,step[3])+'</p>';
 if(!e.gate&&e.pages.includes(0))html+='<button data-mode="gate">Wskaż fundament przy magazynie</button>';
 if(e.gate)html+='<button data-quest="visit" data-key="'+(E.valley(Math.round(a.x),Math.round(a.y))?'33,3':G.key(e.gate.x,e.gate.y))+'">'+(step?'Dobuduj · '+step[1]:'Przejdź przez portal')+'</button>';
 html+='<h3>Odkryte miejsca</h3><small>Podejdź WASD do współrzędnych; kliknij, aby zbadać w zasięgu.</small><div class="questGrid">';
 const sites=e.sites.filter(k=>a.seen[k]&&E.valley(...k.split(',').map(Number))===E.valley(Math.round(a.x),Math.round(a.y)));
 for(const k of sites.sort((u,v)=>Number(s.cells[v].site.type==='cave')-Number(s.cells[u].site.type==='cave'))){
  const site=s.cells[k].site,tool=E.deposits[site.type]?.[2],wait=Math.ceil(site.ready-s.time);
  html+='<button data-quest="visit" data-key="'+k+'" '+(wait>0?'disabled':'')+'>'+siteName(site)+'<small>'+k+' · '+(wait>0?wait+' s':tool?G.TOOLS[tool].name:'Zbadaj')+'</small></button>';
 }
 html+='</div><h3>Rzemiosło</h3><div class="questGrid">';
 for(const [id,cost] of Object.entries(E.recipes)){
  const made=a.tools.includes(id);
  html+='<button data-quest="'+(made?'equip':'make')+'" data-key="'+id+'">'+G.TOOLS[id].name+'<small>'+(made?'Weź do ręki':costs(a,cost))+'</small></button>';
 }
 html+='</div><h3>Sakwa · '+(G.L.weight(a.pack)/10).toFixed(1)+' / '+G.packLimitLabel(s,a)+'</h3><small>W zakładce Plecak przeniesiesz rzeczy do magazynu.</small>';
 for(const i of e.pages)html+='<p class="folio"><b>'+E.scrolls[i][0]+' · '+E.scrolls[i][1]+'</b><br>'+E.scrolls[i][2]+'</p>';
 return html;
}
/** Route journal actions through the same command channel as world clicks. */
function handleQuest({quest,key}){
 if(quest==='make')return send({type:'make',tool:key});
 if(quest==='equip')return selectMode('tool',key);
 if(quest==='visit'){
  const [x,y]=key.split(',').map(Number);
  const error=G.actionRangeError(state,me(),x,y);
  if(error){setPanel(false);notice(error+' Cel: '+x+', '+y+'.',true);return;}
  return send({type:'act',mode:'interact',x,y});
 }

}
/** Stone vault, parchment, metal veins and the restored arch in both renderers. */
function renderSite(m,s,k,site,t){
 const [x,z]=k.split(',').map(Number),y=height(x,z),type=site.type;
 if(site.ready>s.time)return;
 const cave=type==='cave',stone=rgb('625e57'),gold=rgb('f2b352');
 if(cave||type==='gate'||type==='return'){
  m.box(x,y+.045,z,1.08,.12,.55,stone);
  if(!cave&&s.expedition.stage<2)return;
  for(const sign of [-1,1])for(let i=0;i<5;i++){
   const h=i*.25+.18;
   if(cave)m.blob(x+sign*.44,y+h,z,.27,.25,.44,stone,8,4,i);
   else m.box(x+sign*.43,y+h,z,.23,.23,.32,i%2?stone:rgb('807a67'));
  }
  m.box(x,y+1.4,z,1.18,.24,.46,stone);
  if(cave){
   m.blob(x,y+.64,z,.46,.74,.28,rgb('161715'));
   for(const d of [-1,1]){
    m.box(x,y+.61,z+.31*d,.31,.4,.03,rgb('ebcd90'));
    for(const h of [.42,.81])m.rod([x-.2,y+h,z+.31*d],[x+.2,y+h,z+.31*d],.04,.04,gold);
    for(let i=0;i<4;i++)m.box(x,y+.5+i*.06,z+.33*d,.17,.014,.01,stone);
   }
  }else if(s.expedition.stage===3){
   m.blob(x,y+.72,z,.36,.66,.08,rgb('21778b'),14,8);
   for(let i=0;i<24;i++){
    const u=i*TAU/24+t*.8;
    m.blob(x+.32*Math.cos(u),y+.72+.59*Math.sin(u),z,.05,.05,.09,rgb(i%3?'78fffc':'ecffff'),6,3);
   }
  }
  return;
 }
 if(type==='wood'){
  for(let i=0;i<5;i++)m.rod([x-.32,y+.045,z-.13+i*.058],[x+.31,y+.085,z+.15-i*.04],.045,.025,rgb('94623a'));
  return;
 }
 const col=rgb(({iron:'a6b0bd',copper:'e89054',clay:'b26243',sand:'ebcd92',food:'b23a27',seed:'c49039',stone:'8d8a80'})[type]);
 const ore=['copper','iron'].includes(type);
 if(ore)m.blob(x,y+.12,z,.42,.3,.38,stone,9,5,x);
 for(let i=0;i<7;i++)m.blob(x+.21*Math.cos(i*2),y+(ore?.32:.08)+i*.009,z+.16*Math.sin(i*2),.12,.09,.11,col,6,3,i);
}
