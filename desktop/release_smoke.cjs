/* Test an actual previous bootstrap against the integrated release in three processes. */
'use strict';
const {app,dialog}=require('electron'),assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const [oldDir,newDir,profile,phase]=process.argv.slice(-4);
const base=path.resolve(oldDir),source=path.resolve(newDir);
assert.ok(['install','updated','restored'].includes(phase));
assert.ok(path.basename(profile).startsWith('test-sync-'));
fs.mkdirSync(profile,{recursive:true});
app.setPath('userData',path.resolve(profile));
const oldMeta=JSON.parse(fs.readFileSync(path.join(base,'desktop/update.json')));
const meta=JSON.parse(fs.readFileSync(path.join(source,'desktop/update.json')));
const catalog=JSON.parse(fs.readFileSync(path.join(source,'desktop/mods.json')));
const mod=catalog.mods.find(m=>m.id==='production-pr16');
assert.ok(mod);assert.ok(require(path.join(base,'desktop/updates.cjs')).older(oldMeta.version,meta.version)||oldMeta.version===meta.version);
const snapshot=require('node:child_process').execFileSync('git',['show',mod.commit+':Dzikie_Ziemie_Native.html'],{cwd:source,maxBuffer:33554432});
assert.equal(require('node:crypto').createHash('sha256').update(snapshot).digest('hex'),mod.sha256);
const oldHasHUD=fs.readFileSync(path.join(base,'Dzikie_Ziemie_Native.html'),'utf8').includes('id="gamePanel"');
const newHasHUD=fs.readFileSync(path.join(source,'Dzikie_Ziemie_Native.html'),'utf8').includes('id="gamePanel"');
const oldHasCraft=fs.readFileSync(path.join(base,'Dzikie_Ziemie_Native.html'),'utf8').includes('const MOD_RECIPES=');
const newHasAdmin=fs.readFileSync(path.join(source,'Dzikie_Ziemie_Native.html'),'utf8').includes('id="localModeSelect"');
const newHasCraft=fs.readFileSync(path.join(source,'Dzikie_Ziemie_Native.html'),'utf8').includes('const MOD_RECIPES=');
/** Check the exact release bytes for embedded models. */
function hasTreeModels(root){return /\bconst TreeModels\s*=/.test(fs.readFileSync(path.join(root,'Dzikie_Ziemie_Native.html'),'utf8'));}
const oldHasTrees=hasTreeModels(base),newHasTrees=hasTreeModels(source);
const key=mod.id+'--'+mod.commit;
const received=[];
/** Supply the exact release and pinned snapshot bytes, without touching live main during tests. */
global.fetch=async url=>{
 const prefix='https://raw.githubusercontent.com/sliferek2-cmyk/vg2_dzikieziemie/';
 assert.ok(url.startsWith(prefix),url);
 const name=url.slice(prefix.length);received.push(name);
 if(name==='main/desktop/update.json')return new Response(JSON.stringify(meta));
 if(name==='main/desktop/mods.json')return new Response(JSON.stringify(catalog));
 if(name===mod.commit+'/Dzikie_Ziemie_Native.html')return new Response(snapshot);
 const relative=name.replace(/^main\//,'');
 if(name.startsWith('main/')&&Object.hasOwn(meta.files,relative))return new Response(fs.readFileSync(path.join(source,relative)));
 throw Error('Unexpected request: '+url);
};
const guard=setTimeout(()=>{console.error('Release smoke timeout',phase);app.exit(1);},150000);
let stable,child,pages=0,confirmCount=0;
/** Simulate the affirmative click in the native deletion confirmation dialog. */
dialog.showMessageBox=async(win,options)=>{
 assert.equal(win,stable);assert.match(options.message,/Usunąć MOD/);assert.equal(options.defaultId,0);confirmCount++;
 return {response:1,checkboxChecked:false};
};
/** Poll the actual Electron page, tolerating navigation during window creation. */
async function until(predicate,label){
 for(let i=0;i<200;i++){
  try{const result=await predicate();if(result)return result;}catch{/* Page still loading. */}
  await new Promise(resolve=>setTimeout(resolve,100));
 }
 throw Error('Timed out: '+label);
}
/** Evaluate a script in the stable renderer only. */
function run(code){return stable.webContents.executeJavaScript(code,true);}
/** Evaluate a script in the separate mod window. */
function modRun(code){return child.webContents.executeJavaScript(code,true);}
/** Wait for the mod's actual world and profile, then complete the character creator. */
async function launchMod(){
 child=null;
 await until(()=>run("!!document.querySelector('[data-mod-action=launch]')&&!document.querySelector('[data-mod-action=launch]').disabled"),'MOD launch button');
 const outcome=await run(`(()=>{const button=document.querySelector('[data-mod-action=launch]'),original=button.onclick;let result;button.onclick=e=>(result=original(e));button.click();return result;})()`);
 assert.equal(outcome?.running,key,JSON.stringify(outcome));
 try{await until(()=>child&&!child.isDestroyed()&&!child.webContents.isLoading()&&modRun('typeof me==="function"&&!!me()'),'MOD world');}
 catch(error){
  console.error('MOD diagnostic',await run('desktopGame.mods("status")'),child&&!child.isDestroyed()?await modRun('({url:location.href,ready:document.readyState,loading:document.getElementById("loading")?.textContent,me:typeof me})'):null);
  throw error;
 }
 assert.notEqual(child.webContents.session,stable.webContents.session);
 assert.equal(await modRun('typeof desktopGame'),'undefined');
 assert.equal(await modRun('typeof require'),'undefined');
 assert.equal(await modRun('online'),false);
 await modRun("if(!document.getElementById('joinModal').hidden)document.getElementById('joinBtn').click();true");
}
/** Close the test window without stopping the stable application. */
async function closeMod(){
 child.close();
 await until(()=>run('desktopGame.mods("status").then(s=>!s.running)'),'MOD closed');
}
/** Download a snapshot using the real menu button. */
async function installMod(){
 await until(()=>run("!!document.querySelector('[data-mod-action=install]')&&!document.querySelector('[data-mod-action=install]').disabled"),'MOD install button');
 await run("document.querySelector('[data-mod-action=install]').click();true");
 await until(()=>run("!!document.querySelector('[data-mod-action=launch]')&&!document.querySelector('[data-mod-action=launch]').disabled"),'MOD installed');
}
/** Exercise the confirmation UI, storage deletion and removal of the local snapshot. */
async function removeMod(){
 await until(()=>run("!!document.querySelector('[data-mod-action=remove]')&&!document.querySelector('[data-mod-action=remove]').disabled"),'MOD remove button');
 await run("document.querySelector('[data-mod-action=remove]').click();true");
 await until(()=>run("desktopGame.mods('status').then(s=>s.items.some(m=>m.key==="+JSON.stringify(key)+"&&!m.installed))"),'MOD removed');
 assert.equal(fs.existsSync(path.join(profile,'game-mods',key)),false);
}
/** Drive a complete install/play/save/reopen/remove/reinstall cycle in the real UI. */
async function exerciseMods(){
 await run("document.querySelector('#quality').value='cpu';document.getElementById('openMods').click();true");
 await installMod();
 await launchMod();assert.notEqual(await modRun('me().pack.wood'),9);
 await modRun('me().pack.wood=42;save(true);true');
 child.webContents.session.flushStorageData();
 await closeMod();
 await launchMod();assert.equal(await modRun('me().pack.wood'),42);
 await closeMod();await removeMod();assert.equal(confirmCount,1);
 await installMod();await launchMod();assert.notEqual(await modRun('me().pack.wood'),42);
 await closeMod();await removeMod();assert.equal(confirmCount,2);
 await run("document.getElementById('closeMods').click();true");
 console.log('PASS isolated MOD install, independent save, reopen, confirmed removal, clean reinstall');
}
/** Select an independent mode in the actual stable creator and resume the renderer. */
async function chooseStable(kind){
 await run('(()=>{const s=document.getElementById("localModeSelect");s.value='+JSON.stringify(kind)+';s.dispatchEvent(new Event("change",{bubbles:true}));document.getElementById("joinBtn").click();return true})()');
 await until(()=>run('document.getElementById("joinModal").hidden&&!!me()'),'stable mode selected');
 assert.equal(await run('G.admin(state,me())'),kind==='admin');
}
/** Confirm the actual desktop panel cannot clip its construction controls at full stock. */
async function assertAdminPanelLayout(){
 const layout=await run('(()=>{const p=document.getElementById("gamePanel"),r=document.getElementById("resources"),s=document.getElementById("side");const pr=p.getBoundingClientRect(),rr=r.getBoundingClientRect(),sr=s.getBoundingClientRect();return {count:r.children.length,summary:rr.height,space:sr.height,top:sr.top,bottom:sr.bottom,panelBottom:pr.bottom,panelScroll:p.scrollTop}})()');
 assert.ok(layout.count>=70&&layout.summary<=129&&layout.space>=100&&layout.top<layout.bottom&&layout.bottom<=layout.panelBottom+1&&layout.panelScroll===0,JSON.stringify(layout));
}
/** Exercise Admin on the freshly updated stable game and preserve the original survival save. */
async function exerciseStableAdmin(){
 assert.equal(await run('G.admin(state,me())'),false);
 assert.equal(await run('me().pack.wood'),9);
 await run('document.getElementById("localModeBtn").click();true');await chooseStable('admin');
 assert.equal(await run('Object.keys(G.L.WEIGHTS).every(k=>me().pack[k]===1000)&&G.packLimit(state,me())===Infinity'),true);
 await run('document.dispatchEvent(new KeyboardEvent("keydown",{code:"KeyB",key:"b"}));true');
 await assertAdminPanelLayout();
 await run('document.querySelector("#side [data-mode=build][data-item=woodtable]").click();true');
 assert.equal(await run('view.cameraMode==="third"&&document.getElementById("gamePanel").hidden'),true);
 const point=await run('(()=>{view.camera(me());const p=view.project([17,height(17,14)+.015,14]),r=canvas.getBoundingClientRect();return {x:Math.round(p.x+r.left),y:Math.round(p.y+r.top)};})()');
 stable.webContents.sendInputEvent({type:'mouseMove',...point});stable.webContents.sendInputEvent({type:'mouseDown',button:'left',clickCount:1,...point});stable.webContents.sendInputEvent({type:'mouseUp',button:'left',clickCount:1,...point});
 await until(()=>run('G.cell(state,17,14).structure==="woodtable"'),'stable Admin mouse construction');
 assert.equal(await run('me().pack.wood'),997);
 await run('document.dispatchEvent(new KeyboardEvent("keydown",{code:"KeyB",key:"b"}));document.querySelector("#side [data-mode=build][data-item=stonewall]").click();document.dispatchEvent(new KeyboardEvent("keydown",{code:"KeyB",key:"b"}));document.querySelector("#adminPlacementGrid [data-place-x=\\"18\\"][data-place-y=\\"13\\"]").click();true');
 await until(()=>run('G.cell(state,18,13).structure==="stonewall"'),'stable Admin grid construction');
 await run('document.getElementById("adminSupply").click();true');await until(()=>run('me().pack.wood===1000'),'stable restock');
 await run('document.getElementById("localModeBtn").click();true');await chooseStable('survival');
 assert.equal(await run('me().pack.wood===9&&!G.cell(state,17,14).structure&&!G.cell(state,18,13).structure&&G.packLimit(state,me())===600'),true);
 await run('document.getElementById("localModeBtn").click();true');await chooseStable('admin');
 assert.equal(await run('me().pack.wood===1000&&G.cell(state,17,14).structure==="woodtable"&&G.cell(state,18,13).structure==="stonewall"'),true);
 await run('document.getElementById("localModeBtn").click();true');await chooseStable('survival');
 assert.equal(await run('me().pack.wood'),9);
 assert.equal(await run('me().pack.brick_q1===2&&me().specialty==="ceramics"&&me().practice.ceramics===8'),true);
 assert.equal(await run('JSON.parse(localStorage.getItem(ADMIN_SAVE)).adminSandbox===true&&!JSON.parse(localStorage.getItem(SAVE)).adminSandbox'),true);
 console.log('PASS stable Admin: real mouse and grid construction, restock, switch, persistent isolated saves');
}
/** Test the stable launcher, migration and rollback across separate Electron processes. */
async function stablePage(){
 try{
  pages++;
  if(pages===1){
   const status=await run('desktopGame.updates("status")');
   assert.equal(status.version,phase==='updated'?meta.version:oldMeta.version);
   if(phase==='install'){
    await until(()=>run('desktopGame.updates("status").then(s=>s.pending)'),'download verified');
    const changed=Object.keys(meta.files).filter(name=>oldMeta.files[name]!==meta.files[name]).sort();
    assert.deepEqual([...new Set(received.filter(n=>n.startsWith('main/')&&n!=='main/desktop/update.json').map(n=>n.slice(5)))].sort(),changed);
    assert.ok(changed.includes('Dzikie_Ziemie_Native.html'));
    assert.ok(!received.includes('main/desktop/main.cjs'));
   }
   if(phase==='restored')assert.equal(status.auto,false);
   if(phase==='updated'){assert.ok(status.back);await exerciseMods();}
   await run("document.querySelector('#quality').value='cpu';document.getElementById('solo').click();true");
  }else if(pages===2){
   await run("if(!document.getElementById('joinModal').hidden)document.getElementById('joinBtn').click();true");
   await until(()=>run('!!me()&&joined&&frameCount>0'),'stable world');
   if(phase==='install')await run('me().pack.wood=9;save(true);true');
   assert.equal(await run('me().pack.wood'),9);
   assert.equal(await run('typeof TreeModels!=="undefined"'),phase==='updated'?newHasTrees:oldHasTrees);
   if(phase==='updated'&&newHasTrees)assert.deepEqual(await run('TreeModels.assets.map(a=>a.name)'),['Pine_4','CommonTree_5','PalmTree_1']);
   if(phase==='updated')assert.equal(await run("typeof G.Processing.enqueue"),'function');
   const hasCraft=phase==='updated'?newHasCraft:oldHasCraft;
   if(phase==='updated'){
    assert.equal(await run("!!G.Processing.MOD_RECIPES"),hasCraft);
    if(newHasCraft){
     assert.equal(await run('Object.keys(G.Processing.MOD_RECIPES).length'),19);
     assert.ok(await run('me().thirst>90&&me().thirst<=100'));
     assert.equal(await run('me().practice.ceramics'),0);
     assert.equal(await run('me().pack.brick_q1'),0);
     await run("me().practice.ceramics=8;me().specialty='ceramics';me().pack.brick_q1=2;me().thirst=60;save(true);true");
    }
   }
   if(phase==='restored'&&newHasCraft){
    assert.equal(await run('me().pack.brick_q1'),2);assert.equal(await run('me().specialty'),'ceramics');
   }
   const hasHUD=phase==='updated'?newHasHUD:oldHasHUD;
   assert.equal(await run("!!document.getElementById('gamePanel')"),hasHUD);
   if(hasHUD){
    assert.equal(await run("document.getElementById('gamePanel').hidden"),true);
    await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'KeyI',key:'i'}));true");
    assert.equal(await run("tab==='storage'&&!document.getElementById('gamePanel').hidden"),true);
    await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'Escape',key:'Escape'}));true");
    assert.equal(await run("document.getElementById('gamePanel').hidden"),true);
   }
   if(phase==='updated'&&newHasAdmin)await exerciseStableAdmin();
   stable.webContents.session.flushStorageData();
   await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'F10',key:'F10'}));true");
  }else{
   if(phase==='updated'){
    await run("document.getElementById('back').click();true");
    await until(()=>run('desktopGame.updates("status").then(s=>s.pending)'),'rollback staged');
   }
   clearTimeout(guard);console.log('PASS actual release',phase,'stable save preserved, menu and world');stable.close();
  }
 }catch(e){console.error(e);clearTimeout(guard);app.exit(1);}
}
app.on('browser-window-created',(_,win)=>{
 if(!stable){stable=win;win.webContents.on('did-finish-load',stablePage);}
 else{child=win;win.webContents.on('did-fail-load',(_,code,description,url)=>console.error('MOD load failed',code,description,url));win.webContents.on('console-message',details=>{if(details.level==='error'||details.level===3)console.error('MOD renderer',details.message);});win.webContents.on('render-process-gone',(_,details)=>console.error('MOD renderer exited',details));}
});
require(path.join(base,'desktop/main.cjs'));
