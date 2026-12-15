/* Tests use synthetic data only: no Fab or Megascans files are redistributed. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
const {validateGLB,loadPack}=require('./tools/megascans-preview.cjs'),Preview=require('./tools/megascans-runtime.js');
/** Create a small synthetic GLB header/JSON fixture to test input validation. */
function glb(overrides={}){
 const obj={asset:{version:'2.0'},meshes:[{primitives:[{attributes:{POSITION:0}}]}],accessors:[{count:3}],...overrides};
 const raw=Buffer.from(JSON.stringify(obj)),padding=(4-raw.length%4)%4,chunk=Buffer.concat([raw,Buffer.alloc(padding,32)]),header=Buffer.alloc(20);
 header.writeUInt32LE(0x46546c67,0);header.writeUInt32LE(2,4);header.writeUInt32LE(20+chunk.length,8);header.writeUInt32LE(chunk.length,12);header.writeUInt32LE(0x4e4f534a,16);
 return Buffer.concat([header,chunk]);
}
test('validateGLB checks container, static meshes, resource URIs and budgets',()=>{
 assert.equal(validateGLB(glb()).asset.version,'2.0');
 assert.throws(()=>validateGLB(Buffer.alloc(10)),/header/);
 assert.throws(()=>validateGLB(glb({images:[{uri:'https://example.com/image.jpg'}]})),/External/);
 assert.throws(()=>validateGLB(glb({accessors:[{count:18003}]})),/LOD/);
 assert.throws(()=>validateGLB(glb({extensionsUsed:['KHR_draco_mesh_compression']})),/uncompressed/);
 assert.throws(()=>validateGLB(glb({skins:[{}]})),/static/);
 assert.throws(()=>validateGLB(glb({accessors:[{count:4}]})),/accessor/);
});
test('loadPack reads only supported local names and rejects missing or invalid data',()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'dz-scan-test-'));
 try{
  assert.throws(()=>loadPack(dir),/No local/);
  fs.writeFileSync(path.join(dir,'rock-forest.glb'),glb());
  fs.writeFileSync(path.join(dir,'ignored.glb'),Buffer.alloc(4));
  assert.deepEqual(Object.keys(loadPack(dir)),['rock-forest']);
  fs.writeFileSync(path.join(dir,'stump.glb'),Buffer.alloc(4));
  assert.throws(()=>loadPack(dir),/stump/);
 }finally{fs.rmSync(dir,{recursive:true,force:true});}
});
/** Minimal authoritative game contract for slot decisions. */
const game={ROCK:{hits:3},rockStage:n=>n?.type==='rock'?n.stage:null,treeStage:n=>n?.type==='tree'?n.stage:null,biome:x=>x>20?'desert':'forest',hash:()=>.25};
test('slot uses biome and intact rock; preserves breaking, rubble, standing trees and loot',()=>{
 const slot=(node,x=10)=>Preview.slot(game,x,5,{node});
 assert.equal(slot({type:'rock',stage:'solid',amount:3}),'rock-forest');
 assert.equal(slot({type:'rock',stage:'solid',amount:3},21),'rock-desert');
 for(const stage of ['solid','breaking','rubble','depleted'])assert.equal(slot({type:'rock',stage,amount:2}),null);
 for(const stage of ['standing','falling','fallen','debris'])assert.equal(slot({type:'tree',stage}),null);
 assert.equal(slot({type:'tree',stage:'stump',loot:{wood:1}}),null);
 assert.equal(slot({type:'tree',stage:'stump'}),'stump');
 assert.equal(slot(null),null);
});
test('fitScale caps width/height proportionally and rejects invalid geometry',()=>{
 assert.equal(Preview.fitScale({x:1,y:2,z:0},'rock-forest'),.34);
 assert.equal(Preview.fitScale({x:3,y:.1,z:4},'stump'),.1);
 assert.throws(()=>Preview.fitScale({x:0,y:0,z:0},'stump'),/invalid/);
});
test('empty preview and failed loads preserve procedural models; placement resets',async()=>{
 const scan=new Preview({}, {},()=>assert.fail('unexpected load'),{});
 await scan.pending;
 const cell={node:{type:'rock',stage:'solid',amount:3}};
 assert.equal(scan.place(game,10,5,cell,1),false);
 scan.models.set('rock-forest',[]);
 assert.equal(scan.place(game,10,5,cell,1),true);
 assert.deepEqual(scan.placements.get('rock-forest'),[{x:10,y:.988,z:5,angle:Math.PI/2}]);
 scan.begin();assert.equal(scan.placements.size,0);
 const oldWarn=console.warn;console.warn=()=>{};
 try{await scan.load('stump','invalid');assert.equal(scan.errors.length,1);assert.equal(scan.models.has('stump'),false);}
 finally{console.warn=oldWarn;}
});
test('finish discards instance buffers only, preserves shared data and clears obsolete batches',()=>{
 const removed=[],added=[];
 class Matrix {
  /** Fake matrix preserving call order for verification. */
  makeRotationY(angle){this.angle=angle;return this;}
  /** Record placement. */
  setPosition(...p){this.position=p;return this;}
  /** Record local transform. */
  multiply(part){this.part=part;return this;}
 }
 class Mesh {
  /** Record allocation without a GPU. */
  constructor(geometry,material,count){Object.assign(this,{geometry,material,count,instanceMatrix:{},matrices:[]});}
  /** Store the instance transform. */
  setMatrixAt(i,m){this.matrices[i]=m;}
  /** Record bounds calculation. */
  computeBoundingSphere(){this.bounded=true;}
  /** Free just the instance buffers. */
  dispose(){this.disposed=true;}
 }
 const scan=new Preview({Matrix4:Matrix,InstancedMesh:Mesh},{add:x=>added.push(x),remove:x=>removed.push(x)},()=>{},{});
 const part={geometry:{},material:{},matrix:{}};
 scan.models.set('rock-forest',[part]);scan.place(game,10,5,{node:{type:'rock',stage:'solid',amount:3}},1);scan.finish();
 assert.equal(added[0].name,'megascans:rock-forest');assert.equal(added[0].count,1);assert.equal(added[0].bounded,true);
 assert.deepEqual(added[0].matrices[0].position,[10,.988,5]);assert.equal(added[0].matrices[0].part,part.matrix);
 scan.begin();scan.finish();assert.deepEqual(removed,added);assert.equal(removed[0].disposed,true);assert.equal(scan.instances.length,0);
});
