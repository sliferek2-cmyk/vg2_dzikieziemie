/* Exercise window transitions and real Electron pointer lock in an isolated profile. */
'use strict';
const {app,screen}=require('electron'),assert=require('node:assert/strict');
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const root=path.resolve(process.argv.at(-1)),profile=fs.mkdtempSync(path.join(os.tmpdir(),'dz-screen-'));
app.setPath('documents',profile);app.setPath('userData',profile);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
setTimeout(()=>app.exit(1),100000);
app.on('browser-window-created',(_,win)=>{
 const wc=win.webContents,run=code=>wc.executeJavaScript(code,true);
 async function until(fn,label){
  for(let i=0;i<80;i++){if(await fn())return;await sleep(100);}
  throw Error('Timeout '+label);
 }
 const wait=code=>until(()=>run(code),code);
 function key(keyCode){for(const type of ['keyDown','keyUp'])wc.sendInputEvent({type,keyCode});}
 function click(x,y){
  wc.sendInputEvent({type:'mouseMove',x,y});
  for(const type of ['mouseDown','mouseUp'])wc.sendInputEvent({type,x,y,button:'left',clickCount:1});
 }
 async function apply(mode){
  await run("Field.open('video');document.querySelector('#pref-resolution').value='1280x720';document.querySelector('#pref-windowMode').value='"+mode+"';document.querySelector('#applyVideo').click();true");
  await wait("JSON.parse(localStorage.getItem('dz-field-v1')).cfg.windowMode==='"+mode+"'");
 }
 wc.on('did-finish-load',async()=>{
  try{
   win.focus();
   await wait("document.getElementById('windowBar')!==null");
   if(wc.getURL().includes('menu.html')){
    await apply('window');
    await until(()=>win.getBounds().width===Math.min(1280,screen.getPrimaryDisplay().workArea.width),'window size');
    await run("document.querySelector('#field').close();get('quality').value='cpu';get('quality').dispatchEvent(new Event('change'));get('solo').click();true");return;
   }
   await run("$('joinBtn').click();window.original=me();true");
   await wait("frameCount>0&&document.body.classList.contains('framed')");
   assert.equal(await run('canvas.getBoundingClientRect().top'),32);
   await apply('borderless');
   await wait("!Field.active()&&canvas.getBoundingClientRect().top===0");
   assert.equal(win.getBounds().width,screen.getPrimaryDisplay().workArea.width);
   await apply('fullscreen');
   await until(()=>win.isFullScreen(),'full screen');
   await sleep(350);key('F11');
   await until(()=>!win.isFullScreen(),'F11');
   await wait("JSON.parse(localStorage.getItem('dz-field-v1')).cfg.windowMode==='borderless'");
   await apply('window');
   await wait("!Field.active()&&canvas.getBoundingClientRect().top===32");
   assert.ok(await run('original===me()&&Field.scale(1920,1080,1)===1280/1920'));
   console.log('PASS framed, borderless, fullscreen, F11, resolution, retained player');
   win.focus();await sleep(300);
   click(500,350);await wait('document.pointerLockElement===canvas');
   for(const camera of ['first','third']){
    await run("setCamera('"+camera+"');window.beforeYaw=view.yaw;true");
    if(process.env.DZ_RELATIVE_TEST){
     const {execFile}=require('node:child_process');
     await require('node:util').promisify(execFile)(process.env.DZ_RELATIVE_TEST,[camera]);
    }else{
     await run("for(let i=0;i<60;i++)document.dispatchEvent(new MouseEvent('mousemove',{buttons:2,movementX:80}));true");
    }
    await wait('Math.abs(view.yaw-beforeYaw)>6.28&&document.pointerLockElement===canvas');
    console.log('PASS continuous rotation',camera,await run('view.yaw-beforeYaw'));
   }
   await run("setCamera('third');document.dispatchEvent(new MouseEvent('mousemove',{movementX:6000,movementY:-6000}));true");
   assert.ok(await run('mouse.x===canvas.clientWidth-1&&mouse.y===0'));
   key('Tab');await wait("!document.pointerLockElement&&!$('gamePanel').hidden");
   key('Tab');await wait("$('gamePanel').hidden");
   await sleep(1500);click(500,350);await wait('document.pointerLockElement===canvas');
   await run("window.dispatchEvent(new Event('blur'));true");
   await wait('!document.pointerLockElement&&!pressed.size');
   console.log('PASS FPP capture, TPP cursor bounds, Tab, reacquire, blur');
   await run("G.toggleAdmin(state,true);selectMode('build','wall');true");
   await sleep(1400);click(480,350);await wait('document.pointerLockElement===canvas');
   key('Escape');await wait("mode==='interact'&&!Field.active()");
   await run("selectMode('build','woodtable');clickAt({x:17,y:14});true");
   key('E');await wait("processingTarget?.station==='woodtable'&&!document.pointerLockElement");
   await run("document.querySelector('[data-p-action=target][data-recipe=boards]').click();true");
   await wait("!!$('stationAmount')?.open");
   await run("$('stationAmount').querySelector('input').value=me().pack.plank+3;$('stationAmount').querySelector('button').click();true");
   await wait("G.cell(state,17,14).products?.plank===3 && me().pack.plank===1000");
   await run("refreshProcessing();document.querySelector('[data-p-action=take][data-item=plank]').click();true");
   await wait("me().pack.plank===1003");
   key('Escape');await wait("!processingTarget&&!Field.active()");
   console.log('PASS Escape while captured, station shortcut, desktop target order and output');app.exit(0);
  }catch(e){console.error(e);app.exit(1);}
 });
});
require(path.join(root,'desktop/main.cjs'));
