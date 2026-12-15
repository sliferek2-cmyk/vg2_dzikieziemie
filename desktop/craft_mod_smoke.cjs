/* Exercise the exact published crafting MOD alongside stable crafting, with distinct saves. */
'use strict';
const {app,dialog}=require('electron'),assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const [stage,source,profile,snapshot]=process.argv.slice(-4).map(x=>path.resolve(x));
assert.ok(path.basename(profile).startsWith('test-sync-'));
fs.mkdirSync(profile,{recursive:true});app.setPath('userData',profile);
const meta=JSON.parse(fs.readFileSync(path.join(source,'desktop/update.json')));
const catalog=JSON.parse(fs.readFileSync(path.join(source,'desktop/mods.json')));
const bytes=fs.readFileSync(snapshot),{digest}=require(path.join(source,'desktop/mods.cjs'));
const mod=catalog.mods.find(m=>m.id==='craft-survival-test'&&m.revision===1);
assert.ok(mod);const key=mod.id+'--'+mod.commit;
assert.equal(digest(bytes),mod.sha256);
assert.equal(mod.testOnly,true);assert.equal(mod.promotable,false);
let connected=true,tamper=false,downloads=0,stable,child,pages=0,confirmCount=0;
const guard=setTimeout(()=>{console.error('Craft MOD smoke timeout',pages);app.exit(1);},150000);
/** Supply only the actual pinned game and catalogue bytes; simulate connectivity and corruption. */
global.fetch=async url=>{
 if(!connected)throw Error('offline test');
 const prefix='https://raw.githubusercontent.com/sliferek2-cmyk/vg2_dzikieziemie/';
 assert.ok(url.startsWith(prefix),url);const name=url.slice(prefix.length);
 if(name==='main/desktop/update.json')return new Response(JSON.stringify(meta));
 if(name==='main/desktop/mods.json')return new Response(JSON.stringify(catalog));
 if(name===mod.commit+'/Dzikie_Ziemie_Native.html'){downloads++;return new Response(tamper?Buffer.concat([bytes,Buffer.from('corrupt')]):bytes);}
 throw Error('Unexpected request: '+url);
};
/** Affirm the actual native deletion confirmation, without touching unrelated profiles. */
dialog.showMessageBox=async(win,options)=>{assert.equal(win,stable);assert.match(options.message,/Usunąć MOD/);confirmCount++;return {response:1,checkboxChecked:false};};
/** Poll the actual app UI while it loads or renders. */
async function until(fn,label){for(let i=0;i<200;i++){try{const v=await fn();if(v)return v;}catch{}await new Promise(r=>setTimeout(r,100));}throw Error('Timed out: '+label);}
/** Evaluate code in the stable launcher or stable game. */
function run(code){return stable.webContents.executeJavaScript(code,true);}
/** Evaluate code in the isolated craft snapshot. */
function modRun(code){return child.webContents.executeJavaScript(code,true);}
/** Find a specific action for the craft snapshot, not another catalogue entry. */
function selector(action){return '[data-mod-action="'+action+'"][data-mod-key="'+key+'"]';}
/** Click the real menu button and await its IPC result. */
async function action(name){
 const q=JSON.stringify(selector(name));
 await until(()=>run('!!document.querySelector('+q+')&&!document.querySelector('+q+').disabled'),'action '+name);
 return run(`(()=>{const button=document.querySelector(${q}),original=button.onclick;let result;button.onclick=e=>(result=original(e));button.click();return result;})()`);
}
/** Launch a checked offline snapshot in its own sandbox and partition. */
async function launch(){
 child=null;const result=await action('launch');assert.equal(result.running,key,JSON.stringify(result));
 await until(()=>child&&!child.isDestroyed()&&!child.webContents.isLoading()&&modRun('typeof me==="function"&&!!me()'),'craft world');
 assert.notEqual(child.webContents.session,stable.webContents.session);
 assert.equal(await modRun('typeof desktopGame'),'undefined');assert.equal(await modRun('typeof require'),'undefined');assert.equal(await modRun('online'),false);
 assert.equal(await modRun('Object.keys(G.Processing.MOD_RECIPES).length'),19);
 await modRun("if(!document.getElementById('joinModal').hidden)document.getElementById('joinBtn').click();true");
}
/** Close the isolated window and wait for the real manager to release it. */
async function close(){child.close();await until(()=>run('desktopGame.mods("status").then(s=>!s.running)'),'MOD closed');}
/** Exercise install, failed checksum, offline reload and confirmed removal. */
async function exercise(){
 await run("document.querySelector('#quality').value='cpu';document.getElementById('openMods').click();true");
 tamper=true;let status=await action('install');assert.ok(status.items.some(m=>m.key===key&&!m.installed));assert.match(status.message,/zweryfikować/);
 tamper=false;status=await action('install');assert.ok(status.items.some(m=>m.key===key&&m.installed));assert.equal(downloads,2);
 connected=false;await launch();
 assert.notEqual(await modRun('me().pack.wood'),9);
 await modRun("me().pack.wood=42;me().thirst=42;me().practice.ceramics=8;me().specialty='ceramics';me().pack.brick_q1=3;save(true);true");
 child.webContents.session.flushStorageData();await close();
 await launch();assert.equal(await modRun('me().pack.wood'),42);assert.equal(await modRun('me().specialty'),'ceramics');
 assert.equal(await modRun('me().practice.ceramics'),8);assert.equal(await modRun('me().pack.brick_q1'),3);
 assert.ok(await modRun('me().thirst<=42&&me().thirst>30'));
 await close();status=await action('remove');assert.ok(!fs.existsSync(path.join(profile,'game-mods',key)));assert.equal(confirmCount,1);
 connected=true;status=await action('install');assert.ok(status.items.some(m=>m.key===key&&m.installed));await launch();
 assert.notEqual(await modRun('me().pack.wood'),42);assert.equal(await modRun('me().practice.ceramics'),0);
 await close();await action('remove');assert.equal(confirmCount,2);await run("document.getElementById('closeMods').click();true");
 console.log('PASS craft MOD: digest rejection, real install/launch, offline quality and hydration save, delete and reinstall');
}
/** Enter the stable world and complete character setup if necessary. */
async function enterStable(){await run("document.querySelector('#quality').value='cpu';document.getElementById('solo').click();true");}
/** Verify stable save before and after the entire opt-in MOD lifecycle. */
async function stablePage(){
 try{
  pages++;
  if(pages===1){assert.equal((await run('desktopGame.updates("status")')).version,meta.version);await enterStable();}
  else if(pages===2||pages===4){
   await run("if(!document.getElementById('joinModal').hidden)document.getElementById('joinBtn').click();true");
   await until(()=>run('!!me()&&joined&&frameCount>0'),'stable world');
   if(pages===2){await run("me().pack.wood=9;me().thirst=67;me().practice.textiles=9;me().specialty='textiles';me().pack.rope_q1=2;save(true);true");stable.webContents.session.flushStorageData();await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'F10',key:'F10'}));true");}
   else{assert.equal(await run('me().pack.wood'),9);assert.equal(await run('typeof G.Processing.enqueue'),'function');assert.equal(await run('Object.keys(G.Processing.MOD_RECIPES).length'),19);assert.equal(await run('me().specialty'),'textiles');assert.equal(await run('me().practice.textiles'),9);assert.equal(await run('me().pack.rope_q1'),2);assert.equal(await run('me().pack.brick_q1'),0);assert.ok(await run('me().thirst<=67&&me().thirst>55'));clearTimeout(guard);console.log('PASS stable version, save and production unchanged');stable.close();}
  }else if(pages===3){await exercise();await enterStable();}
 }catch(e){console.error(e);clearTimeout(guard);app.exit(1);}
}
app.on('browser-window-created',(_,win)=>{
 if(!stable){stable=win;win.webContents.on('did-finish-load',stablePage);}
 else{child=win;win.webContents.on('did-fail-load',(_,code,description,url)=>console.error('MOD load failed',code,description,url));win.webContents.on('render-process-gone',(_,details)=>console.error('MOD renderer exited',details));}
});
require(path.join(stage,'desktop/main.cjs'));
