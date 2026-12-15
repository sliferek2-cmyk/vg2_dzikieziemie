/* Revision-aware updates with separate save partitions and failure-safe publication. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {validateEntry,validateCatalog,compatibleUpdate,findUpdate,modKey,partition,digest,createMods}=require('./desktop/mods.cjs');
const {validateStorage,sameStorage,clearModPartition,copyModStorage}=require('./desktop/mod_storage.cjs');
const oldBytes=Buffer.from('<html>old</html>'),newBytes=Buffer.from('<html>new</html>');
const old={id:'weather-test',title:'Weather',description:'Original',commit:'a'.repeat(40),sha256:digest(oldBytes),testOnly:true,promotable:false};
const next={...old,commit:'b'.repeat(40),sha256:digest(newBytes),revision:2,updatesFrom:[old.commit]};
/** Set up an isolated filesystem and simulated save partitions with no stable data access. */
function fixture(t){
 const root=fs.mkdtempSync(path.join(os.tmpdir(),'dz-mod-update-'));t.after(()=>fs.rmSync(root,{recursive:true,force:true}));
 const saves=new Map([['stable','stable-save']]),remote={mods:[old],bad:false,offline:false,calls:[]};
 const manager=createMods(root,async name=>{
  remote.calls.push(name);if(remote.offline)throw Error('offline');
  if(name==='main/desktop/mods.json')return Buffer.from(JSON.stringify({schema:1,mods:remote.mods}));
  if(name===old.commit+'/Dzikie_Ziemie_Native.html')return oldBytes;
  if(name===next.commit+'/Dzikie_Ziemie_Native.html')return remote.bad?Buffer.from('bad'):newBytes;
  throw Error('unexpected download');
 });
 return {root,saves,remote,manager,oldKey:modKey(old),nextKey:modKey(next),
  copy:async(a,b)=>{assert.equal(a.key,modKey(old));assert.equal(b.key,modKey(next));saves.set(partition(b.key),saves.get(partition(a.key)));},
  clear:async p=>{assert.notEqual(p,'stable');saves.delete(p);}
 };
}
/** Install the old revision then offer a compatible successor without automatically installing it. */
async function ready(f){
 await f.manager.refresh();await f.manager.install(f.oldKey);f.saves.set(partition(f.oldKey),'world-v1');
 f.remote.mods=[next];await f.manager.refresh();
}
test('validate explicit revision metadata and preserve existing restrictions',()=>{
 assert.deepEqual(validateEntry(old),old);assert.deepEqual(validateEntry(next),next);
 assert.ok(compatibleUpdate(old,next));
 for(const bad of [{...next,revision:1},{...next,revision:2.5},{...next,updatesFrom:[]},{...next,updatesFrom:[next.commit]},{...next,updatesFrom:['main']},{...next,promotable:'false'}])assert.throws(()=>validateEntry(bad));
 for(const bad of [{...next,id:'other'},{...next,revision:1},{...next,updatesFrom:['c'.repeat(40)]},{...next,testOnly:false},{...next,promotable:true}])assert.equal(compatibleUpdate(old,bad),false);
 assert.throws(()=>validateCatalog({schema:1,mods:[old,{...next,promotable:true}]}));
 assert.throws(()=>validateCatalog({schema:1,mods:[next,{...next,commit:'c'.repeat(40)}]}));
});
test('select only an explicit newer compatible revision, independent of order',()=>{
 const later={...next,commit:'c'.repeat(40),revision:3};
 assert.equal(findUpdate(old,[later,next],new Set()).commit,later.commit);
 assert.equal(findUpdate(old,[next,later],new Set()).commit,later.commit);
 assert.equal(findUpdate(old,[later,next],new Set([modKey(later)])),null);
 assert.equal(findUpdate(old,[{...next,id:'other'}],new Set()),null);
 assert.equal(findUpdate(old,[{...next,updatesFrom:undefined}],new Set()),null);
});
test('E2E: explicit update copies only isolated save and preserves original revision for rollback',async t=>{
 const f=fixture(t);await ready(f);const {manager:m,oldKey,nextKey,saves,remote}=f;
 assert.equal(m.status().items.find(x=>x.key===oldKey).updateKey,nextKey);assert.equal(fs.existsSync(path.join(f.root,nextKey)),false);
 const status=await m.update(oldKey,f.copy,f.clear);
 assert.match(status.message,/zaktualizowany/);assert.equal(status.items.filter(x=>x.installed).length,2);
 assert.equal(fs.readFileSync(m.launch(oldKey).file).toString(),oldBytes.toString());assert.equal(fs.readFileSync(m.launch(nextKey).file).toString(),newBytes.toString());
 assert.equal(saves.get(partition(nextKey)),'world-v1');saves.set(partition(nextKey),'world-v2');
 assert.equal(saves.get(partition(oldKey)),'world-v1');assert.equal(saves.get('stable'),'stable-save');
 remote.offline=true;await m.refresh();assert.ok(m.launch(nextKey));assert.ok(m.launch(oldKey));
 await m.remove(nextKey,f.clear);assert.ok(m.launch(oldKey));assert.equal(saves.get(partition(oldKey)),'world-v1');assert.equal(saves.get('stable'),'stable-save');
});
test('bad checksum, offline or withdrawn successor cannot alter the installed revision',async t=>{
 const f=fixture(t);await ready(f);f.remote.bad=true;let s=await f.manager.update(f.oldKey,f.copy,f.clear);
 assert.match(s.message,/nieudana/);assert.equal(fs.existsSync(path.join(f.root,f.nextKey)),false);
 f.remote.bad=false;f.remote.offline=true;await f.manager.update(f.oldKey,f.copy,f.clear);
 f.remote.offline=false;f.remote.mods=[];await f.manager.update(f.oldKey,f.copy,f.clear);
 assert.ok(f.manager.launch(f.oldKey));assert.equal(f.saves.get(partition(f.oldKey)),'world-v1');assert.equal(f.saves.has(partition(f.nextKey)),false);
});
test('migration error cleans only target; interrupted migration remains unlaunchable',async t=>{
 const f=fixture(t);await ready(f);
 const bad=async(a,b)=>{await f.copy(a,b);assert.throws(()=>f.manager.launch(b.key));throw Error('copy failed');};
 await f.manager.update(f.oldKey,bad,f.clear);assert.equal(fs.existsSync(path.join(f.root,f.nextKey)),false);assert.equal(f.saves.has(partition(f.nextKey)),false);
 await f.manager.update(f.oldKey,bad,async()=>{throw Error('clear failed');});
 const restarted=createMods(f.root,async()=>{throw Error('offline');});
 assert.throws(()=>restarted.launch(f.nextKey),/Przerwana/);assert.ok(restarted.status().items.find(x=>x.key===f.nextKey).broken);
 assert.ok(restarted.launch(f.oldKey));await restarted.remove(f.nextKey,f.clear);assert.ok(restarted.launch(f.oldKey));
});
test('existing target is never overwritten; operations are serialized',async t=>{
 const f=fixture(t);await ready(f);await f.manager.install(f.nextKey);f.saves.set(partition(f.nextKey),'existing');
 await f.manager.update(f.oldKey,f.copy,f.clear);assert.equal(f.saves.get(partition(f.nextKey)),'existing');
 await f.manager.remove(f.nextKey,f.clear);
 let resume;const pending=f.manager.update(f.oldKey,async(a,b)=>{await f.copy(a,b);await new Promise(r=>{resume=r;});},f.clear);
 while(!resume)await new Promise(r=>setImmediate(r));
 assert.equal(f.manager.status().busy,true);assert.throws(()=>f.manager.launch(f.oldKey));assert.ok((await f.manager.remove(f.oldKey,f.clear)).busy);assert.ok((await f.manager.update(f.oldKey,f.copy,f.clear)).busy);
 resume();await pending;assert.ok(f.manager.launch(f.oldKey));assert.ok(f.manager.launch(f.nextKey));
});

test('storage transfer validates strings, unique keys, size and equality without executing data',async()=>{
 const items=[['save','{"name":"żółć"}'],['x','<script>throw 1</script>']];
 assert.deepEqual(validateStorage(items),items);assert.equal(sameStorage(items,[...items].reverse()),true);assert.equal(sameStorage(items,[['save','other'],items[1]]),false);assert.equal(sameStorage(items,[]),false);
 for(const invalid of [null,[['x',{}]],[['x','a'],['x','b']],[['x','a'.repeat(16*1024*1024)]],Array.from({length:1025},(_,i)=>[String(i),'x'])])assert.throws(()=>validateStorage(invalid));
 await assert.rejects(clearModPartition('default'),/partycja/);
 await assert.rejects(copyModStorage({key:modKey(old),meta:old},{key:modKey(old),meta:old}),/partycje/);
});
