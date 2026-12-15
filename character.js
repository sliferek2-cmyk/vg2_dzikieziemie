'use strict';
let draftLook;
/** Copy validated selections for offline or LAN play. */
function chosenLook(){return G.appearance(draftLook);}
/** Render unlocks independently from the overall character level. */
function talentButtons(a){
 return Object.entries(G.PERKS).map(([skill,label])=>{
  const locked=G.skill(a,skill)<15||a.talents[skill];
  return '<button data-action="talent" data-skill="'+skill+'" '+(locked?'disabled':'')+'>'+
    (a.talents[skill]?'✓ ':'')+G.SKILLS[skill]+' · '+label+'</button>';
 }).join('');
}

/** Render the same face and outfit as the game, with a portrait-sized depth buffer. */
function portrait(){
 const surface=$('portrait'),ctx=surface.getContext('2d');
 const rig=typeof view!=='undefined'&&view?.villagers?.ready?view.villagers:null;
 if(rig){
  const shown=rig.portrait(surface,Number($('rotate').value),CreatorStudio.camera(surface.width,surface.height),chosenLook());
  if(shown)return;
  $('creatorModelNote').textContent='Nie udało się odświeżyć teksturowanego podglądu. W grze działa ten sam zapis wyglądu.';
  $('creatorModelNote').hidden=false;
 }
 const mesh=new NativeMesh(),ground=height(17,13);
 nativeHuman(mesh,{x:17,y:13,look:chosenLook()},0,0,null,true);
 const angle=Number($('rotate').value)*Math.PI/180;
 const cos=Math.cos(angle),sin=Math.sin(angle);
 const img=ctx.createImageData(surface.width,surface.height);
 const depth=new Float32Array(img.width*img.height).fill(-Infinity);
 const camera=CreatorStudio.camera(surface.width,surface.height),scale=camera.scale;
 for(let i=0;i<mesh.a.length;i+=27){
  const points=[];
  for(let j=i;j<i+27;j+=9){
   const [x,y,z,nx,ny,nz]=mesh.a.slice(j,j+6);
   const screenX=(x-17)*cos+(z-13)*sin;
   const screenZ=(z-13)*cos-(x-17)*sin;
   const light=.63+.56*Math.max(0,ny*.55+(nz*cos-nx*sin)*.68-(nx*cos+nz*sin)*.46);
   points.push([surface.width/2+screenX*scale,surface.height/2-(y-ground-camera.centerY)*scale,screenZ,light]);
  }
  paintFaceTriangle(img,depth,points,mesh.a.slice(i+6,i+9));
 }
 ctx.putImageData(img,0,0);
}
/** Interpolate depth and lighting to resolve overlapping facial features. */
function paintFaceTriangle(img,depth,[a,b,c],rgb){
 const dx=b[0]-a[0],dy=b[1]-a[1],ex=c[0]-a[0],ey=c[1]-a[1];
 const determinant=dx*ey-dy*ex;
 if(Math.abs(determinant)<.001)return;
 const left=Math.max(0,Math.floor(Math.min(a[0],b[0],c[0])));
 const right=Math.min(img.width-1,Math.ceil(Math.max(a[0],b[0],c[0])));
 const top=Math.max(0,Math.floor(Math.min(a[1],b[1],c[1])));
 const bottom=Math.min(img.height-1,Math.ceil(Math.max(a[1],b[1],c[1])));
 for(let y=top;y<=bottom;y++)for(let x=left;x<=right;x++){
  const u=((x-a[0])*ey-(y-a[1])*ex)/determinant;
  const v=((y-a[1])*dx-(x-a[0])*dy)/determinant;
  const w=1-u-v;
  if(u<0||v<0||w<0)continue;
  const z=w*a[2]+u*b[2]+v*c[2],index=y*img.width+x;
  if(z<=depth[index])continue;
  depth[index]=z;
  const light=255*(w*a[3]+u*b[3]+v*c[3]);
  for(let channel=0;channel<3;channel++)img.data[4*index+channel]=rgb[channel]*light;
  img.data[4*index+3]=255;
 }
}
/** Select only controls that actually affect the current renderer. */
function creatorFields(rigged){
 return rigged?[
  ['Sylwetka i ubiór',[['body','Budowa ciała'],['coat','Kolor płaszcza']]],
  ['Twarz',[['face','Kształt twarzy'],['jaw','Szczęka'],['nose','Nos'],['skin','Odcień skóry']]],
  ['Włosy',[['haircut','Fryzura'],['hair','Kolor włosów']]]
 ]:[
  ['Wygląd podstawowy',[['face','Twarz'],['skin','Odcień skóry'],['style','Fryzura'],['hair','Włosy'],['beard','Zarost'],['coat','Strój']]]
 ];
}
/** Change the actual camera to the region being edited. */
function focusCreatorField(key){
 if(['body','coat'].includes(key))CreatorStudio.setMode('body');
 else if(['face','jaw','nose','skin','haircut','hair','style','beard'].includes(key))CreatorStudio.setMode('face');
 else portrait();
}
/** Construct a real, accessible appearance control with its supported palette. */
function creatorControl(key,label){
 const row=document.createElement('div');row.className='creator-field';
 const title=document.createElement('span');title.textContent=label;row.append(title);
 const values=G.LOOK[key],swatches=['skin','hair','coat'].includes(key);
 if(!swatches){
  const select=document.createElement('select');select.setAttribute('aria-label',label);select.dataset.look=key;
  values.forEach((v,i)=>select.add(new Option(v,i)));
  select.selectedIndex=draftLook[key];
  select.onchange=()=>{draftLook[key]=select.selectedIndex;focusCreatorField(key);};
  row.append(select);
 }else{
  const group=document.createElement('div');group.className='swatches';group.dataset.look=key;
  values.forEach((color,i)=>{
   const chip=document.createElement('button');chip.type='button';chip.style.setProperty('--paint','#'+color);
   chip.setAttribute('aria-label',label+' '+(i+1));chip.setAttribute('aria-pressed',String(i===draftLook[key]));chip.dataset.index=i;
   chip.onclick=()=>{group.children[draftLook[key]].setAttribute('aria-pressed','false');chip.setAttribute('aria-pressed','true');draftLook[key]=i;focusCreatorField(key);};
   group.append(chip);
  });
  row.append(group);
 }
 return row;
}
/** Display the same name and body selection that will enter the world. */
function updateCreatorIdentity(){
 const name=$('name').value.trim().slice(0,22)||'Wędrowiec';
 $('creatorIdentity').textContent=name;
}
/** Select an appearance group without scrolling away the name or hiding the camera controls. */
function selectCreatorGroup(index,changeCamera=true){
 const sections=[...$('options').querySelectorAll('.creator-group')];
 const buttons=[...$('options').querySelectorAll('[data-creator-tab]')];
 sections.forEach((section,i)=>section.hidden=i!==index);
 buttons.forEach((b,i)=>{b.setAttribute('aria-selected',String(i===index));b.tabIndex=i===index?0:-1;});
 if(changeCamera)CreatorStudio.setMode(index===0?'body':'face');
}
/** Construct keyboard-accessible appearance tabs. */
function creatorTabs(groups){
 const nav=document.createElement('nav');nav.className='creator-tabs';nav.setAttribute('role','tablist');nav.setAttribute('aria-label','Kategorie wyglądu');
 const labels=['Sylwetka','Twarz','Włosy'];
 groups.forEach((g,i)=>{
  const button=document.createElement('button');button.type='button';button.textContent=labels[i]||g[0];button.dataset.creatorTab=i;
  button.id='creator-tab-'+i;button.setAttribute('role','tab');button.setAttribute('aria-controls','creator-group-'+i);
  button.onclick=()=>selectCreatorGroup(i);
  button.onkeydown=e=>{
   if(!['ArrowLeft','ArrowRight','Home','End'].includes(e.key))return;e.preventDefault();
   const next=e.key==='Home'?0:e.key==='End'?groups.length-1:(i+(e.key==='ArrowRight'?1:-1)+groups.length)%groups.length;
   selectCreatorGroup(next);nav.children[next].focus();
  };
  nav.append(button);
 });
 return nav;
}
/** Bind the actual supported fields to the shared preview and existing save contract. */
function openCreator(){
 const saved=me(),rigged=!!(typeof view!=='undefined'&&view?.villagers?.ready&&view.villagers.design);
 draftLook=G.appearance(saved?.look||{hair:2,skin:1,coat:1});
 $('name').value=saved?.name||'Wędrowiec';$('name').oninput=updateCreatorIdentity;updateCreatorIdentity();
 $('worldMode').textContent=online?'Wspólny świat LAN':localMode==='admin'?'Admin/Test · osobny świat':'Survival · osada offline';
 $('localModeChoice').hidden=online;$('localModeSelect').value=online?'survival':localMode;
 $('options').replaceChildren();
 const groups=creatorFields(rigged);
 if(groups.length>1)$('options').append(creatorTabs(groups));
 for(const [i,[heading,fields]] of groups.entries()){
  const section=document.createElement('section');section.className='creator-group';section.id='creator-group-'+i;
  if(groups.length>1){section.setAttribute('role','tabpanel');section.setAttribute('aria-labelledby','creator-tab-'+i);}
  const h=document.createElement('h2');h.textContent=heading;section.append(h);
  for(const [key,label] of fields)section.append(creatorControl(key,label));
  $('options').append(section);
 }
 $('joinModal').hidden=false;
 CreatorStudio.bind(portrait,{getLook:chosenLook,setLook:applyCreatorLook,keys:groups.flatMap(([,fields])=>fields.map(([key])=>key))});
 CreatorStudio.setAppearanceEditable(true,rigged?'Dopasuj wygląd — zmiany są widoczne od razu.':'Tryb podstawowy — pełna personalizacja wymaga Three.js / WebGL 2.');
 if(groups.length>1)selectCreatorGroup(0,false);
 portrait();
}
/** Apply an appearance to the existing widgets, then render the same authoritative selection. */
function applyCreatorLook(look){
 draftLook=G.appearance(look);
 for(const field of $('options').querySelectorAll('[data-look]')){
  const key=field.dataset.look;
  if(field.tagName==='SELECT')field.selectedIndex=draftLook[key];
  else for(const chip of field.children)chip.setAttribute('aria-pressed',String(Number(chip.dataset.index)===draftLook[key]));
 }
 portrait();
}
/** Commit only the chosen character to the active world. */
async function enterWorld(){
 $('joinBtn').disabled=true;
 try{
  if(online){await joinOnline();return;}
  me().name=$('name').value.trim().slice(0,22)||'Wędrowiec';
  me().look=chosenLook();
  $('joinModal').hidden=true;
  save(true);refresh(true);canvas.focus();
 }finally{$('joinBtn').disabled=false;}
}

/** Display the next quality unlock and its fixed market cost. */
function gearButton(a){
 const next=(a.gear||0)+1;
 if(next>3)return '<small>Najwyższa jakość</small>';
 const locked=G.level(a.xp)<next*2;
 return '<button data-action="gear" '+(locked?'disabled':'')+'>Kup · '+G.QUAL[next]+
  ' · poziom '+next*2+' · '+next*8+' monet</button>';
}
