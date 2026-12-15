/* Test promotion against real disposable Git repositories, including concurrent publication. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {digest}=require('./desktop/mods.cjs');
const {gamePage}=require('./desktop/updates.cjs');
const P=require('./scripts/promote-mod.cjs');
const {git,line,blob,GENERATED}=P;
/** Write a regular fixture file, creating its parent directory. */
function put(root,name,value){
 const file=path.join(root,name);fs.mkdirSync(path.dirname(file),{recursive:true});fs.writeFileSync(file,value);
}
/** Commit a temporary repository's complete fixture tree. */
function commit(root,message){
 git(root,['add','-A']);git(root,['commit','-m',message]);return line(root,['rev-parse','HEAD']);
}
/** Produce a minimal release manifest compatible with the real bootstrap validator. */
function release(root,version,html){
 const names=['server.js','engine.js','desktop/window.cjs','desktop/preload.cjs','desktop/menu.js','desktop/menu.html','desktop/controls.js','vendor/maps.js'];
 put(root,GENERATED[0],html);put(root,GENERATED[1],html);
 const files=Object.fromEntries([GENERATED[1],...names].map(n=>[n,digest(fs.readFileSync(path.join(root,n)))]));
 put(root,'desktop/update.json',JSON.stringify({schema:1,version,game:digest(gamePage(Buffer.from(html),fs.readFileSync(path.join(root,'desktop/controls.js')))),files}));
 // The CI checks the actual archive with desktop/starter_test.py; this fixture tests the seal/hash gate.
 put(root,'desktop/Dzikie-Ziemie-Start.zip',Buffer.from([0x50,0x4b,0x03,0x04,0x00]));
}
/** Create a divergent snapshot and a newer stable revision with independent source changes. */
function fixture(t,modify=()=>{},opts={}){
 const temp=fs.mkdtempSync(path.join(os.tmpdir(),'dz-promote-test-'));
 t.after(()=>fs.rmSync(temp,{recursive:true,force:true}));
 const root=path.join(temp,'repo');fs.mkdirSync(root);
 git(root,['init','-b','main']);git(root,['config','user.name','Promotion test']);git(root,['config','user.email','test@example.invalid']);
 const original=Array.from({length:18},(_,i)=>'// original '+i).join('\n')+'\n';
 put(root,'engine.js',original);
 for(const n of ['server.js','desktop/window.cjs','desktop/preload.cjs','desktop/menu.js','desktop/menu.html','desktop/controls.js','vendor/maps.js'])put(root,n,'// stable '+n+'\n');
 put(root,'AGENTS.md','keep policy\n');
 put(root,'desktop/package.json',JSON.stringify({version:'0.10.0',name:'game'}));
 put(root,'desktop/mod-promotions.json',JSON.stringify({schema:1,promotions:[]}));
 put(root,'desktop/mods.json',JSON.stringify({schema:1,mods:[]}));
 release(root,'0.10.0','<script>boot();</script>');
 const initial=commit(root,'initial stable');
 git(root,['switch','-c','mod']);
 put(root,'engine.js',original.replace('// original 0','// approved feature'));
 put(root,'.github/workflows/mod-test.yml','name: ignored\n');
 release(root,'0.10.0','<script>/* mod */boot();</script>');
 modify(root);
 const snapshot=commit(root,'pinned mod');
 const meta={id:'sample',title:'Sample',description:'Pinned fixture',commit:snapshot,sha256:digest(blob(root,snapshot,GENERATED[1]))};
 git(root,['switch','main']);
 put(root,'engine.js',original.replace(opts.conflict?'// original 0':'// original 17','// newer stable feature'));
 const catalog={schema:1,mods:[{...meta,sha256:opts.badHash?'a'.repeat(64):meta.sha256}]};
 if(opts.already)catalog.mods.push({...meta,id:'already',commit:initial,sha256:digest(blob(root,initial,GENERATED[1]))});
 put(root,'desktop/mods.json',JSON.stringify(catalog));
 release(root,'0.10.0','<script>/* newer stable */boot();</script>');
 const base=commit(root,'newer stable and catalog');
 return {temp,root,base,snapshot,initial,meta,plan:()=>P.inspect(root,base,'sample',snapshot),prepare:()=>P.prepare(root,base,'sample',snapshot)};
}
test('validate exact SHA, monotonic version, ledger, protected path classification and approval',()=>{
 assert.equal(P.exactSha('a'.repeat(40)),'a'.repeat(40));
 for(const x of ['main','--all','abc','A'.repeat(40),null])assert.throws(()=>P.exactSha(x));
 assert.equal(P.nextVersion('0.10.0'),'0.10.1');assert.equal(P.nextVersion('0.10.99999'),'0.11.0');
 assert.throws(()=>P.nextVersion('v1'));assert.throws(()=>P.nextVersion('99999.99999.99999'));
 assert.deepEqual(P.history('{"schema":1,"promotions":[]}'),{schema:1,promotions:[]});
 assert.throws(()=>P.history('{"schema":2,"promotions":[]}'));assert.throws(()=>P.history('{"schema":1,"promotions":[{}]}'));
 for(const n of ['engine.js','new.test.js','climate_browser_test.py','template.html','desktop/controls.js','vendor/maps.js'])assert.equal(P.classify(n),'source');
 for(const n of GENERATED.concat(['desktop/mods.json','desktop/package.json','.github/workflows/test.yml','wilderness-fpp.png']))assert.equal(P.classify(n),'ignore');
 for(const n of ['../engine.js','AGENTS.md','desktop/updates.cjs','desktop/main.cjs','scripts/promote-mod.cjs','promote-mod.test.js','.gitattributes','foo/bar.js'])assert.equal(P.classify(n),'protected');
 const env={GITHUB_ACTIONS:'true',GITHUB_REPOSITORY:'sliferek2-cmyk/vg2_dzikieziemie',GITHUB_REF:'refs/heads/main',GITHUB_EVENT_NAME:'workflow_dispatch',GITHUB_ACTOR:'sliferek2-cmyk',GITHUB_TRIGGERING_ACTOR:'sliferek2-cmyk',PROMOTION_APPROVED:'true'};
 assert.ok(P.authorized(env));
 for(const key of Object.keys(env))assert.equal(P.authorized({...env,[key]:'no'}),false,key);
});
test('read-only plan checks pinned bytes and exact catalog selection; already integrated is a no-op',t=>{
 const f=fixture(t,()=>{},{already:true});
 assert.equal(P.line(f.root,['rev-parse','HEAD']),f.base);
 assert.ok(P.ancestor(f.root,f.initial,f.base));assert.ok(!P.ancestor(f.root,f.snapshot,f.base));
 const list=P.list(f.root,f.base);assert.equal(list.find(x=>x.id==='sample').status,'test');assert.equal(list.find(x=>x.id==='already').status,'already');
 const plan=f.plan();assert.equal(plan.sourceBase,f.initial);assert.equal(plan.version,'0.10.1');assert.deepEqual(plan.source,['engine.js']);
 assert.ok(plan.ignored.includes(GENERATED[1]));assert.ok(plan.ignored.includes('.github/workflows/mod-test.yml'));
 assert.throws(()=>P.inspect(f.root,f.base,'wrong',f.snapshot));
 assert.equal(P.prepare(f.root,f.base,'already',f.initial).status,'already');
 assert.deepEqual(P.main(['list'],f.root),list);P.clean(f.root,f.base);
 put(f.root,'dirty.txt','not a clean checkout');assert.throws(()=>f.prepare(),/czystej/);
});
test('reject bad snapshot hashes, protected changes, deletions and symlinks before source integration',async t=>{
 await t.test('bad hash',t=>{const f=fixture(t,()=>{},{badHash:true});assert.throws(()=>f.plan(),/SHA-256/);P.clean(f.root,f.base);});
 await t.test('bootstrap',t=>{const f=fixture(t,r=>put(r,'desktop/main.cjs','changed'));assert.throws(()=>f.plan(),/ręczna integracja/);P.clean(f.root,f.base);});
 await t.test('source deletion',t=>{const f=fixture(t,r=>fs.unlinkSync(path.join(r,'server.js')));assert.throws(()=>f.plan(),/ręczna integracja/);});
 await t.test('symlink',t=>{const f=fixture(t,r=>fs.symlinkSync('engine.js',path.join(r,'new.js')));assert.throws(()=>f.plan(),/typ pliku/);});
});
test('conflicting source edits are never automatically overwritten',t=>{
 const f=fixture(t,()=>{},{conflict:true});
 assert.throws(()=>f.prepare(),/Konflikt integracji/);
 assert.equal(line(f.root,['rev-parse','HEAD']),f.base);
 assert.equal(JSON.parse(blob(f.root,f.base,'desktop/package.json')).version,'0.10.0');
});
test('E2E: three-way merge, stable version bump, manifest verification, bundle, exact publication and duplicate guard',t=>{
 const f=fixture(t),plan=f.prepare(),root=f.root;
 const engine=fs.readFileSync(path.join(root,'engine.js'),'utf8');
 assert.match(engine,/approved feature/);assert.match(engine,/newer stable feature/);
 assert.equal(fs.readFileSync(path.join(root,'AGENTS.md'),'utf8'),'keep policy\n');
 assert.ok(!fs.existsSync(path.join(root,'.github/workflows/mod-test.yml')));
 assert.deepEqual(plan.applied,['engine.js']);
 assert.equal(JSON.parse(fs.readFileSync(path.join(root,'desktop/package.json'))).version,'0.10.1');
 assert.throws(()=>P.seal(root,plan,path.join(f.temp,'bad.bundle')),/manifest/);
 release(root,plan.version,'<script>/* integrated */boot();</script>');
 const meta=P.verifyRelease(n=>fs.readFileSync(path.join(root,n)),plan.version);assert.equal(meta.version,plan.version);
 const file=path.join(f.temp,'candidate.bundle'),sealed=P.seal(root,plan,file);
 assert.ok(fs.existsSync(file));
 assert.equal(line(root,['show','-s','--format=%P',sealed.candidate]),f.base);
 git(root,['reset','--hard',f.base]);P.clean(root,f.base);
 assert.equal(P.verifyCandidate(root,sealed,f.base,'sample',f.snapshot),sealed.candidate);
 assert.throws(()=>P.verifyCandidate(root,{...sealed,stagedTree:'a'.repeat(40)},f.base,'sample',f.snapshot),/odtworzyć/);
 // Transfer the exact tested candidate to a clean repository via its bundle.
 const remote=path.join(f.temp,'remote.git');fs.mkdirSync(remote);git(remote,['init','--bare']);
 git(root,['push',remote,f.base+':refs/heads/main']);
 const reviewer=path.join(f.temp,'reviewer');git(f.temp,['clone',remote,reviewer]);git(reviewer,['checkout','--detach',f.base]);
 git(reviewer,['fetch',root,f.snapshot]);git(reviewer,['fetch',file,'refs/heads/promotion-tested:refs/heads/promotion-tested']);
 assert.equal(P.verifyCandidate(reviewer,sealed,f.base,'sample',f.snapshot),sealed.candidate);
 assert.deepEqual(P.pushCandidate(reviewer,f.base,sealed.candidate,'chatgpt/promote-mod-1-1','origin'),{candidate:sealed.candidate,branch:'chatgpt/promote-mod-1-1'});
 assert.equal(P.remoteHead(reviewer,'origin'),sealed.candidate);
 assert.throws(()=>P.pushCandidate(reviewer,f.base,sealed.candidate,'chatgpt/promote-mod-1-2','origin'),/Main zmienił/);
 git(root,['checkout','--detach',sealed.candidate]);assert.equal(P.prepare(root,sealed.candidate,'sample',f.snapshot).status,'already');
 assert.equal(JSON.parse(blob(root,sealed.candidate,'desktop/mod-promotions.json')).promotions.length,1);
});
test('later revision uses an already promoted source ancestor, not the original snapshot base',t=>{
 const f=fixture(t);
 git(f.root,['checkout','--detach',f.snapshot]);put(f.root,'engine.js',fs.readFileSync(path.join(f.root,'engine.js'),'utf8')+'// next revision\n');
 const next=commit(f.root,'next source revision');
 assert.equal(P.sourceBase(f.root,f.base,next,{promotions:[{commit:f.snapshot}]}),f.snapshot);
});
test('seal rejects modifications to staged source and unexpected tracked source edits',t=>{
 const f=fixture(t),p=f.prepare();
 release(f.root,p.version,'<script>boot();</script>');
 put(f.root,'server.js','unexpected');
 assert.throws(()=>P.seal(f.root,p,path.join(f.temp,'x.bundle')),/Testy zmieniły/);
 git(f.root,['add','server.js']);
 assert.throws(()=>P.seal(f.root,p,path.join(f.temp,'x.bundle')),/indeks/);
});

test('test-only policy blocks explicit flags, invalid flags, descendants and retired snapshots',t=>{
 const f=fixture(t),r=f.root;
 const catalog=JSON.parse(blob(r,f.base,'desktop/mods.json'));
 catalog.mods[0].testOnly=true;put(r,'desktop/mods.json',JSON.stringify(catalog));
 const blockedBase=commit(r,'test-only policy');
 assert.throws(()=>P.inspect(r,blockedBase,'sample',f.snapshot),/wyłącznie testowy/);
 assert.equal(P.list(r,blockedBase)[0].status,'test-only');
 catalog.mods[0].testOnly=false;catalog.mods[0].promotable=false;
 put(r,'desktop/mods.json',JSON.stringify(catalog));
 const second=commit(r,'explicit veto');
 assert.throws(()=>P.inspect(r,second,'sample',f.snapshot),/zabroniona/);
 catalog.mods[0].promotable='false';put(r,'desktop/mods.json',JSON.stringify(catalog));
 const malformed=commit(r,'malformed policy');
 assert.throws(()=>P.inspect(r,malformed,'sample',f.snapshot),/flaga polityki/);
 delete catalog.mods[0].promotable;catalog.mods[0].testOnly=true;
 git(r,['checkout','--detach',f.snapshot]);
 put(r,'engine.js',fs.readFileSync(path.join(r,'engine.js'),'utf8')+'// derived test-only\n');
 const derived=commit(r,'derived snapshot');
 git(r,['checkout','main']);
 catalog.mods.push({...f.meta,id:'derived',commit:derived,sha256:digest(blob(r,derived,GENERATED[1]))});
 put(r,'desktop/mods.json',JSON.stringify(catalog));
 const descendantBase=commit(r,'derived catalog entry');
 assert.throws(()=>P.inspect(r,descendantBase,'derived',derived),/zabroniona/);
 catalog.mods.shift();
 put(r,'desktop/mods.json',JSON.stringify(catalog));
 put(r,'desktop/mod-promotions.json',JSON.stringify({schema:1,promotions:[],blocked:[{commit:f.snapshot,reason:'Retired test-only revision'}]}));
 const retired=commit(r,'retired test-only revision');
 assert.throws(()=>P.inspect(r,retired,'derived',derived),/zabroniona/);
 assert.equal(P.list(r,retired)[0].status,'test-only');
});
