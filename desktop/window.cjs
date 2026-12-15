'use strict';
const {app,BrowserWindow,Menu,ipcMain,dialog}=require('electron');
const path=require('node:path');
const {request,localIP,addresses}=require('./lan.cjs');
const {createServer}=require('../server.js');
let win,server,host,busy=false;
let updates;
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
 if(busy||!['solo','join','host'].includes(mode))return 'Wybierz tryb gry.';
 if(mode==='join'&&!localIP(ip))return 'Wpisz lokalny adres IPv4 gospodarza.';
 busy=true;
 try{
  if(mode==='host')await startHost();
  host=mode==='join'?ip:mode==='host'?'127.0.0.1':null;
  const query={};
  if(host)query.online='1';
  if(mode==='host')query.address=addresses().join('  ·  ');
  if(['lite','cpu','native'].includes(quality))query[quality]='1';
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
/** Create the application window and prevent web navigation. */
async function openGame(){
 Menu.setApplicationMenu(null);
 win=new BrowserWindow({title:'Dzikie Ziemie',width:1440,height:900,minWidth:1000,minHeight:680,backgroundColor:'#101916',
  webPreferences:{preload:path.join(__dirname,'preload.cjs'),contextIsolation:true,sandbox:true,nodeIntegration:false,backgroundThrottling:false}});
 win.webContents.setWindowOpenHandler(()=>({action:'deny'}));
 win.webContents.on('will-navigate',e=>e.preventDefault());
 win.webContents.on('page-title-updated',e=>e.preventDefault());
 win.webContents.on('before-input-event',(event,key)=>{
  if(key.type==='keyDown'&&key.key==='F11'&&!key.isAutoRepeat){
   event.preventDefault();win.setFullScreen(!win.isFullScreen());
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
 bind('addresses',addresses);
 bind('updates',async(action,value)=>{
  if(server||busy||!win.webContents.getURL().split('?')[0].endsWith('/desktop/menu.html'))return updates.status();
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
