'use strict';
const get=id=>document.getElementById(id);
const art=document.querySelector('canvas'),ctx=art.getContext('2d'),clouds=new Image();
/** Paint the panorama and layers of misty fir trees at the current resolution. */
function paint(){
 const w=art.width=innerWidth,h=art.height=innerHeight;
 ctx.drawImage(clouds,0,0,w,h*1.35);
 const glow=ctx.createRadialGradient(w*.74,h*.42,0,w*.74,h*.42,w*.58);
 glow.addColorStop(0,'#fff6ca');glow.addColorStop(.33,'#fdd29a94');glow.addColorStop(1,'#667f8266');
 ctx.fillStyle=glow;ctx.fillRect(0,0,w,h);
 let seed=5;
 const random=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296);
 for(let layer=0;layer<7;layer++){
  ctx.fillStyle=['#afa895','#9c9886','#828776','#586e60','#334e47','#1b3530','#0b211f'][layer];
  for(let x=0;x<w+10;x+=3){
   const y=h*(.41+layer*.091+Math.sin(x/w*7+layer*.87)*.06+Math.cos(x/w*15+layer)*.025);
   ctx.fillRect(x,y,5,h);
   const size=(.006+layer**3*.0016)*h*(.18+random()*.87);
   ctx.beginPath();ctx.moveTo(x,y-size);
   for(let j=1;j<=12;j++){
    const r=size*j*.012*(.62+random()*.55),v=y-size+size*j/12;
    ctx.lineTo(x-r,v);ctx.lineTo(x+r,v);ctx.lineTo(x,v-size*.11);ctx.lineTo(x-r,v);
   }
   ctx.fill();
  }
 }
}
clouds.onload=paint;clouds.src=sky;
window.onresize=paint;
desktopGame.addresses().then(list=>get('info').textContent=list.length?'Twój adres LAN · '+list.join(' / '):'Gra solo działa bez internetu.');
for(const mode of ['solo','host','join'])get(mode).onclick=async()=>{
 get('info').textContent='Przygotowywanie świata…';
 get('info').textContent=await desktopGame.play(mode,get('ip').value.trim(),get('quality').value)||'';
};
get('quit').onclick=()=>desktopGame.quit();
/** Keep LAN messages and update messages independent. */
async function refreshUpdates(action='status',value){
 const api=desktopGame.updates;
 try{
  const s=await api(action,value);
  get('version').textContent='GITHUB　/　'+s.version+' · '+s.revision;
  get('auto').checked=s.auto;
  get('auto').disabled=s.busy;
  get('check').disabled=s.busy||s.pending;
  get('check').textContent=s.busy?'Sprawdzanie…':'Sprawdź i pobierz';
  get('restart').hidden=!s.pending;
  get('back').hidden=!s.back||s.pending;
  get('back').disabled=s.busy;
  get('syncStatus').textContent=s.message||(s.auto?'Automatyczne aktualizacje włączone.':'Sprawdzanie automatyczne wyłączone.');
 }catch{get('syncStatus').textContent='Aktualizacje niedostępne. Możesz grać offline.';}
}
get('check').onclick=()=>refreshUpdates('check');
get('auto').onchange=()=>refreshUpdates('auto',get('auto').checked);
get('restart').onclick=()=>refreshUpdates('restart');
get('back').onclick=()=>refreshUpdates('back');
refreshUpdates('ready');
setInterval(()=>refreshUpdates(),1200);

/** Build controls from data using text nodes, never remote HTML. */
function renderMods(s){
 get('modsStatus').textContent=s.message||(s.items.length?'Wybierz MOD.':'Brak modów w katalogu.');
 get('refreshMods').disabled=s.busy;
 const list=get('modsList');list.replaceChildren();
 for(const m of s.items){
  const card=document.createElement('article'),title=document.createElement('h3'),revision=document.createElement('small'),desc=document.createElement('p'),buttons=document.createElement('div');
  title.textContent=m.title;revision.textContent='TEST · r'+(m.revision||1)+' · '+m.commit.slice(0,8)+' · '+(m.installed?'Zainstalowany':'Do pobrania')+(m.updateKey?' · Aktualizacja r'+m.updateRevision:'');desc.textContent=m.description;buttons.className='mod-actions';
  /** Create one action using the immutable snapshot key. */
  const button=(label,action,disabled)=>{
   const el=document.createElement('button');el.textContent=label;el.dataset.modAction=action;el.dataset.modKey=m.key;el.disabled=disabled;
   el.onclick=()=>refreshMods(action,m.key);buttons.append(el);
  };
  if(m.installed){button('Uruchom MOD','launch',s.busy||!!s.running||!!m.broken);if(m.updateKey)button('Aktualizuj MOD → r'+m.updateRevision,'update',s.busy||!!s.running||!!m.broken);button('Usuń MOD','remove',s.busy||!!s.running);}
  else button(m.updateAvailableFrom?'Pobierz bez kopiowania zapisu':'Pobierz MOD','install',s.busy||!!s.running);
  card.append(title,revision,desc,buttons);list.append(card);
 }
}
/** Request a catalog or action only through the menu's narrow IPC bridge. */
async function refreshMods(action='status',key){
 try{const state=await desktopGame.mods(action,key,get('quality').value);renderMods(state);return state;}
 catch{get('modsStatus').textContent='MOD-y niedostępne. Stabilna gra pozostaje bez zmian.';}
}
get('openMods').onclick=()=>{get('modsDialog').showModal();refreshMods('refresh');};
get('closeMods').onclick=()=>get('modsDialog').close();
get('refreshMods').onclick=()=>refreshMods('refresh');
setInterval(()=>{if(get('modsDialog').open)refreshMods();},1200);
Field.init();
get('newGame').onclick=()=>{Field.open('save');Field.newGame();};
get('library').onclick=()=>Field.open('save');
get('optionsBtn').onclick=()=>Field.open('general');
get('bugBtn').onclick=()=>Field.open('bug');
