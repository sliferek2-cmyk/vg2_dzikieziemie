/* Pure view tests; actual clicks and save/restore are verified in Chromium. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const G=require('./engine.js'),R=G.Processing;
const src=fs.readFileSync(path.join(__dirname,'processing_ui.js'),'utf8');
/** Load real UI helpers without starting an unrelated simulation. */
function ui(){return Function('G','esc',src+'\nreturn {processingIcon,processingCard,processingHTML,freshLabel,craftSurvivalHTML};')(G,x=>String(x).replace(/&/g,'&amp;').replace(/</g,'&lt;'));}
test('station markup presents new recipes, durations, quality and icons',()=>{
 const u=ui(),s=G.createWorld(),a=G.join(s,'p');a.x=17;a.y=13;
 const station='woodtable';G.editCell(s,17,12).structure=station;
 a.pack.thread=6;a.specialty='textiles';a.practice.textiles=8;
 const html=u.processingHTML(s,a,{x:17,y:12,station});
 for(const id of ['clean-fiber','spin-thread','twist-rope','weave-cloth'])assert.ok(html.includes('data-recipe="'+id+'"'));
 assert.match(html,/Lina · Dobra/);assert.match(html,/Włókiennictwo/);
 for(const id of Object.keys(R.ITEMS))assert.match(u.processingIcon(id),/^<svg.*<\/svg>$/);
});
test('character and warehouse freshness labels expose actual state, action and quality price',()=>{
 const u=ui(),s=G.createWorld(),a=G.join(s,'p');a.thirst=50;a.pack.clean_water=2;a.pack.dried_fish_q2=1;a.pack.rope_q1=2;a.pack.spoiled_food=1;
 R.syncFreshness(s,a.pack,a);assert.match(u.freshLabel(s,a,'dried_fish_q2',1),/1200 s/);
 assert.equal(u.freshLabel(s,a,'dried_fish_q2',0),'');assert.equal(u.freshLabel(s,a,'coin',1),'');
 const html=u.craftSurvivalHTML(s,a);
 for(const part of ['Nawodnienie','Białko','data-action="drink"','data-item="dried_fish_q2"','data-action="specialize"','Sprzedaj za 6','data-action="discard-spoiled"'])assert.ok(html.includes(part),part);
});
