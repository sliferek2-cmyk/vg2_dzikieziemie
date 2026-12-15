'use strict';
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const SOURCE='https://raw.githubusercontent.com/sliferek2-cmyk/vg2_dzikieziemie/main/';
const HASH=/^[0-9a-f]{64}$/;
const REQUIRED=['Dzikie_Ziemie_Native.html','server.js','engine.js','desktop/window.cjs','desktop/preload.cjs','desktop/menu.js','desktop/menu.html','desktop/controls.js','vendor/maps.js'];
/** Identify file content independently of filesystem timestamps. */
function digest(bytes){return crypto.createHash('sha256').update(bytes).digest('hex');}
/** The desktop overlay is applied exactly as in pack.py. */
function gamePage(html,controls){
 const parts=html.toString().split('boot();');
 if(parts.length!==2)throw Error('Nieobsługiwany format gry.');
 return (parts[0]+controls.toString()+'\nboot();'+parts[1]).replaceAll('PPM obraca kamerę','Tab uwalnia mysz');
}
/** Only game resources are allowed, never arbitrary paths or launcher replacements. */
function validate(data){
 const invalid=()=>{throw Error('Niepoprawny opis aktualizacji.');};
 if(data?.schema!==1||!/^\d{1,5}\.\d{1,5}\.\d{1,5}$/.test(data.version)||!HASH.test(data.game))invalid();
 const files=data.files;
 if(!files||typeof files!=='object'||Array.isArray(files)||Object.keys(files).length>256)invalid();
 const seen=new Set();
 for(const [file,hash] of Object.entries(files)){
  if(!/^(?:(?:desktop|vendor)\/)?[a-zA-Z0-9_-]{1,90}\.(?:js|cjs|css|html)$/.test(file)||
    /^(?:.*\/)?(?:con|aux|nul|prn|com\d|lpt\d)\./i.test(file)||
    /^desktop\/(?:main\.cjs|updates\.cjs|game\.html)$/i.test(file)||
    seen.has(file.toLowerCase())||typeof hash!=='string'||!HASH.test(hash))invalid();
  seen.add(file.toLowerCase());
 }
 if(REQUIRED.some(n=>!Object.hasOwn(files,n)))invalid();
 return data;
}
/** Fetch a bounded resource from the fixed repository over HTTPS. */
async function download(name,limit,fetcher=fetch){
 const r=await fetcher(SOURCE+name,{signal:AbortSignal.timeout(name==='desktop/update.json'?8000:45000),redirect:'error',cache:'no-store'});
 if(r.status===404&&name==='desktop/update.json')return null;
 if(!r.ok)throw Error('GitHub · HTTP '+r.status);
 const chunks=[];let size=0;
 for await(const part of r.body){
  size+=part.length;
  if(size>limit)throw Error('Za duży plik aktualizacji.');
  chunks.push(part);
 }
 return Buffer.concat(chunks);
}
/** Compare three numeric version fields, allowing revisions under the same game version. */
function older(next,current){
 const a=next.split('.').map(Number),b=current.split('.').map(Number);
 return (a[0]-b[0]||a[1]-b[1]||a[2]-b[2])<0;
}
/** Read and optionally authenticate a complete local release before boot. */
function readRelease(dir,id){
 const meta=validate(JSON.parse(fs.readFileSync(path.join(dir,'desktop/update.json'))));
 const key=digest(JSON.stringify(meta));
 if(id){
  if(key!==id)throw Error('Nieznana wersja.');
  for(const [n,h] of Object.entries({...meta.files,'desktop/game.html':meta.game})){
   if(digest(fs.readFileSync(path.join(dir,n)))!==h)throw Error('Uszkodzony plik '+n);
  }
 }
 return {meta,key,dir};
}
/** Keep activation and rollback decisions atomic across crashes and power loss. */
function writeState(root,state){
 const file=path.join(root,'state.json');
 fs.writeFileSync(file+'.new',JSON.stringify(state),{flush:true});
 fs.renameSync(file+'.new',file);
}
/** Prepare one complete revision; reuse unchanged files from the active release. */
async function prepare(root,current,meta,get){
 const key=digest(JSON.stringify(meta)),final=path.join(root,key);
 if(fs.existsSync(final)){
  try{return readRelease(final,key);}
  catch{fs.rmSync(final,{recursive:true,force:true});}
 }
 const stage=fs.mkdtempSync(path.join(root,'stage-'));
 try{
  let budget=96*1024*1024;
  for(const [name,hash] of Object.entries(meta.files)){
   let bytes;
   if(current.meta.files[name]===hash){
    try{bytes=fs.readFileSync(path.join(current.dir,name));}catch{/* Download a missing local file. */}
   }
   if(!bytes||digest(bytes)!==hash)bytes=await get(name,Math.min(budget,32*1024*1024));
   if(!bytes||digest(bytes)!==hash||(budget-=bytes.length)<0)throw Error('Błąd weryfikacji '+name);
   const target=path.join(stage,name);
   fs.mkdirSync(path.dirname(target),{recursive:true});fs.writeFileSync(target,bytes);
  }
  const read=n=>fs.readFileSync(path.join(stage,n));
  const html=gamePage(read('Dzikie_Ziemie_Native.html'),read('desktop/controls.js'));
  fs.writeFileSync(path.join(stage,'desktop/game.html'),html);
  fs.writeFileSync(path.join(stage,'desktop/update.json'),JSON.stringify(meta));
  readRelease(stage,key);
  fs.renameSync(stage,final);
  return {meta,key,dir:final};
 }finally{if(fs.existsSync(stage))fs.rmSync(stage,{recursive:true,force:true});}
}
/** Manage two bootable versions, a pending revision and an offline fallback. */
function updater(base,root,get=download){
 const packaged=readRelease(base);
 fs.mkdirSync(root,{recursive:true});
 let state={active:packaged.key,auto:true};
 try{
  const saved=JSON.parse(fs.readFileSync(path.join(root,'state.json')));
  if(saved.base===packaged.key)state=saved;
 }catch{/* First launch or a damaged pointer uses the bundled game. */}
 state.base=packaged.key;
 const save=()=>writeState(root,state);
 const resolve=id=>{
  if(id===packaged.key)return packaged;
  if(typeof id!=='string'||!HASH.test(id))throw Error('Nieznana wersja.');
  return readRelease(path.join(root,id),id);
 };
 let issue='',running=false,trial=false;
 if(state.trial){
  issue='Przywrócono wersję sprzed nieudanego startu.';
  state.active=state.previous||packaged.key;
  state.auto=false;delete state.previous;delete state.trial;delete state.pending;
 }
 if(state.pending){
  state.previous=state.active;state.active=state.pending;
  delete state.pending;state.trial=true;trial=true;
 }
 let current;
 try{current=resolve(state.active);}
 catch{
  try{current=resolve(state.previous);}catch{current=packaged;}
  state={base:packaged.key,active:current.key,auto:false};
  issue='Przywrócono działającą wersję po błędzie plików.';trial=false;
 }
 save();
 // Only remove obsolete revisions owned by the updater, never player data.
 for(const entry of fs.readdirSync(root)){
  if((HASH.test(entry)||/^stage-[a-zA-Z0-9]{6}$/.test(entry))&&![state.active,state.previous].includes(entry)){
   try{fs.rmSync(path.join(root,entry),{recursive:true,force:true});}catch{/* Retry at the next launch. */}
  }
 }
 /** Show only display data to the sandboxed renderer. */
 function status(){return {version:current.meta.version,revision:current.key.slice(0,8),auto:state.auto,pending:!!state.pending,back:!!state.previous,busy:running,message:issue};}
 /** A completed menu load confirms the trial boot. */
 function ready(){if(trial){delete state.trial;save();trial=false;issue='Uruchomiono aktualizację.';}}
 /** Automatic checks can be disabled. A manual check always stages the latest approved build. */
 async function check(manual=false){
  if(trial||running||state.pending||(!manual&&!state.auto))return status();
  running=true;issue='Sprawdzam GitHub…';
  try{
   const bytes=await get('desktop/update.json',65536);
   if(bytes===null){issue='Brak wydania na main. Możesz grać offline.';}
   else{
    const meta=validate(JSON.parse(bytes));
    if(older(meta.version,current.meta.version))issue='Masz nowszą wersję.';
    else if(digest(JSON.stringify(meta))===current.key)issue='Gra jest aktualna.';
    else{
     issue='Pobieram zmienione pliki…';
     const next=await prepare(root,current,meta,get);
     state.pending=next.key;save();
     issue='Wersja '+meta.version+' gotowa. Uruchom grę ponownie.';
    }
   }
  }catch{issue='Nie udało się pobrać lub zweryfikować aktualizacji. Możesz grać dalej.';}
  finally{running=false;}
  return status();
 }
 /** Queue a user-requested rollback and pause auto updates to avoid a loop. */
 function rollback(){
  if(!running&&state.previous&&!state.pending){
   resolve(state.previous);state.pending=state.previous;state.auto=false;save();
   issue='Poprzednia wersja gotowa do uruchomienia.';
  }
  return status();
 }
 /** Persist the player's automatic download preference. */
 function automatic(value){
  if(!running&&typeof value==='boolean'){state.auto=value;save();}
  return status();
 }
 return {dir:current.dir,status,check,ready,rollback,automatic};
}
module.exports={updater,digest,gamePage,validate,download,older,readRelease,prepare,writeState};
