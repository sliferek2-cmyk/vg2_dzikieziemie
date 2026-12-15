'use strict';
const {app}=require('electron');
const path=require('node:path');
const {updater}=require('./updates.cjs');
app.setName('Dzikie Ziemie');
if(!app.requestSingleInstanceLock())app.quit();
else{
 const service=updater(path.dirname(__dirname),path.join(app.getPath('userData'),'game-updates'));
 require(path.join(service.dir,'desktop/window.cjs'))(service);
}
