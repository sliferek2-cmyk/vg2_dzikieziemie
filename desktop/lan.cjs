'use strict';
const {isIPv4}=require('node:net');
const os=require('node:os');
/** Only connect to a numeric private IPv4 address on the fixed game port. */
function localIP(ip){
 if(typeof ip!=='string'||!isIPv4(ip))return false;
 const [a,b]=ip.split('.').map(Number);
 return ip==='127.0.0.1'||a===10||(a===172&&b>=16&&b<=31)||(a===192&&b===168);
}
/** Display addresses useful to players on the same local network. */
function addresses(){
 return Object.values(os.networkInterfaces()).flat().filter(i=>!i.internal&&localIP(i.address)).map(i=>i.address);
}
/** Limit the desktop bridge to the three public game operations. */
async function request(ip,route,body,token){
 if(!localIP(ip)||!['/api/join','/api/state','/api/action'].includes(route))throw Error('Niepoprawny adres gry.');
 const get=route==='/api/state';
 const data=await fetch('http://'+ip+':8080'+route,{
  method:get?'GET':'POST',body:get?undefined:JSON.stringify(body),
  headers:{'Content-Type':'application/json',...(token?{Authorization:'Bearer '+token}:{})},
  signal:AbortSignal.timeout(6000),redirect:'error'
 });
 const result=await data.json();
 if(!data.ok)throw Error(result.error||'Błąd serwera.');
 return result;
}
module.exports={request,localIP,addresses};
