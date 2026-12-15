/* Local render data only. Coordinates, clock and occupancy come from the shared world. */
const Nature=(()=>{
 /** A planned layer is temporary, never inserted into the cell dictionary. */
 function plan(g,s,a,t,id,rotation){
  if(!t||!g.inside(t.x,t.y)||!Object.hasOwn(g.BUILD,id))return null;
  const {x,y}=t,def=g.BUILD[id],error=g.buildError(s,a,x,y,id)||g.actionRangeError(s,a,x,y);
  return {x,y,id,error,cell:{[def.layer]:def.layer==='structure'?id:true,rot:rotation%2}};
 }
 /** Use the exact construction mesh, tinted and raised slightly to avoid z-fighting. */
 function ghost(m,p){
  const first=m.a.length,old=m.material;
  m.material=12;
  structure(m,p.x,p.y,p.cell);
  const c=rgb(p.error?'ff5545':'50ffd0');
  for(let i=first;i<m.a.length;i+=9){
   m.a[i+1]+=.024;
   for(let j=0;j<3;j++)m.a[i+6+j]=c[j]*(.72+.5*m.a[i+6+j]);
  }
  for(const d of [-.47,.47]){
   m.box(p.x+d,height(p.x,p.y)+.07,p.y,.028,.03,.96,c);
   m.box(p.x,height(p.x,p.y)+.07,p.y+d,.96,.03,.028,c);
  }
  m.material=old;
 }
 /** Clear patches disappear when occupied by a site, a crop or a building. */
 function clear(g,s,x,z){
  if(!g.inside(x,z)||g.water(x,z))return false;
  const c=g.cell(s,x,z);
  return !(c.structure||c.floor||c.roof||c.crop||c.dug||c.node||c.site||c.encounter||c.wanderer);
 }
 /** Select deterministic patches near the observer, with distinct species per biome. */
 function patches(g,s,a){
  const out=[],cx=Math.round(a.x),cz=Math.round(a.y);
  for(let z=cz-7;z<=cz+7;z++)for(let x=cx-7;x<=cx+7;x++){
   if((x-a.x)**2+(z-a.y)**2>49||!clear(g,s,x,z))continue;
   const seed=g.hash(x,z,173+(s.seed||0)),biome=g.biome(x,z);
   const flower=seed<.32&&!(biome==='forest'&&g.climateProfile(s).snow>.05);
   const animal=(g.hash(x,z,87+(s.seed||0))<.045||!s.seed&&x===15&&z===10)&&clear(g,s,x+1,z)&&g.biome(x+1,z)===biome;
   if(flower||animal)out.push({x,z,seed,biome,flower,animal});
  }
  return out;
 }
 /** Fan-shaped leaves, flower petals and branching desert cacti. */
 function flora(m,x,z,biome,seed){
  const y=height(x,z),jungle=biome==='jungle',green=rgb(jungle?'328445':'65913c');
  if(biome==='desert'){
   const body=rgb('54835c'),h=.32+seed*.8;
   m.rod([x,y,z],[x,y+h,z],.065,.047,body,7);
   for(const d of [-1,1]){
    const v=y+h*(d>0?.36:.52),tip=[x+d*.126,v+.045,z];
    m.rod([x,v,z],tip,.038,.03,body,6);
    m.rod(tip,[tip[0],v+.15,z],.032,.024,body,6);
   }
   m.blob(x,y+h,z,.05,.058,.05,rgb('ff6471'),6,3);return;
  }
  for(let j=0;j<9;j++){
   const angle=j*2.4+seed*9,dx=Math.sin(angle),dz=Math.cos(angle);
   const r=(jungle?.32:.14)*(.65+.16*(j%3)),h=r*(.9+j%4*.27),w=r*.26;
   const base=[x,y,z],tip=[x+dx*r,y+h*.68,z+dz*r],mid=[x+dx*r*.54,y+h,z+dz*r*.54];
   for(const sign of [-1,1]){
    const edge=[mid[0]+dz*w*sign,mid[1]-.045,mid[2]-dx*w*sign];
    m.tri(base,edge,mid,green,[0,1,0]);m.tri(mid,edge,tip,shade(green,1.22),[0,1,0]);
   }
  }
  const top=y+(jungle?.52:.22)+seed*.25,col=rgb(jungle?'ff632f':seed<.16?'ffdc65':'c799ff');
  m.rod([x,y,z],[x,top,z],.012,.006,green,4);
  for(let k=0;k<6;k++){
   const u=k*TAU/6,dx=Math.sin(u),dz=Math.cos(u),r=jungle?.095:.063;
   m.tri([x,top,z],[x+dx*r-dz*.027,top+.018,z+dz*r+dx*.027],[x+dx*r+dz*.027,top+.018,z+dz*r-dx*.027],col,[0,1,0]);
  }
  m.blob(x,top+.014,z,.024,.021,.024,rgb('ffad34'),5,2);
 }
 /** A smooth two-cell itinerary, with pauses and turns at the endpoints. */
 function motion(t){
  const phase=t%10,dir=phase<5?1:-1,u=Math.min(1,(phase%5)/2.4);
  const distance=u*u*(3-2*u);
  return {offset:dir===1?distance:1-distance,dir,hop:Math.abs(Math.sin(u*Math.PI*3)),stride:Math.sin(u*Math.PI*6)};
 }
 /** Animate hares, lizards and paired butterfly wings against the simulation clock. */
 function animal(m,x,z,biome,t){
  const {dir,offset,hop,stride}=motion(t);
  x+=offset;
  const ground=height(x,z),black=rgb('191412');
  if(biome==='jungle'){
   const y=ground+.71+.15*Math.sin(t*3),flap=Math.sin(t*17);
   m.rod([x-.056,y,z],[x+.056,y,z],.01,.012,black,4);
   for(const side of [-1,1]){
    const tip=[x+.09,y+.13*flap,z+side*(.14-.06*Math.abs(flap))];
    m.tri([x-.055,y,z],[x+.055,y,z],tip,rgb('20cfff'),[0,1,0]);
    m.tri([x-.055,y,z],[x-.091,tip[1],tip[2]],tip,rgb('2943c4'),[0,1,0]);
   }
   return;
  }
  m.shadow(x,z,.24,.135);
  if(biome==='desert'){
   const y=ground+.062,c=rgb('92a341');
   m.blob(x,y,z,.155,.06,.073,c,7,3);
   m.blob(x+dir*.16,y+.016,z,.072,.054,.062,c,6,3);
   m.rod([x-dir*.09,y,z],[x-dir*.39,ground+.024,z+.055*stride],.052,.006,c,6);
   for(const d of [-1,1]){
    m.blob(x+dir*.19,y+.035,z+d*.05,.013,.013,.013,black,5,2);
    for(const k of [-1,1])m.rod([x+k*.075,y,z],[x+k*.11+.044*d*k*stride,ground+.01,z+d*.12],.02,.009,c,5);
   }
   return;
  }
  const y=ground+.144+.14*hop,c=rgb('b88d69'),cream=rgb('f8ebd1');
  m.blob(x,y,z,.181,.14,.118,c,9,5);
  m.blob(x-dir*.17,y+.03,z,.06,.06,.06,cream,6,3);
  m.blob(x+dir*.15,y+.086,z,.097,.1,.092,c,8,4);
  m.blob(x+dir*.234,y+.06,z,.045,.037,.048,cream,6,3);
  for(const d of [-1,1]){
   const ear=[x+dir*.14,y+.14,z+d*.032];
   m.rod(ear,[x+dir*(.078-.06*hop),y+.34-.055*hop,z+d*.068],.037,.014,c,6);
   m.blob(x+dir*.20,y+.11,z+d*.072,.016,.018,.016,black,6,3);
   m.blob(x-dir*.094,y-.036,z+d*.079,.093,.092,.057,c,7,4);
   for(const k of [-1,1])m.rod([x+dir*k*.096,y-.02,z+d*.067],[x+dir*(k*.093+.047+.07*k*stride),y-.13,z+d*.075],.039,.021,c,5);
  }
 }
 /** Generate visual detail in the shared dynamic pass for all three renderers. */
 function draw(m,s,a,p,cam=null,cachedPlants=false){
  const old=m.material;
  m.material=8;
  for(const patch of patches(G,s,a)){
   const {x,z,biome,seed}=patch;
   if(cam&&!nativeVisible({center:[x+.35,height(x,z)+.45,z],radius:1.35},cam))continue;
   if(!cachedPlants&&patch.flower)flora(m,x-.27,z+.27,biome,seed);
   if(patch.animal)animal(m,x,z,biome,s.time+seed*10);
  }
  m.material=old;
  if(p)ghost(m,p);
 }
 /** Reuse one plant buffer until the nearby patch selection changes. */
 function plants(s,a,previous){
  const list=patches(G,s,{x:Math.round(a.x),y:Math.round(a.y)}).filter(p=>p.flower);
  const key=(s.seed||0)+":"+list.map(p=>p.x+','+p.z).join('|');
  if(previous?.key===key)return previous;
  const m=new NativeMesh();m.material=8;
  for(const p of list)flora(m,p.x-.27,p.z+.27,p.biome,p.seed);
  return {...compileNative(m),key};
 }
 return {plan,clear,patches,motion,draw,plants};
})();
if(typeof module!=='undefined'&&module.exports)module.exports=Nature;
