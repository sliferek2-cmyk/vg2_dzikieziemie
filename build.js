/* Produce one self-contained offline game, without a package manager. */
'use strict';
const fs=require('node:fs'),path=require('node:path');
/** Load UTF-8 project source. */
function read(name){return fs.readFileSync(path.join(__dirname,name),'utf8');}
/** Embed the source files in dependency order, preserving the original gameplay. */
function build(){const pack=['vendor/three.js','vendor/maps.js','vendor/grip.js','vendor/tree-pine.js','vendor/tree-broadleaf.js','vendor/tree-palm.js','tree_models.js','nature.js','glusza.js'].map(read).join('\n');
 const licenses=['vendor/LICENSE-hand.txt','vendor/LICENSE-three.txt','vendor/LICENSE-trees.txt'].map(read).join('\n');
 let html=read('template.html').replace('/* GLUSZA */',()=>pack+'\n/*\n'+licenses+'*/');for(const [marker,name] of [['PROCESSING_CSS','processing.css'],['SURVIVAL_HUD_CSS','survival_hud.css'],['PHYSICS','tree_physics.js'],['PROCESSING','processing.js'],['LOGISTICS','logistics.js'],['EXPEDITION','expedition.js'],['CLIMATE','climate.js'],['FIRE','fire.js'],['ENGINE','engine.js'],['RENDERER','renderer.js'],['VISUALS','visuals.js'],['NATIVE','native_renderer.js'],['CHARACTER','character.js'],['QUEST','quest.js'],['PROCESSING_UI','processing_ui.js'],['SURVIVAL_HUD','survival_hud.js'],['FIELD_STYLE','desktop/field.css'],['FIELD_MENU','desktop/field.js'],['CLIENT','client.js']])html=html.replace('/* '+marker+' */',()=>read(name));for(const name of ['Dzikie_Ziemie_Native.html','Dzikie_Ziemie.html'])fs.writeFileSync(path.join(__dirname,name),html);return html;}
if(require.main===module){build();require('./desktop/manifest.cjs').publish(__dirname);}module.exports={build};
