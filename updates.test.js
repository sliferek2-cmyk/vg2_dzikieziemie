'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {digest,validate,updater,download,older,gamePage,readRelease}=require('./desktop/updates.cjs');
const {manifest}=require('./desktop/manifest.cjs');
/** Create a local bundled installation and a second revision on an isolated transport. */
function fixture(t){
 const temp=fs.mkdtempSync(path.join(os.tmpdir(),'dz-game-'));
 t.after(()=>fs.rmSync(temp,{recursive:true,force:true}));
 const root=path.join(temp,'updates'),base=path.join(temp,'bundle');
 fs.mkdirSync(path.join(base,'desktop'),{recursive:true});
 const source=manifest(__dirname);
 for(const name of Object.keys(source.files)){
  const file=path.join(base,name);
  fs.mkdirSync(path.dirname(file),{recursive:true});
  fs.copyFileSync(path.join(__dirname,name),file);
 }
 fs.writeFileSync(path.join(base,'desktop/update.json'),JSON.stringify(source));
 const changed=Buffer.from('// Nowy projekt\n');
 const next={...source,version:source.version.split('.').map((n,i)=>i===2?Number(n)+1:n).join('.'),files:{...source.files,'update-fixture.js':digest(changed)}};
 const calls=[];
 const get=async name=>{
  calls.push(name);
  if(name==='desktop/update.json')return Buffer.from(JSON.stringify(next));
  assert.equal(name,'update-fixture.js');
  return changed;
 };
 return {root,base,next,source,calls,get,open:(fetcher=get)=>updater(base,root,fetcher)};
}
test('manifest exactly matches the tested repository, including overlay',()=>{
 assert.deepEqual(manifest(__dirname),require('./desktop/update.json'));
 assert.throws(()=>gamePage('boot();boot();',''));
 assert.ok(older('0.9.9','0.10.0'));assert.ok(!older('0.10.0','0.9.9'));
});
test('rejects unsafe paths, launcher replacement and incomplete manifests',()=>{
 const data=manifest(__dirname);
 for(const file of ['../foo.js','C:/game.js','desktop/MAIN.cjs','desktop/game.html','CON.js','vendor/maps.js.exe','ENGINE.js','a\\b.js']){
  assert.throws(()=>validate({...data,files:{...data.files,[file]:digest('x')}}));
 }
 assert.throws(()=>validate({...data,schema:2}));
 assert.throws(()=>validate({...data,game:'not-a-hash'}));
 assert.throws(()=>validate({...data,files:{}}));
});
test('pinned GitHub main endpoint, no redirects, bounded download and missing channel',async()=>{
 const bytes=await download('server.js',3,async(url,options)=>{
  assert.equal(url,'https://raw.githubusercontent.com/sliferek2-cmyk/vg2_dzikieziemie/main/server.js');
  assert.equal(options.redirect,'error');return new Response('123');
 });
 assert.equal(bytes.toString(),'123');
 assert.equal(await download('desktop/update.json',3,async()=>new Response(null,{status:404})),null);
 await assert.rejects(download('server.js',2,async()=>new Response('123')));
 await assert.rejects(download('server.js',3,async()=>new Response(null,{status:404})));
});
test('new project downloads only changed files, switches after restart and rolls back offline',async t=>{
 const f=fixture(t),a=f.open();
 assert.equal(a.dir,f.base);
 const [one,two]=await Promise.all([a.check(),a.check()]);
 assert.ok(one.pending&&two.busy);assert.deepEqual(f.calls,['desktop/update.json','update-fixture.js']);
 assert.ok(!fs.existsSync(path.join(a.dir,'update-fixture.js')));
 const b=f.open();b.ready();
 assert.notEqual(b.dir,f.base);assert.ok(b.status().back);
 assert.equal(b.status().version,f.next.version);
 assert.equal(readRelease(b.dir).meta.game,f.source.game);
 assert.ok(fs.existsSync(path.join(b.dir,'update-fixture.js')));
 assert.equal((await b.check()).pending,false);
 assert.equal(b.rollback().pending,true);
 const c=f.open();c.ready();assert.equal(c.dir,f.base);
 assert.equal(c.status().auto,false);
 const count=f.calls.length;await c.check();assert.equal(f.calls.length,count);
 assert.equal((await c.check(true)).pending,true);
});
test('corrupt, incomplete, offline and stale releases keep the active game',async t=>{
 const f=fixture(t);
 for(const get of [async()=>null,async()=>{throw Error('offline');},async n=>n==='update-fixture.js'?Buffer.from('bad'):f.get(n),async()=>Buffer.from('{')]){
  assert.equal((await f.open(get).check()).pending,false);
  assert.equal(f.open().dir,f.base);
  assert.ok(!fs.readdirSync(f.root).some(n=>n.startsWith('stage-')));
 }
 f.next.version='0.8.0';assert.equal((await f.open().check()).pending,false);
 f.next.version=f.source.version;assert.equal((await f.open().check()).pending,true);
});
test('crash before ready and modified local files recover without deleting saves',async t=>{
 const f=fixture(t),save=path.join(f.root,'save.json');
 const a=f.open();a.automatic(false);assert.equal(f.open().status().auto,false);
 fs.writeFileSync(save,'world');
 await a.check(true);
 const b=f.open();assert.notEqual(b.dir,f.base);
 const c=f.open();assert.equal(c.dir,f.base);assert.equal(c.status().auto,false);
 await c.check(true);
 const d=f.open();d.ready();fs.appendFileSync(path.join(d.dir,'server.js'),'bad');
 const e=f.open();assert.equal(e.dir,f.base);assert.equal(e.status().auto,false);
 assert.equal(fs.readFileSync(save,'utf8'),'world');
});
