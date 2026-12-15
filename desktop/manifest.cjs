'use strict';
const fs=require('node:fs'),path=require('node:path');
const {digest,gamePage,validate}=require('./updates.cjs');
/** Include gameplay modules even when a new server-side project adds a source file. */
function manifest(root){
 const names=fs.readdirSync(root).filter(n=>n.endsWith('.js')&&!n.endsWith('.test.js')&&n!=='build.js');
 const desktop=fs.readdirSync(path.join(root,'desktop')).filter(n=>/\.(js|cjs|html|css)$/.test(n)&&!['main.cjs','smoke.cjs','updates.cjs','manifest.cjs','game.html'].includes(n)&&!n.endsWith('_smoke.cjs'));
 names.push('vendor/maps.js','Dzikie_Ziemie_Native.html',...desktop.map(n=>'desktop/'+n));
 const read=n=>fs.readFileSync(path.join(root,n));
 const files=Object.fromEntries(names.sort().map(n=>[n,digest(read(n))]));
 const game=digest(gamePage(read('Dzikie_Ziemie_Native.html'),read('desktop/controls.js')));
 const data={schema:1,version:JSON.parse(read('desktop/package.json')).version,game,files};
 validate(data);
 return data;
}
/** Commit this file with the tested HTML, it is the public release index. */
function publish(root){
 fs.writeFileSync(path.join(root,'desktop/update.json'),JSON.stringify(manifest(root),null,2)+'\n');
}
module.exports={manifest,publish};
