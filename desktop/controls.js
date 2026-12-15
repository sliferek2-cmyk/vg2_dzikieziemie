/** Adapt the game to an independent desktop window. */
function desktopControls(){
 const shell=window.desktopGame;
 api=(route,body)=>shell.api(route,body,token);
 const back=document.createElement('button');
 back.textContent='Menu · F10';
 $('helpBtn').after(back);
 const address=new URLSearchParams(location.search).get('address');
 const info=document.createElement('p');
 info.textContent='Kliknij świat, by przejąć mysz. Tab uwalnia kursor. B otwiera budowę, I plecak, J wyprawę. F11 przełącza pełny ekran. F10 wraca do menu.'+(address?' Adres gospodarza LAN · '+address:'');
 $('help').querySelector('p').prepend(info);
 if(address)$('joinError').textContent='Twój adres LAN · '+address;
 /** Release the cursor before touching the side panel or leaving play. */
 function release(){
  if(document.pointerLockElement)document.exitPointerLock();
  drag=null;pressed.clear();
 }
 back.onclick=()=>{release();if(joined&&!online)save(true);shell.home();};
 document.addEventListener('keydown',e=>{
  if(e.code==='F10'){e.preventDefault();back.click();return;}
  if(!$('joinModal').hidden||!$('help').hidden||!$('processingModal').hidden||['INPUT','SELECT'].includes(e.target.tagName))return;
  const tabId=({KeyB:'build',KeyI:'storage',KeyJ:'quest'})[e.code];
  if(e.code==='Tab'||tabId){
   e.preventDefault();release();
   if(tabId)document.querySelector('[data-tab="'+tabId+'"]')?.click();
  }
 },true);
 document.addEventListener('pointerdown',e=>{
  if(document.pointerLockElement===canvas&&e.button===2){e.stopImmediatePropagation();return;}
  if(e.target!==canvas||view.cameraMode!=='first'||e.button!==0||document.pointerLockElement)return;
  e.stopImmediatePropagation();canvas.focus();
  canvas.requestPointerLock()?.catch(()=>notice('Mysz niedostępna. Użyj prawego przycisku.',true));
 },true);
 document.addEventListener('mousemove',e=>{
  if(document.pointerLockElement!==canvas)return;
  view.yaw+=e.movementX*.0026;
  view.firstPitch=G.clamp(view.firstPitch-e.movementY*.0026,-1.15,1.15);
  heading=Math.PI-view.yaw;view.dirty=true;
 },true);
 document.addEventListener('pointerlockchange',()=>{
  drag=null;
  if(document.pointerLockElement)notice('Tab · kursor     B · budowa     I · plecak     J · wyprawa');
 });
 document.addEventListener('keyup',e=>{if(e.code==='KeyC'&&view.cameraMode!=='first')release();});
 window.addEventListener('blur',release);
}
desktopControls();
