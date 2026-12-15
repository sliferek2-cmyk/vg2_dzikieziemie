/* Shared camera and accessible, deterministic creator controls. */
'use strict';
const CreatorStudio=(()=>{
 let mode='body',editable=true,redraw=()=>{},readLook=()=>({}),applyLook=()=>{},baseline={};
 const el=id=>document.getElementById(id);
 /** Wrap a finite angle to the slider interval, preserving both endpoints. */
 function normalizeAngle(value){
  if(!Number.isFinite(value))return 0;
  if(value>=-180&&value<=180)return Math.round(value);
  return Math.round(((value+180)%360+360)%360-180);
 }
 /** Camera in normalized game units, shared by procedural and rigged previews. */
 function camera(width=520,height=600){
  const face=mode==='face';
  return {mode,centerY:face?.825:.48,scale:Math.min(height*(face?1.95:.86),width*(face?2.45:1.50)),width,height};
 }
 /** Build a new selection using only the currently supported appearance values. */
 function randomLook(look,random=Math.random){
  return Object.fromEntries(Object.entries(look).map(([key,values])=>[key,Math.min(values.length-1,Math.max(0,Math.floor(random()*values.length)))]));
 }
 /** Synchronize the slider, angle readout and exact preset buttons without changing appearance. */
 function syncAngle(value){
  const angle=normalizeAngle(value);
  el('rotate').value=String(angle);el('creatorAngle').value=angle+'°';
  el('creatorFront').setAttribute('aria-pressed',String(angle===0));
  el('creatorProfile').setAttribute('aria-pressed',String(Math.abs(angle)===90));
  el('creatorBack').setAttribute('aria-pressed',String(Math.abs(angle)===180));
  return angle;
 }
 /** Set rotation and redraw the actual model. */
 function setAngle(value){const angle=syncAngle(value);redraw();return angle;}
 /** Choose a camera without changing appearance or the authoritative actor. */
 function setMode(next){
  mode=next==='face'?'face':'body';
  el('creatorBody').setAttribute('aria-pressed',String(mode==='body'));
  el('creatorFace').setAttribute('aria-pressed',String(mode==='face'));
  redraw();
 }
 /** Expose only functional appearance controls for a fixed-look imported model. */
 function setAppearanceEditable(value,note=''){
  editable=!!value;
  const status=el('creatorModelNote');
  status.textContent=note;status.hidden=!note;
  el('options').querySelectorAll('button,select,input').forEach(control=>{control.disabled=!editable;});
  el('creatorRandom').disabled=el('creatorReset').disabled=!editable;
 }
 /** Apply validated appearance controls without changing the saved name or world. */
 function restore(){if(editable)applyLook({...baseline});}
 /** Choose a supported appearance and redraw once. */
 function randomize(){if(editable)applyLook(randomLook(G.LOOK));}
 /** Bind pointer, keyboard, slider and camera controls; repeated opens replace handlers. */
 function bind(render,{getLook=()=>({}),setLook=()=>{}}={}){
  redraw=render;readLook=getLook;applyLook=setLook;baseline={...readLook()};
  mode='body';
  const surface=el('portrait'),slider=el('rotate');
  let drag=null;
  slider.oninput=()=>setAngle(Number(slider.value));
  surface.onpointerdown=e=>{
   if(e.button!==0)return;
   drag={id:e.pointerId,x:e.clientX,angle:Number(slider.value)};
   surface.setPointerCapture(e.pointerId);
  };
  surface.onpointermove=e=>{if(drag?.id===e.pointerId)setAngle(drag.angle+(e.clientX-drag.x)*.8);};
  /** Cancel a completed, lost or interrupted pointer gesture. */
  const stop=()=>{drag=null;};
  surface.onpointerup=surface.onpointercancel=surface.onlostpointercapture=stop;
  surface.onkeydown=e=>{
   if(!['ArrowLeft','ArrowRight','Home'].includes(e.key))return;
   e.preventDefault();setAngle(e.key==='Home'?0:Number(slider.value)+(e.key==='ArrowRight'?15:-15));
  };
  el('creatorBody').onclick=()=>setMode('body');
  el('creatorFace').onclick=()=>setMode('face');
  el('creatorRandom').onclick=randomize;
  el('creatorReset').onclick=restore;
  el('creatorFront').onclick=()=>setAngle(0);
  el('creatorProfile').onclick=()=>setAngle(90);
  el('creatorBack').onclick=()=>setAngle(180);
  setAppearanceEditable(true);
  syncAngle(0);
  el('creatorBody').setAttribute('aria-pressed','true');el('creatorFace').setAttribute('aria-pressed','false');
 }
 return {normalizeAngle,camera,randomLook,syncAngle,setAngle,setMode,setAppearanceEditable,restore,randomize,bind};
})();
if(typeof module!=='undefined'&&module.exports)module.exports=CreatorStudio;
