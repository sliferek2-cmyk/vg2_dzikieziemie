/* Regression tests for opt-in, isolated test snapshots. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {pathToFileURL}=require('node:url');
const {SOURCE,validateEntry,modKey,modDirectory,partition,validateCatalog,digest,download,allowedModRequest,readInstalled,installed,createMods}=require('./desktop/mods.cjs');
const bytes=Buffer.from('<!doctype html><title>Test</title>');
const meta={id:'production-test',title:'Test production',description:'Pinned fixture',commit:'a'.repeat(40),sha256:digest(bytes)};
const index={schema:1,mods:[meta]};
/** Prepare an isolated repository transport, mod directory and stable-save sentinel. */
function fixture(t){
 const temp=fs.mkdtempSync(path.join(os.tmpdir(),'dz-mod-test-'));
 t.after(()=>fs.rmSync(temp,{recursive:true,force:true}));
 const root=path.join(temp,'mods'),save=path.join(temp,'stable-save.json');
 fs.writeFileSync(save,'stable');
 const calls=[];
 const get=async(name,limit)=>{
  calls.push([name,limit]);
  if(name==='main/desktop/mods.json')return Buffer.from(JSON.stringify(index));
  assert.equal(name,meta.commit+'/Dzikie_Ziemie_Native.html');
  return bytes;
 };
 return {root,save,calls,get,key:modKey(meta),manager:createMods(root,get)};
}
test('validate pinned snapshot identity, paths, index, partition and exact SHA-256',()=>{
 assert.deepEqual(validateEntry(meta),meta);
 assert.equal(digest('abc'),'ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad');
 const key=modKey(meta);
 assert.equal(key,meta.id+'--'+meta.commit);
 assert.equal(modDirectory('/tmp/mods',key),path.join('/tmp/mods',key));
 assert.equal(partition(key),'persist:dz-mod-'+key);
 for(const id of ['../foo','a/b','a\\b','https://foo','A','',null])assert.throws(()=>validateEntry({...meta,id}));
 for(const m of [{...meta,commit:'main'},{...meta,sha256:'bad'},{...meta,title:' '},{...meta,description:'x'.repeat(501)}])assert.throws(()=>validateEntry(m));
 for(const key of ['../stable','/tmp/foo','x--main',null]){assert.throws(()=>modDirectory('.',key));assert.throws(()=>partition(key));}
 assert.deepEqual(validateCatalog(index),[meta]);
 for(const x of [{schema:2,mods:[meta]},{schema:1,mods:[meta,meta]},{schema:1,mods:Array(65).fill(meta)}])assert.throws(()=>validateCatalog(x));
});
test('catalog download uses the trusted repository and enforces byte limits and pinned paths',async()=>{
 const get=async(url,options)=>{
  assert.equal(url,SOURCE+'main/desktop/mods.json');assert.equal(options.redirect,'error');
  return new Response('123');
 };
 assert.equal((await download('main/desktop/mods.json',3,get)).toString(),'123');
 await assert.rejects(download('main/desktop/mods.json',2,get));
 for(const relative of ['https://other.invalid/a','main/game.html','../server.js','main/Dzikie_Ziemie_Native.html'])await assert.rejects(download(relative,10,get));
 await assert.rejects(download(meta.commit+'/Dzikie_Ziemie_Native.html',10,async()=>new Response(null,{status:404})));
 assert.equal((await download(meta.commit+'/Dzikie_Ziemie_Native.html',100,async url=>{
  assert.equal(url,SOURCE+meta.commit+'/Dzikie_Ziemie_Native.html');return new Response(bytes);
 })).toString(),bytes.toString());
});
test('mod session may load only its own local HTML and embedded resources',()=>{
 const file=path.resolve('example-mod.html'),url=pathToFileURL(file).href;
 assert.ok(allowedModRequest(url+'?cpu=1#test',file));
 assert.ok(allowedModRequest('data:image/png;base64,abc',file));
 assert.ok(allowedModRequest('blob:null/abc',file));
 for(const bad of ['https://example.com','http://127.0.0.1:8080/api/state',pathToFileURL(path.resolve('other.html')).href,'not a url','javascript:alert(1)'])assert.equal(allowedModRequest(bad,file),false);
});
test('real catalog is valid and does not enter the stable update manifest',()=>{
 const mods=validateCatalog(require('./desktop/mods.json'));
 assert.ok(mods.length);
 assert.ok(mods.some(m=>m.id==='production-pr16'));
 const stable=require('./desktop/update.json');
 assert.ok(stable.files['desktop/mods.cjs']);
 assert.equal(Object.hasOwn(stable.files,'desktop/mods.json'),false);
});
test('E2E: explicit download, offline relaunch, local verification and isolated removal',async t=>{
 const f=fixture(t),m=f.manager;
 assert.deepEqual(m.status().items,[]);assert.deepEqual(f.calls,[]);
 assert.equal((await m.install(f.key)).items.length,0);
 assert.equal((await m.refresh()).items[0].installed,false);
 assert.equal(f.calls.length,1); // Refreshing is not installing.
 assert.throws(()=>m.launch(f.key));
 const state=await m.install(f.key);
 assert.equal(state.items[0].installed,true);
 assert.equal(state.items[0].key,f.key);
 const local=m.launch(f.key);
 assert.deepEqual(local.meta,meta);assert.equal(fs.readFileSync(local.file).toString(),bytes.toString());
 assert.deepEqual(readInstalled(f.root,f.key,true),local);
 assert.equal(installed(f.root).length,1);
 const offline=createMods(f.root,async()=>{throw Error('offline');});
 assert.equal((await offline.refresh()).items[0].installed,true);
 assert.equal(offline.launch(f.key).file,local.file);
 const calls=[];
 await offline.remove(f.key,async name=>calls.push(name));
 assert.deepEqual(calls,[partition(f.key)]);
 assert.equal(fs.existsSync(path.dirname(local.file)),false);
 assert.equal(fs.readFileSync(f.save,'utf8'),'stable');
 assert.equal(offline.status().items.length,0);
});
test('bad download and tampering are rejected; unsuccessful deletion preserves the files',async t=>{
 const f=fixture(t);
 const bad=createMods(f.root,async(name,limit)=>name.includes('mods.json')?f.get(name,limit):Buffer.from('bad'));
 await bad.refresh();assert.equal((await bad.install(f.key)).items[0].installed,false);
 assert.deepEqual(fs.readdirSync(f.root),[]);
 await f.manager.refresh();await f.manager.install(f.key);
 const local=f.manager.launch(f.key);
 fs.appendFileSync(local.file,'bad');assert.throws(()=>f.manager.launch(f.key),/Uszkodzony/);
 await f.manager.remove(f.key,async()=>{throw Error('cannot clear profile');});
 assert.ok(fs.existsSync(local.file));
 fs.writeFileSync(path.join(path.dirname(local.file),'mod.json'),'{');
 assert.ok(f.manager.status().items[0].broken);
 await f.manager.remove(f.key,async()=>{});
 assert.equal(f.manager.status().items[0].installed,false);
});
test('busy operations cannot overlap; interrupted staging is cleaned without deleting other files',async t=>{
 const f=fixture(t);
 fs.mkdirSync(path.join(f.root,'stage-abcdef'));fs.writeFileSync(path.join(f.root,'keep.txt'),'keep');
 let resolve;
 const manager=createMods(f.root,async()=>new Promise(r=>{resolve=r;}));
 assert.deepEqual(fs.readdirSync(f.root),['keep.txt']);
 const pending=manager.refresh();assert.ok(manager.status().busy);
 assert.ok((await manager.refresh()).busy);assert.ok((await manager.install(f.key)).busy);
 assert.throws(()=>manager.launch(f.key));assert.ok((await manager.remove(f.key,async()=>{})).busy);
 resolve(Buffer.from(JSON.stringify(index)));await pending;
 assert.equal(manager.status().busy,false);
});
