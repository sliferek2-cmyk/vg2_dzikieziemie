/** Adapt the game to an independent desktop window. */
function desktopControls(){
 const shell=window.desktopGame;
 api=(route,body)=>shell.api(route,body,token);

 const address=new URLSearchParams(location.search).get('address');
 const info=document.createElement('p');
 info.textContent='Kliknij świat, by przejąć mysz. Lewy Alt zwalnia kursor. W TPP przytrzymaj PPM, aby obrócić kamerę. Tab lub I otwiera plecak i uwalnia kursor. B otwiera budowę, J wyprawę. Esc zamyka panel. F11 przełącza pełny ekran. F10 wraca do menu.'+(address?' Adres gospodarza LAN · '+address:'');
 $('help').querySelector('p').prepend(info);
 if(address)$('joinError').textContent='Twój adres LAN · '+address;
 // Relative movement keeps both camera control and the TPP build cursor on this monitor.
 const cursor=document.createElement('div');
 cursor.id='gameCursor';cursor.hidden=true;cursor.setAttribute('aria-hidden','true');
 $('view').append(cursor);
 document.body.classList.add('desktopInput');
 let pending=false,retryAt=0,releasing=false;
 const playing=()=>!!view&&!!me()&&!Field.active()&&$('gamePanel').hidden&&$('joinModal').hidden&&$('help').hidden&&!processingTarget;
 function release(){
  if(document.pointerLockElement){releasing=true;document.exitPointerLock();}
  cursor.hidden=true;drag=mouse=hover=null;pressed.clear();
 }
 function position(x,y){
  mouse={x:G.clamp(x,0,canvas.clientWidth-1),y:G.clamp(y,0,canvas.clientHeight-1)};
  cursor.style.transform='translate('+mouse.x+'px,'+mouse.y+'px)';
 }
 function failed(){
  pending=false;retryAt=performance.now()+1500;
  notice('Nie udało się przejąć myszy. Przytrzymaj PPM, aby obracać kamerę. Kolejne kliknięcie po chwili ponowi próbę.',true);
 }
 function capture(){
  if(pending||performance.now()<retryAt||document.pointerLockElement||!playing())return;
  pending=true;canvas.focus();
  try{canvas.requestPointerLock()?.catch(failed);}catch{failed();}
 }
 // The player's entry click already provides the activation required for pointer lock.
 document.addEventListener('click',e=>{
  if(!e.isTrusted||!e.target.closest('#joinBtn,#closePanel,#cameraModes button'))return;
  if(playing()){position(canvas.clientWidth/2,canvas.clientHeight/2);capture();}
 });
 document.addEventListener('keydown',e=>{
  if(e.code==='F10'){e.preventDefault();if(!Field.active())Field.home();return;}
  if(e.code==='AltLeft'&&!e.repeat){release();retryAt=0;}
 },true);
 document.addEventListener('pointerdown',e=>{
  if(e.target!==canvas||!playing()||![0,2].includes(e.button))return;
  if(document.pointerLockElement===canvas){
   if(e.button===2)e.stopImmediatePropagation();
   return;
  }
  if(performance.now()<retryAt)return;
  const r=canvas.getBoundingClientRect();
  position(e.clientX-r.left,e.clientY-r.top);
  capture();
  // Third-person clicks already point at specific terrain. Only FPP reserves the entry click.
  if(view.cameraMode==='first'&&e.button===0)e.stopImmediatePropagation();
 },true);
 document.addEventListener('mousemove',e=>{
  if(document.pointerLockElement!==canvas||!playing())return;
  if(view.cameraMode==='first'||(e.buttons&2)){
   view.yaw+=e.movementX*.0026*Field.x();
   if(view.cameraMode==='first')view.firstPitch=G.clamp(view.firstPitch-e.movementY*.0026*Field.y(),-1.15,1.15);
   else view.pitch=G.clamp(view.pitch+e.movementY*.002*Field.y(),-.1,.75);
   heading=Math.PI-view.yaw;
  }else{
   position((mouse?.x??canvas.clientWidth/2)+e.movementX,(mouse?.y??canvas.clientHeight/2)+e.movementY);
  }
 },true);
 document.addEventListener('pointerlockerror',failed);
 document.addEventListener('pointerlockchange',()=>{
  pending=false;drag=null;
  const locked=document.pointerLockElement===canvas;
  document.body.classList.toggle('captured',locked);
  if(!locked){
   // Chromium consumes Escape before keydown when it releases a captured pointer.
   const escaped=!releasing&&document.hasFocus()&&playing();
   releasing=false;release();
   if(escaped&&(mode==='build'||mode==='demolish'))cancelBuilding();
   return;
  }
  releasing=false;
  retryAt=0;
  if(!playing()||!document.hasFocus()){release();return;}
  position(mouse?.x??canvas.clientWidth/2,mouse?.y??canvas.clientHeight/2);
  cursor.hidden=false;
  notice('Lewy Alt · zwolnij mysz     Tab · plecak     B · budowa');
 });
 window.addEventListener('resize',()=>{
  if(view)view.dirty=true;
  if(document.pointerLockElement===canvas)position(canvas.clientWidth/2,canvas.clientHeight/2);
  else mouse=hover=null;
 });
 window.addEventListener('blur',release);
 document.addEventListener('visibilitychange',()=>{if(document.hidden)release();});
}
desktopControls();
