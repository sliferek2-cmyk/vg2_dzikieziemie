/* Seasonal terrain recovery and natural irrigation, authoritative simulation. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),P=require('./tree_physics.js'),G=require('./engine.js'),C=G.Climate;
/** Compare numeric quantities with floating point tolerance. */
function close(a,b,tol=1e-8){assert.ok(Math.abs(a-b)<=tol,a+' != '+b);}
/** Find a potential unobstructed forest depression in the generated world. */
function findBasin(s){for(let y=1;y<G.H-1;y++)for(let x=1;x<G.W-1;x++){const b=P.basin(x,y);if(b&&G.biome(x,y)==='forest'&&G.walkable(s,x,y)&&!G.cell(s,x,y).node&&!G.cell(s,x,y).structure)return b;}throw Error('No basin');}
/** Change authoritative simulation time without integrating an arbitrary large tick. */
function at(s,time){s.time=time;G.syncClimate(s,false);return G.climateProfile(s);}
test('water infiltrates before the dry terrain recovers and next autumn forms depressions again',()=>{
 close(C.trialAt(150).basinShape,0);close(C.trialAt(300).basinShape,0);close(C.trialAt(345).basinShape,1);
 close(C.trialAt(975).puddle,1);close(C.trialAt(1200).puddle,.35);close(C.trialAt(1245).puddle,.175);close(C.trialAt(1290).puddle,0);
 close(C.trialAt(1290).basinShape,1);close(C.trialAt(1320).basinShape,.5);close(C.trialAt(1350).basinShape,0);close(C.trialAt(1545).basinShape,1);
 assert.notEqual(C.visualProfile(C.trialAt(1290)).key,C.visualProfile(C.trialAt(1320)).key);
});
test('physical floor, water mesh and contact follow the same seasonal topography',()=>{
 const s=G.createWorld({climateMode:'trial'}),b=findBasin(s),dry=P.baseTerrainHeight(b.x,b.z);
 let p=at(s,150);close(G.terrainFor(s)(b.x,b.z),dry);assert.equal(G.terrainBasin(b.x,b.z,p.basinShape),null);
 p=at(s,450);const wet=G.environment(s,b.x,b.z);close(G.terrainFor(s)(b.x,b.z),b.floor);close(G.waterContact(s,b.x,b.z),wet.puddleDepth);
 for(const v of G.puddleTriangles(b.x,b.z,wet.waterLevel,p.basinShape).flat())close(v[1],wet.waterLevel);
 p=at(s,1290);close(G.waterContact(s,b.x,b.z),0);close(G.terrainFor(s)(b.x,b.z),b.floor);
 p=at(s,1320);close(G.terrainFor(s)(b.x,b.z),(b.floor+dry)/2);
 p=at(s,1350);close(G.terrainFor(s)(b.x,b.z),dry);assert.equal(G.environment(s,b.x,b.z).puddleDepth,0);
 const copy=G.upgradeWorld(JSON.parse(JSON.stringify(s)));close(G.terrainFor(copy)(b.x,b.z),dry);
});
test('resting tree and rock debris follow the changed terrain without gaining resources',()=>{
 const s=G.createWorld({climateMode:'trial'}),b=findBasin(s);at(s,450);const tree=P.create(b.x,b.z,[1,0],2.5,G.terrainFor(s));for(let i=0;i<60&&tree.phase!=='rest';i++)P.advance(tree,.1,G.terrainFor(s));assert.equal(tree.phase,'rest');
 const c=G.editCell(s,b.x,b.z);c.node={type:'tree',stage:'fallen',amount:3,physics:tree};const rock=G.editCell(s,b.x+1,b.z);rock.node={type:'rock',stage:'rubble',amount:0,fragments:[{x:b.x,y:b.z,z:b.floor+.072,size:.1,rest:true}]};
 const stock={...s.stock};at(s,1350);const terrain=G.terrainFor(s);assert.ok(P.penetration(tree,terrain)<.005);close(rock.node.fragments[0].z,terrain(b.x,b.z)+.072);assert.deepEqual(s.stock,stock);
});
test('rain hydrates exposed soil and snow accumulates a reservoir instead of growing frozen crops',()=>{
 const s=G.createWorld({climateMode:'trial'}),b=G.BIOMES.forest,c=G.makeCrop('wheat',17,13),covered=G.makeCrop('wheat',17,13);c.moist=20;covered.moist=20;
 G.editCell(s,18,13).roof=true;at(s,450);G.grow(c,b,G.environment(s,17,13),10);G.grow(covered,b,G.environment(s,18,13),10);assert.ok(c.moist>20&&covered.moist<20);
 at(s,750);const progress=c.progress,moist=c.moist;G.grow(c,b,G.environment(s,17,13),30);close(c.snowWater,30);close(c.moist,moist);close(c.progress,progress);
 G.grow(covered,b,G.environment(s,18,13),30);assert.equal(covered.snowWater,undefined);
 at(s,900);G.grow(c,b,G.environment(s,17,13),10);close(c.snowWater,14);assert.ok(c.moist>moist&&c.progress>progress);
});
test('E2E field hydration survives sowing and harvest, blocks wasted bucket water and resumes in summer',()=>{
 const s=G.createWorld({demo:true,climateMode:'trial'}),a=G.join(s,'p');s.npcs={};const c=G.editCell(s,19,13);c.structure='field';delete c.crop;at(s,450);
 for(let i=0;i<80;i++)G.tick(s,.25);assert.ok(c.fieldWater.moist>65);const m=c.fieldWater.moist;assert.equal(G.plant(s,a,c,19,13,'wheat'),'');close(c.crop.moist,m);
 a.bucket=3;assert.match(G.useTool(s,a,19,13,'bucket'),/Naturalne nawodnienie/);assert.equal(a.bucket,3);assert.match(G.irrigate(s,a,c,19,13),/Naturalne nawodnienie/);
 at(s,750);const progress=c.crop.progress;for(let i=0;i<80;i++)G.tick(s,.25);close(c.crop.progress,progress);assert.ok(c.crop.snowWater>0);assert.match(G.useTool(s,a,19,13,'bucket'),/Zamarznięta/);
 const copy=G.upgradeWorld(JSON.parse(JSON.stringify(s)));close(copy.cells['19,13'].crop.snowWater,c.crop.snowWater);
 at(s,900);for(let i=0;i<120;i++)G.tick(s,.25);assert.equal(c.crop.snowWater,0);assert.ok(c.crop.moist>=G.CROPS.wheat.moist);assert.match(G.irrigationReason(s,c,19,13),/Naturalne nawodnienie/);
 at(s,1350);c.crop.moist=25;assert.equal(G.irrigationReason(s,c,19,13),'');assert.equal(G.useTool(s,a,19,13,'bucket'),'');assert.equal(a.bucket,2);
 c.crop.progress=1;const end=c.crop.moist;assert.ok(G.reap(s,a,c));close(c.fieldWater.moist,end);assert.equal(G.plant(s,a,c,19,13,'wheat'),'');close(c.crop.moist,end);
});
test('covered fields can still need water in rain and warm biomes use local weather',()=>{
 const s=G.createWorld({demo:true,climateMode:'trial'}),c=G.editCell(s,19,13);c.structure='field';c.roof=true;c.crop=G.makeCrop('wheat',19,13);at(s,450);assert.equal(G.irrigationReason(s,c,19,13),'');
 at(s,750);assert.equal(G.environment(s,3,13).naturalIrrigation,false);assert.equal(G.environment(s,32,13).naturalIrrigation,true);
});
test('native terrain and chunks rebuild on seasonal shape changes, using the same mesh vertices',()=>{
 const vm=require('node:vm'),fs=require('node:fs'),path=require('node:path'),ctx=vm.createContext({Game:G,console});
 for(const name of ['renderer.js','visuals.js','native_renderer.js'])vm.runInContext(fs.readFileSync(path.join(__dirname,name),'utf8'),ctx);
 const r=vm.runInContext(`(()=>{const s=G.createWorld({climateMode:'trial'}),cache=new NativeChunks();setTerrainShape(G.climateProfile(s));const view={terrain:compileNative(nativeLandscape()),terrainGeometryKey:renderTerrainShape};s.time=450;G.syncClimate(s,false);const p=G.visualProfile(s);updateTerrainClimate(view,p);const wet=view.terrain,one=cache.refresh(s,p);s.time=1350;G.syncClimate(s,false);const q=G.visualProfile(s);updateTerrainClimate(view,q);const two=cache.refresh(s,q);return {changed:wet!==view.terrain,shape:view.terrainGeometryKey,noPools:two.every(m=>m.surfaceCounts.puddles===0),geometryChanged:one.some(m=>!two.includes(m)),height:height(15,11),physical:G.terrainHeight(15,11,q.basinShape)};})()`,ctx);
 assert.ok(r.changed&&r.noPools&&r.geometryChanged);assert.equal(r.shape,0);close(r.height,r.physical);
});

test('NPC does not schedule unnecessary watering during precipitation but resumes on dry soil',()=>{
 const s=G.createWorld({demo:true,climateMode:'trial'}),c=G.editCell(s,19,13);c.structure='field';c.crop=G.makeCrop('wheat',19,13);c.crop.moist=0;s.stock.seed=0;
 const n=G.actor('n99','Farmer',18,13,true);n.priorities={farm:1};s.npcs={n};at(s,450);G.chooseTask(s,n);assert.notEqual(n.task?.type,'water');
 n.task=null;n.path=[];at(s,750);G.chooseTask(s,n);assert.notEqual(n.task?.type,'water');
 n.task=null;n.path=[];at(s,1350);G.chooseTask(s,n);assert.equal(n.task?.type,'water');
});
