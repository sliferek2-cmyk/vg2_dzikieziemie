/* Prepare a self-contained CC0 rig and a pinned Three.js loader bundle. */
'use strict';
const fs=require('node:fs'),path=require('node:path');
const ROOT=path.resolve(__dirname,'..');
/** Reject external resources and unbounded meshes before they reach the offline game. */
function inspectGLB(bytes,optimized=true){
 const limit=(optimized?16:40)*1024*1024;
 if(bytes.length<20||bytes.length>limit||bytes.readUInt32LE(0)!==0x46546c67||bytes.readUInt32LE(4)!==2||bytes.readUInt32LE(8)!==bytes.length)throw Error('Invalid GLB header/size');
 const n=bytes.readUInt32LE(12);if(n%4||n>bytes.length-20||bytes.readUInt32LE(16)!==0x4e4f534a)throw Error('Invalid JSON chunk');
 const json=JSON.parse(bytes.subarray(20,20+n).toString('utf8'));
 if(json.asset?.version!=='2.0'||!json.skins?.length||!json.animations?.some(a=>/walk/i.test(a.name||'')))throw Error('Actual rig and walk animation required');
 for(const item of [...(json.buffers||[]),...(json.images||[])])if(item.uri!==undefined&&(typeof item.uri!=='string'||!item.uri.startsWith('data:')))throw Error('External resources forbidden');
 if((json.extensionsRequired||[]).some(e=>['KHR_draco_mesh_compression','EXT_meshopt_compression','KHR_texture_basisu'].includes(e)))throw Error('Unsupported compressed geometry or textures');
 let triangles=0,parts=0;
 for(const mesh of json.meshes||[])for(const p of mesh.primitives||[]){
  if((p.mode??4)!==4)throw Error('Non-triangle primitive');
  const count=json.accessors?.[p.indices??p.attributes?.POSITION]?.count;
  if(!Number.isSafeInteger(count)||count<=0||count%3)throw Error('Invalid triangle count');
  triangles+=count/3;parts++;
 }
 if(!parts||triangles>(optimized?120000:1000000)||parts>64)throw Error('Optimize the mesh to at most 120000 triangles and 64 primitives');
 return {triangles,parts,skins:json.skins.length,animations:json.animations.map(a=>a.name)};
}
/** Bundle the official GLTF loader with the exact existing Three.js release. */
function bundleThree(deps){
 const esbuild=require(path.join(deps,'node_modules','esbuild'));
 return esbuild.buildSync({stdin:{contents:"export * from './vendor/entry.mjs';\nexport {Box3,AnimationMixer} from 'three';\nexport {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js';\nexport {clone as cloneSkeleton} from 'three/addons/utils/SkeletonUtils.js';",resolveDir:ROOT,sourcefile:'villager-entry.mjs'},nodePaths:[path.join(deps,'node_modules')],bundle:true,format:'iife',globalName:'GluszaThree',target:'es2020',minify:true,write:false}).outputFiles[0].text.replace(/<\/script/gi,'<\\/script');
}
/** Materialize only a validated optimized CC0 asset and reproducible offline bundle. */
function prepare(input,deps){
 const bytes=fs.readFileSync(input),summary=inspectGLB(bytes),source=bundleThree(path.resolve(deps));
 fs.writeFileSync(path.join(ROOT,'vendor/villager-rigged.glb'),bytes);
 fs.writeFileSync(path.join(ROOT,'vendor/three-villager.js'),source);
 return summary;
}
if(require.main===module){
 if(process.argv[2]==='--inspect-original')console.log(JSON.stringify(inspectGLB(fs.readFileSync(process.argv[3]),false),null,2));
 else console.log(JSON.stringify(prepare(process.argv[2],process.argv[3]),null,2));
}
module.exports={inspectGLB,bundleThree,prepare};
