/* Run three fresh Electron processes against one isolated test profile. */
'use strict';
const {app}=require('electron'),assert=require('node:assert/strict');
const path=require('node:path'),fs=require('node:fs');
const [root,profile,phase]=process.argv.slice(-3);
assert.ok(['install','updated','restored'].includes(phase));
assert.ok(path.basename(profile).startsWith('test-sync-'));
fs.mkdirSync(profile,{recursive:true});
app.setPath('userData',path.resolve(profile));
const base=path.resolve(root),{digest}=require(path.join(base,'desktop/updates.cjs'));
const next=JSON.parse(fs.readFileSync(path.join(base,'desktop/update.json')));
const script=fs.readFileSync(path.join(base,'desktop/menu.js'),'utf8')+'\ndocument.title="Nowy projekt";';
const bundledVersion=next.version;
next.version=next.version.split('.').map((n,i)=>i===2?Number(n)+1:n).join('.');
next.files['desktop/menu.js']=digest(script);
const received=[];
// Replace the transport in this test process only. No production test URL.
global.fetch=async url=>{
 assert.ok(url.startsWith('https://raw.githubusercontent.com/sliferek2-cmyk/vg2_dzikieziemie/main/'));
 const name=url.split('/main/')[1];received.push(name);
 if(name==='desktop/update.json')return new Response(JSON.stringify(next));
 if(name==='desktop/menu.js')return new Response(script);
 throw Error('Unexpected request: '+url);
};
const timeout=setTimeout(()=>app.exit(1),90000);
let pages=0;
app.on('browser-window-created',(_,win)=>{
 const wc=win.webContents;
 const run=code=>wc.executeJavaScript(code,true);
 wc.on('did-finish-load',async()=>{
  try{
   if(++pages===1){
    const status=await run('desktopGame.updates("status")');
    assert.equal(status.version,phase==='updated'?next.version:bundledVersion);
    assert.equal(await run('document.title==="Nowy projekt"'),phase==='updated');
    if(phase==='install'){
     for(let i=0;i<60&&!await run('desktopGame.updates("status").then(s=>s.pending)');i++)await new Promise(r=>setTimeout(r,100));
     assert.deepEqual(received,['desktop/update.json','desktop/menu.js']);
     assert.ok((await run('desktopGame.updates("status")')).pending);
    }
    if(phase==='restored')assert.equal(status.auto,false);
    await run("document.getElementById('quality').value='cpu';document.getElementById('solo').click();true");
   }else if(pages===2){
    if(phase==='install')await run('me().pack.wood=9;save(true);true');
    assert.equal(await run('me().pack.wood'),9);
    await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'F10',key:'F10'}));true");
   }else{
    if(phase==='updated'){
     await run("document.getElementById('back').click();true");
     assert.ok((await run('desktopGame.updates("status")')).pending);
    }
    clearTimeout(timeout);console.log('PASS',phase,'world preserved',received);win.close();
   }
  }catch(e){console.error(e);app.exit(1);}
 });
});
require(path.join(base,'desktop/main.cjs'));
