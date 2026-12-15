/* Exercise the exact verified CC0 villager snapshot through the current stable desktop MOD manager. */
'use strict';
const {app,dialog}=require('electron'),assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const [stage,source,profile,snapshot]=process.argv.slice(-4).map(x=>path.resolve(x));
assert.ok(path.basename(profile).startsWith('test-sync-'));
fs.mkdirSync(profile,{recursive:true});app.setPath('userData',profile);
const meta=JSON.parse(fs.readFileSync(path.join(source,'desktop/update.json')));
const catalog=JSON.parse(fs.readFileSync(path.join(source,'desktop/mods.json')));
const mod=catalog.mods.find(m=>m.id==='medieval-villager-test'),key=mod.id+'--'+mod.commit;
const bytes=fs.readFileSync(snapshot),{digest}=require(path.join(source,'desktop/mods.cjs'));
assert.equal(digest(bytes),mod.sha256);
assert.equal(mod.id,'medieval-villager-test');
let connected=true,tamper=false,downloads=0,stable,child,pages=0,confirmCount=0;
const guard=setTimeout(()=>{console.error('Villager MOD smoke timeout',pages);app.exit(1);},240000);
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
async function until(fn,label){for(let i=0;i<600;i++){try{const v=await fn();if(v)return v;}catch{}await new Promise(r=>setTimeout(r,100));}throw Error('Timed out: '+label);}
/** Evaluate code in the stable launcher or stable game. */
function run(code){return stable.webContents.executeJavaScript(code,true);}
/** Evaluate code in the isolated Villager snapshot. */
function modRun(code){return child.webContents.executeJavaScript(code,true);}
/** Find a specific action for the Villager snapshot, not another catalogue entry. */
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
 await until(()=>child&&!child.isDestroyed()&&!child.webContents.isLoading()&&modRun('typeof me==="function"&&!!me()&&view?.villagers?.ready===true&&document.getElementById("loading").hidden'),'Villager world');
 assert.notEqual(child.webContents.session,stable.webContents.session);
 assert.equal(await modRun('typeof desktopGame'),'undefined');assert.equal(await modRun('typeof require'),'undefined');assert.equal(await modRun('online'),false);
 // Enter the real game after the character creator; the MOD has no stable desktop IPC.
 await modRun("if(!document.getElementById('joinModal').hidden)document.getElementById('joinBtn').click();true");
 await until(()=>modRun('!!me()&&joined&&frameCount>0'),'Villager character entered world');
 assert.match(await modRun('view.backend'),/Three\.js.*Medieval Villager/);
 assert.equal(await modRun('view.villagers.ready&&view.villagers.skins>0&&view.villagers.textures>0&&view.villagers.triangles<=120000'),true);
 assert.equal(await modRun('(()=>{setCamera("front");view.draw(state,playerId,"axe",heading,1,null);return view.villagers.entries.get(playerId)?.root.name==="villager:player"&&view.gl.getError()===0})()'),true);
 assert.equal(await modRun('(()=>{setCamera("first");view.draw(state,playerId,null,heading,2,null);return !view.villagers.entries.has(playerId)})()'),true);
 assert.equal(await modRun("document.getElementById('gamePanel').hidden"),true);
 assert.equal(await modRun("document.getElementById('panelBtn').getAttribute('aria-expanded')"),'false');
 assert.equal(await modRun("(()=>{const r=canvas.getBoundingClientRect();return Math.abs(r.width-innerWidth)<2&&Math.abs(r.height-innerHeight)<2})()"),true);
}
/** Close the isolated window and wait for the real manager to release it. */
async function close(){child.close();await until(()=>run('desktopGame.mods("status").then(s=>!s.running)'),'MOD closed');}
/** Exercise install, failed checksum, real HUD panel, offline reload and confirmed removal. */
async function exercise(){
 await run("document.querySelector('#quality').value='lite';document.getElementById('openMods').click();true");
 tamper=true;let status=await action('install');assert.ok(status.items.some(m=>m.key===key&&!m.installed));assert.match(status.message,/zweryfikować/);
 tamper=false;status=await action('install');assert.ok(status.items.some(m=>m.key===key&&m.installed));assert.equal(downloads,2);
 connected=false;await launch();
 assert.notEqual(await modRun('me().pack.wood'),9);
 // The actual HUD button opens and closes the panel without resizing the world.
 assert.equal(await modRun("(()=>{const r=canvas.getBoundingClientRect();document.getElementById('panelBtn').click();const p=canvas.getBoundingClientRect();return !document.getElementById('gamePanel').hidden&&r.width===p.width&&r.height===p.height})()"),true);
 assert.equal(await modRun("document.getElementById('panelBtn').getAttribute('aria-expanded')"),'true');
 await modRun("document.getElementById('closePanel').click();true");
 assert.equal(await modRun("document.getElementById('gamePanel').hidden"),true);
 assert.equal(await modRun("document.querySelectorAll('#labels .target').length"),0);
 // A test save in the MOD must persist offline without reaching the stable profile.
 await modRun('me().pack.wood=42;save(true);true');child.webContents.session.flushStorageData();await close();
 await launch();assert.equal(await modRun('me().pack.wood'),42);
 await close();status=await action('remove');assert.ok(!fs.existsSync(path.join(profile,'game-mods',key)));assert.equal(confirmCount,1);
 connected=true;status=await action('install');assert.ok(status.items.some(m=>m.key===key&&m.installed));await launch();assert.notEqual(await modRun('me().pack.wood'),42);assert.equal(await modRun("document.getElementById('gamePanel').hidden"),true);
 await close();await action('remove');assert.equal(confirmCount,2);await run("document.getElementById('closeMods').click();true");
 console.log('PASS Villager MOD: corrupt digest rejected, actual Three.js rig and FPP, offline separate save, confirmed delete and reinstall');
}
/** Enter the stable world and complete character setup if necessary. */
async function enterStable(){await run("document.querySelector('#quality').value='cpu';document.getElementById('solo').click();true");}
/** Verify stable save before and after the entire opt-in MOD lifecycle. */
async function stablePage(){
 try{
  pages++;
  if(pages===1){assert.equal((await run('desktopGame.updates("status")')).version,meta.version);await enterStable();}
  else if(pages===2||pages===4){
   await until(()=>run('typeof me==="function"&&!!me()&&document.getElementById("loading").hidden'),'stable initialized');
   await run("if(!document.getElementById('joinModal').hidden)document.getElementById('joinBtn').click();true");
   await until(()=>run('!!me()&&joined&&frameCount>0'),'stable world');
   if(pages===2){await run('me().pack.wood=9;save(true);true');stable.webContents.session.flushStorageData();await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'F10',key:'F10'}));true");}
   else{assert.equal(await run('me().pack.wood'),9);assert.equal(await run('typeof G.Processing.enqueue'),'function');assert.equal(await run('!!document.getElementById("gamePanel")'),fs.readFileSync(path.join(source,'Dzikie_Ziemie_Native.html'),'utf8').includes('id="gamePanel"'));clearTimeout(guard);console.log('PASS stable version, save and production unchanged');stable.close();}
  }else if(pages===3){await exercise();await enterStable();}
 }catch(e){console.error(e);clearTimeout(guard);app.exit(1);}
}
app.on('browser-window-created',(_,win)=>{
 if(!stable){stable=win;win.webContents.on('did-finish-load',stablePage);}
 else{child=win;win.webContents.on('did-fail-load',(_,code,description,url)=>console.error('MOD load failed',code,description,url));win.webContents.on('render-process-gone',(_,details)=>console.error('MOD renderer exited',details));}
});
require(path.join(stage,'desktop/main.cjs'));
