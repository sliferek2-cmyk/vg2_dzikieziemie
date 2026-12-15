/* Interactive, shared station window. Uses the real game ledger and server commands. */
let processingTarget=null,processingBusy=false,processingMessage='',processingAmounts={},processingLast='';
let preferredStation=null;
// Only adjacent tiles can be used. A direct aim wins, followed by the last construction.
function nearbyStations(s,a){
 const found=[],cx=Math.round(a.x),cy=Math.round(a.y);
 for(const [dx,dy] of [[0,0],[0,-1],[1,0],[0,1],[-1,0],[1,1],[1,-1],[-1,1],[-1,-1]]){
  const x=cx+dx,y=cy+dy,station=G.Processing.stationAt(G,s,x,y);
  if(station&&!G.actionRangeError(s,a,x,y)&&!G.Processing.access(G,s,a,x,y,station))found.push({x,y,station});
 }
 return found;
}
function currentStation(){
 const all=nearbyStations(state,me());
 const match=p=>p&&all.find(t=>t.x===p.x&&t.y===p.y);
 return match(hover)||match(preferredStation)||all[0];
}
function refreshStationAction(){
 const button=$('stationAction'),t=!processingTarget&&$('gamePanel').hidden&&currentStation();
 button.hidden=!t;
 if(t){
  const c=G.cell(state,t.x,t.y),R=G.Processing,used=R.slots(c.products).length;
  button.textContent=Field.binding('e')+'  ·  '+(c.structure==='well'?'Studnia':R.STATIONS[t.station].name)+'  ·  '+(used?'Odbierz ('+used+'/'+R.SLOT_COUNT+')':'Użyj');
 }
}
function useNearbyStation(){
 const t=currentStation();
 if(!t){notice('Stań tuż obok stanowiska.',true);return;}
 if(mode==='build'||mode==='demolish')cancelBuilding(false);
 setPanel(false);openProcessing(t);
}
function stationTabs(s,a,t){
 const all=nearbyStations(s,a);
 if(all.length<2)return '';
 return '<div class="proc-buttons">'+all.map(p=>'<button data-p-action="station" data-x="'+p.x+'" data-y="'+p.y+'" '+(p.x===t.x&&p.y===t.y?'disabled':'')+'>'+esc(G.Processing.STATIONS[p.station].name)+' · '+p.x+', '+p.y+'</button>').join('')+'</div>';
}
function workshopActions(s,a,near){
 const cost={wood:a.talents.craft?2:3,stone:2},ready=near&&G.L.has(G.carried(s,a),cost);
 return '<article class="proc-recipe"><div class="proc-recipe-art">'+processingIcon('plank')+'</div><div class="proc-recipe-text"><h3>Narzędzia dla osady</h3><p>'+processingBundleLabel(cost)+' → 1 × Narzędzia</p></div><div class="proc-buttons"><button data-p-action="workshop" '+(ready?'':'disabled')+'>Wykonaj</button></div></article>'+
 '<p>Zlecenia mieszkańców · '+s.orders+'/20. Wymagają rzemieślnika oraz 3 kłód i 2 kamieni w osadzie.</p><div class="proc-buttons"><button data-p-action="order" '+(near&&s.orders<20?'':'disabled')+'>Zleć mieszkańcom</button></div>';
}
/** Choose an original vector silhouette for each resource. */
function processingIcon(kind){
 kind=G.Processing.productInfo(kind)?.kind||kind;
 const log='<path d="M12 47 42 13q6-5 12 0l6 10-33 34Z" fill="#996034"/><ellipse cx="22" cy="48" rx="13" ry="11" fill="#d9a464" stroke="#57341e" stroke-width="2"/><ellipse cx="22" cy="48" rx="8" ry="7" fill="none" stroke="#8c542d" stroke-width="2"/><ellipse cx="22" cy="48" rx="3" ry="3" fill="none" stroke="#9e6d3e"/>';
 const boards='<path d="m8 43 39-30 12 5-39 31Z" fill="#dba766"/><path d="m8 43 12 6v8L8 51Z" fill="#a16b37"/><path d="m20 49 39-31v8L20 57Z" fill="#8d542c"/><path d="m19 32 28-21 10 5-29 22Z" fill="#f3c081"/><path d="m28 38 29-22v6L28 44Z" fill="#9e6335"/>';
 const rock='<path d="m9 43 8-20 21-10 19 15 2 19-17 11-27-4Z" fill="#a2a19a" stroke="#5f5c55" stroke-width="2"/><path d="m17 23 14 14 26-9-19-15Z" fill="#c6c2b6"/><path d="m31 37 11 21 17-11-2-19Z" fill="#73736f"/>';
 const branch='<path d="M9 55 54 13M24 41 18 21M39 28 55 33" stroke="#92562a" stroke-width="5" stroke-linecap="round"/><path d="M18 28Q2 12 11 8q18 1 11 17ZM39 30Q28 9 44 5q11 12-1 22ZM48 31Q68 18 64 37q-7 8-16-6Z" fill="#6d903d" stroke="#3b5f25" stroke-width="1.5"/>';
 const leaf='<path d="M13 54Q3 14 53 7q9 48-40 47Z" fill="#709e41" stroke="#365b24" stroke-width="2"/><path d="M10 59 50 12M25 42 20 24M34 31 52 32" fill="none" stroke="#c4d28d" stroke-width="2"/>';
 const water='<path d="M32 5C24 18 12 30 12 44a20 20 0 0 0 40 0C52 30 40 18 32 5Z" fill="#6da4c8" stroke="#345d82" stroke-width="2"/><path d="M23 33q-8 15 2 20" fill="none" stroke="#d7efff" stroke-width="4" stroke-linecap="round"/>';
 const ingot='<path d="m8 43 12-25 34 1 6 24-12 12-36-2Z" fill="currentColor" stroke="#55504a" stroke-width="2"/><path d="m20 18 34 1 6 24-39-2Z" fill="#fff" opacity=".28"/><path d="m8 43 13-2 39 2-12 12-36-2Z" fill="#000" opacity=".23"/>';
 const clay='<path d="M8 26 25 13 60 24 43 39 8 26V50L43 62V39L60 24V48L43 62" fill="#b76a48" stroke="#733f2b" stroke-width="2"/>';
 const vessel='<path d="M20 9h28v8l-5 5q17 12 13 29-8 12-22 12T12 51q-4-17 13-29l-5-5Z" fill="#c08152" stroke="#805139" stroke-width="2"/><ellipse cx="34" cy="10" rx="14" ry="4" fill="#6e432a"/>';
 const fiber='<path d="M9 49Q8 14 29 20T58 34Q57 54 34 49T9 49Z" fill="none" stroke="#c6a665" stroke-width="6"/><path d="M18 45Q1 8 33 12T60 46M30 50Q48 56 58 61" fill="none" stroke="#987340" stroke-width="3"/>';
 const cloth='<path d="M11 13 55 18 59 55 15 50Z" fill="#bca783" stroke="#806a50" stroke-width="2"/><path d="m18 18 3 30m8-28 3 30m8-29 3 30m-25-24 34 4m-33 8 35 4" stroke="#76674d" stroke-width="1.5"/>';
 const meal='<path d="M6 39q28 32 56 0l-6 15q-22 18-44 0Z" fill="#a76a42"/><ellipse cx="34" cy="36" rx="28" ry="12" fill="#d5b682" stroke="#704729"/><path d="M18 36q5-13 12 0 8-16 17 0" stroke="#72964a" stroke-width="6" fill="none"/>';
 const shape=({clay_paste:clay,green_brick:clay,dry_brick:clay,brick:clay,green_pot:vessel,dry_pot:vessel,ceramic:vessel,prepared_fiber:fiber,fiber,thread:fiber,rope:fiber,cloth,fish_meal:meal,meat_meal:meal,plant_meal:meal,bread_meal:meal,dried_fish:meal,dried_meat:meal,preserved_plant:meal,hardtack:meal,spoiled_food:meal,fish:'<path d="M8 34Q30 8 51 34L64 17V51L51 34Q30 60 8 34Z" fill="#719bb3"/><circle cx="19" cy="30" r="3"/>',meat:'<path d="M10 40Q3 10 38 12Q67 14 60 43Q47 64 10 40Z" fill="#ad5650" stroke="#e8b6a1" stroke-width="5"/>',wood:log,bark:'<path d="m8 45 40-30 12 14-38 30Z" fill="#795034" stroke="#432e21" stroke-width="2"/><path d="m16 44 32-24M22 51 35 33M30 50 26 40" stroke="#c08d54" stroke-width="3"/>',branch,stick:'<path d="m12 53 39-38M8 40 44-28M20 58 38-25" stroke="#9e683d" stroke-width="6" stroke-linecap="round"/>',leaf,plank:boards,firewood:'<g transform="translate(-4 5) scale(.8)">'+log+'</g><g transform="translate(24 9) rotate(17 20 30) scale(.68)">'+log+'</g>',stone:rock,stoneblock:'<path d="m6 22 17-11 38 12-18 12Z" fill="#c7c1af"/><path d="M6 22v23l37 12V35Z" fill="#918d83"/><path d="m43 35 18-12v23L43 57Z" fill="#64635d"/>',slab:'<path d="m5 38 23-19 34 7-23 19Z" fill="#c2beb0"/><path d="M5 38v10l34 8V45Z" fill="#8e8d85"/><path d="m39 45 23-19v11L39 56Z" fill="#66645e"/>',gravel:'<g transform="translate(0 10) scale(.55)">'+rock+'</g><g transform="translate(27 14) scale(.52)">'+rock+'</g><g transform="translate(15 32) scale(.55)">'+rock+'</g>',copper:rock+'<path d="m20 26 11 5-4 9-12-5m25-10 10 7-7 7-10-4" fill="#c57f4e"/>',iron:rock+'<path d="m20 26 11 5-4 9-12-5m25-10 10 7-7 7-10-4" fill="#474c50"/>',copper_ingot:ingot,iron_ingot:ingot,raw_water:water,clean_water:water,sand:'<path d="M5 52Q13 38 22 31q9-22 19 0l19 21Z" fill="#d4b578" stroke="#947a4c" stroke-width="2"/><path d="m13 47 6-2m10-9 5-1m9 11 7 3" stroke="#8e6e45" stroke-width="2"/>'})[kind]||rock;
 return '<svg class="proc-icon" viewBox="0 0 68 68" aria-hidden="true" style="color:'+(kind==='copper_ingot'?'#bc794d':'#a3adb3')+'">'+shape+'</svg>';
}
/** Format a recipe quantity without relying on HTML from server data. */
function processingBundleLabel(items){return Object.entries(items).map(([k,v])=>v+' × '+esc(G.RES[k]||({'grain0':'Zboże · niska','grain1':'Zboże · zwykła','grain2':'Zboże · dobra','grain3':'Zboże · doskonała'})[k]||k)).join(' + ');}
/** Build a recipe card and clamp the requested batch count against the real maximum. */
function processingCard(s,a,t,id){
 const R=G.Processing,r=R.RECIPES[id],max=R.stationAt(G,s,t.x,t.y)===t.station?R.queueMax(G,s,a,t.x,t.y,id):0,n=Math.max(1,Math.min(processingAmounts[id]||1,max||1));
 const formula=r.bucketFill?'Źródło → pełne wiadro (3/3)':r.bucketUse?'1 porcja z wiadra → 1 l wody surowej':processingBundleLabel(r.input)+' → '+processingBundleLabel(R.outputBundle(a,r,1));
 const why=R.validate(G,s,a,t.x,t.y,id,n,t.station,true),disabled=max===0||processingBusy||!!why;
 return '<article class="proc-recipe"><div class="proc-recipe-art">'+processingIcon(r.icon)+'</div><div class="proc-recipe-text"><h3>'+esc(r.name)+'</h3><p>'+formula+'</p><small>'+(max?'Dostępne partie: '+max:esc(why))+(r.discipline?' · '+esc(R.DISCIPLINES[r.discipline])+' · '+R.duration(id)+' s':'')+'</small></div><div class="proc-controls"><div class="proc-stepper"><span>Liczba partii:</span><button data-p-action="min" data-recipe="'+id+'">Min</button><button aria-label="Zmniejsz '+esc(r.name)+'" data-p-action="minus" data-recipe="'+id+'" '+(n<=1||processingBusy?'disabled':'')+'>−</button><output aria-label="Liczba partii">'+n+'</output><button data-p-action="max" data-recipe="'+id+'">Max</button><button aria-label="Zwiększ '+esc(r.name)+'" data-p-action="plus" data-recipe="'+id+'" '+(n>=max||processingBusy?'disabled':'')+'>+</button></div><div class="proc-buttons"><button data-p-action="make" data-recipe="'+id+'" data-count="'+n+'" '+(disabled?'disabled':'')+'>'+(r.bucketFill?'Napełnij':r.bucketUse?'Przelej '+n:'Dodaj do kolejki × '+n)+'</button><button data-p-action="make-max" data-recipe="'+id+'" data-count="'+max+'" '+(max===0||processingBusy||r.bucketFill?'disabled':'')+'>Wyprodukuj max'+(max?' ('+max+')':'')+'</button>'+(Object.keys(r.output).length?'<button data-p-action="target" data-recipe="'+id+'" '+(max===0||processingBusy?'disabled':'')+'>Uzupełnij do…</button>':'')+'</div></div></article>';
}
/** Render collection controls without creating inventory during a preview. */
function productSlots(s,a,t,near){
 const c=G.cell(s,t.x,t.y),R=G.Processing,items=R.slots(c.products);
 if(!c.structure)return '';
 const boxes=Array.from({length:R.SLOT_COUNT},(_,i)=>{
  const slot=items[i];
  if(!slot)return '<span aria-label="Puste miejsce">'+(i+1)+'</span>';
  const {item,count}=slot,label=esc(G.RES[item]||item);
  return '<button data-p-action="take" data-count="'+count+'" data-item="'+esc(item)+'" '+(near&&!processingBusy?'':'disabled')+' title="Odbierz · '+label+'">'+label+'<b>'+count+' / '+R.STACK_SIZE+'</b></button>';
 });
 return '<section class="proc-output"><button data-p-action="take" '+(items.length&&near&&!processingBusy?'':'disabled')+'>Odbierz wszystko</button><h3>Gotowe do odbioru · '+items.length+' / '+R.SLOT_COUNT+'</h3><div>'+boxes.join('')+'</div><small>Produkcja trwa po odejściu. Kliknij stos, aby zabrać tyle, ile uniesiesz.</small></section>';
}
/** Render current quantities, batch controls and status from authoritative state. */
function flamePanel(s,t){
 const f=G.cell(s,t.x,t.y).fire,F=G.Fire;
 if(!f)return '';
 const button=(action,label,recipe='')=>'<button data-p-action="fire" data-op="'+action+'" data-recipe="'+recipe+'">'+label+'</button>';
 const controls=[button('fuel','Dodaj kłodę'),button(f.lit?'extinguish':'ignite',f.lit?'Zgaś':'Rozpal'),button('unload','Wyjmij kłodę'),button('discard','Wyrzuć opał')];
 if(f.job){
  const job=F.RECIPES[f.job.recipe];
  controls.push('<span>'+job.name+' · '+Math.floor(f.job.progress)+' / '+job.seconds+' s · '+(F.output(f)?'Odbierz produkty':F.hot(f)?'W toku':'Potrzebny ogień')+'</span>');
  if(!f.job.progress)controls.push(button('cancel','Anuluj'));
 }else for(const id of F.type(t.station).recipes){
  const r=F.RECIPES[id];controls.push(button('produce',r.name+' · '+processingBundleLabel(r.input)+' → '+processingBundleLabel(r.output),id));
 }
 return '<p>'+F.status(f)+' · '+Math.ceil(f.burnLeft)+' s · opał '+f.fuel+'/'+F.MAX_FUEL+' · wilgotność '+Math.ceil(f.moisture)+'%</p><div class="proc-buttons" style="flex-wrap:wrap">'+controls.join('')+'</div>';
}
/** Render current quantities and actions for this station. */
function processingHTML(s,a,t){
 const R=G.Processing,station=R.STATIONS[t.station],ledger=G.carried(s,a),valid=R.stationAt(G,s,t.x,t.y)===t.station,near=!R.access(G,s,a,t.x,t.y,t.station);
 const water=t.station==='source'||t.station==='waterfilter';
 return '<div class="proc-title"><span class="proc-kicker">DZIKIE ZIEMIE · RZEMIOSŁO</span><h2 id="processingTitle">'+esc(station.name)+'</h2><p>'+esc(station.subtitle)+'</p><button class="proc-close" data-p-action="close" aria-label="Zamknij okno">×</button></div><div class="proc-intro">'+processingIcon(station.icon)+'<div><h3>'+esc(station.name)+(station.level?' · poziom '+station.level:'')+'</h3><p>'+esc(station.description)+'</p></div><span class="proc-location">'+t.x+', '+t.y+'</span></div>'+stationTabs(s,a,t)+productSlots(s,a,t,near)+'<div class="proc-grid"><section class="proc-inventory"><h3>Materiały w ekwipunku</h3>'+station.items.map(k=>'<div class="proc-item">'+processingIcon(k)+'<span>'+esc(G.RES[k]||({'grain0':'Zboże · niska','grain1':'Zboże · zwykła','grain2':'Zboże · dobra','grain3':'Zboże · doskonała'})[k]||k)+'</span><b>'+Number(ledger[k]||0)+freshLabel(s,R.freshnessOwner(G,s,a),k,ledger[k])+'</b></div>').join('')+(water?'<div class="proc-item">'+processingIcon('raw_water')+'<span>Woda w wiadrze</span><b>'+Number(a.bucket||0)+'/3</b></div>':'')+(G.survival(s)?'<p class="proc-weight">Udźwig '+(G.L.weight(ledger)/10).toFixed(1)+' / '+G.packLimitLabel(s,a)+'</p>':'')+'</section><section class="proc-recipes"><h3>Przepisy</h3>'+(G.Fire.type(t.station)?flamePanel(s,t):t.station==='workshop'?workshopActions(s,a,near):t.station==='pen'?'<div class="proc-buttons"><button data-p-action="pen-interact">Zbierz jaja / nakarm</button><button data-p-action="meat">Pozyskaj mięso</button></div>':station.recipes.map(id=>processingCard(s,a,t,id)).join(''))+'</section></div>'+processingQueue(s,a)+'<div class="proc-footer"><span>'+(G.Fire.type(t.station)?'Suchy opał · do 15% wilgotności':t.station==='workshop'?'Odbierz narzędzia w warsztacie':t.station==='source'?'Pobranie wody nie daje XP':'+2 XP rzemiosła za partię obróbki')+'</span><span class="proc-status" role="status">'+esc(processingMessage||(!valid?'Stanowisko już nie istnieje.':near?'Stanowisko w zasięgu.':'Podejdź do stanowiska.'))+'</span>'+(!near&&valid?'<button data-p-action="close">Zamknij i podejdź (WASD)</button>':'')+'<button data-p-action="close">Zamknij</button></div>';
}
/** Render saved jobs and real simulation progress. */
function processingQueue(s,a){const R=G.Processing,j=R.orders(a)[0],p=j?Math.min(100,Math.floor(100*j.elapsed/R.duration(j.recipe))):0;return '<section class="proc-queue"><h3>Kolejka produkcji</h3>'+(j?'<div class="proc-work '+(j.status==='running'&&!a.productionPaused?'working':'')+'">'+processingIcon(R.RECIPES[j.recipe].icon)+'<span>⚒</span></div><progress max="100" value="'+p+'"></progress> '+p+'% · '+esc(({running:'W toku',waiting:'Oczekuje',paused:'Wstrzymano'})[j.status]||j.status):'Brak zleceń')+R.orders(a).map(q=>'<div class="proc-job">'+esc(R.RECIPES[q.recipe].name)+' · '+esc(R.STATIONS[q.station]?.name||'')+' ('+q.x+', '+q.y+') · '+(q.total-q.left)+'/'+q.total+' <button data-p-action="cancel" data-count="'+q.id+'">Anuluj</button></div>').join('')+'<button data-p-action="pause">'+(a.productionPaused?'Wznów':'Wstrzymaj')+'</button></section>';}
/** Keep the modal live while avoiding needless replacement of focused controls. */
function refreshProcessing(){
 if(!processingTarget||!me())return;
 const root=$('processingContent'),html=processingHTML(state,me(),processingTarget);
 if(html===processingLast)return;
 const active=document.activeElement,recipe=active?.dataset?.recipe,action=active?.dataset?.pAction,count=active?.dataset?.count;
 root.innerHTML=html;processingLast=html;
 if(action){const target=Array.from(root.querySelectorAll('button')).find(b=>b.dataset.pAction===action&&b.dataset.recipe===recipe&&(action!=='take'||b.dataset.item===active.dataset.item)&&(action!=='make'||b.dataset.count===count));if(target&&!target.disabled)target.focus({preventScroll:true});}
}
/** Open a real station only in reach; never route the player to it. */
function openProcessing(t){
 const station=G.Processing.stationAt(G,state,t.x,t.y);if(!station)return false;
 const error=G.actionRangeError(state,me(),t.x,t.y)||G.Processing.access(G,state,me(),t.x,t.y,station);if(error){notice(error,true);return true;}
 processingTarget={x:t.x,y:t.y,station};$('stationAction').hidden=true;processingMessage='';processingAmounts={};processingLast='';
 pressed.clear();drag=null;if(document.pointerLockElement)document.exitPointerLock();
 $('processingModal').hidden=false;refreshProcessing();$('processingModal').querySelector('[data-p-action="close"]')?.focus();
 return true;
}
/** Close the station and return input to the game. */
function closeProcessing(){processingTarget=null;processingLast='';processingMessage='';$('processingModal').hidden=true;refreshStationAction();pressed.clear();canvas.focus();}
/** Execute exactly the selected action; guard against stale counts and concurrent clicks. */
async function processingAction(b){
 if(!processingTarget)return;
 const t=processingTarget,id=b.dataset.recipe,act=b.dataset.pAction;
 if(act==='close'){closeProcessing();return;}
 if(processingBusy)return;
 if(act==='fire'){
  processingBusy=true;
  try{processingMessage=await send({type:'fire',action:b.dataset.op,recipe:id,x:t.x,y:t.y})||'';}
  finally{processingBusy=false;refreshProcessing();}
  return;
 }
 if(act==='take'){
  processingBusy=true;
  try{processingMessage=await send({type:'production-take',x:t.x,y:t.y,item:b.dataset.item,count:b.dataset.count?Number(b.dataset.count):undefined})||'Przeniesiono produkty do ekwipunku.';}
  finally{processingBusy=false;refreshProcessing();}
  return;
 }
 if(act==='station'){openProcessing({x:Number(b.dataset.x),y:Number(b.dataset.y)});return;}
 if(act==='workshop'||act==='order'){
  if(t.station!=='workshop')return;
  const cmd=act==='order'?{type:'act',mode:'interact'}:{type:'craftNearby'};
  processingBusy=true;
  try{processingMessage=await send({...cmd,x:t.x,y:t.y})||(act==='order'?'Zlecono pracę.':'Wykonano narzędzia.');}
  finally{processingBusy=false;refreshProcessing();}
  return;
 }
 if(act==='minus'||act==='plus'||act==='min'||act==='max'){const max=G.Processing.queueMax(G,state,me(),t.x,t.y,id);processingAmounts[id]=act==='min'?1:act==='max'?Math.max(1,max):Math.max(1,Math.min(max||1,(processingAmounts[id]||1)+(act==='plus'?1:-1)));processingMessage='';refreshProcessing();return;}
 if(act==='meat'||act==='pen-interact'){processingMessage=await send(act==='meat'?{type:'harvest-meat',x:t.x,y:t.y}:{type:'act',mode:'interact',x:t.x,y:t.y})||'';refreshProcessing();return;}
 if(act==='cancel'||act==='pause'){processingMessage=await send(act==='cancel'?{type:'production-cancel',id:Number(b.dataset.count)}:{type:'production-pause',paused:!me().productionPaused})||'';refreshProcessing();return;}
 if(act==='target'){const value=window.desktopGame?await stationAmount():prompt('Docelowy zapas produktu:','10');if(value===null||processingTarget!==t)return;processingMessage=await send({type:'production-add',x:t.x,y:t.y,recipe:id,mode:'target',target:Number(value)})||'Dodano zlecenie.';refreshProcessing();return;}
 if(act!=='make'&&act!=='make-max')return;
 const count=Number(b.dataset.count),err=G.Processing.validate(G,state,me(),t.x,t.y,id,count,t.station,true);
 if(err){processingMessage=err;refreshProcessing();return;}
 processingBusy=true;processingMessage='Obróbka…';refreshProcessing();
 try{const error=await send({type:'production-add',x:t.x,y:t.y,recipe:id,count,mode:act==='make-max'?'max':'exact'});if(processingTarget===t)processingMessage=error||'Dodano do kolejki: '+G.Processing.RECIPES[id].name+' × '+count+'.';}
 finally{processingBusy=false;if(processingTarget)refreshProcessing();}
}
/** Wire modal controls and prevent gameplay hotkeys from leaking through the dialog. */
function stationAmount(){
 return new Promise(resolve=>{
  const dialog=document.createElement('dialog');
  dialog.id='stationAmount';
  dialog.innerHTML='<form method="dialog"><label>Docelowy zapas <input type="number" min="1" max="1000000" required value="10"></label> <button value="ok">Zatwierdź</button> <button value="cancel" formnovalidate>Anuluj</button></form>';
  document.body.append(dialog);
  dialog.onclose=()=>{resolve(dialog.returnValue==='ok'?dialog.querySelector('input').value:null);dialog.remove();};
  dialog.showModal();
 });
}
function wireProcessing(){
 $('stationAction').onclick=useNearbyStation;
 const modal=$('processingModal');
 modal.addEventListener('click',e=>{const b=e.target.closest('button[data-p-action]');if(b&&!b.disabled)processingAction(b);else if(e.target===modal)closeProcessing();});
 document.addEventListener('keydown',e=>{if(modal.hidden||$('stationAmount'))return;if(e.key==='Escape'){e.preventDefault();e.stopImmediatePropagation();closeProcessing();return;}if(e.key==='Tab'){const buttons=Array.from(modal.querySelectorAll('button:not(:disabled)'));if(buttons.length){const i=buttons.indexOf(document.activeElement);buttons[i<0?(e.shiftKey?buttons.length-1:0):(i+(e.shiftKey?-1:1)+buttons.length)%buttons.length].focus();e.preventDefault();}e.stopImmediatePropagation();return;}e.stopPropagation();},true);
}

/** Show a saved deadline in simulation seconds, never fabricate a freshness value. */
function freshLabel(s,holder,kind,count){
 const until=holder.freshUntil?.[kind];
 return count>0&&Number.isFinite(until)?' · '+Math.max(0,Math.ceil(until-s.time))+' s':'';
}
/** Render consumable items, specialization progress and quality-priced market actions. */
function craftSurvivalHTML(s,a){
 const R=G.Processing,ledger=G.carried(s,a),owner=R.freshnessOwner(G,s,a),nut=a.nutrients||{protein:75,carbs:75,plants:75};
 const action=(act,k,label,disabled=false)=>'<button data-action="'+act+'" data-item="'+esc(k)+'" '+(disabled?'disabled':'')+'>'+esc(label)+'</button>';
 const meals=Object.keys(R.MEALS).flatMap(R.familyKeys).filter(k=>ledger[k]>0);
 const goods=Object.keys(R.CRAFT_PRICES).flatMap(R.familyKeys).filter(k=>ledger[k]>0);
 return '<div class="section"><h3>Pragnienie i odżywianie</h3><div class="line"><span>Nawodnienie</span><b>'+Math.round(a.thirst??100)+'%</b></div>'+
 Object.entries({protein:'Białko',carbs:'Węglowodany',plants:'Rośliny'}).map(([k,n])=>'<div class="line"><span>'+n+'</span><b>'+Math.round(nut[k])+'%</b></div>').join('')+
 (a.stomachUntil>s.time?'<p class="muted">Dolegliwości po surowej wodzie: '+Math.ceil(a.stomachUntil-s.time)+' s</p>':'')+
 action('drink','clean_water','Wypij czystą wodę ('+(ledger.clean_water||0)+')',!ledger.clean_water||(a.thirst??100)>=100)+
 action('drink','raw_water','Wypij surową wodę ('+(ledger.raw_water||0)+')',!ledger.raw_water||(a.thirst??100)>=100)+
 action('drink','bucket','Wypij z wiadra ('+(a.bucket||0)+')',!a.bucket||(a.thirst??100)>=100)+
 '<h3>Posiłki i zapasy</h3>'+(meals.length?meals.map(k=>'<div class="line"><span>'+esc(G.RES[k])+' × '+ledger[k]+freshLabel(s,owner,k,ledger[k])+'</span>'+action('eat-item',k,'Zjedz')+'</div>').join(''):'<p class="muted">Przygotuj potrawę lub susz przy stole żywności.</p>')+
 (ledger.spoiled_food?action('discard-spoiled','spoiled_food','Wyrzuć odpady ('+ledger.spoiled_food+')'):'')+
 '<h3>Specjalizacja rzemieślnicza</h3><p class="muted">Po 3 partiach wybierz dziedzinę. Dobra jakość od 8, doskonała od 20 partii. Zmiana wymaga pustej kolejki.</p>'+
 Object.entries(R.DISCIPLINES).map(([k,n])=>'<div class="line"><span>'+esc(n)+' · '+(a.practice?.[k]||0)+' partii</span>'+action('specialize',k,a.specialty===k?'Aktywna':'Wybierz',a.specialty===k||(a.practice?.[k]||0)<3||R.orders(a).length>0)+'</div>').join('')+
 '<h3>Sprzedaż wyrobów</h3><p class="muted">Podejdź do kramu. Jakość zwiększa cenę.</p>'+goods.map(k=>{const info=R.productInfo(k),price=R.CRAFT_PRICES[info.kind]*(info.grade+1);return '<div class="line"><span>'+esc(G.RES[k])+' × '+ledger[k]+'</span>'+action('sell-crafted',k,'Sprzedaj za '+price,!G.nearMarket(s,a))+'</div>';}).join('')+'</div>';
}
