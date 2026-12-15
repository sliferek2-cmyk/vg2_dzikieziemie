/* Build a private offline preview; never change a stable HTML, manifest or starter ZIP. */
'use strict';
const fs=require('node:fs'),path=require('node:path');
const ROOT=path.resolve(__dirname,'..'),PRIVATE=path.join(ROOT,'.megascans-private');
const SLOTS=['rock-forest','rock-desert','stump'],LIMIT=12*1024*1024;
/** Validate a self-contained static GLB 2.0 with a conservative geometry/file budget. */
function validateGLB(bytes){
 if(bytes.length<20||bytes.length>LIMIT||bytes.readUInt32LE(0)!==0x46546c67||bytes.readUInt32LE(4)!==2||bytes.readUInt32LE(8)!==bytes.length)throw new Error('Invalid GLB 2.0 header or file exceeds 12 MiB');
 const length=bytes.readUInt32LE(12);
 if(length%4||length>bytes.length-20||bytes.readUInt32LE(16)!==0x4e4f534a)throw new Error('Invalid GLB JSON chunk');
 const json=JSON.parse(bytes.subarray(20,20+length).toString('utf8'));
 if(json.asset?.version!=='2.0'||!json.meshes?.length||json.skins?.length)throw new Error('A static glTF 2.0 mesh is required');
 for(const item of [...(json.buffers||[]),...(json.images||[])])
  if(item.uri!==undefined&&(typeof item.uri!=='string'||!item.uri.startsWith('data:')))throw new Error('External GLB resources are forbidden; export embedded images and buffers');
 const unsupported=['KHR_draco_mesh_compression','EXT_meshopt_compression','KHR_texture_basisu','EXT_mesh_gpu_instancing'];
 if([...(json.extensionsUsed||[]),...(json.extensionsRequired||[])].some(e=>unsupported.includes(e)))throw new Error('Export uncompressed GLB with PNG/JPEG textures');
 let triangles=0,parts=0;
 for(const mesh of json.meshes)for(const primitive of mesh.primitives||[]){
  if((primitive.mode??4)!==4||primitive.targets?.length)throw new Error('Only static triangles are supported');
  const count=json.accessors?.[primitive.indices??primitive.attributes?.POSITION]?.count;
  if(!Number.isSafeInteger(count)||count<=0||count%3)throw new Error('Invalid triangle accessor');
  triangles+=count/3;parts++;
 }
 if(!parts||parts>8||triangles>6000)throw new Error('Choose lower LOD: max 6000 triangles and 8 parts per scan');
 return json;
}
/** Read only named files in the ignored local directory; reject invalid files explicitly. */
function loadPack(directory){
 const pack={};
 for(const slot of SLOTS){
  const file=path.join(directory,slot+'.glb');
  if(!fs.existsSync(file))continue;
  if(fs.statSync(file).size>LIMIT)throw new Error(slot+': file exceeds 12 MiB');
  const bytes=fs.readFileSync(file);
  try{validateGLB(bytes);}catch(e){throw new Error(slot+': '+e.message);}
  pack[slot]=bytes.toString('base64');
 }
 if(!Object.keys(pack).length)throw new Error('No local GLB files found: '+SLOTS.join(', '));
 return pack;
}
/** Extend the existing pinned Three.js entry only for the private preview. */
function bundleThree(root,directory){
 const esbuild=require(path.join(directory,'node_modules','esbuild'));
 return esbuild.buildSync({
  stdin:{contents:"export * from './vendor/entry.mjs';\nexport {Box3, Matrix4} from 'three';\nexport {GLTFLoader} from 'three/addons/loaders/GLTFLoader.js';",resolveDir:root,sourcefile:'megascans-entry.mjs'},
  nodePaths:[path.join(directory,'node_modules')],bundle:true,format:'iife',globalName:'GluszaThree',target:'es2020',minify:true,write:false
 }).outputFiles[0].text.replace(/<\/script/gi,'<\\/script');
}
/** Embed authorized local scans in an ignored preview; leave the standard build unchanged. */
function buildPreview(){
 const pack=loadPack(PRIVATE),threeSource=bundleThree(ROOT,PRIVATE);
 const runtime=fs.readFileSync(path.join(__dirname,'megascans-runtime.js'),'utf8');
 const previewScript='const MegascansPack='+JSON.stringify(pack)+';\n'+runtime;
 const {renderHtml}=require('../build.js');
 const html=renderHtml({threeSource,previewScript});
 const output=path.join(PRIVATE,'preview.html');
 fs.writeFileSync(output,html);
 return output;
}
if(require.main===module){
 try{console.log('Local only: '+buildPreview());}
 catch(error){console.error(error.message);process.exitCode=1;}
}
module.exports={validateGLB,loadPack,bundleThree,buildPreview,SLOTS};
