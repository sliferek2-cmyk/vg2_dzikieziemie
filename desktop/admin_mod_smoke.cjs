/* Exercise the exact candidate HTML through the stable Electron MOD manager, not a fake game window. */
'use strict';
const {app,dialog}=require('electron'),assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path');
const [stage,source,profile,snapshot,commit,oldSnapshot,oldCommit]=process.argv.slice(-7);
assert.ok(/^[a-f0-9]{40}$/.test(commit));assert.ok(path.basename(profile).startsWith('test-sync-'));
fs.mkdirSync(profile,{recursive:true});app.setPath('userData',path.resolve(profile));
const {digest}=require(path.join(path.resolve(source),'desktop/mods.cjs'));
const bytes=fs.readFileSync(snapshot),meta=JSON.parse(fs.readFileSync(path.join(stage,'desktop/update.json')));
const mod={id:'admin-survival',title:'Admin / Survival — test',description:'Separate local test world',commit,sha256:digest(bytes),testOnly:true,promotable:false,revision:1};
mod.revision=2;mod.updatesFrom=[oldCommit];const oldBytes=fs.readFileSync(oldSnapshot),oldMod={...mod,commit:oldCommit,sha256:digest(oldBytes),revision:1};delete oldMod.updatesFrom;
const key=mod.id+'--'+mod.commit,oldKey=oldMod.id+'--'+oldCommit;
let stable,child,pages=0,connected=true,confirmCount=0,offerUpdate=false,tamper=false;
const guard=setTimeout(()=>{console.error('Admin MOD smoke timeout',pages);app.exit(1);},150000);
/** Provide immutable candidate bytes and the stable manifest; reject all unexpected requests. */
global.fetch=async url=>{
 if(!connected)throw Error('offline test');
 const prefix='https://raw.githubusercontent.com/sliferek2-cmyk/vg2_dzikieziemie/';
 assert.ok(url.startsWith(prefix),url);const name=url.slice(prefix.length);
 if(name==='main/desktop/update.json')return new Response(JSON.stringify(meta));
 if(name==='main/desktop/mods.json')return new Response(JSON.stringify({schema:1,mods:offerUpdate?[oldMod,mod]:[oldMod]}));
 if(name===oldCommit+'/Dzikie_Ziemie_Native.html')return new Response(oldBytes);
 if(name===commit+'/Dzikie_Ziemie_Native.html')return new Response(tamper?Buffer.concat([bytes,Buffer.from('bad')]):bytes);
 throw Error('Unexpected request: '+url);
};
/** Affirm the actual confirmation only for the selected test MOD. */
dialog.showMessageBox=async(win,options)=>{
 assert.equal(win,stable);assert.match(options.message,/Usunąć MOD|Aktualiz|Zaktualiz/);confirmCount++;
 return{response:1,checkboxChecked:false};
};
/** Poll the actual app UI while it loads or renders. */
async function until(fn,label){for(let i=0;i<200;i++){try{const v=await fn();if(v)return v;}catch{}await new Promise(r=>setTimeout(r,100));}throw Error('Timed out: '+label);}
/** Evaluate code only in the stable launcher or stable game. */
function run(code){return stable.webContents.executeJavaScript(code,true);}
/** Evaluate code only in the isolated candidate window. */
function modRun(code){return child.webContents.executeJavaScript(code,true);}
/** Click the real catalogue control and await its IPC result. */
async function action(name,target=key){
 const q=JSON.stringify('[data-mod-action="'+name+'"][data-mod-key="'+target+'"]');
 await until(()=>run('!!document.querySelector('+q+')&&!document.querySelector('+q+').disabled'),'action '+name);
 return run('(()=>{const b=document.querySelector('+q+'),handler=b.onclick;let result;b.onclick=e=>(result=handler(e));b.click();return result;})()');
}
/** Launch in the isolated persistent session with no stable IPC or Node privileges. */
async function launch(target=key){
 child=null;const result=await action('launch',target);assert.equal(result.running,target,JSON.stringify(result));
 await until(()=>child&&!child.isDestroyed()&&!child.webContents.isLoading()&&modRun('typeof me==="function"&&!!me()'),'MOD world');
 assert.notEqual(child.webContents.session,stable.webContents.session);
 assert.equal(await modRun('typeof desktopGame'),'undefined');assert.equal(await modRun('typeof require'),'undefined');assert.equal(await modRun('online'),false);
}
/** Select a real mode and enter via the creator. */
async function choose(kind){
 await modRun('(()=>{const select=document.getElementById("localModeSelect");select.value='+JSON.stringify(kind)+';select.dispatchEvent(new Event("change",{bubbles:true}));document.getElementById("joinBtn").click();return true;})()');
 await until(()=>modRun('document.getElementById("joinModal").hidden'),'creator closed');
 assert.equal(await modRun('G.admin(state,me())'),kind==='admin');
}
/** Close a test world without changing or restarting the stable game. */
async function close(){child.close();await until(()=>run('desktopGame.mods("status").then(s=>!s.running)'),'MOD closed');}
/** Test candidate install, local mode switching, offline reopen and confirmed removal. */
async function exercise(){
 await run("document.querySelector('#quality').value='cpu';document.getElementById('openMods').click();true");
 const installed=await action('install',oldKey);assert.ok(installed.items.some(m=>m.key===oldKey&&m.installed));
 connected=false;await launch(oldKey);assert.equal(await modRun('G.L.weight(me().pack)'),0);
 await choose('survival');
 await modRun('G.receive(state,me(),{kind:"wood",amount:7});save(true);document.getElementById("localModeBtn").click();true');
 await choose('admin');
 await modRun('G.command(state,"local",{type:"act",mode:"build",item:"woodtable",x:17,y:14});G.tick(state,.1);refresh(true);save(true);true');
 assert.equal(await modRun('G.cell(state,17,14).structure'),'woodtable');assert.equal(await modRun('me().pack.wood'),997);
 child.webContents.session.flushStorageData();await close();
 connected=true;offerUpdate=true;
 await run('desktopGame.mods("refresh")');await until(()=>run('desktopGame.mods("status").then(s=>s.items.some(m=>m.key==='+JSON.stringify(oldKey)+'&&m.updateKey==='+JSON.stringify(key)+'))'),'compatible update');
 tamper=true;let status=await action('update',oldKey);assert.ok(!status.items.find(m=>m.key===key).installed);
 assert.ok(status.items.find(m=>m.key===oldKey).installed);
 tamper=false;status=await action('update',oldKey);
 assert.ok(status.items.find(m=>m.key===key).installed,JSON.stringify(status));assert.ok(status.items.find(m=>m.key===oldKey).installed);
 connected=false;await launch();assert.equal(await modRun('me().pack.wood'),7);await choose('admin');
 assert.equal(await modRun('me().pack.wood'),997);assert.equal(await modRun('G.cell(state,17,14).structure'),'woodtable');
 // Real DOM button click followed by a real terrain pointer event in the Electron renderer.
 await modRun('document.querySelector("[data-tab=build]").click();document.querySelector("[data-mode=build][data-item=stonewall]").click();true');
 assert.equal(await modRun('view.cameraMode'),'third');
 const point=await modRun('(()=>{view.camera(me());const p=view.project([18,height(18,13)+.015,13]),r=canvas.getBoundingClientRect();return {x:Math.round(p.x+r.left),y:Math.round(p.y+r.top)};})()');
 child.webContents.sendInputEvent({type:'mouseMove',...point});child.webContents.sendInputEvent({type:'mouseDown',button:'left',clickCount:1,...point});child.webContents.sendInputEvent({type:'mouseUp',button:'left',clickCount:1,...point});
 await until(()=>modRun('G.cell(state,18,13).structure==="stonewall"'),'real Electron terrain construction');
 await modRun('document.getElementById("adminSupply").click();true');
 await until(()=>modRun('me().pack.wood===1000'),'restock');
 await close();await action('remove');assert.ok(!fs.existsSync(path.join(profile,'game-mods',key)));
 // Old version and both of its saves still exist and are not changed by the update.
 await launch(oldKey);assert.equal(await modRun('me().pack.wood'),7);await choose('admin');assert.equal(await modRun('me().pack.wood'),997);assert.equal(await modRun('G.cell(state,18,13).structure===undefined'),true);await close();
 await action('remove',oldKey);
 connected=true;await action('install');await launch();
 assert.equal(await modRun('me().pack.wood'),0);await choose('admin');
 assert.equal(await modRun('G.cell(state,17,14).structure===undefined'),true);
 await close();await action('remove');assert.equal(confirmCount,5);
 await run('document.getElementById("closeMods").click();true');
 console.log('PASS real Electron MOD: revision 1 install, corrupt update rejected, revision 2 migration of both saves, mouse construction, old revision unchanged, offline, remove and clean reinstall');
}
/** Enter the stable app via the existing menu. */
async function enterStable(){await run("document.querySelector('#quality').value='cpu';document.getElementById('solo').click();true");}
/** Compare the stable save before and after the complete MOD lifecycle. */
async function stablePage(){
 try{
  pages++;
  if(pages===1){assert.equal((await run('desktopGame.updates("status")')).version,meta.version);await enterStable();}
  else if(pages===2||pages===4){
   await run("if(!document.getElementById('joinModal').hidden)document.getElementById('joinBtn').click();true");
   await until(()=>run('!!me()&&joined&&frameCount>0'),'stable world');
   if(pages===2){await run('G.receive(state,me(),{kind:"wood",amount:9});save(true);true');stable.webContents.session.flushStorageData();await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'F10',key:'F10'}));true");}
   else{assert.equal(await run('me().pack.wood'),9);assert.equal(await run('!!document.getElementById("localModeSelect")'),false);clearTimeout(guard);console.log('PASS stable game and save unchanged');stable.close();}
  }else if(pages===3){await exercise();await enterStable();}
 }catch(e){console.error(e);clearTimeout(guard);app.exit(1);}
}
app.on('browser-window-created',(_,win)=>{
 if(!stable){stable=win;win.webContents.on('did-finish-load',stablePage);}
 else{child=win;win.webContents.on('did-fail-load',(_,code,description,url)=>console.error('MOD load failed',code,description,url));win.webContents.on('render-process-gone',(_,details)=>console.error('MOD renderer exited',details));}
});
require(path.join(path.resolve(stage),'desktop/main.cjs'));
