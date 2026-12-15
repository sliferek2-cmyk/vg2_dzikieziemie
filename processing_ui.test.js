/* Render real recipe markup from the game engine; DOM interaction is covered by processing_browser_test.py. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path'),G=require('./engine.js');
const src=fs.readFileSync(path.join(__dirname,'processing_ui.js'),'utf8');
/** Load pure view helpers without starting the browser or a second game simulation. */
function ui(){return Function('G','esc',src+'\nreturn {processingIcon,processingBundleLabel,processingCard,processingHTML};')(G,x=>String(x).replace(/&/g,'&amp;').replace(/</g,'&lt;'));}
/** Set a real adjacent station with a personal pack for markup assertions. */
function fixture(id){const s=G.createWorld(),a=G.join(s,'p');a.x=17;a.y=13;G.editCell(s,17,12).structure=id;return{s,a,t:{x:17,y:12,station:id}};}
test('icons and bundles use known resource names and valid vector markup',()=>{const u=ui();for(const id of Object.keys(G.Processing.ITEMS))assert.match(u.processingIcon(id),/^<svg.*<\/svg>$/);assert.equal(u.processingBundleLabel({wood:1,stone:2}),'1 × Kłody + 2 × Kamień');});
test('all four station panels render their exact recipes, resource list and quantity controls',()=>{const u=ui();for(const id of ['woodtable','stonetable','furnace','waterfilter']){const {s,a,t}=fixture(id),html=u.processingHTML(s,a,t);assert.ok(html.includes(G.Processing.STATIONS[id].name));for(const key of G.Processing.STATIONS[id].recipes)assert.ok(html.includes('data-recipe="'+key+'"'));assert.ok(html.includes('Materiały w ekwipunku')&&html.includes('Liczba partii:'));}});
test('recipe buttons reflect inventory, physical proximity and station removal',()=>{const u=ui(),{s,a,t}=fixture('woodtable');a.pack.wood=3;let html=u.processingCard(s,a,t,'boards');assert.ok(html.includes('data-recipe="boards" data-count="3" >'));a.x=14;html=u.processingCard(s,a,t,'boards');assert.ok(html.includes('data-recipe="boards" data-count="1" disabled'));a.x=17;delete G.cell(s,t.x,t.y).structure;assert.match(u.processingHTML(s,a,t),/Stanowisko już nie istnieje/);});
