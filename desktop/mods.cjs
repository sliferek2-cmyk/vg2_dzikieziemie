/* Opt-in, pinned, offline test snapshots. Stable releases and saves are never modified. */
'use strict';
const fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto');
const {fileURLToPath}=require('node:url');
const SOURCE='https://raw.githubusercontent.com/sliferek2-cmyk/vg2_dzikieziemie/';
const ID=/^[a-z0-9][a-z0-9-]{0,47}$/;
const COMMIT=/^[a-f0-9]{40}$/;
const SHA=/^[a-f0-9]{64}$/;
const KEY=/^[a-z0-9][a-z0-9-]{0,47}--[a-f0-9]{40}$/;
const MAX_HTML=32*1024*1024;
/** Reject untrusted paths, unpinned revisions and oversized display text. */
function validateEntry(m){
 if(!m||typeof m!=='object'||!ID.test(m.id)||!COMMIT.test(m.commit)||!SHA.test(m.sha256)||
    typeof m.title!=='string'||!m.title.trim()||m.title.length>100||
    typeof m.description!=='string'||m.description.length>500||
    typeof m.id!=='string'||typeof m.commit!=='string'||typeof m.sha256!=='string')throw Error('Niepoprawny opis modu.');
 const result={id:m.id,title:m.title,description:m.description,commit:m.commit,sha256:m.sha256};
 for(const flag of ['testOnly','promotable'])if(Object.hasOwn(m,flag)){if(typeof m[flag]!=='boolean')throw Error('Niepoprawna flaga MOD.');result[flag]=m[flag];}
 if(Object.hasOwn(m,'revision')){
  if(!Number.isSafeInteger(m.revision)||m.revision<1||m.revision>999999)throw Error('Niepoprawna rewizja MOD.');
  result.revision=m.revision;
 }
 if(Object.hasOwn(m,'updatesFrom')){
  if(!Array.isArray(m.updatesFrom)||!m.updatesFrom.length||m.updatesFrom.length>32||
     !m.updatesFrom.every(x=>typeof x==='string'&&COMMIT.test(x)&&x!==m.commit)||
     new Set(m.updatesFrom).size!==m.updatesFrom.length||!(m.revision>1))throw Error('Niepoprawni poprzednicy MOD.');
  result.updatesFrom=[...m.updatesFrom];
 }
 return result;
}
/** Derive an immutable local identity without accepting any filesystem path from a renderer. */
function modKey(m){m=validateEntry(m);return m.id+'--'+m.commit;}
/** Resolve only the validated child of the mod root. */
function modDirectory(root,key){
 if(typeof key!=='string'||!KEY.test(key))throw Error('Nieznany mod.');
 return path.join(root,key);
}
/** Keep each snapshot's Chromium storage in its own persistent partition. */
function partition(key){modDirectory('.',key);return 'persist:dz-mod-'+key;}
/** Validate the bounded owner-curated index; duplicate revisions are rejected. */
function validateCatalog(data){
 if(data?.schema!==1||!Array.isArray(data.mods)||data.mods.length>64)throw Error('Niepoprawny katalog modów.');
 const mods=data.mods.map(validateEntry);
 if(new Set(mods.map(modKey)).size!==mods.length)throw Error('Powtórzony mod.');
 for(const m of mods){
  if(m.revision&&mods.some(x=>x!==m&&x.id===m.id&&x.revision===m.revision))throw Error('Powtórzony numer rewizji MOD.');
  for(const commit of m.updatesFrom||[]){
   const prev=mods.find(x=>x.id===m.id&&x.commit===commit);
   if(prev&&!compatibleUpdate(prev,m))throw Error('Niezgodne następstwo MOD.');
  }
 }
 return mods;
}
/** A successor must explicitly promise compatibility, increase its revision and keep test restrictions. */
function compatibleUpdate(previous,next){
 return previous.id===next.id&&previous.commit!==next.commit&&
  (next.revision||1)>(previous.revision||1)&&next.updatesFrom?.includes(previous.commit)===true&&
  (!(previous.testOnly===true||previous.promotable===false)||(next.testOnly===true&&next.promotable===false));
}
/** Select the highest eligible explicit successor; never infer ordering from SHA or array position. */
function findUpdate(previous,catalog,localKeys){
 const listed=catalog.find(m=>m.id===previous.id&&m.commit===previous.commit);
 const source={...listed,...previous,testOnly:listed?.testOnly===true||previous.testOnly===true,
  promotable:listed?.promotable===false||previous.promotable===false?false:previous.promotable};
 const candidates=catalog.filter(m=>compatibleUpdate(source,m)).sort((a,b)=>b.revision-a.revision);
 const next=candidates[0];return next&&!localKeys.has(modKey(next))?next:null;
}
/** Hash the exact downloaded bytes. */
function digest(bytes){return crypto.createHash('sha256').update(bytes).digest('hex');}
/** Fetch only an approved catalog or a pinned standalone HTML, never a renderer-supplied URL. */
async function download(relative,limit,fetcher=fetch){
 if(relative!=='main/desktop/mods.json'&&!/^[a-f0-9]{40}\/Dzikie_Ziemie_Native\.html$/.test(relative))throw Error('Niedozwolony adres modu.');
 const r=await fetcher(SOURCE+relative,{signal:AbortSignal.timeout(45000),redirect:'error',cache:'no-store'});
 if(!r.ok||!r.body)throw Error('GitHub · HTTP '+r.status);
 const chunks=[];let size=0;
 for await(const chunk of r.body){size+=chunk.length;if(size>limit)throw Error('Za duży plik modu.');chunks.push(chunk);}
 return Buffer.concat(chunks);
}
/** Restrict the isolated test window to its own HTML and embedded resources. */
function allowedModRequest(url,file){
 try{
  const target=new URL(url);
  if(target.protocol==='data:'||target.protocol==='blob:')return true;
  if(target.protocol!=='file:')return false;
  target.search='';target.hash='';
  return path.resolve(fileURLToPath(target))===path.resolve(file);
 }catch{return false;}
}
/** Read only valid local metadata from a real, non-symlink mod directory. */
function readInstalled(root,key,verify=false){
 const dir=modDirectory(root,key);
 if(fs.existsSync(path.join(dir,'pending-update')))throw Error('Przerwana aktualizacja MOD — usuń nieukończoną wersję.');
 if(!fs.lstatSync(dir).isDirectory())throw Error('Nieprawidłowy katalog modu.');
 const meta=validateEntry(JSON.parse(fs.readFileSync(path.join(dir,'mod.json'),'utf8')));
 if(modKey(meta)!==key)throw Error('Niezgodny identyfikator modu.');
 const file=path.join(dir,'game.html');
 if(!fs.lstatSync(file).isFile())throw Error('Nieprawidłowy plik modu.');
 if(verify&&digest(fs.readFileSync(file))!==meta.sha256)throw Error('Uszkodzony mod. Usuń go i pobierz ponownie.');
 return {meta,key,file};
}
/** Enumerate locally installed snapshots independently of network availability. */
function installed(root){
 const result=[];
 for(const entry of fs.readdirSync(root,{withFileTypes:true})){
  if(!entry.isDirectory()||!KEY.test(entry.name))continue;
  try{result.push({...readInstalled(root,entry.name).meta,key:entry.name,installed:true});}
  catch{result.push({key:entry.name,title:entry.name.split('--')[0],description:'Uszkodzona instalacja — usuń i pobierz ponownie.',commit:entry.name.slice(-40),installed:true,broken:true});}
 }
 return result;
}
/** Create a serial, atomic manager; the stable updater and browser profile are not dependencies. */
function createMods(root,get=download){
 fs.mkdirSync(root,{recursive:true});
 // Clean only incomplete directories created by this manager after an interrupted download.
 for(const entry of fs.readdirSync(root,{withFileTypes:true}))if(entry.isDirectory()&&/^stage-[a-zA-Z0-9]{6}$/.test(entry.name))fs.rmSync(path.join(root,entry.name),{recursive:true,force:true});
 let catalog=[],busy=false,message='';
 /** Combine cached remote entries with installed snapshots, including retired revisions. */
 function status(){
  const entries=new Map(catalog.map(m=>[modKey(m),{...m,key:modKey(m),installed:false}]));
  const local=installed(root),keys=new Set(local.map(m=>m.key));
  for(const m of local)entries.set(m.key,{...entries.get(m.key),...m});
  for(const m of local){
   if(m.broken)continue;
   const next=findUpdate(m,catalog,keys);
   if(next){const target=entries.get(modKey(next));Object.assign(entries.get(m.key),{updateKey:target.key,updateRevision:next.revision,updateTitle:next.title});target.updateAvailableFrom=m.key;}
  }
  return {items:[...entries.values()],busy,message};
 }
 /** Refresh only on explicit request; retain installed entries when offline. */
 async function refresh(){
  if(busy)return status();
  busy=true;message='Sprawdzam katalog MOD…';
  try{catalog=validateCatalog(JSON.parse(await get('main/desktop/mods.json',65536)));message='Katalog MOD jest aktualny.';}
  catch{message='Katalog niedostępny. Zainstalowane mody działają offline.';}
  finally{busy=false;}
  return status();
 }
 /** Download and verify immutable bytes, then publish a prepared directory without overwriting an installed revision. */
 async function prepareSnapshot(m,pending=false){
  const key=modKey(m),final=modDirectory(root,key);
  if(fs.existsSync(final))throw Error('Wersja już zainstalowana.');
  const bytes=await get(m.commit+'/Dzikie_Ziemie_Native.html',MAX_HTML);
  if(!Buffer.isBuffer(bytes)||bytes.length>MAX_HTML||digest(bytes)!==m.sha256)throw Error('Niezgodna suma SHA-256.');
  const stage=fs.mkdtempSync(path.join(root,'stage-'));
  try{
   fs.writeFileSync(path.join(stage,'game.html'),bytes);
   fs.writeFileSync(path.join(stage,'mod.json'),JSON.stringify(m));
   if(pending)fs.writeFileSync(path.join(stage,'pending-update'),'1');
   if(fs.existsSync(final))throw Error('Wersja już zainstalowana.');
   fs.renameSync(stage,final);
   return {meta:m,key,file:path.join(final,'game.html')};
  }finally{if(fs.existsSync(stage))fs.rmSync(stage,{recursive:true,force:true});}
 }
 /** Stage, hash and atomically install one catalogued snapshot on user request. */
 async function install(key){
  if(busy)return status();
  const m=catalog.find(e=>modKey(e)===key);
  if(!m){message='Najpierw odśwież katalog MOD.';return status();}
  const final=modDirectory(root,key);
  if(fs.existsSync(final)){message='Mod już jest zainstalowany. Uszkodzoną kopię najpierw usuń.';return status();}
  busy=true;message='Pobieram MOD…';
  try{await prepareSnapshot(m);message='MOD zainstalowany. Możesz go uruchomić offline.';}
  catch{message='Nie udało się pobrać lub zweryfikować modu.';}
  finally{busy=false;}
  return status();
 }
 /** Update a closed MOD into a new revision and copy only its separate save.
  * The pending marker prevents execution after interruption. Never mutate the source revision.
  */
 async function update(key,copy,clear){
  if(busy)return status();
  if(typeof copy!=='function'||typeof clear!=='function')return status();
  busy=true;message='Sprawdzam aktualizację MOD…';let destination;
  try{
   const source=readInstalled(root,key,true);
   const fresh=validateCatalog(JSON.parse(await get('main/desktop/mods.json',65536)));
   catalog=fresh;
   const next=findUpdate(source.meta,fresh,new Set(installed(root).map(m=>m.key)));
   if(!next)throw Error('Brak zgodnej, niezainstalowanej aktualizacji.');
   message='Pobieram nową rewizję i kopiuję zapis…';
   destination=await prepareSnapshot(next,true);
   await copy(source,destination);
   fs.unlinkSync(path.join(modDirectory(root,destination.key),'pending-update'));
   message='MOD zaktualizowany. Poprzednia wersja i zapis pozostają dostępne.';
  }catch{
   message='Aktualizacja nieudana. Dotychczasowy MOD i jego zapis pozostają bez zmian.';
   if(destination){
    try{await clear(partition(destination.key));fs.rmSync(modDirectory(root,destination.key),{recursive:true,force:true});}
    catch{message+=' Usuń nieukończoną nową rewizję przed ponowną próbą.';}
   }
  }finally{busy=false;}
  return status();
 }
 /** Recheck a local snapshot immediately before executing it. */
 function launch(key){
  if(busy)throw Error('Poczekaj na zakończenie operacji MOD.');
  return readInstalled(root,key,true);
 }
 /** Clear only the selected snapshot's storage, then delete its own files. */
 async function remove(key,clear){
  if(busy)return status();
  const dir=modDirectory(root,key);
  if(!fs.existsSync(dir)||!fs.lstatSync(dir).isDirectory()||typeof clear!=='function')return status();
  busy=true;
  try{await clear(partition(key));fs.rmSync(dir,{recursive:true,force:true});message='Usunięto MOD i jego testowy zapis.';}
  catch{message='Nie udało się usunąć modu. Spróbuj ponownie.';}
  finally{busy=false;}
  return status();
 }
 return {status,refresh,install,update,launch,remove};
}
module.exports={SOURCE,validateEntry,modKey,modDirectory,partition,validateCatalog,compatibleUpdate,findUpdate,digest,download,allowedModRequest,readInstalled,installed,createMods};
