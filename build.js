/* Produce one self-contained offline game, without a package manager. */
'use strict';
const fs=require('node:fs'),path=require('node:path');
/** Load UTF-8 project source. */
function read(name){return fs.readFileSync(path.join(__dirname,name),'utf8');}
/** Embed the source files in dependency order, preserving the original gameplay. */
function build(){const model=path.join(__dirname,'vendor/villager-rigged.glb'),bundle=path.join(__dirname,'vendor/three-villager.js');
 if(!fs.existsSync(model)||!fs.existsSync(bundle))throw Error('Missing verified Medieval Villager assets; see tools/villager-build.cjs');
 const pack=[read('vendor/three-villager.js'),read('vendor/maps.js'),read('vendor/grip.js'),
 'const VillagerPack='+JSON.stringify(fs.readFileSync(model).toString('base64'))+';',read('tools/avatar-design.js'),read('tools/villager-runtime.js'),read('glusza.js')].join('\n');
 const licenses=['vendor/LICENSE-hand.txt','vendor/LICENSE-three.txt'].map(read).join('\n');
 let html=read('template.html').replace('/* GLUSZA */',()=>pack+'\n/*\n'+licenses+'*/');for(const [marker,name] of [['PROCESSING_CSS','processing.css'],['SURVIVAL_HUD_CSS','survival_hud.css'],['PHYSICS','tree_physics.js'],['PROCESSING','processing.js'],['LOGISTICS','logistics.js'],['EXPEDITION','expedition.js'],['ENGINE','engine.js'],['RENDERER','renderer.js'],['VISUALS','visuals.js'],['NATIVE','native_renderer.js'],['CREATOR_STUDIO_CSS','creator_studio.css'],['CREATOR_STUDIO','creator_studio.js'],['CHARACTER','character.js'],['QUEST','quest.js'],['PROCESSING_UI','processing_ui.js'],['SURVIVAL_HUD','survival_hud.js'],['CLIENT','client.js']])html=html.replace('/* '+marker+' */',()=>read(name));for(const name of ['Dzikie_Ziemie_Native.html','Dzikie_Ziemie.html'])fs.writeFileSync(path.join(__dirname,name),html);return html;}
if(require.main===module){build();require('./desktop/manifest.cjs').publish(__dirname);}module.exports={build};
