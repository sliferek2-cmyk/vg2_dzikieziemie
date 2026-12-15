'use strict';
const assert=require('node:assert/strict'),G=require('./engine.js');
/** Test fixture: traverse a reachable approach explicitly, one authoritative keyboard step at a time. */
function walkToRange(s,a,x,y){
 if(!G.actionRangeError(s,a,x,y))return;
 const path=G.pathfind(s,a,x,y,true);assert.notEqual(path,null,'No reachable approach '+x+','+y);
 for(const step of path){
  assert.equal(G.command(s,a.id,{type:'move',...step}),'');
  for(let i=0;i<20&&a.path.length;i++)G.tick(s,.1);
  assert.equal(a.path.length,0);
 }
 assert.equal(G.actionRangeError(s,a,x,y),'');
}
module.exports={walkToRange};
