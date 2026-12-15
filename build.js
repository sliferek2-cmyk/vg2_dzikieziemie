/* Produce one self-contained offline game, without a package manager. */
'use strict';
const fs=require('node:fs'),path=require('node:path');
/** Load UTF-8 project source. */
function read(name){return fs.readFileSync(path.join(__dirname,name),'utf8');}
/** Embed the source files in dependency order, preserving the original gameplay. */
function build(){let html=read('template.html').replace('/* HUD_STYLE */',()=>read('hud.css'));for(const [marker,name] of [['PHYSICS','tree_physics.js'],['LOGISTICS','logistics.js'],['ENGINE','engine.js'],['RENDERER','renderer.js'],['VISUALS','visuals.js'],['NATIVE','native_renderer.js'],['HUD','hud.js'],['CLIENT','client.js']])html=html.replace('/* '+marker+' */',()=>read(name));for(const name of ['Dzikie_Ziemie_Native.html','Dzikie_Ziemie.html'])fs.writeFileSync(path.join(__dirname,name),html);return html;}
if(require.main===module)build();module.exports={build};
