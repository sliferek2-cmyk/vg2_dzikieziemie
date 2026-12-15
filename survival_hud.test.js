'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs'),vm=require('node:vm');
const HUD=require('./survival_hud'),G=require('./engine');
test('panel shortcuts include every existing tab and legacy worlds fall back to settlement',()=>{
 for(const [key,tab] of Object.entries({Tab:'storage',I:'storage',B:'build',J:'quest',O:'settle',U:'farm',K:'player',L:'forestry'}))assert.equal(HUD.shortcut(key),tab);
 assert.equal(HUD.shortcut('j',false),'settle');assert.equal(HUD.shortcut('w'),null);assert.equal(HUD.shortcut('constructor'),null);
});
test('ground name is suppressed in normal exploration but preserved in work modes',()=>{
 const ground='Ziemia · Las';
 for(const [mode,item] of [['interact',''],['tool','axe'],['tool','pick'],['tool','bucket']])assert.equal(HUD.targetLabel(ground,mode,item),'');
 for(const [mode,item] of [['build','floor'],['gate',''],['demolish',''],['plant','wheat'],['tool','hoe'],['tool','shovel']])assert.equal(HUD.targetLabel(ground,mode,item),ground);
 assert.equal(HUD.targetLabel('Skała · kilof','interact',''),'Skała · kilof');assert.equal(HUD.targetLabel(null,'build',''),'');
});
test('empty tool slots cannot be active and equipped tools remain numbered',()=>{
 const tools=[['axe','Siekiera','Tnij'],['pick','Kilof','Kop']],none=HUD.toolSlots(tools,[],'tool','axe');
 assert.ok(none.every(t=>!t.available&&!t.active));const owned=HUD.toolSlots(tools,['pick'],'tool','pick');
 assert.deepEqual(owned.map(t=>[t.key,t.available,t.active]),[[1,false,false],[2,true,true]]);
 assert.equal(HUD.toolSlots(tools,['pick'],'interact','')[1].active,false);assert.equal(HUD.toolSlots(tools,null,'tool','axe')[0].available,false);
});
test('resource summary contains only positive known stacks and preserves quantities',()=>{
 const ledger={wood:3,stone:0,negative:-1,unknown:2,invalid:Infinity};
 assert.deepEqual(HUD.resources(ledger,{wood:'Kłody',stone:'Kamień',negative:'X',invalid:'Y'}),[{name:'Kłody',count:3}]);
 assert.deepEqual(HUD.resources(null,{}),[]);assert.equal(ledger.wood,3);
});
test('quest summary is optional and reads exact progression',()=>{
 assert.equal(HUD.questProgress(null),'');assert.equal(HUD.questProgress({pages:[0,1],stage:1}),'Zwoje 2/3 · Portal 1/3');
});
test('shared actor mesh is identical with and without a hovered tile in all camera modes',()=>{
 const ctx=vm.createContext({Game:G,console});
 for(const f of ['renderer.js','visuals.js','native_renderer.js'])vm.runInContext(fs.readFileSync(require('node:path').join(__dirname,f),'utf8'),ctx,{filename:f});
 const result=vm.runInContext(`(()=>{
  const s=G.createWorld({demo:true});G.join(s,'local');const before=JSON.stringify(s),target={x:18,y:13};
  const classic=animated(s,'local',null,0,0,null).a;
  const same=(a,b)=>a.length===b.length&&a.every((v,i)=>v===b[i]);
  return same(classic,animated(s,'local',null,0,0,target).a)&&['first','front','third'].every(camera=>same(nativeActors(s,'local',null,0,0,null,null,camera).a,nativeActors(s,'local',null,0,0,target,null,camera).a))&&JSON.stringify(s)===before;
 })()`,ctx);
 assert.equal(result,true);
});
