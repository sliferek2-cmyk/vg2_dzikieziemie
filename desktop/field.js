/* Shared by the launcher and the embedded game, including isolated offline worlds. */
const Field=(()=>{
 'use strict';
 const id=name=>document.getElementById(name),game=!!id('game'),shell=window.desktopGame;
 const profile='dz-field-v1',pending='dz-open-save';
 const defaults={windowMode:'window',resolution:'auto',interval:12,camera:'first',map:true,tips:true,blur:false,quality:'auto',light:100,fps:0,contrast:100,
  volume:60,effects:70,wind:25,mute:false,sensitivity:100,invert:false};
 const names={w:'Naprzód',s:'Wstecz',a:'W lewo',d:'W prawo',q:'Kucanie',c:'Kamera',r:'Obrót',f:'Interakcja',e:'Użyj stanowiska',i:'Plecak',b:'Budowa',j:'Wyprawa',o:'Osada',u:'Uprawa',k:'Postać',l:'Leśnictwo'};
 const tabs={save:'Zapisy gry',general:'Ogólne',video:'Grafika',audio:'Dźwięk',keys:'Sterowanie',bug:'Zgłoś błąd'};
 const byMode={survival:'dzikie-ziemie-expedition',admin:'dzikie-ziemie-admin-test-v1'};
 let cfg={...defaults},keys={},dialog,pane,msg,page,waiting,ctx,master,wind,kind='survival',lastDraw=-Infinity;
 let draft={category:'Rozgrywka',description:'',steps:''};
 /** Resolve a physical key once, even after swapping two bindings. */
 function key(e){
  const k=e.key.toLowerCase();
  return Object.keys(names).find(a=>(keys[a]||a)===k)||(Object.hasOwn(names,k)?'':k);
 }
 /** Menu and game use the same persistent profile. */
 function apply(write=true){
  if(write)try{localStorage.setItem(profile,JSON.stringify({cfg,keys}));}catch{msg.textContent='Brak miejsca na ustawienia.';}
  if(game){
   document.body.classList.toggle('noMap',!cfg.map);
   document.body.classList.toggle('noTips',!cfg.tips);
   id('game').style.filter='brightness('+cfg.light+'%) contrast('+cfg.contrast+'%)';
  }else id('quality').value=cfg.quality;
  if(ctx){
   master.gain.setTargetAtTime(cfg.mute?0:cfg.volume/100,ctx.currentTime,.03);
   wind.gain.setTargetAtTime(cfg.wind*.002,ctx.currentTime,.05);
  }
 }
 /** Start a low-pass wind bed on a user gesture, without external assets. */
 function unlock(){
  if(!window.AudioContext)return;
  if(ctx){if(ctx.state==='suspended')ctx.resume();return;}
  ctx=new AudioContext();master=ctx.createGain();master.connect(ctx.destination);
  wind=ctx.createGain();wind.connect(master);wind.gain.value=0;
  const noise=ctx.createBuffer(1,ctx.sampleRate*5,ctx.sampleRate),samples=noise.getChannelData(0);
  for(let i=0;i<samples.length;i++)samples[i]=2*Math.random()-1;
  const src=ctx.createBufferSource(),filter=ctx.createBiquadFilter();
  filter.frequency.value=460;src.buffer=noise;src.loop=true;
  src.connect(filter).connect(wind);src.start();master.gain.value=cfg.mute?0:cfg.volume/100;wind.gain.value=cfg.wind*.002;
 }
 /** Short, softly decaying interaction sound. */
 function cue(hz=440){
  unlock();if(!ctx||cfg.mute||!cfg.effects)return;
  const note=ctx.createOscillator(),level=ctx.createGain(),t=ctx.currentTime;
  note.frequency.setValueAtTime(hz,t);note.frequency.exponentialRampToValueAtTime(hz*.58,t+.12);
  level.gain.value=cfg.effects*.0015;level.gain.exponentialRampToValueAtTime(.0001,t+.16);
  note.connect(level).connect(master);note.start();note.stop(t+.17);
 }
 /** Create a labeled control without interpolating player data into markup. */
 function el(tag,parent,label,action){
  const node=document.createElement(tag);if(label!=null)node.textContent=label;
  if(action)node.onclick=action;parent.append(node);return node;
 }
 /** Range, toggle or select with instant preview. */
 function option(label,name,values,suffix='%'){
  const row=el('label',pane,label),input=el(values&&!Array.isArray(values)?'select':'input',row);
  input.id='pref-'+name;
  if(!values){input.type='checkbox';input.checked=cfg[name];}
  else if(Array.isArray(values)){input.type='range';[input.min,input.max]=values;input.value=cfg[name];}
  else{
   for(const [v,title] of Object.entries(values))el('option',input,title).value=v;
   input.value=cfg[name];
  }
  const out=Array.isArray(values)?el('output',row,input.value+suffix):null;
  input.oninput=()=>{
   if(['quality','windowMode','resolution'].includes(name))return;
   cfg[name]=!values?input.checked:typeof defaults[name]==='number'?Number(input.value):input.value;
   if(out)out.textContent=input.value+suffix;
   apply();if(name==='camera'&&game)setCamera(cfg.camera);
  };
 }
 /** In-place confirmation keeps native shortcuts and modal focus predictable. */
 function confirmAction(question,action){
  pane.replaceChildren();el('p',pane,question);
  el('button',pane,'Anuluj',()=>open(page)).focus();
  el('button',pane,'Potwierdź',action).className='gold';
 }
 /** Read a slot without overwriting an invalid save. */
 function readSlot(mode,n){
  const raw=localStorage.getItem(byMode[mode]+(n?'.'+n:''));
  if(!raw)return null;
  const s=JSON.parse(raw);
  if(!s?.players?.local?.tools||!s.cells||!s.stock||(mode==='admin')!==(s.adminSandbox===true))throw Error('Nieprawidłowy zapis.');
  return s;
 }
 /** Validate and upgrade before replacing the current world. */
 function restore(mode,n){
  const saved=readSlot(mode,n);
  if(!saved)throw Error('Brak zapisu.');
  const next=mode==='admin'?G.resumeAdminWorld(saved):G.upgradeWorld(saved);
  if(!next||G.admin(next,next.players.local)!==(mode==='admin'))throw Error('Nieprawidłowy świat.');
  state=next;localMode=mode;joined=true;hover=null;mouse=null;rot=0;lastSave=performance.now();
  setPanel(false);beginQuest();view.dirty=true;refresh(true);setCamera(cfg.camera);
  if(dialog.open)dialog.close();
  $('joinModal').hidden=true;canvas.focus();notice('Wczytano świat.');
 }
 /** Hand off only the slot reference to the game page. */
 async function load(n){
  try{
   if(game)return restore(kind,n);
   sessionStorage.setItem(pending,JSON.stringify([kind,n]));
   const error=await shell.play('solo','',cfg.quality);
   if(error){sessionStorage.removeItem(pending);msg.textContent=error;}
  }catch{msg.textContent='Nie udało się wczytać zapisu.';}
 }
 /** Reserve an empty manual slot before starting a new solo world. */
 function newGame(){
  if(game&&(online||localMode!=='survival'))return;
  try{
   const previous=game?JSON.stringify(G.snapshot(state)):localStorage.getItem(byMode.survival);
   const slot=previous?[1,2,3].find(n=>localStorage.getItem(byMode.survival+'.'+n)===null):0;
   if(slot===undefined){msg.textContent='Zwolnij jedno miejsce na kopię obecnego świata.';return;}
   confirmAction('Rozpocząć nową grę z losowym rozmieszczeniem zasobów i zwierząt?'+(slot?' Obecny świat trafi do miejsca 0'+slot+'.':''),async()=>{
    try{
     if(slot){
      const key=byMode.survival+'.'+slot;
      if(localStorage.getItem(key)!==null)throw Error();
      localStorage.setItem(key,previous);
     }
     if(game)return generate();
     sessionStorage.setItem(pending,'new');
     const error=await shell.play('solo','',cfg.quality);
     if(error){sessionStorage.removeItem(pending);msg.textContent=error;}
    }catch{sessionStorage.removeItem(pending);msg.textContent='Nie można rozpocząć gry. Sprawdź wolne miejsce.';}
   });
  }catch{msg.textContent='Brak dostępu do zapisów.';}
 }
 function generate(){
  const seed=crypto.getRandomValues(new Uint32Array(1))[0]||1;
  const next=G.newExpedition(seed);
  G.join(next,'local','Wędrowiec');
  localStorage.setItem(byMode.survival,JSON.stringify(G.snapshot(next)));
  if(processingTarget)closeProcessing();
  state=next;localMode='survival';joined=true;hover=mouse=gridTarget=null;rot=0;
  setPanel(false);beginQuest();view.dirty=true;setCamera(cfg.camera);refresh(true);
  dialog.close();openCreator();
 }
 /** Render the current world and three independent snapshots. */
 function slots(){
  if(game&&online){el('p',pane,'Świat LAN działa w pamięci gospodarza do zakończenia sesji. Zapisy lokalne są dostępne w grze solo.');return;}
  if(game)kind=localMode;
  else{
   const modes=el('article',pane);
   for(const m of Object.keys(byMode))el('button',modes,m==='admin'?'Admin/Test':'Survival',()=>{kind=m;open('save');}).disabled=kind===m;
  }
  for(let n=0;n<=3;n++){
   const row=el('article',pane),info=el('span',row),storageKey=byMode[kind]+(n?'.'+n:'');
   el('strong',info,n?'Zapis 0'+n:'Bieżący świat');
   let saved,bad=false;
   try{saved=readSlot(kind,n);}catch{bad=true;}
   el('small',info,bad?'Uszkodzony zapis':saved?saved.players.local.name+(saved.seed?" · świat "+saved.seed:"")+' · '+(saved.savedAt?new Date(saved.savedAt).toLocaleString('pl-PL'):'starszy zapis'):'Puste miejsce');
   if(saved)el('button',row,'Wczytaj',()=>game?confirmAction('Wczytać ten świat? Niezapisane zmiany zostaną utracone.',()=>load(n)):load(n));
   if(n&&game){
    /** Persist a separate snapshot without changing the automatic save. */
    const write=()=>{
     try{
      if((state.adminSandbox===true&&G.admin(state,me()))!==(kind==='admin'))throw Error();
      localStorage.setItem(storageKey,JSON.stringify(G.snapshot(state)));
      open('save');msg.textContent='Zapisano świat w miejscu 0'+n+'.';
     }catch{msg.textContent='Zapis nieudany. Sprawdź wolne miejsce.';}
    };
    el('button',row,saved||bad?'Nadpisz':'Zapisz',()=>saved||bad?confirmAction('Zastąpić zapis 0'+n+'?',write):write());
   }
   if(n&&(saved||bad))el('button',row,'Usuń',()=>confirmAction('Usunąć zapis 0'+n+'?',()=>{localStorage.removeItem(storageKey);open('save');}));
  }
  if(kind==='survival')el('button',pane,'Nowa gra',newGame).className='gold';
  el('p',pane,'Bieżący świat obejmuje szybki zapis i autozapis. Miejsca 01–03 zmieniasz ręcznie.');
 }
 /** Local-only feedback form. Keep the draft on failure. */
 function bug(){
  el('p',pane,shell?'Raport pozostaje na komputerze w folderze Dokumenty / Dzikie Ziemie / raport błędów.':'W tej wersji możesz pobrać raport jako plik tekstowy.');
  const select=el('select',el('label',pane,'Kategoria'));
  for(const name of ['Rozgrywka','Interfejs','Grafika','Dźwięk','Sterowanie','Zapis','LAN','Inne'])el('option',select,name);
  select.value=draft.category;select.onchange=()=>draft.category=select.value;
  for(const [field,label,max] of [['description','Co się stało?',4000],['steps','Jak odtworzyć problem? (opcjonalnie)',2000]]){
   const t=el('textarea',el('label',pane,label));t.maxLength=max;t.value=draft[field];t.oninput=()=>draft[field]=t.value;
  }
  const send=el('button',pane,'Zapisz raport',async()=>{
   if(!draft.description.trim()){msg.textContent='Dodaj opis problemu.';return;}
   send.disabled=true;
   try{
    if(shell){
     const file=await shell.report(draft);
     if(page!=='bug')return;
     msg.textContent='Zapisano · '+file;
    }
    else{
     const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([Object.values(draft).join('\n\n')],{type:'text/plain'}));
     a.download='raport-'+Date.now()+'.txt';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),5000);
    }
    draft={category:'Rozgrywka',description:'',steps:''};pane.replaceChildren();bug();
   }catch{msg.textContent='Nie zapisano raportu. Sprawdź dostęp do folderu Dokumenty.';send.disabled=false;}
  });send.className='gold';
  if(shell)el('button',pane,'Otwórz folder',async()=>{
   try{if(await shell.reports())throw Error();}catch{msg.textContent='Nie można otworzyć folderu.';}
  });
 }
 /** Build the selected category. */
 function settings(){
  if(page==='general'){
   option('Autozapis solo','interval',{0:'Wyłączony',12:'Co 12 s',30:'Co 30 s',60:'Co minutę',300:'Co 5 minut'});
   option('Kamera początkowa','camera',{first:'Pierwsza osoba',third:'Trzecia osoba',front:'Od przodu'});
   option('Minimapa','map');option('Podpowiedzi celu','tips');option('Pauza solo po utracie fokusu','blur');
   el('p',pane,'Przy wyjściu gra zapisuje bieżący świat solo także przy wyłączonym autozapisie.');
  }
  if(page==='video'){
   if(shell?.display){
    option('Tryb okna','windowMode',{window:'Okno z obramowaniem',borderless:'Okno bez obramowania',fullscreen:'Pełny ekran'});
    option('Rozdzielczość','resolution',{auto:'Automatyczna','1280x720':'1280 × 720','1600x900':'1600 × 900','1920x1080':'1920 × 1080','2560x1440':'2560 × 1440','3840x2160':'3840 × 2160'});
   }
   option('Tryb renderowania','quality',{auto:'Głusza · Auto',high:'Głusza · Wysoka',lite:'Głusza · Lekka',native:'Klasyczna · WebGL',cpu:'Klasyczna · CPU'});
   el('p',pane,game?'Aktywny renderer · '+view.backend:'Wysoka poprawia ostrość i cienie. Lekka ogranicza obciążenie GPU.');
   option('Jasność','light',[60,150]);option('Kontrast','contrast',[65,145]);
   option('Limit klatek','fps',{0:'Bez limitu',30:'30 FPS',60:'60 FPS',90:'90 FPS',120:'120 FPS'});
   if(shell?.display)el('p',pane,'F11 przełącza pełny ekran. Obraz zachowuje proporcje okna. Tryby Lekka i CPU ograniczają rozdzielczość dla płynności.');
   const button=el('button',pane,'Zastosuj zmiany',async()=>{
    const quality=id('pref-quality').value;
    const windowMode=id('pref-windowMode')?.value,resolution=id('pref-resolution')?.value;
    button.disabled=true;
    try{
     if(game&&quality!==cfg.quality)await changeRenderer(quality);
     cfg.quality=quality;
     if(shell?.display)syncDisplay(await shell.display('apply',windowMode,resolution));
     apply();
     if(game){dialog.close();notice('Zastosowano · '+view.backend);}
     else msg.textContent='Zapisano ustawienia grafiki.';
    }catch(err){msg.textContent=err.message;}
    finally{button.disabled=false;}
   });
   button.className='gold';button.id='applyVideo';
  }
  if(page==='audio'){
   option('Wycisz wszystko','mute');option('Głośność główna','volume',[0,100]);
   option('Wiatr','wind',[0,100]);option('Efekty i przyciski','effects',[0,100]);
   el('button',pane,'Odtwórz próbkę',()=>cue(740));
  }
  if(page==='keys'){
   option('Czułość myszy','sensitivity',[20,220]);option('Odwróć oś Y','invert');
   el('p',pane,'Wybierz czynność i naciśnij literę A–Z. Zajęte klawisze zamienią się miejscami. Esc anuluje.');
   for(const [a,title] of Object.entries(names)){
    const row=el('article',pane);el('span',row,title);
    el('button',row,(keys[a]||a).toUpperCase(),()=>{waiting=a;msg.textContent=title+' · naciśnij literę';});
   }
   el('p',pane,'Spacja · skok     Tab · plecak     1–6 · narzędzia     0 · wolna ręka     PPM · kamera     LPM · akcja');
  }
  el('button',pane,'Przywróć wszystkie ustawienia',()=>confirmAction('Przywrócić ustawienia domyślne i klawisze?',()=>{
   cfg={...defaults};keys={};apply();if(game)setCamera(cfg.camera);open(page);
  }));
 }
 /** Preserve solo progress before leaving. */
 function home(){
  if(game&&!online&&joined&&!save(true)){open('save');msg.textContent='Nie udało się zapisać świata. Pozostań w grze lub usuń zbędny zapis.';return;}
  shell.home();
 }
 /** Local testing changes the clock without skipping simulation ticks. */
 function adminPanel(){
  if(online)return;
  const active=G.admin(state,me());
  if(localMode==='survival'){
   el('p',pane,'Testujesz na obecnej postaci. Budowle i zmiany świata zostają. Po wyłączeniu admina lub wczytaniu zapisu wróci Twój zwykły plecak i zestaw narzędzi.');
   el('button',pane,active?'Wyłącz admina':'Włącz admina',()=>{
    if(!G.toggleAdmin(state,!active)){msg.textContent='Admin wymaga wyprawy solo.';return;}
    setPanel(false);beginQuest();refresh(true);open('admin');
   }).id='toggleAdmin';
  }
  if(!active)return;
  const test=G.climate(state);
  const time=el('input',el('label',pane,'Godzina'));
  time.type='time';time.id='adminClock';time.value=G.clock(state);
  const speed=el('select',el('label',pane,'Tempo doby'));
  for(const n of [0,1,10,60,600,3600])el('option',speed,n?n+'×':'Zatrzymaj').value=n;
  speed.value=test.speed;speed.id='adminSpeed';
  const season=el('select',el('label',pane,'Pora roku'));
  season.id='adminSeason';
  for(const entry of G.Climate.SEASONS)el('option',season,entry.name).value=entry.id;
  season.value=G.climateProfile(state).season;
  const weather=el('select',el('label',pane,'Pogoda'));
  el('option',weather,'Zmienna').value='auto';
  for(const [k,v] of Object.entries(G.WEATHER))el('option',weather,v.name).value=k;
  weather.value=test.weather;weather.id='adminWeather';
  weather.onchange=()=>{if(weather.value==='snow')season.value='winter';};
  el('small',pane,'Śnieg pada w lesie. W dżungli zmienia się w deszcz, na pustyni w wiatr.');
  el('button',pane,'Zastosuj czas i pogodę',()=>{
   const [h,m]=time.value.split(':').map(Number);
   if(!G.setClimate(state,h*60+m,Number(speed.value),weather.value,season.value)){msg.textContent='Sprawdź godzinę.';return;}
   view.dirty=true;view.lastShadow=-Infinity;refresh(true);dialog.close();
   notice(G.clock(state)+' · '+G.environment(state,me().x,me().y).name);
  }).className='gold';
 }
 /** Open a modal over gameplay or the forest launcher. */
 function open(next='general'){
  waiting=null;page=next;
  if(game){pressed.clear();drag=null;if(document.pointerLockElement)document.exitPointerLock();}
  if(!dialog.open)dialog.showModal();
  if(game&&!online)dialog.querySelector('nav small').textContent=G.admin(state,me())?'PAUZA · ADMIN/TEST':'PAUZA · SURVIVAL';
  dialog.querySelector('h2').textContent=tabs[page];pane.replaceChildren();msg.textContent='';
  for(const b of dialog.querySelectorAll('[data-page]'))b.setAttribute('aria-current',String(b.dataset.page===page));
  if(page==='admin'&&game)adminPanel();else if(page==='save')slots();else if(page==='bug')bug();else settings();
  pane.scrollTop=0;dialog.querySelector('[aria-current=true]').focus();
 }
 /** Scope keyboard capture to the dialog and preserve existing panel dismissal. */
 function shortcut(e){
  if(game&&!dialog.open&&e.key==='Escape'&&!processingTarget&&id('joinModal').hidden&&id('help').hidden&&
     (mode==='build'||mode==='demolish')){
   e.preventDefault();e.stopImmediatePropagation();cancelBuilding();return;
  }
  if(dialog.open){
   e.stopImmediatePropagation();
   if(waiting){
    e.preventDefault();
    const letter=e.key.toLowerCase();
    if(e.key==='Escape'){waiting=null;msg.textContent='';return;}
    if(!/^[a-z]$/.test(letter)||e.ctrlKey||e.altKey||e.metaKey)return;
    const existing=key(e);
    if(names[existing])keys[existing]=keys[waiting]||waiting;
    keys[waiting]=letter;apply();waiting=null;msg.textContent='Zapisano przypisanie.';
    for(const [i,a] of Object.keys(names).entries())pane.querySelectorAll('article button')[i].textContent=(keys[a]||a).toUpperCase();
   }else if(e.key==='Escape'){e.preventDefault();dialog.close();}
  }else if(game&&e.key==='Escape'&&!e.repeat&&id('joinModal').hidden&&id('gamePanel').hidden&&id('help').hidden&&!processingTarget){
   e.preventDefault();e.stopImmediatePropagation();open();
  }
 }
 function syncDisplay({mode,resolution}){
  cfg.windowMode=mode;cfg.resolution=resolution;
  document.body.classList.toggle('framed',mode==='window');
  if(id('pref-windowMode'))id('pref-windowMode').value=mode;
  if(id('pref-resolution'))id('pref-resolution').value=resolution;
  if(game){if(document.pointerLockElement)document.exitPointerLock();view.dirty=true;}
  apply();
 }
 function displayBar(){
  const bar=el('div',document.body);bar.id='windowBar';
  el('span',bar,'DZIKIE ZIEMIE');
  for(const [text,title,action] of [['−','Minimalizuj','minimize'],['□','Maksymalizuj lub przywróć','maximize'],['×','Zamknij','close']]){
   const b=el('button',bar,text,()=>{if(action==='close'){
    if(game&&!online&&joined&&!save(true))return;
    shell.quit();
   }else shell.display(action);});
   b.title=title;b.setAttribute('aria-label',title);
  }
  shell.onDisplay(syncDisplay);
  shell.display('init',cfg.windowMode,cfg.resolution).then(syncDisplay).catch(()=>shell.display('init','window','auto').then(syncDisplay));
 }
 // Limit the drawing buffer independently of DOM input coordinates and the HUD.
 function scale(w,h,automatic){
  if(cfg.resolution==='auto')return automatic;
  const [x,y]=cfg.resolution.split('x').map(Number);
  return x&&y?Math.min(x/w,y/h):automatic;
 }
 /** Set up the modal once, before the first frame. */
 function init(){
  try{
   const saved=JSON.parse(localStorage.getItem(profile));
   if(saved){cfg={...defaults,...saved.cfg};keys=saved.keys||{};}
  }catch{}
  if(game){
   cfg.quality=requestedQuality();
   if(!online)tabs.admin='Admin';
  }
  dialog=el('dialog',document.body);dialog.id='field';dialog.setAttribute('aria-labelledby','field-title');
  const nav=el('nav',dialog);el('small',nav,game?(online?'LAN · ŚWIAT AKTYWNY':'GRA WSTRZYMANA'):'DZIKIE ZIEMIE');
  for(const [k,title] of Object.entries(tabs))el('button',nav,title,()=>open(k)).dataset.page=k;
  el('button',nav,game?'Wznów grę':'Wróć',()=>dialog.close()).className='gold';
  if(game&&shell)el('button',nav,'Menu główne',home);
  const box=el('section',dialog);el('h2',box).id='field-title';
  pane=el('section',box);msg=el('p',box);msg.setAttribute('role','status');
  dialog.onclose=()=>{waiting=null;if(game){lastFrame=0;canvas.focus();}};
  document.addEventListener('keydown',shortcut,true);
  document.addEventListener('pointerdown',()=>{
   if(!ctx)unlock();
  },true);
  document.addEventListener('click',e=>{if(e.target.closest('button'))cue();},true);
  if(game){
   id('pauseBtn').onclick=()=>open('save');
   window.addEventListener('blur',()=>{if(cfg.blur&&!online&&!dialog.open&&id('joinModal').hidden)open();});
   if(!online&&shell){
    const request=sessionStorage.getItem(pending);sessionStorage.removeItem(pending);
    if(request)try{if(request==='new')generate();else restore(...JSON.parse(request));}catch{notice('Nie udało się przywrócić zapisu.',true);}
   }
   setCamera(cfg.camera);
  }else id('quality').onchange=()=>{cfg.quality=id('quality').value;apply();};
  if(shell?.display)displayBar();
  apply(false);
 }
 /** Throttle rendering without changing the simulation tick. */
 function draw(now){
  if(cfg.fps&&now-lastDraw<1000/cfg.fps-.7)return false;
  lastDraw=now;return true;
 }
 return {init,open,scale,binding:key=>(keys[key]||key).toUpperCase(),newGame,home,key,draw,cue,active:()=>!!dialog?.open,interval:()=>cfg.interval*1000||Infinity,
  x:()=>cfg.sensitivity/100,y:()=>cfg.sensitivity/100*(cfg.invert?-1:1)};
})();
