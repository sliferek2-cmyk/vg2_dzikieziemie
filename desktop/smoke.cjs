/* Launch with Electron against a staged local build. */
'use strict';
const {app}=require('electron'),assert=require('node:assert/strict');
const path=require('node:path');
const root=path.resolve(process.argv.at(-1));
let page=0;
const guard=setTimeout(()=>{console.error('Timeout',page);app.exit(1);},120000);
app.on('browser-window-created',(_,win)=>{
 const wc=win.webContents;
 console.log('WINDOW',root);win.on('closed',()=>console.log('closed'));wc.on('render-process-gone',(_,d)=>console.log('gone',d));wc.on('did-fail-load',(_,a,b,c)=>console.log(a,b,c));
 wc.on('console-message',(details)=>{if(details.level==='error')console.error(details.message);});
 wc.on('did-finish-load',async()=>{
  const run=code=>wc.executeJavaScript(code,true);
  try{
   page++;
   console.log('PAGE', page, wc.getURL());
   if(page===1||page===3){
    assert.equal(await run('typeof desktopGame.api'),'function');
    const mode=page===1?'solo':'host';
    await run("document.querySelector('#quality').value='cpu';document.getElementById('"+mode+"').click();true");
   }else{
    await run("document.getElementById('joinBtn').click();true");
    for(let i=0;i<60&&!await run('!!me() && joined && frameCount>0');i++)await new Promise(r=>setTimeout(r,150));
    assert.equal(await run('!!me() && joined && !!state.expedition && frameCount>0'),true);
    assert.equal(await run('online'),page===4);
    if(page===4&&await run('typeof G.admin==="function"')){
     assert.equal(await run('G.admin(state,me())'),false);
     assert.equal(await run('document.getElementById("localModeChoice").hidden&&document.getElementById("localModeBtn").hidden&&document.getElementById("adminSupply").hidden'),true);
     assert.equal(await run('switchLocalMode("admin")'),false);
    }
    await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'KeyI',key:'i'}));true");
    assert.equal(await run('tab'),'storage');
    if(await run("!!document.getElementById('gamePanel')")){
     assert.equal(await run("!document.getElementById('gamePanel').hidden"),true);
     assert.equal(await run("(()=>{const r=canvas.getBoundingClientRect(),bar=document.getElementById('windowBar')?.offsetHeight||0;return r.top===bar&&Math.abs(r.width-innerWidth)<2&&Math.abs(r.bottom-innerHeight)<2})()"),true);
     await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'Escape',key:'Escape'}));true");
     assert.equal(await run("document.getElementById('gamePanel').hidden"),true);
    }
    if(page===4){
     // The pause dialog blocks local commands but does not stop the authoritative LAN world.
     assert.equal(await run('typeof Field.open'),'function');
     await run("document.getElementById('pauseBtn').click();true");
     assert.equal(await run('Field.active()&&online'),true);
     const t=await run('state.time');
     for(let i=0;i<30&&await run('state.time')<=t;i++)await new Promise(r=>setTimeout(r,150));
     assert.ok(await run('state.time')>t,'LAN server time must keep progressing in the menu');
     assert.equal(await run("document.querySelector('#field nav small').textContent.includes('LAN')"),true);
     await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'Escape',key:'Escape'}));true");
     assert.equal(await run('Field.active()'),false);
     console.log('PASS LAN menu keeps server simulation active');
    }
    console.log('PASS',page===2?'solo':'LAN host',await run('view.backend'));
    if(page===2)await run("document.dispatchEvent(new KeyboardEvent('keydown',{code:'F10',key:'F10'}));true");
    else{clearTimeout(guard);win.close();}
   }
  }catch(error){console.error(error);app.exit(1);}
 });
});
require(path.join(root,'desktop/main.cjs'));
