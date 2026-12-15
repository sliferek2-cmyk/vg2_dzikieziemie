'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const fs=require('node:fs/promises'),os=require('node:os'),path=require('node:path');
const {report,directory}=require('./desktop/reports.cjs');
test('local reports keep Unicode and collisions separate and reject empty, oversized or unknown input',async t=>{
 const tmp=await fs.mkdtemp(path.join(os.tmpdir(),'dz-review-'));
 t.after(()=>fs.rm(tmp,{recursive:true,force:true}));
 const data={category:'Dźwięk',description:'Łąka / ../ polana',steps:'Włącz dźwięk',path:'../escape.txt'};
 const files=await Promise.all([report(tmp,data,'1.2.3'),report(tmp,data,'1.2.3')]);
 assert.notEqual(...files);
 assert.equal(await directory(tmp),path.join(tmp,'Dzikie Ziemie','raport błędów'));
 for(const f of files){
  assert.equal(path.dirname(f),await directory(tmp));
  assert.match(await fs.readFile(f,'utf8'),/1\.2\.3.*Łąka.*Włącz dźwięk/s);
 }
 for(const bad of [{description:'  '},{category:'../'},{description:'x'.repeat(4001)},{steps:42},{steps:'a'.repeat(2001)}])
  await assert.rejects(report(tmp,{...data,...bad},'1'));
 assert.equal((await fs.readdir(await directory(tmp))).length,2);
});
