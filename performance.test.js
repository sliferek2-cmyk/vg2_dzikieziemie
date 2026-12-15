'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm'),fs=require('node:fs');
const ctx=vm.createContext({Game:require('./engine.js'),console});
for(const f of ['renderer','visuals','native_renderer','quest','nature'])vm.runInContext(fs.readFileSync(f+'.js','utf8'),ctx);
/** Evaluate the offline rendering path without relying on machine speed. */
function check(code){return vm.runInContext('(()=>{'+code+'})()',ctx);}
test('stationary resources rebuild only on depletion, regrowth or portal activation',()=>{
 assert.ok(check(`
  const s={time:1,expedition:{stage:1},cells:{'1,1':{site:{type:'wood'}},'8,8':{site:{type:'gate'}}}};
  const cache=new NativeChunks(),[wood,gate]=cache.refresh(s);
  s.cells['1,1'].site.ready=5;
  const [empty,unchanged]=cache.refresh(s);
  s.time=5;const [grown]=cache.refresh(s);
  s.expedition.stage=3;const [,active]=cache.refresh(s);
  return wood.a.length>0&&empty.a.length===0&&unchanged===gate&&grown.a.length===wood.a.length&&active.a.length===0;
 `));
});
test('third person animation budget and cached plants leave simulation intact',()=>{
 assert.ok(check(`
  const s=G.newExpedition();G.join(s,'local','Test');
  const a=s.players.local,before=JSON.stringify(s),cam={eye:[17,2,16],right:[1,0,0],up:[0,1,0],forward:[0,0,-1],lens:[1,1]};
  const plants=Nature.plants(s,a),m=nativeActors(s,'local',null,0,1,null,cam,'third',true);
  const same=Nature.plants(s,a,plants);
  const patch=Nature.patches(G,s,a).find(p=>p.flower),clean=JSON.stringify(s)===before;
  s.cells[patch.x+','+patch.z]={floor:true};
  return clean&&plants===same&&Nature.plants(s,a,plants)!==plants&&m.tags.length>0&&m.tags.length<9000;
 `));
});
