/* Run with Electron against a staged game in a disposable profile. */
'use strict';
const {app}=require('electron'),assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const root=path.resolve(process.argv.at(-1)),profile=fs.mkdtempSync(path.join(os.tmpdir(),'dz-field-'));
app.setPath('documents',profile);app.setPath('userData',profile);
let page=0;
setTimeout(()=>app.exit(1),90000);
app.on('browser-window-created',(_,win)=>{
 const wc=win.webContents;
 const run=code=>wc.executeJavaScript(code,true);
 const sleep=ms=>new Promise(r=>setTimeout(r,ms));
 /** Wait for asynchronous game initialization or IPC response. */
 async function wait(code){
  for(let i=0;i<100;i++){if(await run(code))return;await sleep(100);}
  throw Error('Timeout '+code);
 }
 /** Optional review captures are stored outside the repo. */
 async function shot(name){
  if(!process.env.DZ_SHOTS)return;
  await sleep(200);
  fs.writeFileSync(path.join(process.env.DZ_SHOTS,name+'.png'),(await wc.capturePage()).toPNG());
 }
 wc.on('did-finish-load',async()=>{
  try{
   page++;console.log('UI',page,wc.getURL());
   if(page===1){
    win.setContentSize(1000,680);await shot('launcher');
    await run("get('optionsBtn').click();document.querySelector('#pref-map').click();Field.open('video');true");
    await shot('video');
    await run("Field.open('audio');document.querySelector('#pref-mute').click();Field.open('bug');true");
    await run("document.querySelector('#field button.gold:not(nav button)').click();true");
    assert.match(await run("document.querySelector('#field [role=status]').textContent"),/Dodaj/);
    await run("const desc=document.querySelector('#field textarea');desc.value='Mój błąd';desc.dispatchEvent(new Event('input'));document.querySelector('#field section .gold').click();true");
    await wait("document.querySelector('#field [role=status]').textContent.includes('.txt')");
    const folder=path.join(profile,'Dzikie Ziemie','raport błędów');
    assert.match(fs.readFileSync(path.join(folder,fs.readdirSync(folder)[0]),'utf8'),/Mój błąd/);
    await shot('report');
    await run("document.querySelector('#field').close();get('quality').value='cpu';get('quality').dispatchEvent(new Event('change'));get('solo').click();true");
   }else if(page===2){
    await wait("typeof joined!=='undefined'&&joined&&!!document.querySelector('#field')");
    await run("$('joinBtn').click();true");await wait('frameCount>0');
    assert.ok(await run("document.body.classList.contains('noMap')"));
    await run("me().pack.wood=37;document.dispatchEvent(new KeyboardEvent('keydown',{key:'Escape'}));true");
    assert.ok(await run('Field.active()'));
    const time=await run('state.time');await sleep(500);assert.equal(await run('state.time'),time);
    await run("Field.open('keys');document.querySelector('#field article button').click();document.dispatchEvent(new KeyboardEvent('keydown',{key:'s'}));true");
    assert.equal(await run("Field.key({key:'w'})"),'s');
    await run("Field.open('save');document.querySelectorAll('#field article')[1].querySelector('button').click();true");
    await shot('slots');
    assert.equal(await run("JSON.parse(localStorage.getItem(SAVE+'.1')).players.local.pack.wood"),37);
    await run("me().pack.wood=2;Field.home();true");
   }else if(page===3){
    assert.equal(await run("get('quality').value"),'cpu');
    await run("get('library').click();document.querySelectorAll('#field article')[2].querySelector('button').click();true");
   }else if(page===4){
    await wait("typeof joined!=='undefined'&&joined&&frameCount>0");
    assert.equal(await run('me().pack.wood'),37);
    assert.equal(await run("Field.key({key:'s'})"),'w');
    await run("Field.open('save');document.querySelectorAll('#field article')[1].lastChild.click();document.querySelector('#field section section button').click();true");
    assert.ok(await run("!!localStorage.getItem(SAVE+'.1')"));
    await run("document.querySelectorAll('#field article')[1].lastChild.click();document.querySelector('#field section .gold').click();document.querySelector('#field').close();switchLocalMode('admin');$('joinBtn').click();Field.open('save');true");
    assert.ok(await run("!localStorage.getItem(SAVE+'.1') && G.admin(state,me())"));
    await run("document.querySelectorAll('#field article')[1].querySelector('button').click();true");
    assert.ok(await run("JSON.parse(localStorage.getItem(ADMIN_SAVE+'.1')).adminSandbox && !localStorage.getItem(SAVE+'.1')"));
    console.log('PASS settings, remap, report, pause, slot and launcher restore');
    await run("document.querySelector('#field').close();Field.home();true");
   }else if(page===5){
    await run("get('newGame').click();document.querySelector('#field section .gold').click();true");
   }else{
    await wait("typeof joined!=='undefined'&&joined&&state.seed>0");
    assert.ok(await run("!G.admin(state,me())&&me().pack.wood===0&&JSON.parse(localStorage.getItem(SAVE+'.1')).players.local.pack.wood===37"));
    console.log('PASS New game preserves previous solo world');app.exit(0);
   }
  }catch(e){console.error(e);app.exit(1);}
 });
});
require(path.join(root,'desktop/main.cjs'));
