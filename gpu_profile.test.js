'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict');
const {adapter,choose,scale}=require('./gpu_profile.js');
test('read active renderer and allow redacted WebGL adapter names',()=>{
 assert.match(adapter(null),/CPU/);
 assert.match(adapter({getExtension:()=>null}),/niedostępna/);
 assert.equal(adapter({getExtension:()=>({UNMASKED_RENDERER_WEBGL:7}),getParameter:n=>n===7?'NVIDIA':''}),'NVIDIA');
});
test('4060 automatic quality, override, software and capacity limits',()=>{
 const name='ANGLE (NVIDIA, NVIDIA GeForce RTX 4060 Laptop GPU Direct3D11)';
 const high=choose(name,'',16384,16);
 assert.ok(high.ultra&&!high.lite);
 assert.equal(high.shadow,3072);
 assert.equal(high.filtering,16);
 assert.ok(choose(name,'?lite=1',8192,8).lite);
 assert.equal(choose('hidden','?ultra=1',8192,8).filtering,8);
 assert.ok(!choose('hidden','',8192,16).ultra);
 assert.ok(!choose(name,'',2048,16).ultra);
 assert.ok(!choose('SwiftShader','?ultra=1',8192,16).ultra);
 assert.equal(scale(high,1920,1080,1),1.25);
 assert.equal(scale(high,2560,1440,2),1);
 assert.equal(scale(high,3840,2160,1),2/3);
 assert.equal(scale({lite:true},1440,920),.5);
 assert.equal(scale({},1920,1080),1);
});
