'use strict';
const {app,BrowserWindow,Menu,ipcMain,dialog,session}=require('electron');
const path=require('node:path');
const {request,localIP,addresses}=require('./lan.cjs');
const {createServer}=require('../server.js');
const {createMods,partition,allowedModRequest}=require('./mods.cjs');
const {copyModStorage,clearModPartition}=require('./mod_storage.cjs');
let win,server,host,busy=false;
let updates,mods,modWindow=null,activeMod=null,modError='';
/** Close the in-memory simulation on host exit. */
function stopHost(){
 if(server){server.close();server.closeAllConnections();server=null;}
 host=null;
}
/** Start the same authoritative LAN server as the web distribution. */
async function startHost(){
 const instance=createServer().server;
 await new Promise((resolve,reject)=>{
  instance.once('error',reject);instance.listen(8080,'0.0.0.0',resolve);
 });
 server=instance;
}
/** Load local files only. Remote players exchange JSON, never executable pages. */
async function play(mode,ip,quality){
 if(modWindow||mods?.status().busy)return 'Zamknij okno MOD lub zakończ operację MOD przed rozpoczęciem stabilnej gry.';
 if(busy||!['solo','join','host'].includes(mode))return 'Wybierz tryb gry.';
 if(mode==='join'&&!localIP(ip))return 'Wpisz lokalny adres IPv4 gospodarza.';
 busy=true;
 try{
  if(mode==='host')await startHost();
  host=mode==='join'?ip:mode==='host'?'127.0.0.1':null;
  const query={};
  if(host)query.online='1';
  if(mode==='host')query.address=addresses().join('  ·  ');
  if(['lite','cpu','native','high'].includes(quality))query[quality]='1';
  await win.loadFile(path.join(__dirname,'game.html'),{query});
 }catch(e){
  stopHost();return e.code==='EADDRINUSE'?'Port 8080 jest zajęty. Zamknij drugi serwer.':'Nie udało się uruchomić gry.';
 }finally{busy=false;}
}
/** Confirm LAN shutdown before leaving the game. */
async function home(){
 if(server){
  const {response}=await dialog.showMessageBox(win,{message:'Zakończyć sesję LAN dla wszystkich graczy?',detail:'Świat LAN istnieje tylko podczas gry.',buttons:['Graj dalej','Zakończ sesję'],cancelId:0});
  if(!response)return;
 }
 await win.loadFile(path.join(__dirname,'menu.html'));stopHost();
}
/** Provide a small IPC interface to the top-level local window. */
function bind(name,handler){
 ipcMain.handle(name,(event,...args)=>{
  if(event.sender!==win.webContents||event.senderFrame!==win.webContents.mainFrame)throw Error('Nieprawidłowe okno.');
  return handler(...args);
 });
}
/** Open a pinned offline snapshot without the stable preload or shared Chromium storage. */
async function openMod(key,quality){
 if(modWindow||server||busy)throw Error('Najpierw zamknij bieżącą grę lub MOD.');
 const {meta,file}=mods.launch(key);
 const ses=session.fromPartition(partition(key));
 ses.setPermissionRequestHandler((wc,permission,callback)=>callback(false));
 ses.setPermissionCheckHandler(()=>false);
 ses.webRequest.onBeforeRequest((details,callback)=>callback({cancel:!allowedModRequest(details.url,file)}));
 const child=new BrowserWindow({parent:win,title:'MOD TESTOWY · '+meta.title,width:1360,height:860,minWidth:900,minHeight:620,
  backgroundColor:'#101916',webPreferences:{session:ses,sandbox:true,contextIsolation:true,nodeIntegration:false,webSecurity:true,allowRunningInsecureContent:false,backgroundThrottling:false}});
 modWindow=child;activeMod=key;
 child.webContents.setWindowOpenHandler(()=>({action:'deny'}));
 child.webContents.on('will-navigate',e=>e.preventDefault());
 child.webContents.on('page-title-updated',e=>e.preventDefault());
 child.on('closed',()=>{if(modWindow===child){modWindow=null;activeMod=null;}});
 const query={};if(['cpu','native','lite'].includes(quality))query[quality]='1';
 try{await child.loadFile(file,{query});}
 catch(e){if(!child.isDestroyed())child.destroy();throw e;}
}
/** Return the isolated mod manager state to the stable menu. */
function modStatus(error=''){
 return {...mods.status(),running:activeMod,...(error||modError?{message:error||modError}:{})};
}
/** Expose opt-in mod actions only while the stable launcher is on its own menu. */
async function modAction(action,key,quality){
 if(server||busy||!win.webContents.getURL().split('?')[0].endsWith('/desktop/menu.html'))return modStatus('Wróć do menu głównego.');
 try{
  if(['refresh','install','launch','remove','update'].includes(action))modError='';
  if(action==='refresh')await mods.refresh();
  if(action==='install'&&!modWindow)await mods.install(key);
  if(action==='launch')await openMod(key,quality);
  if(action==='update'&&!modWindow&&!mods.status().busy&&mods.status().items.some(m=>m.key===key&&m.updateKey)){
   const {response}=await dialog.showMessageBox(win,{message:'Zaktualizować MOD i skopiować zapis?',detail:'Nowa rewizja otrzyma kopię zapisu. Stara wersja i jej zapis pozostaną dostępne. Zapis stabilnej gry nie będzie zmieniany.',buttons:['Anuluj','Aktualizuj MOD'],cancelId:0,defaultId:0});
   if(response===1&&!modWindow&&!server&&!busy&&win.webContents.getURL().split('?')[0].endsWith('/desktop/menu.html'))await mods.update(key,copyModStorage,clearModPartition);
  }
  if(action==='remove'&&!modWindow&&!mods.status().busy&&mods.status().items.some(m=>m.key===key&&m.installed)){
   const {response}=await dialog.showMessageBox(win,{message:'Usunąć MOD i jego osobny zapis testowy?',detail:'Stabilna wersja gry i jej zapisy pozostaną bez zmian.',buttons:['Anuluj','Usuń MOD'],cancelId:0,defaultId:0});
   if(response===1&&!modWindow&&!server&&!busy)await mods.remove(key,clearModPartition);
  }
  return modStatus();
 }catch(e){console.error('MOD operation failed:',action,e);modError=e.message;return modStatus();}
}
// A single frameless native surface keeps the game, LAN host and WebGL context alive.
// The windowed profile adds a draggable title bar in the shared desktop UI.
const sizes=['auto','1280x720','1600x900','1920x1080','2560x1440','3840x2160'];
let display=null,previousMode='window',windowBounds;
function fitWindow(){
 const area=require('electron').screen.getDisplayMatching(win.getBounds()).workArea;
 const framed=display.mode==='window';
 win.setResizable(framed);
 if(!framed){win.setBounds(area);return;}
 const [w,h]=display.resolution==='auto'?[1440,868]:display.resolution.split('x').map(Number);
 const width=Math.min(w,area.width),height=Math.min(h+32,area.height);
 const bounds=windowBounds||{width,height,x:area.x+Math.floor((area.width-width)/2),y:area.y+Math.floor((area.height-height)/2)};
 bounds.width=Math.min(bounds.width,area.width);bounds.height=Math.min(bounds.height,area.height);
 bounds.x=Math.max(area.x,Math.min(bounds.x,area.x+area.width-bounds.width));
 bounds.y=Math.max(area.y,Math.min(bounds.y,area.y+area.height-bounds.height));
 win.setBounds(bounds);
}
function displayAction(action,mode,resolution){
 if(action==='minimize'){win.minimize();return;}
 if(action==='maximize'&&display?.mode==='window'){if(win.isMaximized())win.unmaximize();else win.maximize();return;}
 if(action==='init'&&display)return display;
 if(!['init','apply'].includes(action)||!['window','borderless','fullscreen'].includes(mode)||!sizes.includes(resolution))throw Error('Nieprawidłowy tryb ekranu.');
 if(display?.mode===mode&&display.resolution===resolution)return display;
 if(display?.mode==='window'){
  windowBounds=win.getNormalBounds();
  if(win.isMaximized())win.unmaximize();
 }
 if(display?.resolution!==resolution)windowBounds=null;
 if(mode==='fullscreen'&&display&&display.mode!=='fullscreen')previousMode=display.mode;
 display={mode,resolution};
 if(mode==='fullscreen'){win.setResizable(true);win.setFullScreen(true);}
 else if(win.isFullScreen())win.setFullScreen(false);
 else fitWindow();
 win.webContents.send('display-change',display);
 return display;
}
/** Create the application window and prevent web navigation. */
async function openGame(){
 Menu.setApplicationMenu(null);
 mods=createMods(path.join(app.getPath('userData'),'game-mods'));
 win=new BrowserWindow({title:'Dzikie Ziemie',frame:false,width:1440,height:900,minWidth:800,minHeight:540,backgroundColor:'#101916',
  webPreferences:{preload:path.join(__dirname,'preload.cjs'),contextIsolation:true,sandbox:true,nodeIntegration:false,backgroundThrottling:false}});
 bind('display',displayAction);
 win.on('leave-full-screen',()=>{
  if(!display)return;
  if(display.mode==='fullscreen')display={...display,mode:previousMode};
  fitWindow();win.webContents.send('display-change',display);
 });
 win.webContents.setWindowOpenHandler(()=>({action:'deny'}));
 win.webContents.on('will-navigate',e=>e.preventDefault());
 win.webContents.on('page-title-updated',e=>e.preventDefault());
 win.webContents.on('before-input-event',(event,key)=>{
  if(key.type==='keyDown'&&key.key==='F11'&&!key.isAutoRepeat){
   event.preventDefault();
   if(display)displayAction('apply',display.mode==='fullscreen'?previousMode:'fullscreen',display.resolution);
  }
 });
 bind('play',play);bind('menu',home);bind('quit',()=>app.quit());
 bind('game-api',async(...args)=>{
  const address=host;
  try{return await request(address,...args);}
  catch(error){
   // A final state poll can still be in flight while leaving the session.
   if(!host||address!==host||win.isDestroyed())return null;
   throw error;
  }
 });
 const reports=require('./reports.cjs');
 bind('report',data=>reports.report(app.getPath('documents'),data,updates.status().version));
 bind('reports',async()=>require('electron').shell.openPath(await reports.directory(app.getPath('documents'))));
 bind('addresses',addresses);
 bind('mods',modAction);
 bind('updates',async(action,value)=>{
  if(server||busy||modWindow||mods?.status().busy||!win.webContents.getURL().split('?')[0].endsWith('/desktop/menu.html'))return updates.status();
  if(action==='ready'){updates.ready();return updates.status();}
  if(action==='check')return updates.check(true);
  if(action==='auto')return updates.automatic(value);
  if(action==='back')return updates.rollback();
  if(action==='restart'&&updates.status().pending){app.relaunch();app.quit();}
  return updates.status();
 });
 await home();
}
/** Start the selected game version. Only a working menu commits the boot. */
module.exports=function launch(service){
 updates=service;
 app.whenReady().then(async()=>{
  await openGame();

  updates.check();
 }).catch(error=>{
  dialog.showErrorBox('Dzikie Ziemie','Błąd uruchamiania. Otwórz grę ponownie. '+error.message);
  app.quit();
 });
};
app.on('will-quit',stopHost);
app.on('window-all-closed',()=>app.quit());
