/* Produce one self-contained offline game, without a package manager. */
'use strict';
const fs=require('node:fs'),path=require('node:path');
/** Load UTF-8 project source. */
function read(name){return fs.readFileSync(path.join(__dirname,name),'utf8');}
/** Embed the source files in dependency order, preserving the original gameplay. */
function build(){let html=read('template.html');for(const [marker,name] of [['ENGINE','engine.js'],['RENDERER','renderer.js'],['VISUALS','visuals.js'],['NATIVE','native_renderer.js'],['CLIENT','client.js']])html=html.replace('/* '+marker+' */',()=>read(name));fs.writeFileSync(path.join(__dirname,'Dzikie_Ziemie_Native.html'),html);return html;}
if(require.main===module)build();module.exports={build};
