/** Adapt the game to an independent desktop window. */
function desktopControls(){
 const shell=window.desktopGame;
 api=(route,body)=>shell.api(route,body,token);

 const address=new URLSearchParams(location.search).get('address');
 const info=document.createElement('p');
 info.textContent='Kliknij świat, by przejąć mysz. Tab lub I otwiera plecak i uwalnia kursor. B otwiera budowę, J wyprawę. Esc zamyka panel. F11 przełącza pełny ekran. F10 wraca do menu.'+(address?' Adres gospodarza LAN · '+address:'');
 $('help').querySelector('p').prepend(info);
 if(address)$('joinError').textContent='Twój adres LAN · '+address;
 /** Release the cursor before touching the side panel or leaving play. */
 function release(){
  if(document.pointerLockElement)document.exitPointerLock();
  drag=null;pressed.clear();
 }

 document.addEventListener('keydown',e=>{
  if(e.code==='F10'){e.preventDefault();if(!Field.active())Field.home();return;}
 },true);
 document.addEventListener('pointerdown',e=>{
  if(document.pointerLockElement===canvas&&e.button===2){e.stopImmediatePropagation();return;}
  if(!$('gamePanel').hidden||e.target!==canvas||view.cameraMode!=='first'||e.button!==0||document.pointerLockElement)return;
  e.stopImmediatePropagation();canvas.focus();
  canvas.requestPointerLock()?.catch(()=>notice('Mysz niedostępna. Użyj prawego przycisku.',true));
 },true);
 document.addEventListener('mousemove',e=>{
  if(document.pointerLockElement!==canvas)return;
  view.yaw+=e.movementX*.0026*Field.x();
  view.firstPitch=G.clamp(view.firstPitch-e.movementY*.0026*Field.y(),-1.15,1.15);
  heading=Math.PI-view.yaw;view.dirty=true;
 },true);
 document.addEventListener('pointerlockchange',()=>{
  drag=null;
  if(document.pointerLockElement)notice('Tab · plecak     B · budowa     J · wyprawa');
 });
 document.addEventListener('keyup',e=>{if(Field.key(e)==='c'&&view.cameraMode!=='first')release();});
 window.addEventListener('blur',release);
}
desktopControls();
