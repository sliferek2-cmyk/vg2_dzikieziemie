'use strict';
const fs=require('node:fs/promises'),path=require('node:path');
const {randomUUID}=require('node:crypto');
/** Only the trusted process chooses the destination. */
async function directory(documents){
 const folder=path.join(documents,'Dzikie Ziemie','raport błędów');
 await fs.mkdir(folder,{recursive:true});
 return folder;
}
/** Store a single UTF-8 report. No network, clipboard or game data is collected. */
async function report(documents,data,version){
 const {category,description,steps}=data||{};
 if(!['Rozgrywka','Interfejs','Grafika','Dźwięk','Sterowanie','Zapis','LAN','Inne'].includes(category)||
    typeof description!=='string'||!description.trim()||description.length>4000||
    typeof steps!=='string'||steps.length>2000)throw Error('Sprawdź pola raportu.');
 const date=new Date().toISOString();
 const file=path.join(await directory(documents),date.replace(/:/g,'-')+'-'+randomUUID()+'.txt');
 await fs.writeFile(file,['Dzikie Ziemie · '+version,date,category,'',description.trim(),'','Kroki do odtworzenia',steps.trim()||'—',''].join('\n'),{flag:'wx',mode:0o600});
 return file;
}
module.exports={directory,report};
