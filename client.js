/* Browser client: tool selection, authoritative game commands, 3D navigation and HUD. */
'use strict';
const $=id=>document.getElementById(id),mini=$('mini');
let canvas=$('game');
let lastSideRefresh=-999;
let view,state=null,playerId='local',token='',mode='tool',item='axe',rot=0,tab='settle',heading=Math.PI,lastFrame=0,lastHUD=-1,lastMove=0,lastSave=0,lastError='',hover=null,mouse=null,drag=null,noticeUntil=0,requestBusy=false,joined=false,frameCount=0;
const online=new URLSearchParams(location.search).has('online'),SAVE='dzikie-ziemie-expedition',ADMIN_SAVE='dzikie-ziemie-admin-test-v1',pressed=new Set();
let localMode='survival';
const TOOLS=[['axe','Siekiera','3 uderzenia: ścinanie. Po upadku 3 cięcia pnia. 0 lub F: zbierz materiały.'],['pick','Kilof','3 uderzenia rozbijają skałę. Po zatrzymaniu odłamków: F lub 0.'],['shovel','Łopata','Wykop glinę z wolnego pola.'],['hoe','Motyka','Przygotuj grunt pod uprawy.'],['rake','Grabie','Popraw żyzność przygotowanego pola.'],['bucket','Wiadro','Napełnij przy studni, następnie podlewaj.']];
/** Escape all user-controlled text inserted into HTML. */
function esc(s){return String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'})[c]);}
/** Get the local player's authoritative actor. */
function me(){return state?.players[playerId];}
/** Show a nonblocking action result. */
function notice(text,error=false){$('notice').hidden=false;$('notice').textContent=text;$('notice').classList.toggle('error',error);noticeUntil=performance.now()+4000;}
/** Use embedded SVG silhouettes for all real tool types. */
function toolIcon(id){const handle='<path d="M18 45 L37 9" stroke="#b68d59" stroke-width="6" stroke-linecap="round"/><path d="M17 44 L35 10" stroke="#e1b987" stroke-width="1.3"/>';const shapes={axe:'<path d="M28 10 L42 5 Q50 10 51 24 L34 25 L29 19 Z" fill="#aab7b5" stroke="#596767" stroke-width="2"/><path d="M42 6 Q48 12 49 23" stroke="#e2d9bf" stroke-width="2" fill="none"/>',pick:'<path d="M14 13 Q33 -1 52 16 L46 19 Q33 10 19 20 Z" fill="#a6b0ae" stroke="#556366" stroke-width="2"/>',shovel:'<path d="M11 33 L25 39 L21 51 Q10 55 5 44 Z" fill="#aeb5b1" stroke="#566568" stroke-width="2"/><path d="M32 9 Q37 0 44 5 L39 13Z" fill="#d0a76b"/>',hoe:'<path d="M13 34 L34 46 L28 51 L9 42Z" fill="#aab8b7" stroke="#586466" stroke-width="2"/>',rake:'<path d="M4 35 L31 49" stroke="#aeb9b6" stroke-width="5"/><path d="M5 36 L1 43 M11 39 L7 46 M17 42 L13 49 M23 45 L19 52 M29 48 L25 55" stroke="#bdc7be" stroke-width="3"/>',bucket:'<path d="M14 22 Q14 3 29 3 Q44 3 44 22" fill="none" stroke="#b6c1ba" stroke-width="4"/><path d="M10 22 L48 22 L42 49 L16 49Z" fill="#9a7247" stroke="#d5b17b" stroke-width="2"/><path d="M13 30 L45 30 M15 43 L43 43" stroke="#727d7b" stroke-width="4"/><ellipse cx="29" cy="22" rx="19" ry="6" fill="#536e71" stroke="#d5b17b" stroke-width="2"/>',hand:'<path d="M14 44 L10 23 Q10 18 15 18 L21 27 L19 8 Q19 4 24 6 L28 23 L29 5 Q34 1 36 7 L36 23 L40 11 Q44 8 46 13 L45 33 Q44 45 34 49Z" fill="#c49d79" stroke="#765a40" stroke-width="2"/>'};return `<svg viewBox="0 0 58 57" aria-hidden="true">${id==='bucket'||id==='hand'?'':handle}${shapes[id]||''}</svg>`;}
/** Create or restore a standalone world; online mode always uses the server. */
function startLocal(reset=false,kind=localMode){
 if(online||!['survival','admin'].includes(kind))return false;
 localMode=kind;state=null;
 if(!reset){
  try{
   const raw=kind==='admin'?localStorage.getItem(ADMIN_SAVE):localStorage.getItem(SAVE)||localStorage.getItem('dzikie-ziemie-survival-v5')||localStorage.getItem('dzikie-ziemie-native-v4');
   if(raw){
    const saved=JSON.parse(raw);
    if(kind==='admin')state=G.resumeAdminWorld(saved);
    else if(saved.adminSandbox!==true&&saved.players?.local?.tools&&saved.cells&&saved.stock)state=G.upgradeWorld(saved);
   }
  }catch(e){notice('Zapis przeglądarkowy niedostępny.',true);}
 }
 if(!state){
  if(kind==='admin')state=G.newAdminWorld();
  else{state=G.newExpedition();G.join(state,'local','Wędrowiec');}
 }
 joined=true;beginQuest();setPanel(false);view.dirty=true;refresh(true);return true;
}
/** Persist only the selected local world; never write a test inventory into the normal save. */
function save(silent=false){
 if(online){if(!silent)notice('Świat LAN znajduje się w pamięci serwera.');return false;}
 if(!state||!me())return false;
 try{
  const isAdmin=state.adminSandbox===true&&G.admin(state,me());
  if(isAdmin!==(localMode==='admin')||(!isAdmin&&state.adminSandbox===true))throw Error('Niezgodny tryb zapisu.');
  localStorage.setItem(isAdmin?ADMIN_SAVE:SAVE,JSON.stringify(G.snapshot(state)));
  if(!silent)notice('Zapisano świat.');return true;
 }catch(e){notice('Nie można zapisać świata. Sprawdź dostęp do pamięci lokalnej.',true);return false;}
}
/** Switch between separate saves only after the current world has been saved successfully. */
function switchLocalMode(kind){
 if(online||!['survival','admin'].includes(kind))return false;
 if(kind===localMode)return true;
 if(state&&!save(true))return false;
 if(processingTarget)closeProcessing();
 if(document.pointerLockElement)document.exitPointerLock();
 pressed.clear();drag=null;hover=null;lastError='';lastFrame=0;
 mode='interact';item='';rot=0;tab='settle';
 startLocal(false,kind);setCamera('first');openCreator();return true;
}
/** Supply the actual test inventory through the same validated command path used by other actions. */
async function refillAdmin(){
 if(online||!G.admin(state,me()))return false;
 const error=await send({type:'admin-restock'});
 if(error)return false;
 notice('Admin/Test: uzupełniono wszystkie surowce do co najmniej '+G.ADMIN_STOCK+'.');save(true);return true;
}
/** Send a server request; HTTP status and game-level validation are distinguished. */
async function api(path,body){const r=await fetch(path,{method:body===undefined?'GET':'POST',headers:{...(body===undefined?{}:{'Content-Type':'application/json'}),...(token?{Authorization:'Bearer '+token}:{})},body:body===undefined?undefined:JSON.stringify(body)});const d=await r.json();if(!r.ok)throw Error(d.error||'Błąd połączenia');return d;}
/** Establish a LAN session. */
async function joinOnline(){try{const d=await api('/api/join',{name:$('name').value||'Wędrowiec',look:chosenLook()});token=d.token;playerId=d.id;state=d.state;joined=true;beginQuest();setPanel(false);$('joinModal').hidden=true;view.dirty=true;refresh(true);notice('Dołączono do wspólnego świata.');}catch(e){$('joinError').textContent=e.message;}}
/** Poll server state; don't advance a duplicate client simulation. */
async function poll(){if(!joined||!online||requestBusy||processingBusy)return;requestBusy=true;try{const snapshot=await api('/api/state');if(!processingBusy)state=snapshot;}catch(e){notice(e.message,true);}finally{requestBusy=false;}}
/** Dispatch an action to the same authority in local and multiplayer modes. */
async function send(cmd){if(!me())return;try{if(online){await api('/api/action',cmd);if(['fire','act','move','make','craftNearby','transfer','process-resource','wood-process','production-take','production-add','production-cancel','production-pause','harvest-meat','specialize','drink','eat-item','sell-crafted','discard-spoiled'].includes(cmd.type))state=await api('/api/state');}else {const err=G.command(state,playerId,cmd);if(err)throw Error(err);if(cmd.type!=='move')view.dirty=true;}if(cmd.type==='act'&&cmd.mode==='build'){
  const station=G.Processing.stationAt(G,state,cmd.x,cmd.y);
  if(station&&cmd.item===G.cell(state,cmd.x,cmd.y).structure){
   preferredStation={x:cmd.x,y:cmd.y};
   if(mode==='build'&&item===cmd.item&&$('gamePanel').hidden)cancelBuilding(false);
   notice(G.BUILD[cmd.item].name+' · '+Field.binding('e')+' — użyj stanowiska');
  }else notice('Zbudowano. Esc kończy budowanie.');
 }if(cmd.type!=='move'&&cmd.type!=='steer')refresh(true);return '';}catch(e){notice(e.message,true);return e.message;}}
/** The construction aid is available only in the explicitly selected local Admin world. */
function adminPlacement(){return !online&&!!me()&&G.admin(state,me())&&mode==='build'&&Object.hasOwn(G.BUILD,item);}
/** Return a read-only placement assessment shared by the map, hover and click. */
function placementError(t){
 return SurvivalHUD.placementError(G,state,me(),t,item);
}
/** Tilt the existing third-person camera toward the terrain; do not change simulation rules. */
function prepareBuildCamera(){
 if(document.pointerLockElement)document.exitPointerLock();
 drag=null;pressed.clear();hover=null;
 view.pitch=.65;view.distance=5.2;setCamera('third');
}
/** Render a nearby 7-by-7 placement grid as an alternative to perspective aiming. */
function placementGrid(){
 if(!adminPlacement())return '';
 const a=me(),cx=Math.round(a.x),cy=Math.round(a.y),cells=[];
 for(let y=cy-3;y<=cy+3;y++)for(let x=cx-3;x<=cx+3;x++){
  const t={x,y},error=placementError(t),self=x===cx&&y===cy;
  const label=x+', '+y+' — '+(error||'Można budować');
  cells.push('<button type="button" class="placeCell '+(error?'blocked':'free')+(self?' self':'')+'" data-place-x="'+x+'" data-place-y="'+y+'" title="'+esc(label)+'" aria-label="'+esc(label)+'">'+(self?'●':error?'×':'·')+'</button>');
 }
 return '<div class="section" id="adminPlacementGrid"><h3>Wskaż pole budowy</h3><p class="muted">Kliknij zielone pole w zasięgu lub zamknij panel (B), podejdź WASD i kliknij ziemię w TPP. Północ jest u góry. ● to Twoja pozycja; × oznacza przeszkodę lub niespełniony warunek.</p><div class="placeGrid">'+cells.join('')+'</div><small>Wybrano: '+esc(G.BUILD[item].name)+'</small></div>';
}
function cancelBuilding(announce=true){
 mode='interact';item='';gridTarget=hover=null;rot=0;pressed.clear();
 setPanel(false);view.dirty=true;refresh(true);canvas.focus();
 if(announce)notice('Zakończono budowanie.');
}
/** Select a tool or building mode and update the hotbar. */
function selectMode(m,id=''){if(m==='tool'&&me()&&!me().tools.includes(id)){notice('Wykonaj narzędzie w zakładce Wyprawa.',true);return;}mode=m;item=id;hover=null;gridTarget=null;$('hint').style.color='';setPanel(false);if(adminPlacement())prepareBuildCamera();if(me()){const tool=m==='tool'?id:null;if(online)send({type:'equip',tool});else G.command(state,playerId,{type:'equip',tool});}refresh(true);const desc=TOOLS.find(t=>t[0]===id);if(m==='tool'&&desc)notice(desc[2]);if(m==='build')notice('Budowanie: '+G.BUILD[id].name+(adminPlacement()?' · kliknij ziemię w TPP lub B → siatka budowy.':' · kliknij ziemię.'));if(m==='plant')notice('Sadzenie: '+G.CROPS[id].name+' · kliknij pole.');}
/** Describe the selected action without guessing the hovered object. */
function toolInfo(){if(mode==='gate')return '<b>Portal</b>Wskaż teren obok magazynu.';if(mode==='tool'){const t=TOOLS.find(t=>t[0]===item);return `<b>${t[1]}</b>${t[2]}${item==='bucket'?`<br>Woda: ${me()?.bucket||0}/3`:''}`;}if(mode==='build')return `<b>${esc(G.BUILD[item].name)}</b>Wybierz miejsce. R: obrót.`;if(mode==='plant')return `<b>${esc(G.CROPS[item].name)}</b>Wybierz przygotowane pole.`;if(mode==='demolish')return '<b>Rozbiórka</b>Wybierz element.';return '<b>Wolne ręce</b>Kliknij ziemię lub obiekt.';}
/** Human-readable target name and contextual action. */
function targetInfo(t){if(!t||!state)return '';if(mode==='build'){const error=placementError(t);return t.x+', '+t.y+' · '+(error||'Można budować: '+G.BUILD[item].name);}const c=G.cell(state,t.x,t.y),stage=G.treeStage(c.node),rock=G.rockStage(c.node);if(c.structure==="bed"&&me().escort)return "Posłanie · F: przyuczenie";if(c.site)return siteName(c.site);if(rock==='solid')return `Skała · pęknięcia ${G.ROCK.hits-c.node.amount}/${G.ROCK.hits} · kilof`;if(rock==='breaking')return 'Skała rozpada się · zaczekaj';if(rock==='rubble')return `Odłamki: ${c.node.fragments.length} kamienia · F lub 0`; if(stage==='standing')return `Drzewo · cięcia ${G.TREE.hits-c.node.amount}/${G.TREE.hits} · siekiera`;if(stage==='falling')return 'Drzewo w ruchu · '+(c.node.physics?.phase==='hinge'?'przechyla się':'spada i zderza z podłożem')+' — zaczekaj';if(stage==='fallen')return `Powalony pień · rozrąbano ${G.TREE.cuts-c.node.amount}/${G.TREE.cuts} · siekiera${c.node.loot?.wood?' · F: zbierz':''}`;if(stage==='debris')return `Surowce na ziemi · F lub 0: ${Object.entries(c.node.loot||{}).map(([k,v])=>v+' '+G.RES[k].toLowerCase()).join(', ')}`;if(stage==='stump'&&!c.structure&&!c.floor)return 'Pniak · drzewo odrośnie';if(c.node?.amount)return ({tree:'Drzewo · siekiera',rock:'Skała · kilof',bush:'Krzew · wolne ręce'})[c.node.type]+` (${c.node.amount})`;if(c.crop)return G.CROPS[c.crop.type].name+` · ${Math.round(c.crop.progress*100)}% · wilgoć ${Math.round(c.crop.moist)}%`;if(c.wanderer)return c.trustUntil?'Oswajanie · '+Math.ceil(c.trustUntil-state.time)+' s':'Wędrowiec · F: schwytaj i oswój za 4 żywności';const station=G.Processing.stationAt(G,state,t.x,t.y);if(station)return G.Processing.STATIONS[station].name+' · F: otwórz';if(c.structure)return G.BUILD[c.structure].name+(c.structure==='well'?' · wiadro':c.structure==='field'?' · grabie / nasiona':'');if(G.water(t.x,t.y))return 'Woda · wiadro';return `Ziemia · ${G.BIOMES[G.biome(t.x,t.y)].name}`;}
/** Draw a compact world overview with player and NPC positions. */
function minimap(){const ctx=mini.getContext('2d'),sx=mini.width/G.W,sy=mini.height/G.H;for(let y=0;y<G.H;y++)for(let x=0;x<G.W;x++){const c=G.cell(state,x,y);ctx.fillStyle=G.water(x,y)?'#4f8d94':({desert:'#bc9b61',forest:'#637d4d',jungle:'#365a3e'})[G.biome(x,y)];if(G.treeStage(c.node)==='standing')ctx.fillStyle='#283e2c';else if(G.treeOccupied(c))ctx.fillStyle='#d0a474';if(c.structure||c.floor)ctx.fillStyle='#b79869';if(c.wanderer)ctx.fillStyle="#ffd755";if(c.site)ctx.fillStyle=c.site.type==='cave'?'#ffda79':'#83d3d5';if(me().seen&&!me().seen[G.key(x,y)])ctx.fillStyle='#192320';ctx.fillRect(x*sx,y*sy,sx+.3,sy+.3);}for(const a of Object.values(state.npcs)){ctx.fillStyle='#e7c592';ctx.fillRect(a.x*sx-1,a.y*sy-1,3,3);}for(const a of Object.values(state.players)){ctx.fillStyle=a.id===playerId?'#fff5ce':'#6dc8de';ctx.beginPath();ctx.arc(a.x*sx,a.y*sy,3,0,TAU);ctx.fill();}}
/** Generate status panels; never rebuild a select while the user is changing it. */
/** Show a physical warehouse, personal ledger and validated transfer controls. */
function logisticsHTML(s,a){const L=G.L,pack=a.pack||{},stores=G.stores(s),fmt=n=>(n/10).toFixed(1),title=k=>G.RES[k]||('Zboże · '+G.QUAL[Number(k.slice(5))]);const near=t=>Math.hypot(a.x-t.x,a.y-t.y)<=1.01;const btn=(t,k,d,n,label)=>`<button data-action="transfer" data-x="${t.x}" data-y="${t.y}" data-kind="${k}" data-direction="${d}" data-amount="${n}" ${n<1?'disabled':''}>${label}</button>`;
 return `<h2>Ekwipunek i magazyny</h2><p>Udźwig ${fmt(L.weight(pack))} / ${G.packLimitLabel(s,a)}</p><div class="bar"><i style="width:${Math.min(100,100*L.weight(pack)/G.packLimit(s,a))}%"></i></div><p class="muted">Zbierasz do własnego plecaka. Budujesz z niesionych materiałów. Każdy magazyn ma własną zawartość.</p>${Object.entries(pack).filter(([,n])=>n>0).map(([k,n])=>`<div class="line"><span>${esc(title(k))}${freshLabel(s,a,k,n)}</span><b>${n}</b></div>`).join('')}<h3>Magazyny (${stores.length})</h3>${stores.length?'':'<p class="muted">Nie masz magazynu. W zakładce Budowa postaw pierwszy za 7 kłód i 2 kamienie.</p>'}${stores.map(t=>{const inv=t.c.inventory||{},w=L.weight(inv);return `<div class="section"><h3>Magazyn ${t.x}, ${t.y}</h3><div class="line"><span>${fmt(w)} / ${fmt(L.STORE_LIMIT)} kg</span><span>${near(t)?'W zasięgu':'Za daleko'}</span></div>${near(t)?Object.keys(L.WEIGHTS).filter(k=>pack[k]||inv[k]).map(k=>{const give=Math.min(pack[k]||0,Math.floor((L.STORE_LIMIT-w)/L.WEIGHTS[k])),take=Math.min(inv[k]||0,Math.floor((G.packLimit(s,a)-L.weight(pack))/L.WEIGHTS[k]));return `<div class="section"><div class="line"><b>${esc(title(k))}</b><small>Plecak ${pack[k]||0}${freshLabel(s,a,k,pack[k])} · magazyn ${inv[k]||0}${freshLabel(s,t.c,k,inv[k])}</small></div><div class="line">${btn(t,k,'deposit',give?1:0,'Odłóż 1')}${btn(t,k,'deposit',give,'Odłóż '+give)}${btn(t,k,'withdraw',take?1:0,'Weź 1')}${btn(t,k,'withdraw',take,'Weź '+take)}</div></div>`;}).join(''):`<button data-action="approach-storage" data-x="${t.x}" data-y="${t.y}">Podejdź (WASD)</button>`}</div>`;}).join('')}`;}
/** Present the progression from remote encounter to an active settlement worker. */
function captureHTML(s,a){const pending=Object.entries(s.cells).filter(([,c])=>c.trainee),wild=Object.values(s.cells).filter(c=>c.wanderer).length;return `<div class="section"><h3>Zdobywanie mieszkańców</h3><p class="muted">Żaden NPC nie jest dostępny na starcie. Złote punkty na mapie to osoby poza osadą. Podejdź, naciśnij F, odprowadź do wolnego posłania przy magazynie (do 5 pól), dostarcz 4 żywności do magazynu i naciśnij F przy posłaniu. Przyuczenie trwa 30 s.</p><div class="line"><span>NPC w świecie</span><b>${wild}</b></div><div class="line"><span>Eskorta</span><b>${a.escort?esc(a.escort.name):'Brak'}</b></div>${pending.map(([k,c])=>`<div class="line"><span>${esc(c.trainee.name)} · ${esc(k)}</span><b>${Math.ceil(c.trainee.remaining)} s</b></div>`).join('')}</div>`;}
/** Generate status panels; never rebuild a select while the user is changing it. */
function sideHTML(){const a=me(),s=a.pack?{...state,stock:a.pack,grain:G.QUAL.map((_,i)=>a.pack["grain"+i])}:state;if(tab==='storage')return logisticsHTML(state,a);if(tab==='quest')return questHTML(a,state);if(tab==='forestry')return `<h2>Leśnictwo</h2><p class="muted">Siekiera (1): uderz trzy razy w drzewo. Poczekaj, aż pień fizycznie osiądzie na ziemi, a potem tnij go trzy razy. Wolne ręce (0) lub F zbierają odcięte części. Pniak pozostaje do odrostu. Zbuduj stół drwala i naciśnij przy nim F, aby obrobić kłody i gałęzie.</p><div class="section"><h3>Materiały w ekwipunku</h3>${['wood','bark','branch','stick','leaf','plank','firewood'].map(k=>`<div class="line"><span>${G.RES[k]}</span><b>${(a.pack||s.stock)[k]}</b></div>`).join('')}</div><div class="section"><h3>Stan drzew</h3>${['standing','falling','fallen','debris','stump'].map((st,i)=>`<div class="line muted"><span>${['Stojące','Upadające','Powalone','Do zebrania','Pniaki'][i]}</span><span>${Object.values(s.cells).filter(c=>G.treeStage(c.node)===st).length}</span></div>`).join('')}</div><h3>Drwale w osadzie</h3><p class="muted">Nadaj priorytet Leśnictwo w zakładce Osada. Drwal sam ścina, rozrąbuje, podnosi i zanosi materiały do magazynu.</p>`;if(tab==='settle'){return `<h2>Żyjąca osada</h2>${G.survival(state)?captureHTML(state,a):""}<p class="muted">${Object.keys(s.npcs).length} mieszkańców · ${Object.keys(s.players).length}/10 graczy · magazyny osady</p>${Object.values(s.npcs).map(n=>`<div class="section"><div class="line"><span class="npcname">${esc(n.name)}</span><small>LVL ${G.level(n.xp)}</small></div><p style="color:#a7c7a0;margin:3px 0 9px;font-size:12px">${esc(n.status)}</p><div class="line muted"><span>Energia ${Math.round(n.energy)}%</span><span>Głód ${Math.round(n.hunger)}%</span></div>${Object.entries(G.JOBS).map(([id,name])=>`<div class="line muted"><span>${name}</span><select data-npc="${esc(n.id)}" data-job="${id}" aria-label="${esc(n.name)} ${name}">${[0,1,2,3,4].map(v=>`<option value="${v}" ${n.priorities[id]===v?'selected':''}>${v===0?'—':v}</option>`).join('')}</select></div>`).join('')}</div>`).join('')}<p class="muted">1 = najwyższy priorytet, 4 = najniższy, — = wyłączony. </p><button data-action="order">Zleć produkcję narzędzi (${s.orders})</button><h3>Ostatnie wydarzenia</h3>${s.events.slice(0,4).map(e=>`<div class="event">${esc(e.text)}</div>`).join('')}`;}
 if(tab==='build')return `<h2>Budowanie</h2>${placementGrid()}<p class="muted">Wybierz element i wskaż teren. LPM zatwierdza, R obraca ścianę, Esc kończy budowę. Podejdź do stanowiska i naciśnij ${Field.binding('e')}, aby pracować.</p><div class="buildingList">${Object.entries(G.BUILD).map(([id,b])=>`<button data-mode="build" data-item="${id}" class="${mode==='build'&&item===id?'active':''}" ${!G.admin(state,a)&&G.level(a.xp)<b.level?'disabled':''}>${b.name}<small>${Object.entries(Expedition.cost(state,id,b.cost)).map(([k,v])=>`${v} ${G.RES[k].toLowerCase()}`).join(' · ')}${b.level>1?' · lvl '+b.level:''}</small></button>`).join('')}</div><p><button data-mode="demolish">Rozbierz element</button> <button data-action="rotate">Obróć R</button></p><p class="muted">Dach wymaga podparcia. Motyka przygotowuje pole bez zużywania drewna.</p>`;
 if(tab==='farm')return `<h2>Rolnictwo</h2><p class="muted">Uprawy zależą od biomu, pogody, wilgotności i żyzności.</p><div class="section"><h3>Posadź nasiona · ${s.stock.seed}</h3><div class="plantBtns">${Object.entries(G.CROPS).map(([id,c])=>`<button data-mode="plant" data-item="${id}" class="${mode==='plant'&&item===id?'active':''}">${c.name}</button>`).join('')}</div><p class="muted">Motyka → grabie → nasiona → wiadro → ręczny zbiór lub rolnik NPC.</p></div>${Object.entries(s.cells).filter(([k,c])=>c.structure==='field').map(([k,c])=>`<div class="section"><div class="line"><b>Pole ${esc(k)}</b><small>${c.crop?G.CROPS[c.crop.type].name:'Puste'}</small></div>${c.crop?`<div class="bar"><i style="width:${c.crop.progress*100}%"></i></div><div class="line muted"><span>Wzrost ${Math.round(c.crop.progress*100)}%</span><span>Woda ${Math.round(c.crop.moist)}%</span></div><small>Żyzność ${Math.round(c.crop.soil)}%</small>`:`<small>${c.raked?'Zagrabione':'Wymaga przygotowania'}</small>`}</div>`).join('')}<h3>Rynek plonów</h3>${G.QUAL.map((q,i)=>`<div class="line"><span>${q}: ${s.grain[i]}</span><button data-action="sell" data-grade="${i}" ${s.grain[i]? '':'disabled'}>${G.PRICES[i]} monet</button></div>`).join('')}<p><button data-action="buy" data-item="seed">Kup nasiona · 3 monety</button></p>`;
 return `<h2>${esc(a.name)}</h2><p>Poziom ${G.level(a.xp)} · ${a.xp} XP</p><p class="muted">Poziom odblokowuje receptury. Umiejętności rosną dzięki wykonywaniu pracy.</p>${Object.entries(G.SKILLS).map(([k,n])=>`<div class="skill"><div class="line"><span>${n}</span><span>${G.skill(a,k)}/100</span></div><div class="bar xp"><i style="width:${G.skill(a,k)}%"></i></div></div>`).join('')}<h3>Talenty</h3><p class="muted">Dostępne od biegłości 15 w danej dziedzinie. Ceny rynkowe zależą od jakości.</p>
${talentButtons(a)}
${craftSurvivalHTML(state,a)}<p><button data-action="eat">Zjedz posiłek</button> (zwykła żywność)</p><h3>Warsztat</h3>
<button data-action="craftNearby">Wykonaj narzędzie przy warsztacie</button>
<p class="muted">Koszt · ${a.talents.craft?2:3} kłody i 2 kamienie. Otwórz warsztat, aby zlecić pracę mieszkańcom.</p>
<h3>Uzbrojenie · ${G.QUAL[a.gear||0]}</h3>
${gearButton(a)}
<h3>Własne narzędzia</h3><p class="muted">${a.tools.map(t=>G.TOOLS[t].name).join(' · ')}<br>Woda w wiadrze: ${a.bucket}/3</p>`;}
/** Open a requested panel without resizing the world, or return focus to play. */
function setPanel(open,nextTab=tab){
 const panel=$('gamePanel'),wasOpen=!panel.hidden;
 if(nextTab==='quest'&&$('questTab').hidden)nextTab='settle';
 if([...$('tabs').children].some(b=>b.dataset.tab===nextTab&&!b.hidden))tab=nextTab;
 gridTarget=null;panel.hidden=!open;document.body.classList.toggle('hud-panel-open',open);
 $('panelBtn').setAttribute('aria-expanded',String(open));
 for(const b of $('tabs').children){const active=b.dataset.tab===tab;b.classList.toggle('active',active);b.setAttribute('aria-pressed',String(active));}
 if(open){pressed.clear();hover=null;drag=null;if(document.pointerLockElement===canvas)document.exitPointerLock();refresh(true);}
 else if(wasOpen){pressed.clear();canvas.focus();}
}
/** Route only menu shortcuts and Escape; return true when consumed. */
function panelKey(e){
 if(e.ctrlKey||e.altKey||e.metaKey)return false;
 const k=Field.key(e),open=!$('gamePanel').hidden,next=SurvivalHUD.shortcut(k,!$('questTab').hidden);
 if(k==='escape'&&open){e.preventDefault();setPanel(false);return true;}
 if(!next)return false;
 e.preventDefault();
 if(e.repeat)return true;
 setPanel(!(open&&(k==='tab'||tab===next)),k==='tab'&&open?tab:next);
 return true;
}
/** Render real hotbar tools; empty slots have no misleading silhouette. */
function renderHotbar(a){
 $('hotbar').innerHTML=SurvivalHUD.toolSlots(TOOLS,a.tools,mode,item).map(t=>`<button data-mode="tool" data-item="${t.id}" title="${esc(t.available?t.name+' · '+t.description:'Puste miejsce · '+t.name)}" aria-label="${esc(t.available?t.name:'Puste miejsce '+t.key+' · '+t.name)}" aria-pressed="${t.active}" class="${t.active?'active':''}" ${t.available?'':'disabled'}><span class="k">${t.key}</span>${t.available?toolIcon(t.id):''}<span>${esc(t.name)}</span></button>`).join('')+`<button data-mode="interact" aria-label="Wolne ręce (0)" aria-pressed="${mode==='interact'}" class="${mode==='interact'?'active':''}"><span class="k">0</span>${toolIcon('hand')}<span>Ręce</span></button>`;
}
/** Synchronize the HUD at low frequency; live movement stays in WebGL. */
function refresh(full=false){if(!me())return;refreshProcessing();refreshStationAction();
 const isAdmin=!online&&G.admin(state,me());$('localModeBtn').hidden=online;$('localModeBtn').textContent='Postać i zapisy';$('adminBtn').hidden=online;$('adminBtn').textContent=isAdmin?'Admin • aktywny':'Admin';$('adminSupply').hidden=!isAdmin;
const poseText=me().onRock?(me().crouching?'Kucasz na głazie':'Na głazie'):me().lift>0?'W powietrzu':me().crouching?'Kucasz · Q, aby wstać':'';
const s=state,a=me(),x=G.clamp(Math.round(a.x),0,G.W-1),y=G.clamp(Math.round(a.y),0,G.H-1),b=G.BIOMES[G.biome(x,y)],w=G.environment(s,x,y);
 const panelOpen=!$('gamePanel').hidden;
 if(panelOpen){const resources=$('resources'),html=SurvivalHUD.resources(a.pack||s.stock,G.RES).map(r=>`<div class="res"><span>${esc(r.name)}</span><b>${r.count}</b></div>`).join('');
  if(resources.dataset.last!==html){resources.innerHTML=html;resources.dataset.last=html;}
 }
 $('worldinfo').innerHTML=`<span id="poseInfo">${poseText}</span><div class="region">${s.expedition&&Expedition.valley(x,y)?"Dolina Echa":b.name}</div><div class="weather">${w.name} · ${Math.round(w.temperature)}°C · ${G.clock(s)}</div><div class="weather">${w.seasonName} · dzień ${w.seasonDay}/10${w.snow?' · śnieg '+Math.round(w.snow*100)+'%':''}</div>${isAdmin?'<div class="mode-label">ADMIN / TEST · SOLO</div>':''}`;
 $('rain').classList.toggle('on',w.weather==='rain'&&!w.sheltered);
 $('status').innerHTML=`<small>Ubranie · ${G.Climate.wetStatus(a.clothingWetness)} (${Math.round(a.clothingWetness||0)}%)</small><br><strong>${esc(a.name)} · poziom ${G.level(a.xp)}</strong><div class="line"><span>Sytość</span><span>${Math.round(a.hunger)}%</span></div><div class="bar"><i style="width:${G.clamp(a.hunger,0,100)}%"></i></div><div class="line"><span>Nawodnienie</span><span>${Math.round(a.thirst??100)}%</span></div><div class="bar hydration"><i style="width:${G.clamp(a.thirst??100,0,100)}%"></i></div><small>${a.pack?'Plecak '+(G.L.weight(a.pack)/10).toFixed(1)+' / '+G.packLimitLabel(s,a):a.xp+' XP'}</small>`;
 const progress=SurvivalHUD.questProgress(s.expedition);
 $('questSummary').hidden=!progress;
 if(progress)$('questSummary').innerHTML=esc(progress)+'<small>J · Wyprawa</small>';
 $('toolinfo').innerHTML=toolInfo();$('toolinfo').classList.toggle('context',['build','gate','plant','demolish'].includes(mode)||mode==='tool'&&item==='bucket');
 const hotbarKey=JSON.stringify([a.tools,mode,item]);if($('hotbar').dataset.last!==hotbarKey){renderHotbar(a);$('hotbar').dataset.last=hotbarKey;}
 if(mode!=='build'){$('hint').style.color='';$('hint').textContent=SurvivalHUD.targetLabel(hover?targetInfo(hover):'',mode,item);}
 if(panelOpen&&(full||tab==='quest'||(performance.now()-lastSideRefresh>2000&&!$('side').contains(document.activeElement)&&!$('side').matches(':hover')))){
  lastSideRefresh=performance.now();const html=sideHTML();if($('side').dataset.last!==html){$('side').innerHTML=html;$('side').dataset.last=html;}
 }
 minimap();
}
/** Build a projected label for a nearby visible entity. */
function labels(){const a=me(),list=[];if(!a)return;for(const n of [...Object.values(state.npcs),...Object.values(state.players).filter(p=>p.id!==playerId)]){if(G.dist(a,n)>8)continue;const p=view.project([n.x,height(n.x,n.y)+1.08+(n.lift||0)-.225*(n.bend||0),n.y]);if(p&&p.x>0&&p.x<canvas.clientWidth&&p.y>0&&p.y<canvas.clientHeight)list.push(`<div class="tag" style="left:${p.x}px;top:${p.y}px">${esc(n.name)}${n.npc?`<i>${esc(n.status)}</i>`:''}</div>`);}$('labels').innerHTML=list.join('');}
/** Send camera-relative direction changes, with a heartbeat and immediate stops in LAN. */
let wasMoving=false;
function moveKeys(now){
 if(!me())return;
 const active=!processingTarget&&$('gamePanel').hidden&&!Field.active()&&$('joinModal').hidden&&$('help').hidden;
 const f=active?Number(pressed.has('w')||pressed.has('arrowup'))-Number(pressed.has('s')||pressed.has('arrowdown')):0;
 const r=active?Number(pressed.has('d')||pressed.has('arrowright'))-Number(pressed.has('a')||pressed.has('arrowleft')):0;
 const moving=!!(f||r);
 if(!moving&&!wasMoving)return;
 const length=Math.hypot(f,r)||1,angle=view.yaw;
 const dx=G.clamp((Math.sin(angle)*f+Math.cos(angle)*r)/length,-1,1);
 const dy=G.clamp((-Math.cos(angle)*f+Math.sin(angle)*r)/length,-1,1);
 if(moving)heading=Math.atan2(dx,dy);
 if(online&&moving&&wasMoving&&now-lastMove<100)return;
 lastMove=now;wasMoving=moving;
 const cmd={type:'steer',dx,dy};
 if(online)send(cmd);
 else G.command(state,playerId,cmd);
}
/** Smooth received LAN poses only for rendering. Commands always use the server snapshot. */
const poses=new Map();
function renderWorld(dt){
 if(!online)return state;
 const players={},blend=1-Math.exp(-dt*22);
 for(const [id,a] of Object.entries(state.players)){
  const prev=poses.get(id),pose={...a};
  if(prev&&G.dist(prev,a)<1.5){
   for(const k of ['x','y','lift'])pose[k]=prev[k]+(a[k]-prev[k])*blend;
  }
  players[id]=pose;poses.set(id,pose);
 }
 for(const id of poses.keys())if(!players[id])poses.delete(id);
 return {...state,players};
}
/** Resolve clicks into a world action. Right drag is exclusively camera rotation. */
function clickAt(t,forceInteract=false){
 if(!me())return;
 if(!forceInteract&&mode==='build'){const error=placementError(t);if(error){notice(error,true);return;}}
 if(!t){if(!forceInteract&&mode==='build')notice('Nie wskazano ziemi. Skieruj celownik w dół lub użyj TPP (C).',true);return;}
 const a=me(),c=G.cell(state,t.x,t.y),interact=forceInteract||mode==='interact';
 const station=(interact||mode==='tool'&&c.structure&&!(item==='bucket'&&c.structure==='well'))&&G.Processing.stationAt(G,state,t.x,t.y);
 // Clicking bare terrain is never a movement command, including F with free hands.
 if(interact&&!station&&!(c.site||c.node?.amount||G.treeOccupied(c)||G.rockOccupied(c)||c.crop||c.pen||c.wanderer||['bed','storage','workshop'].includes(c.structure)))return;
 const error=G.actionRangeError(state,a,t.x,t.y);if(error){notice(error,true);return;}
 heading=Math.atan2(t.x-a.x,t.y-a.y);
 if(station){if(mode==='build'||mode==='demolish')cancelBuilding(false);if(openProcessing(t))return;}
 return send(interact?{type:'act',mode:'interact',...t}:{type:'act',mode,item,rot,...t});
}
/** Switch cameras without recreating the world or losing the selected tool. */
const CAMERA_MODES=['first','front','third'];
function setCamera(mode){if(!CAMERA_MODES.includes(mode)||!view)return;view.cameraMode=mode;view.dirty=true;view.lastDraw=-999;hover=null;heading=Math.PI-view.yaw;for(const b of $('cameraModes').querySelectorAll('button')){const active=b.dataset.camera===mode;b.classList.toggle('active',active);b.setAttribute('aria-pressed',String(active));}document.body.classList.toggle('firstPerson',mode==='first');if(me())view.camera(me());}
/** Get the actual target for the selected camera, with crosshair aiming in FPP. */
function aimAt(x,y,ground=false){if(!view||!state)return null;if(view.cameraMode==='first'){x=canvas.clientWidth/2;y=canvas.clientHeight/2;}return view.pick(x,y,state,ground);}
let gridTarget=null;
/** Project the ghost with the current camera. Never attach preview properties to commands. */
function renderTarget(){
 if(mode!=='build')return hover;
 view.camera(me());
 const grid=!$('gamePanel').hidden;
 hover=grid?gridTarget:mouse||view.cameraMode==='first'?aimAt(mouse?.x||0,mouse?.y||0,true):null;
 const plan=Nature.plan(G,state,me(),hover,item,rot);
 if(plan){
  const rotation=['wall','stonewall','door','fence'].includes(item)?' · R · obrót':'';
  const text=G.BUILD[item].name+' · '+(plan.error||'LPM · zbuduj')+rotation+' · 0 · anuluj';
  if($('hint').textContent!==text)$('hint').textContent=text;
  $('hint').style.color=plan.error?'#ffad98':'#91ffcf';
 }else{
  $('hint').textContent='Wskaż teren · 0 · anuluj';
  $('hint').style.color='';
 }
 return plan?{x:plan.x,y:plan.y,plan}:null;
}
/** Keep inputs responsive while continuously updating the offline simulation. */
function frame(now){requestAnimationFrame(frame);const dt=lastFrame?Math.min(.5,(now-lastFrame)/1000):0;lastFrame=now;moveKeys(now);if(Field.active()||!me()||!$('joinModal').hidden)return;if(!online)G.tick(state,dt);if(Field.draw(now)){view.draw(renderWorld(dt),playerId,mode==='tool'?item:null,heading,now/1000,renderTarget());frameCount++;if(mode!=='build'&&$('gamePanel').hidden&&(mouse||view.cameraMode==='first')&&!drag){hover=aimAt(mouse?.x||0,mouse?.y||0,mode==='build'||mode==='demolish'||item==='hoe'||item==='shovel');}if(frameCount%5===0)labels();}if(now-lastHUD>500){const e=me().lastError;if(e&&e!==lastError)notice(e,true);lastError=e;refresh(false);const dirs=['N','NE','E','SE','S','SW','W','NW'];$('compass').textContent=dirs[((Math.round(view.yaw/(Math.PI/4))%8)+8)%8]+'  ·  '+Math.round(((view.yaw/TAU%1+1)%1)*360)+'°';lastHUD=now;}if(!online&&now-lastSave>Field.interval()){save(true);lastSave=now;}if(noticeUntil&&now>noticeUntil){$('notice').hidden=true;$('notice').textContent='';$('notice').classList.remove('error');noticeUntil=0;}}
// Rebind only the canvas. Document listeners, network session and simulation stay live.
function wireCanvas(){
 canvas.addEventListener('contextmenu',e=>e.preventDefault());canvas.addEventListener('pointerdown',e=>{if(!$('gamePanel').hidden){setPanel(false);return;}canvas.focus();if(document.pointerLockElement!==canvas||!mouse){const r=canvas.getBoundingClientRect();mouse={x:e.clientX-r.left,y:e.clientY-r.top};}if(e.button===2){drag={x:e.clientX,y:e.clientY};canvas.setPointerCapture(e.pointerId);return;}if(e.button===0){Field.cue(135);if(mode==='build'&&me())view.camera(me());clickAt(aimAt(mouse.x,mouse.y,mode==='build'||mode==='demolish'||item==='hoe'||item==='shovel'));}});canvas.addEventListener('pointermove',e=>{if(document.pointerLockElement===canvas)return;const r=canvas.getBoundingClientRect();mouse={x:e.clientX-r.left,y:e.clientY-r.top};if(drag){view.yaw+=(e.clientX-drag.x)*.006*Field.x();if(view.cameraMode==='first')view.firstPitch=G.clamp(view.firstPitch-(e.clientY-drag.y)*.004*Field.y(),-1.15,1.15);else view.pitch=G.clamp(view.pitch+(e.clientY-drag.y)*.002*Field.y(),-.10,.75);heading=Math.PI-view.yaw;drag={x:e.clientX,y:e.clientY};}});canvas.addEventListener('pointerup',()=>drag=null);canvas.addEventListener('pointercancel',()=>drag=null);canvas.addEventListener('pointerleave',()=>{if(!drag&&document.pointerLockElement!==canvas){mouse=null;hover=null;}});canvas.addEventListener('wheel',e=>{e.preventDefault();if($('gamePanel').hidden&&view.cameraMode!=='first'){view.distance=G.clamp(view.distance+e.deltaY*.002,1.8,6.4);}},{passive:false});
}
async function changeRenderer(quality){
 const previous=view;
 const next=await initializeRenderer(canvas.cloneNode(false),quality);
 if(quality!=='cpu'&&!next.view.gl)throw Error('WebGL 2 niedostępny. Zachowano poprzedni tryb.');
 for(const k of ['yaw','pitch','firstPitch','cameraMode','distance'])next.view[k]=previous[k];
 canvas.replaceWith(next.canvas);
 canvas=next.canvas;view=next.view;wireCanvas();
 previous.renderer?.dispose();
 previous.gl?.getExtension('WEBGL_lose_context')?.loseContext();
 view.dirty=true;hover=mouse=drag=null;
 $('backendNote').textContent=view.backend+(online?' • LAN':' • OFFLINE');
}
/** Register input, UI commands and camera drag handling. */
function wire(){
 /** Preview a tile when hovering or navigating the alternative Admin grid. */
 function pointGrid(e){
  const b=e.target.closest('[data-place-x]');
  gridTarget=b?{x:Number(b.dataset.placeX),y:Number(b.dataset.placeY)}:null;
 }
 $('side').addEventListener('pointerover',pointGrid);
 $('side').addEventListener('focusin',pointGrid);
 $('side').addEventListener('pointerleave',()=>gridTarget=null);
 wireProcessing();wireCanvas();document.addEventListener('keydown',e=>{if(processingTarget||!$('help').hidden||!$('joinModal').hidden)return;const k=Field.key(e);if(['INPUT','SELECT','TEXTAREA'].includes(e.target.tagName)&&k!=='escape')return;if(e.defaultPrevented&&k!=='tab')return;if(panelKey(e))return;if(k==='e'&&me()&&!e.repeat&&!e.ctrlKey&&!e.altKey&&!e.metaKey){useNearbyStation();return;}if(!$('gamePanel').hidden||e.ctrlKey||e.altKey||e.metaKey)return;if(['w','a','s','d','arrowup','arrowdown','arrowleft','arrowright'].includes(k)){e.preventDefault();pressed.add(k);}if(e.repeat)return;
if(e.code==='Space'){e.preventDefault();send({type:'jump'});return;}
if(k==='q'&&me()){send({type:'crouch',active:!me().crouching});return;}
if(/^[1-6]$/.test(k))selectMode('tool',TOOLS[Number(k)-1][0]);if(k==='0'||k==='escape')selectMode('interact');if(k==='c'){setCamera(CAMERA_MODES[(CAMERA_MODES.indexOf(view.cameraMode)+1)%CAMERA_MODES.length]);}if(k==='r'){rot=1-rot;notice('Obrót elementu: '+(rot*90)+'°');}if(k==='f'&&me()){const target=view.cameraMode==='first'?aimAt(0,0):hover||aimAt(canvas.clientWidth/2,canvas.clientHeight/2);clickAt(target,true);}});document.addEventListener('keyup',e=>{if(pressed.delete(Field.key(e)))moveKeys(performance.now());});window.addEventListener('blur',()=>{pressed.clear();moveKeys(performance.now());});$('cameraModes').addEventListener('click',e=>{const b=e.target.closest('button[data-camera]');if(b)setCamera(b.dataset.camera);});$('tabs').addEventListener('click',e=>{const b=e.target.closest('[data-tab]');if(!b)return;setPanel(true,b.dataset.tab);});const handle=e=>{const b=e.target.closest('button');if(!b||b.disabled)return;if(b.dataset.placeX!==undefined){if(adminPlacement())clickAt({x:Number(b.dataset.placeX),y:Number(b.dataset.placeY)});return;}if(b.dataset.quest)return handleQuest(b.dataset);if(b.dataset.mode)selectMode(b.dataset.mode,b.dataset.item||'');if(b.dataset.action){const act=b.dataset.action;if(act==='rotate'){rot=1-rot;notice('Obrót: '+rot*90+'°');}else if(act==='sell')send({type:'sell',grade:Number(b.dataset.grade)});else if(['buy','drink','eat-item','specialize','sell-crafted','discard-spoiled'].includes(act))send({type:act,item:b.dataset.item});else if(act==='transfer')send({type:'transfer',x:Number(b.dataset.x),y:Number(b.dataset.y),kind:b.dataset.kind,direction:b.dataset.direction,amount:Number(b.dataset.amount)});else if(act==='approach-storage'){setPanel(false);notice('Podejdź klawiszami WASD do magazynu '+b.dataset.x+', '+b.dataset.y+'.');}else if(act==='talent')send({type:'talent',skill:b.dataset.skill});else send({type:act});}};$('side').addEventListener('click',handle);$('hotbar').addEventListener('click',handle);$('side').addEventListener('change',e=>{const d=e.target.dataset;if(d.job)send({type:'priority',npc:d.npc,job:d.job,value:Number(e.target.value)});});$('panelBtn').onclick=()=>setPanel($('gamePanel').hidden);$('closePanel').onclick=()=>setPanel(false);$('localModeBtn').onclick=()=>{if(!online){setPanel(false);pressed.clear();if(document.pointerLockElement)document.exitPointerLock();openCreator();}};$('localModeSelect').onchange=()=>{if(!switchLocalMode($('localModeSelect').value))$('localModeSelect').value=localMode;};$('adminBtn').onclick=()=>Field.open('admin');$('adminSupply').onclick=refillAdmin;$('saveBtn').onclick=()=>save();$('helpBtn').onclick=()=>{setPanel(false);$('help').hidden=false;pressed.clear();if(document.pointerLockElement===canvas)document.exitPointerLock();};$('closeHelp').onclick=()=>$('help').hidden=true;$('resetBtn').onclick=()=>{if(online){notice('Reset nie jest dostępny w LAN.',true);return;}if(confirm('Usunąć tylko bieżący świat ('+(localMode==='admin'?'Admin/Test':'Survival')+')?')){startLocal(true);$('help').hidden=true;openCreator();}};$('joinBtn').onclick=enterWorld;window.addEventListener('pagehide',()=>save(true));}
/** Initialize the renderer asynchronously before wiring input to its active canvas. */
async function boot(){try{const result=await initializeRenderer(canvas);view=result.view;canvas=result.canvas;$('loading').hidden=true;wire();if(online)setInterval(poll,100);
else startLocal();
openCreator();
Field.init();$('backendNote').textContent=view.backend+(online?' • LAN':' • OFFLINE');$('backendNote').hidden=false;requestAnimationFrame(frame);}catch(e){$('loading').textContent='Nie można uruchomić gry: '+e.message;console.error(e);}}
boot();
