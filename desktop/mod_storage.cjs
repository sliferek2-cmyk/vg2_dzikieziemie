/* Transfer localStorage only between two isolated, validated MOD revisions. */
'use strict';
const {partition,allowedModRequest,modKey,compatibleUpdate}=require('./mods.cjs');
const MAX_SAVE_BYTES=16*1024*1024,MAX_ENTRIES=1024;
/** Clear a validated MOD partition, never the default or stable browser profile. */
async function clearModPartition(name){
 if(typeof name!=='string'||!/^persist:dz-mod-[a-z0-9][a-z0-9-]{0,47}--[a-f0-9]{40}$/.test(name))throw Error('Nieprawidłowa partycja MOD.');
 const {session}=require('electron'),ses=session.fromPartition(name);await ses.clearStorageData();await ses.clearCache();
}
/** Limit the transferred storage and reject malformed key/value pairs. */
function validateStorage(items){
 if(!Array.isArray(items)||items.length>MAX_ENTRIES)throw Error('Za duży zapis MOD.');
 const keys=new Set();let size=0;
 for(const entry of items){
  if(!Array.isArray(entry)||entry.length!==2||entry.some(x=>typeof x!=='string')||keys.has(entry[0]))throw Error('Nieprawidłowy zapis MOD.');
  keys.add(entry[0]);size+=Buffer.byteLength(entry[0],'utf8')+Buffer.byteLength(entry[1],'utf8');
  if(size>MAX_SAVE_BYTES)throw Error('Za duży zapis MOD.');
 }
 return items;
}
/** Open an exact local snapshot with scripting disabled; use Chromium's storage protocol, not game code. */
async function withStorage(snapshot,operation){
 const {BrowserWindow,session}=require('electron'),ses=session.fromPartition(partition(snapshot.key));
 ses.setPermissionRequestHandler((wc,p,cb)=>cb(false));ses.setPermissionCheckHandler(()=>false);
 ses.webRequest.onBeforeRequest((details,cb)=>cb({cancel:!allowedModRequest(details.url,snapshot.file)}));
 const win=new BrowserWindow({show:false,webPreferences:{session:ses,sandbox:true,contextIsolation:true,nodeIntegration:false,javascript:false,webSecurity:true,backgroundThrottling:false}});
 const wc=win.webContents,debug=wc.debugger;
 wc.setWindowOpenHandler(()=>({action:'deny'}));wc.on('will-navigate',e=>e.preventDefault());
 try{
  await win.loadFile(snapshot.file);
  debug.attach('1.3');
  const {frameTree}=await debug.sendCommand('Page.getFrameTree');
  const {storageKey}=await debug.sendCommand('Storage.getStorageKeyForFrame',{frameId:frameTree.frame.id});
  const storageId={storageKey,isLocalStorage:true};
  await debug.sendCommand('DOMStorage.enable');
  return await operation(debug,storageId,ses);
 }finally{if(debug.isAttached())debug.detach();if(!win.isDestroyed())win.destroy();}
}
/** Canonical comparison independent of Chromium's key enumeration order. */
function sameStorage(a,b){
 const map=new Map(b);return a.length===b.length&&a.every(([key,value])=>map.get(key)===value);
}
/** Verify lineage, read the old save without running either snapshot, copy into an empty partition and verify. */
async function copyModStorage(source,destination){
 if(source.key!==modKey(source.meta)||destination.key!==modKey(destination.meta)||
    source.key===destination.key||!compatibleUpdate(source.meta,destination.meta))throw Error('Niezgodne partycje MOD.');
 const items=await withStorage(source,async(debug,storageId,ses)=>{
  ses.flushStorageData();const {entries}=await debug.sendCommand('DOMStorage.getDOMStorageItems',{storageId});
  return validateStorage(entries);
 });
 await clearModPartition(partition(destination.key));
 await withStorage(destination,async(debug,storageId,ses)=>{
  for(const [key,value] of items)await debug.sendCommand('DOMStorage.setDOMStorageItem',{storageId,key,value});
  const {entries}=await debug.sendCommand('DOMStorage.getDOMStorageItems',{storageId});
  if(!sameStorage(items,validateStorage(entries)))throw Error('Nie udało się zweryfikować kopii zapisu.');
  ses.flushStorageData();
 });
}
module.exports={clearModPartition,validateStorage,sameStorage,withStorage,copyModStorage};
