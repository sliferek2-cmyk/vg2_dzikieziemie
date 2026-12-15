'use strict';
const test=require('node:test'),assert=require('node:assert/strict');
const {request,localIP,addresses}=require('./desktop/lan.cjs');
const {createServer}=require('./server');
test('desktop accepts private IPv4 addresses and only the three game actions',async()=>{
 for(const ip of ['10.0.0.2','192.168.0.1','172.31.0.1'])assert.equal(localIP(ip),true);
 for(const ip of ['https://example.org','172.32.0.1','1.2.3.4','192.168.0.300','127.0.0.1:8080',null])assert.equal(localIP(ip),false);
 assert.ok(addresses().every(localIP));
 await assert.rejects(request('127.0.0.1','/'));
});
test('desktop LAN transport joins two players and publishes shared state',async t=>{
 const {server}=createServer();
 await new Promise((ok,fail)=>server.once('error',fail).listen(8080,'127.0.0.1',ok));
 t.after(()=>server.close());
 const api=(...args)=>request('127.0.0.1',...args);
 const a=await api('/api/join',{name:'Ada'}),b=await api('/api/join',{name:'Bór'});
 await api('/api/action',{type:'crouch',active:true},a.token);
 const state=await api('/api/state',undefined,b.token);
 assert.ok(state.players[a.id].crouching);
 assert.ok(state.expedition);
 await assert.rejects(api('/api/state',undefined,'bad'));
});
test('desktop package includes required UI boot and local protocol',()=>{
 const fs=require('node:fs');
 const page=fs.readFileSync('Dzikie_Ziemie_Native.html','utf8');
 assert.equal(page.split('boot();').length,2);
 assert.ok(page.includes('id="helpBtn"'));
 assert.ok(page.includes('id="joinBtn"'));
 assert.ok(page.includes('function api(path,body)'));
});
