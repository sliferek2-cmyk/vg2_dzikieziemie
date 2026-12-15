/* Unit and integration tests for native antialiasing and continuous shading. */
'use strict';
const test=require('node:test'),assert=require('node:assert/strict'),vm=require('node:vm'),fs=require('node:fs'),path=require('node:path');
/** Load the actual renderer scripts from the game build. */
function context(){
 const ctx=vm.createContext({Game:require('./engine.js'),console});
 for(const name of ['renderer.js','visuals.js','native_renderer.js'])vm.runInContext(fs.readFileSync(path.join(__dirname,name),'utf8'),ctx,{filename:name});
 return ctx;
}
const ctx=context();
/** Normalize typed arrays and cross-realm objects for Node assertions. */
function run(source){return JSON.parse(JSON.stringify(vm.runInContext(source,ctx)));}
test('mipmap averages are periodic and preserve the original mean',()=>{
 const v=run(`(()=>{const a=nativeMipmaps(Float32Array.from([0,2,4,6]),2),b=NATIVE_MIPS;
 return [a.map(m=>m.size),a[1].data[0],b.map(m=>m.size),b[8].data[0],NATIVE_TEXTURE.reduce((s,n)=>s+n,0)/NATIVE_TEXTURE.length];})()`);
 assert.deepEqual(v[0],[2,1]);assert.equal(v[1],3);assert.deepEqual(v[2],[256,128,64,32,16,8,4,2,1]);assert.ok(Math.abs(v[3]-v[4])<1e-6);
});
test('noise interpolation is continuous across zero and tile edges',()=>{
 const v=run(`(()=>{const a=textureAt(-1e-6,32.2,2.7),b=textureAt(1e-6,32.2,2.7),c=textureAt(256-1e-6,32.2,2.7),d=textureAt(.5,0);
 return [Math.abs(a-b),Math.abs(a-c),Math.abs(d-(NATIVE_TEXTURE[0]+NATIVE_TEXTURE[1])*.5),nativeNoiseLevel(0,12,8),NATIVE_TEXTURE[8*256+12]];})()`);
 assert.ok(v[0]<1e-5&&v[1]<1e-7&&v[2]<1e-8);assert.equal(v[3],v[4]);
});
test('distant foliage samples converge to the global noise average',()=>{
 const v=run(`(()=>{let a=0,b=0;const m=NATIVE_MIPS[8].data[0];for(let i=0;i<100;i++){a+=Math.abs(textureAt(i*9.7,i*17.1,1)-m);b+=Math.abs(textureAt(i*9.7,i*17.1,16)-m);}
 return [a,b,textureAt(12,19,256),m,Array.from({length:8},(_,i)=>surfaceValue(i+1,3,1,7,9,.05)).every(Number.isFinite)];})()`);
 assert.ok(v[1]<v[0]*.5);assert.equal(v[2],v[3]);assert.equal(v[4],true);
});
test('bilinear channel sample clamps borders and perceptual luma is correct',()=>{
 const v=run(`(()=>{const p=Uint8ClampedArray.from([0,0,0,255,100,0,0,255,200,0,0,255,252,0,0,255]);return [aaSample(p,2,2,.5,.5,0),aaSample(p,2,2,-9,7,0),aaLuma(p,4)];})()`);
 assert.deepEqual(v.slice(0,2),[138,200]);assert.ok(Math.abs(v[2]-29.9)<1e-8);
});
test('directional AA blends diagonal stair steps but leaves uniform surfaces and input unchanged',()=>{
 const v=run(`(()=>{const w=24,h=24,p=new Uint8ClampedArray(w*h*4),out=new Uint8ClampedArray(p.length),flat=new Uint8ClampedArray(p.length);
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){const i=(y*w+x)*4,n=x>y?250:10;p[i]=p[i+1]=p[i+2]=n;p[i+3]=255;flat[i]=flat[i+1]=flat[i+2]=77;flat[i+3]=255;}
 const before=Array.from(p);nativeAAFrame(p,w,h,out);let intermediate=0;for(let i=0;i<p.length;i+=4)if(out[i]>10&&out[i]<250)intermediate++;
 const original=before.every((x,i)=>x===p[i]),alpha=out.every((x,i)=>i%4!==3||x===255);
 nativeAAFrame(flat,w,h,out);return {intermediate,original,alpha,flat:flat.every((x,i)=>x===out[i])};})()`);
 assert.ok(v.intermediate>=24&&v.intermediate<100&&v.original&&v.alpha&&v.flat);
});
test('AA zero strength is identity and validates separate storage',()=>{
 const v=run(`(()=>{const p=Uint8ClampedArray.from({length:100},(_,i)=>i),out=new Uint8ClampedArray(100);nativeAAFrame(p,5,5,out,0);let rejected=false;try{nativeAAFrame(p,5,5,p);}catch(e){rejected=true;}return [p.every((x,i)=>x===out[i]),rejected];})()`);
 assert.deepEqual(v,[true,true]);
});
test('smoothTri carries per-vertex colours to native WebGL buffers',()=>{
 const v=run(`(()=>{const m=new NativeMesh();m.material=3;m.smoothTri([0,0,0],[1,0,0],[0,0,1],[1,0,0],[0,1,0],[0,1,0],[0,1,0],[0,1,0],[0,0,1]);const a=gpuVertices(compileNative(m));return [Array.from(a.slice(6,9)),Array.from(a.slice(16,19)),Array.from(a.slice(26,29)),[a[9],a[19],a[29]]];})()`);
 assert.deepEqual(v,[[1,0,0],[0,1,0],[0,0,1],[3,3,3]]);
});
test('foliage shared vertices have consistent colours and no facewise random jumps',()=>{
 const v=run(`(()=>{const m=new NativeMesh();m.material=3;m.blob(0,0,0,.4,.6,.35,[.4,.6,.2],9,5,41);const map=new Map();let mismatch=0;for(let i=0;i<m.a.length;i+=9){const key=m.a.slice(i,i+3).map(v=>Math.round(v*1e9)).join(','),c=m.a.slice(i+6,i+9);if(map.has(key)&&Math.hypot(...V.sub(c,map.get(key)))>1e-8)mismatch++;else map.set(key,c);}return [m.tags.length,mismatch,map.size];})()`);
 assert.equal(v[0],72);assert.equal(v[1],0);assert.ok(v[2]>30);
});
test('multisample selection respects both formats and the 4x budget',()=>{
 assert.deepEqual(run('[nativeSampleCount([8,4,2],[8,2]),nativeSampleCount([8,4,2],[4,2]),nativeSampleCount([8],[8]),nativeSampleCount([],[])]'),[2,4,0,0]);
});
/** Build a strict recording WebGL double for framebuffer lifecycle assertions. */
function fakeGL(){
 const calls=[],gl={calls,RENDERBUFFER:1,RGBA8:2,DEPTH_COMPONENT16:3,SAMPLES:4,FRAMEBUFFER:5,READ_FRAMEBUFFER:6,DRAW_FRAMEBUFFER:7,TEXTURE2:8,TEXTURE_2D:9,TEXTURE_MIN_FILTER:10,TEXTURE_MAG_FILTER:11,LINEAR:12,TEXTURE_WRAP_S:13,TEXTURE_WRAP_T:14,CLAMP_TO_EDGE:15,RGBA:16,UNSIGNED_BYTE:17,COLOR_ATTACHMENT0:18,DEPTH_ATTACHMENT:19,FRAMEBUFFER_COMPLETE:20,COLOR_BUFFER_BIT:21,NEAREST:22,DEPTH_TEST:23,TRIANGLES:24};
 let id=0;
 gl.getInternalformatParameter=()=>[4,2];gl.checkFramebufferStatus=()=>gl.FRAMEBUFFER_COMPLETE;
 for(const n of ['createFramebuffer','createTexture','createRenderbuffer'])gl[n]=()=>({type:n,id:++id});
 for(const n of ['activeTexture','bindTexture','texParameteri','texImage2D','bindFramebuffer','framebufferTexture2D','bindRenderbuffer','renderbufferStorageMultisample','framebufferRenderbuffer','renderbufferStorage','deleteFramebuffer','deleteRenderbuffer','deleteTexture','blitFramebuffer','viewport','disable','useProgram','uniform1i','uniform2f','uniform1f','drawArrays','enable'])gl[n]=(...args)=>calls.push([n,...args]);
 return gl;
}
test('GPU target resolves 4x MSAA and cleans up all owned resources exactly once',()=>{
 const gl=fakeGL();ctx.testGL=gl;const t=vm.runInContext('createAATarget(testGL,320,200)',ctx);assert.equal(t.samples,4);
 assert.equal(gl.calls.filter(c=>c[0]==='renderbufferStorageMultisample').length,2);
 ctx.testTarget=t;vm.runInContext('presentAA(testGL,testTarget,{}, {frame:1,pixel:2,strength:3},true)',ctx);
 assert.equal(gl.calls.filter(c=>c[0]==='blitFramebuffer').length,1);
 assert.ok(gl.calls.some(c=>c[0]==='uniform1f'&&c[2]===.55));
 vm.runInContext('deleteAATarget(testGL,testTarget)',ctx);
 assert.deepEqual(['deleteFramebuffer','deleteRenderbuffer','deleteTexture'].map(n=>gl.calls.filter(c=>c[0]===n).length),[2,2,1]);
});
test('GPU target falls back to one sample plus edge filter if MSAA incomplete',()=>{
 const gl=fakeGL();let count=0;gl.checkFramebufferStatus=()=>++count===2?0:gl.FRAMEBUFFER_COMPLETE;
 ctx.testGL=gl;const t=vm.runInContext('createAATarget(testGL,128,96)',ctx);
 assert.equal(t.samples,0);assert.equal(t.draw,t.resolve);
 ctx.testTarget=t;vm.runInContext('presentAA(testGL,testTarget,{}, {frame:1,pixel:2,strength:3},true)',ctx);
 assert.equal(gl.calls.filter(c=>c[0]==='blitFramebuffer').length,0);
 assert.ok(gl.calls.some(c=>c[0]==='uniform1f'&&c[2]===1));
});
