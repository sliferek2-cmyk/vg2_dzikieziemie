/* Exercise an explicit successor of the exact weather snapshot through the desktop MOD manager. */
'use strict';
const {app,dialog}=require('electron'),assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const [stage,source,profile,snapshot]=process.argv.slice(-4).map(x=>path.resolve(x));
assert.ok(path.basename(profile).startsWith('test-sync-'));
fs.mkdirSync(profile,{recursive:true});app.setPath('userData',profile);
const meta=JSON.parse(fs.readFileSync(path.join(source,'desktop/update.json')));
const catalog=JSON.parse(fs.readFileSync(path.join(source,'desktop/mods.json')));
const mod=catalog.mods.find(m=>m.id==='weather-time-pr22'),key=mod.id+'--'+mod.commit;
const bytes=fs.readFileSync(snapshot),{digest}=require(path.join(source,'desktop/mods.cjs'));
const nextBytes=Buffer.concat([bytes,Buffer.from('<script>localStorage.setItem("test-executions",String(Number(localStorage.getItem("test-executions")||0)+1));</script>')]);
// Synthetic successor exists only in this simulated catalogue, never the public index.
const successor={...mod,commit:'f'.repeat(40),sha256:digest(nextBytes),revision:2,updatesFrom:[mod.commit]},nextKey=successor.id+'--'+successor.commit;
let offersUpdate=false,activeKey=key;
assert.equal(digest(bytes),mod.sha256);assert.equal(meta.version,'0.10.0');
assert.equal(mod.testOnly,true);assert.equal(mod.promotable,false);
let connected=true,tamper=false,downloads=0,stable,child,pages=0,confirmCount=0;
const guard=setTimeout(()=>{console.error('Weather MOD smoke timeout',pages);app.exit(1);},150000);
/** Supply only the actual pinned game and catalogue bytes; simulate connectivity and corruption. */
global.fetch=async url=>{
 if(!connected)throw Error('offline test');
 const prefix='https://raw.githubusercontent.com/sliferek2-cmyk/vg2_dzikieziemie/';
 assert.ok(url.startsWith(prefix),url);const name=url.slice(prefix.length);
 if(name==='main/desktop/update.json')return new Response(JSON.stringify(meta));
 if(name==='main/desktop/mods.json')return new Response(JSON.stringify({...catalog,mods:offersUpdate?[...catalog.mods,successor]:catalog.mods}));
 if(name===mod.commit+'/Dzikie_Ziemie_Native.html'){downloads++;return new Response(tamper?Buffer.concat([bytes,Buffer.from('corrupt')]):bytes);}
 if(name===successor.commit+'/Dzikie_Ziemie_Native.html'){downloads++;return new Response(tamper?Buffer.concat([nextBytes,Buffer.from('corrupt')]):nextBytes);}
 throw Error('Unexpected request: '+url);
};
/** Affirm the actual native deletion confirmation, without touching unrelated profiles. */
dialog.showMessageBox=async(win,options)=>{assert.equal(win,stable);assert.match(options.message,/Usunąć MOD|Zaktualizować MOD/);confirmCount++;return {response:1,checkboxChecked:false};};
/** Poll the actual app UI while it loads or renders. */
async function until(fn,label){for(let i=0;i<200;i++){try{const v=await fn();if(v)return v;}catch{}await new Promise(r=>setTimeout(r,100));}throw Error('Timed out: '+label);}
/** Evaluate code in the stable launcher or stable game. */
function run(code){return stable.webContents.executeJavaScript(code,true);}
/** Evaluate code in the isolated weather snapshot. */
function modRun(code){return child.webContents.executeJavaScript(code,true);}
/** Find a specific action for the weather snapshot, not another catalogue entry. */
function selector(action){return '[data-mod-action="'+action+'"][data-mod-key="'+activeKey+'"]';}
/** Click the real menu button and await its IPC result. */
async function action(name){
 const q=JSON.stringify(selector(name));
 await until(()=>run('!!document.querySelector('+q+')&&!document.querySelector('+q+').disabled'),'action '+name);
 return run(`(()=>{const button=document.querySelector(${q}),original=button.onclick;let result;button.onclick=e=>(result=original(e));button.click();return result;})()`);
}
/** Launch a checked offline snapshot in its own sandbox and partition. */
async function launch(){
 child=null;const result=await action('launch');assert.equal(result.running,activeKey,JSON.stringify(result));
 await until(()=>child&&!child.isDestroyed()&&!child.webContents.isLoading()&&modRun('typeof me==="function"&&!!me()'),'weather world');
 assert.notEqual(child.webContents.session,stable.webContents.session);
 assert.equal(await modRun('typeof desktopGame'),'undefined');assert.equal(await modRun('typeof require'),'undefined');assert.equal(await modRun('online'),false);
 assert.equal(await modRun('!!document.getElementById("clockTestBtn")&&!document.getElementById("clockTestBtn").hidden'),true);
}
/** Close the isolated window and wait for the real manager to release it. */
async function close(){child.close();await until(()=>run('desktopGame.mods("status").then(s=>!s.running)'),'MOD closed');}
/** Drive a real update from old to new, offline rollback and removal, using the existing menu. */
async function exercise(){
 await run("document.querySelector('#quality').value='cpu';document.getElementById('openMods').click();true");
 let status=await action('install');assert.ok(status.items.some(m=>m.key===key&&m.installed));
 await launch();assert.notEqual(await modRun('me().pack.wood'),9);
 await modRun("G.jumpCalendar(state,'season');me().pack.wood=42;localStorage.setItem('unicode-test','żółć 🌧');save(true);true");
 const offset=await modRun('state.calendarOffset');child.webContents.session.flushStorageData();await close();
 // Reproduce metadata created by the original 0.10.0 manager, which ignored policy flags.
 const oldMetaPath=path.join(profile,'game-mods',key,'mod.json');
 const legacy=JSON.parse(fs.readFileSync(oldMetaPath));delete legacy.testOnly;delete legacy.promotable;fs.writeFileSync(oldMetaPath,JSON.stringify(legacy));
 offersUpdate=true;await run("document.getElementById('refreshMods').click();true");
 await until(()=>run('desktopGame.mods("status").then(s=>s.items.some(m=>m.key==='+JSON.stringify(key)+'&&m.updateKey==='+JSON.stringify(nextKey)+'))'),'compatible successor');
 tamper=true;status=await action('update');assert.match(status.message,/nieudana/);assert.ok(!fs.existsSync(path.join(profile,'game-mods',nextKey)));
 tamper=false;status=await action('update');
 assert.ok(status.items.some(m=>m.key===nextKey&&m.installed&&!m.broken),JSON.stringify(status));assert.match(status.message,/zaktualizowany/);
 assert.equal(downloads,3);
 connected=false;activeKey=nextKey;await launch();
 assert.equal(await modRun('me().pack.wood'),42);assert.equal(await modRun('state.calendarOffset'),offset);
 assert.equal(await modRun("localStorage.getItem('unicode-test')"),'żółć 🌧');
 assert.equal(await modRun("localStorage.getItem('test-executions')"),'1'); // No code executed by the hidden copy window.
 await modRun('me().pack.wood=77;save(true);true');child.webContents.session.flushStorageData();await close();
 activeKey=key;await launch();assert.equal(await modRun('me().pack.wood'),42);assert.equal(await modRun("localStorage.getItem('test-executions')"),null);await close();
 activeKey=nextKey;await launch();assert.equal(await modRun('me().pack.wood'),77);await close();
 await action('remove');assert.ok(!fs.existsSync(path.join(profile,'game-mods',nextKey)));
 assert.ok(fs.existsSync(path.join(profile,'game-mods',key)));activeKey=key;await launch();assert.equal(await modRun('me().pack.wood'),42);await close();
 await action('remove');assert.equal(confirmCount,4);await run("document.getElementById('closeMods').click();true");
 console.log('PASS MOD update: corrupt update rejected; Unicode save copied without running game scripts; separate versions, offline rollback, removal');
}
/** Enter the stable world and complete character setup if necessary. */
async function enterStable(){await run("document.querySelector('#quality').value='cpu';document.getElementById('solo').click();true");}
/** Verify stable save before and after the entire opt-in MOD lifecycle. */
async function stablePage(){
 try{
  pages++;
  if(pages===1){assert.equal((await run('desktopGame.updates("status")')).version,'0.10.0');await enterStable();}
  else if(pages===2||pages===4){
   await run("if(!document.getElementById('joinModal').hidden)document.getElementById('joinBtn').click();true");
   await until(()=>run('!!me()&&joined&&frameCount>0'),'stable world');
   if(pages===2){await run('me().pack.wood=9;save(true);true');stable.webContents.session.flushStorageData();await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'F10',key:'F10'}));true");}
   else{assert.equal(await run('me().pack.wood'),9);assert.equal(await run('typeof G.Processing.enqueue'),'function');assert.equal(await run('!!document.getElementById("clockTestBtn")'),false);clearTimeout(guard);console.log('PASS stable version, save and production unchanged');stable.close();}
  }else if(pages===3){await exercise();await enterStable();}
 }catch(e){console.error(e);clearTimeout(guard);app.exit(1);}
}
app.on('browser-window-created',(_,win)=>{
 if(!stable){stable=win;win.webContents.on('did-finish-load',stablePage);}
 else{child=win;win.webContents.on('did-fail-load',(_,code,description,url)=>console.error('MOD load failed',code,description,url));win.webContents.on('render-process-gone',(_,details)=>console.error('MOD renderer exited',details));}
});
require(path.join(stage,'desktop/main.cjs'));
