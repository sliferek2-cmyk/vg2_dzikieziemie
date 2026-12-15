/* Unit, integration and E2E tests for the crafting/survival MOD. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const G=require('./engine.js'),R=G.Processing,L=G.L;
const T={x:17,y:12};
/** Construct a real engine world and adjacent workstation. */
function fixture(station='stonetable'){
 const s=G.createWorld(),a=G.join(s,'p','Tester');a.x=17;a.y=13;
 G.editCell(s,T.x,T.y).structure=station;a.pack=L.empty();return{s,a};
}
/** Enqueue through the actual game authority. */
function order(s,a,id,count=1,mode='exact',target=0){
 return G.command(s,a.id,{type:'production-add',...T,recipe:id,count,mode,target});
}
/** Advance genuine simulation ticks; reject a deadlocked queue. */
function finish(s,a){
 for(let i=0;i<500&&R.orders(a).length;i++)G.tick(s,.5);
 assert.equal(R.orders(a).length,0,'production did not finish');
 assert.equal(G.command(s,a.id,{type:'production-take',...T}),'');
}
/** Complete a recipe at its permitted station. */
function craft(s,a,station,id,count=1){
 G.editCell(s,T.x,T.y).structure=station;assert.equal(order(s,a,id,count),'',id);finish(s,a);
}
/** Advance the clock only for expiry boundary tests. */
function age(s,dt){s.time+=dt;R.ageWorld(G,s);}
/** Place an ordinary storage container. */
function storage(s){
 const c=G.editCell(s,18,13);c.structure='storage';c.inventory=L.empty();return c;
}
/** Execute the same transfer command as the player UI. */
function move(s,a,direction,kind,amount){return G.command(s,a.id,{type:'transfer',x:18,y:13,direction,kind,amount});}
test('catalog, grade identifiers, station extension, recipe factory and mass invariants',()=>{
 assert.equal(Object.keys(R.RECIPES).length,42);assert.equal(Object.keys(R.MOD_RECIPES).length,19);
 assert.equal(Object.keys(R.buildings()).length,5);
 assert.deepEqual(R.familyKeys('brick'),['brick','brick_q1','brick_q2']);assert.deepEqual(R.familyKeys('clay'),['clay']);
 assert.equal(R.gradeKey('brick',0),'brick');assert.equal(R.gradeKey('brick',2),'brick_q2');
 assert.deepEqual(R.productInfo('cloth_q2'),{kind:'cloth',grade:2});
 for(const bad of ['__proto__','cloth_q3','cloth_q01','constructor',null])assert.equal(R.productInfo(bad),null);
 const c=R.itemCatalog();assert.equal(c.weights.brick,c.weights.brick_q2);assert.match(c.items.brick_q1,/Dobra/);
 assert.equal(R.modRecipe('A',{}, {},'a','ceramics',3).seconds,3);
 assert.deepEqual(R.extendStation('source',{items:[],recipes:[]}),{items:[],recipes:[]});
 assert.ok(R.STATIONS.woodtable.items.includes('rope_q2'));
 for(const [id,r] of Object.entries(R.MOD_RECIPES)){
  assert.ok(Object.isFrozen(r)&&Object.isFrozen(r.input)&&Object.isFrozen(r.output));
  assert.ok(L.valid(r.input)&&L.valid(r.output),id);assert.ok(L.weight(r.input)>=L.weight(r.output),id);
  assert.ok(R.duration(id)>0);assert.equal(Object.values(R.STATIONS).filter(st=>st.recipes.includes(id)).length,1,id);
 }
});
test('all 19 new recipes execute exactly one timed transaction through the engine',()=>{
 for(const [id,r] of Object.entries(R.MOD_RECIPES)){
  const station=Object.keys(R.STATIONS).find(k=>R.STATIONS[k].recipes.includes(id));
  const {s,a}=fixture(station);Object.assign(a.pack,r.input);assert.equal(order(s,a,id),'',id);
  for(let i=0;i<R.duration(id)*2-1;i++)G.tick(s,.5);
  for(const [k,n] of Object.entries(r.input))assert.equal(a.pack[k],n,id+' input before completion');
  for(const k of Object.keys(r.output))assert.equal(a.pack[k],0,id+' output before completion');
  G.tick(s,.5);finish(s,a);
  for(const k of Object.keys(r.input))assert.equal(a.pack[k],0,id+' input');
  for(const [k,n] of Object.entries(r.output))assert.equal(a.pack[k],n,id+' output');
  assert.equal(R.orders(a).length,0,id);assert.equal(a.practice[r.discipline],1,id);
 }
});
test('E2E ceramics: raw clay and water to brick and vessel; actual fuel, XP and save migration',()=>{
 const {s,a}=fixture();Object.assign(a.pack,{clay:4,raw_water:2,firewood:2});
 craft(s,a,'stonetable','prepare-clay',2);craft(s,a,'stonetable','shape-brick');craft(s,a,'stonetable','dry-brick');
 assert.equal(a.pack.dry_brick,2);craft(s,a,'furnace','fire-brick');
 craft(s,a,'stonetable','shape-pot');craft(s,a,'stonetable','dry-pot');craft(s,a,'furnace','fire-pot');
 assert.equal(a.pack.brick,2);assert.equal(a.pack.ceramic,1);assert.equal(a.pack.firewood,0);
 assert.equal(a.pack.clay,0);assert.equal(a.pack.clay_paste,0);assert.equal(a.practice.ceramics,8);
 const restored=G.upgradeWorld(JSON.parse(JSON.stringify(s)));
 assert.equal(restored.players.p.pack.ceramic,1);assert.equal(restored.players.p.practice.ceramics,8);
});
test('E2E textiles: fiber to thread, rope and woven cloth',()=>{
 const {s,a}=fixture('woodtable');a.pack.fiber=16;
 craft(s,a,'woodtable','clean-fiber',4);craft(s,a,'woodtable','spin-thread',4);
 craft(s,a,'woodtable','twist-rope');craft(s,a,'woodtable','weave-cloth');
 assert.equal(a.pack.fiber,0);assert.equal(a.pack.prepared_fiber,0);assert.equal(a.pack.thread,1);
 assert.equal(a.pack.rope,1);assert.equal(a.pack.cloth,1);assert.equal(a.practice.textiles,10);
});
test('specialization thresholds, independent practice, quality output, target stock and market value',()=>{
 const {s,a}=fixture('woodtable');const r=R.RECIPES['twist-rope'];
 assert.match(R.specialize(a,'constructor'),/Nieznana/);assert.match(R.specialize(a,'textiles'),/3 partie/);
 R.recordPractice(a,r,3);assert.equal(R.specialize(a,'textiles'),'');
 assert.equal(R.qualityFor(a,r),0);assert.deepEqual(R.outputBundle(a,r,2),{rope:2});
 R.recordPractice(a,r,5);assert.equal(R.qualityFor(a,r),1);
 a.pack.thread=6;assert.equal(order(s,a,'twist-rope'),'');assert.match(R.specialize(a,'textiles'),/kolejkę/);finish(s,a);
 assert.equal(a.pack.rope_q1,1);assert.equal(a.pack.rope,0);assert.equal(R.targetBatches(G,s,a,'twist-rope',2),1);
 R.recordPractice(a,r,11);assert.equal(R.qualityFor(a,r),2);
 craft(s,a,'woodtable','twist-rope');assert.equal(a.pack.rope_q2,1);assert.equal(a.practice.ceramics,0);
 assert.equal(R.qualityFor(a,R.RECIPES['fire-brick']),0);assert.match(R.sellCraft(G,s,a,'rope_q2'),/kramu/);
 G.editCell(s,18,13).structure='market';assert.equal(G.command(s,a.id,{type:'sell-crafted',item:'rope_q2'}),'');
 assert.equal(a.pack.rope_q2,0);assert.equal(a.pack.coin,9);assert.match(R.sellCraft(G,s,a,'rope_q2'),/Brak/);
 assert.equal(a.pack.coin,9);assert.match(R.sellCraft(G,s,a,'dried_fish'),/Nieznany/);
});
test('queue reservation, pause, cancellation, range, wrong station and instant commands cannot bypass MOD',()=>{
 const {s,a}=fixture('woodtable');a.pack.fiber=4;const cmd={...T,recipe:'clean-fiber',count:1};
 assert.match(G.command(s,a.id,{type:'process-resource',...cmd}),/kolejki/);
 assert.match(G.command(s,a.id,{type:'wood-process',...cmd}),/Nieprawidłowa/);
 assert.equal(order(s,a,'clean-fiber'),'');assert.notEqual(order(s,a,'clean-fiber'),'');
 assert.equal(G.command(s,a.id,{type:'production-pause',paused:true}),'');G.tick(s,.5);assert.equal(R.orders(a)[0].elapsed,0);
 assert.equal(G.command(s,a.id,{type:'production-pause',paused:false}),'');a.x=15;G.tick(s,.5);assert.equal(R.orders(a)[0].elapsed,.5);a.x=17;
 assert.equal(G.command(s,a.id,{type:'production-cancel',id:R.orders(a)[0].id}),'');
 assert.equal(a.pack.fiber,4);assert.equal(a.pack.prepared_fiber,0);assert.notEqual(order(s,a,'fire-brick'),'');
});
test('freshness initialization, filleting inherits deadline, mixing and storage transfer do not refresh',()=>{
 const {s,a}=fixture('foodtable');const c=storage(s);assert.equal(R.freshnessOwner(G,s,a),a);
 assert.equal(G.receive(s,a,{kind:'fish',amount:2}),true);const deadline=a.freshUntil.fish;
 age(s,50);assert.equal(G.receive(s,a,{kind:'fish',amount:1}),true);assert.equal(a.freshUntil.fish,deadline);
 craft(s,a,'foodtable','fillet');assert.equal(a.freshUntil.fillet,deadline);
 assert.equal(move(s,a,'deposit','fillet',1),'');assert.equal(c.freshUntil.fillet,deadline);
 age(s,10);assert.equal(move(s,a,'withdraw','fillet',1),'');assert.equal(a.freshUntil.fillet,deadline);
 assert.equal(c.freshUntil.fillet,undefined);assert.equal(a.pack.fillet,2);
 const copy=G.upgradeWorld(JSON.parse(JSON.stringify(s)));assert.equal(copy.players.p.freshUntil.fillet,deadline);
 age(s,deadline-s.time);assert.equal(a.pack.fish,0);assert.equal(a.pack.fillet,0);assert.equal(a.pack.spoiled_food,4);
 assert.equal(R.discardWaste(G,s,a),'');assert.equal(a.pack.spoiled_food,0);assert.match(R.discardWaste(G,s,a),/Brak/);
});
test('warehouse aging retains deadline and settlement aggregates; failed transfers do not duplicate',()=>{
 const {s,a}=fixture('foodtable');const c=storage(s);a.pack.dried_fish=2;R.syncFreshness(s,a.pack,a);
 const deadline=a.freshUntil.dried_fish;
 assert.equal(R.transferFresh(G,s,a.pack,a,c.inventory,c,'dried_fish',1,L.STORE_LIMIT),true);
 assert.equal(c.freshUntil.dried_fish,deadline);
 assert.equal(R.transferFresh(G,s,a.pack,a,c.inventory,c,'dried_fish',2,L.STORE_LIMIT),false);
 assert.equal(a.pack.dried_fish,1);assert.equal(c.inventory.dried_fish,1);
 age(s,1200);assert.equal(c.inventory.dried_fish,0);assert.equal(c.inventory.spoiled_food,1);
 assert.equal(s.stock.spoiled_food,1);assert.equal(a.pack.spoiled_food,1);
});
test('E2E fresh versus preserved meals, expiry and grade-specific nutrition',()=>{
 const {s,a}=fixture('foodtable');a.pack.fillet=2;a.pack.firewood=2;
 craft(s,a,'foodtable','meal-fish');craft(s,a,'foodtable','preserve-fish');
 assert.ok(a.freshUntil.dried_fish-a.freshUntil.fish_meal>1000);
 age(s,200);assert.equal(a.pack.fish_meal,0);assert.equal(a.pack.dried_fish,1);
 assert.match(R.eatMeal(G,s,a,'fish_meal'),/Brak/);assert.match(R.eatMeal(G,s,a,'fish'),/Nieznany/);
 a.hunger=10;a.nutrients={protein:10,carbs:10,plants:10};assert.equal(G.command(s,a.id,{type:'eat-item',item:'dried_fish'}),'');
 assert.equal(a.hunger,35);assert.equal(a.nutrients.protein,34);assert.equal(a.nutrients.carbs,13);assert.equal(a.nutrients.plants,10);
 a.pack.dried_fish_q2=1;R.syncFreshness(s,a.pack,a);a.hunger=10;
 assert.equal(R.eatMeal(G,s,a,'dried_fish_q2'),'');assert.equal(a.hunger,42.5);
 assert.equal(a.pack.dried_fish_q2,0);assert.equal(a.freshUntil.dried_fish_q2,undefined);
});
test('hydration, raw and clean water, bucket, decay, nutrition, bounded migration and work rate',()=>{
 const {s,a}=fixture();a.thirst=20;a.pack.clean_water=1;a.pack.raw_water=1;
 assert.equal(G.command(s,a.id,{type:'drink',item:'clean_water'}),'');assert.equal(a.thirst,55);assert.equal(a.pack.clean_water,0);
 assert.equal(R.drink(G,s,a,'raw_water'),'');assert.equal(a.thirst,75);assert.equal(a.stomachUntil,s.time+45);
 assert.match(R.drink(G,s,a,'raw_water'),/Brak/);a.tools.push('bucket');a.bucket=1;assert.equal(R.drink(G,s,a,'bucket'),'');
 assert.equal(a.bucket,0);assert.equal(a.thirst,95);assert.match(R.drink(G,s,a,'bucket'),/Brak/);assert.match(R.drink(G,s,a,'constructor'),/Nieznany/);
 a.thirst=100;a.pack.clean_water=1;assert.match(R.drink(G,s,a,'clean_water'),/zaspokojone/);assert.equal(a.pack.clean_water,1);
 s.weather='heat';const before=a.hunger;R.tickNeeds(a,s,10);assert.equal(a.thirst,99.1);assert.ok(a.hunger<before);
 a.thirst=10;a.nutrients.protein=10;assert.equal(R.workRate(a),.375);R.nourish(a,200,0,0);
 assert.equal(a.nutrients.protein,100);assert.equal(R.workRate(a),.5);
 const old={thirst:-9,nutrients:{protein:200},practice:{ceramics:-2},specialty:'constructor'};R.initNeeds(old);
 assert.equal(old.thirst,0);assert.equal(old.nutrients.protein,100);assert.equal(old.nutrients.carbs,75);assert.equal(old.practice.ceramics,0);assert.equal(old.specialty,null);
 const legacy=JSON.parse(JSON.stringify(s));delete legacy.players.p.thirst;delete legacy.players.p.practice;delete legacy.players.p.nutrients;
 const loaded=G.upgradeWorld(legacy).players.p;assert.equal(loaded.thirst,100);assert.equal(loaded.practice.ceramics,0);
});
test('production actually slows at low hydration and resumes without loss of progress',()=>{
 const {s,a}=fixture('woodtable');a.thirst=10;a.pack.fiber=4;assert.equal(order(s,a,'clean-fiber'),'');
 G.tick(s,.5);assert.equal(R.orders(a)[0].elapsed,.25);a.thirst=100;G.tick(s,.5);assert.equal(R.orders(a)[0].elapsed,.75);
 finish(s,a);assert.equal(a.pack.prepared_fiber,3);
});
test('quality variants are independent ledger entries; transfer preserves exact grade',()=>{
 const {s,a}=fixture();const c=storage(s);a.pack.cloth_q2=1;a.pack.cloth=2;
 assert.equal(move(s,a,'deposit','cloth_q2',1),'');assert.equal(a.pack.cloth,2);assert.equal(a.pack.cloth_q2,0);assert.equal(c.inventory.cloth_q2,1);
 assert.equal(move(s,a,'withdraw','cloth_q2',1),'');assert.equal(a.pack.cloth_q2,1);assert.equal(c.inventory.cloth_q2,0);
});
/** Run HTTP authority checks using two independent real session tokens. */
async function request(base,path,body,token){
 const response=await fetch(base+path,{method:body===undefined?'GET':'POST',headers:{...(body===undefined?{}:{'Content-Type':'application/json'}),...(token?{Authorization:'Bearer '+token}:{})},body:body===undefined?undefined:JSON.stringify(body)});
 return{status:response.status,data:await response.json()};
}
test('E2E HTTP LAN: client cannot forge quality, duplicate water, or bypass a timed recipe',async()=>{
 const {server,world:s}=require('./server.js').createServer({classic:true});
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));const base='http://127.0.0.1:'+server.address().port;
 try{
  const x=(await request(base,'/api/join',{name:'A'})).data,y=(await request(base,'/api/join',{name:'B'})).data;
  const a=s.players[x.id],b=s.players[y.id];a.x=b.x=17;a.y=b.y=13;a.pack=L.empty();b.pack=L.empty();
  G.editCell(s,T.x,T.y).structure='woodtable';a.pack.thread=3;
  const payload={type:'production-add',...T,recipe:'twist-rope',count:1,grade:2,specialty:'textiles'};
  assert.equal((await request(base,'/api/action',payload,y.token)).status,400);
  assert.equal((await request(base,'/api/action',{...payload,type:'process-resource'},x.token)).status,400);
  assert.equal((await request(base,'/api/action',{...payload,type:'wood-process'},x.token)).status,400);
  assert.equal((await request(base,'/api/action',payload,x.token)).status,200);
  assert.equal((await request(base,'/api/action',payload,x.token)).status,400);
  finish(s,a);assert.equal(a.pack.rope,1);assert.equal(a.pack.rope_q2,0);assert.equal(b.pack.rope,0);
  a.pack.thread=3;
  assert.equal((await request(base,'/api/action',payload,x.token)).status,200);
  for(let i=0;i<50&&R.orders(a).length;i++)G.tick(s,.5);
  const claims=await Promise.all([x,y].map(player=>request(base,'/api/action',{type:'production-take',...T,item:'rope'},player.token)));
  assert.deepEqual(claims.map(r=>r.status).sort(),[200,400]);
  assert.equal(a.pack.rope+b.pack.rope,2);
  a.pack.clean_water=1;a.thirst=30;
  assert.equal((await request(base,'/api/action',{type:'drink',item:'clean_water'},y.token)).status,400);
  assert.equal((await request(base,'/api/action',{type:'drink',item:'clean_water'},x.token)).status,200);
  assert.equal((await request(base,'/api/action',{type:'drink',item:'clean_water'},x.token)).status,400);
 }finally{await new Promise(resolve=>server.close(resolve));}
});
