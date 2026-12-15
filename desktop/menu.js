'use strict';
const get=id=>document.getElementById(id);
const art=document.querySelector('canvas'),ctx=art.getContext('2d'),clouds=new Image();
/** Paint the panorama and layers of misty fir trees at the current resolution. */
function paint(){
 const w=art.width=innerWidth,h=art.height=innerHeight;
 ctx.drawImage(clouds,0,0,w,h*1.35);
 const glow=ctx.createRadialGradient(w*.74,h*.42,0,w*.74,h*.42,w*.58);
 glow.addColorStop(0,'#fff6ca');glow.addColorStop(.33,'#fdd29a94');glow.addColorStop(1,'#667f8266');
 ctx.fillStyle=glow;ctx.fillRect(0,0,w,h);
 let seed=5;
 const random=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296);
 for(let layer=0;layer<7;layer++){
  ctx.fillStyle=['#afa895','#9c9886','#828776','#586e60','#334e47','#1b3530','#0b211f'][layer];
  for(let x=0;x<w+10;x+=3){
   const y=h*(.41+layer*.091+Math.sin(x/w*7+layer*.87)*.06+Math.cos(x/w*15+layer)*.025);
   ctx.fillRect(x,y,5,h);
   const size=(.006+layer**3*.0016)*h*(.18+random()*.87);
   ctx.beginPath();ctx.moveTo(x,y-size);
   for(let j=1;j<=12;j++){
    const r=size*j*.012*(.62+random()*.55),v=y-size+size*j/12;
    ctx.lineTo(x-r,v);ctx.lineTo(x+r,v);ctx.lineTo(x,v-size*.11);ctx.lineTo(x-r,v);
   }
   ctx.fill();
  }
 }
}
clouds.onload=paint;clouds.src=sky;
window.onresize=paint;
desktopGame.addresses().then(list=>get('info').textContent=list.length?'Twój adres LAN · '+list.join(' / '):'Gra solo działa bez internetu.');
for(const mode of ['solo','host','join'])get(mode).onclick=async()=>{
 get('info').textContent='Przygotowywanie świata…';
 get('info').textContent=await desktopGame.play(mode,get('ip').value.trim(),get('quality').value)||'';
};
get('quit').onclick=()=>desktopGame.quit();
/** Keep LAN messages and update messages independent. */
async function refreshUpdates(action='status',value){
 const api=desktopGame.updates;
 try{
  const s=await api(action,value);
  get('version').textContent='GITHUB　/　'+s.version+' · '+s.revision;
  get('auto').checked=s.auto;
  get('auto').disabled=s.busy;
  get('check').disabled=s.busy||s.pending;
  get('check').textContent=s.busy?'Sprawdzanie…':'Sprawdź i pobierz';
  get('restart').hidden=!s.pending;
  get('back').hidden=!s.back||s.pending;
  get('back').disabled=s.busy;
  get('syncStatus').textContent=s.message||(s.auto?'Automatyczne aktualizacje włączone.':'Sprawdzanie automatyczne wyłączone.');
 }catch{get('syncStatus').textContent='Aktualizacje niedostępne. Możesz grać offline.';}
}
get('check').onclick=()=>refreshUpdates('check');
get('auto').onchange=()=>refreshUpdates('auto',get('auto').checked);
get('restart').onclick=()=>refreshUpdates('restart');
get('back').onclick=()=>refreshUpdates('back');
refreshUpdates('ready');
setInterval(()=>refreshUpdates(),1200);
