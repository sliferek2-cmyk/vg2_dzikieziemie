/* Optional LAN server for Dzikie Ziemie. Node.js 20+; no npm dependencies. */
'use strict';
const http=require('node:http'),fs=require('node:fs'),path=require('node:path'),crypto=require('node:crypto'),G=require('./engine.js');
/** Create an isolated game server. Never expose this demonstration server to the public internet. */
function createServer({demo=false,classic=false}={}){const world=demo||classic?G.createWorld({demo}):G.newExpedition(),sessions=new Map();let seq=0;const page=fs.readFileSync(path.join(__dirname,'Dzikie_Ziemie_Native.html'));
 /** Send a JSON response with caching disabled. */
 function json(res,status,body){res.writeHead(status,{'Content-Type':'application/json; charset=utf-8','Cache-Control':'no-store','X-Content-Type-Options':'nosniff'});res.end(JSON.stringify(body));}
 /** Parse at most 4 KB of JSON request body. */
 async function body(req){let data='';for await(const chunk of req){data+=chunk;if(data.length>4096)throw Error('Zbyt duże polecenie.');}return JSON.parse(data||'{}');}
 /** Return a valid session and extend its activity timestamp. */
 function auth(req){const token=(req.headers.authorization||'').replace(/^Bearer /,'');const session=sessions.get(token);if(session)session.last=Date.now();return session;}
 /** Disconnect players who have not contacted the server for 45 seconds. */
 function prune(){for(const [token,s] of sessions){if(Date.now()-s.last>45000){G.releaseEscort(world,world.players[s.id]);delete world.players[s.id];sessions.delete(token);}}}
 /** Route same-origin game requests and reject unsupported paths. */
 const server=http.createServer(async(req,res)=>{try{const url=new URL(req.url,'http://localhost');if(req.method==='GET'&&(url.pathname==='/'||url.pathname==='/Dzikie_Ziemie_Native.html')){if(!url.searchParams.has('online')){res.writeHead(302,{Location:'/?online=1'});res.end();return;}res.writeHead(200,{'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-store'});res.end(page);return;}
 if(req.method==='POST'&&url.pathname==='/api/join'){prune();const d=await body(req);let t=typeof d.token==='string'?d.token:'',session=sessions.get(t);if(session){session.last=Date.now();return json(res,200,{id:session.id,token:t,state:world});}if(Object.keys(world.players).length>=10)return json(res,409,{error:'Serwer pełny (10/10).'});const id='p'+(++seq);t=crypto.randomBytes(24).toString('hex');G.join(world,id,typeof d.name==='string'?d.name.trim()||'Wędrowiec':'Wędrowiec',d.look);sessions.set(t,{id,last:Date.now(),actionAt:0,count:0});return json(res,200,{id,token:t,state:world});}
 if(url.pathname.startsWith('/api/')){const s=auth(req);if(!s)return json(res,401,{error:'Brak aktywnej sesji.'});if(req.method==='GET'&&url.pathname==='/api/state')return json(res,200,world);if(req.method==='POST'&&url.pathname==='/api/action'){if(Date.now()-s.actionAt>1000){s.actionAt=Date.now();s.count=0;}if(++s.count>18)return json(res,429,{error:'Zbyt wiele poleceń.'});const d=await body(req);const error=G.command(world,s.id,d);return json(res,error?400:200,{error});}}
 return json(res,404,{error:'Nie znaleziono.'});}catch(e){if(!res.headersSent)json(res,400,{error:'Nieprawidłowe żądanie.'});else res.end();}});
 const timer=setInterval(()=>{prune();if(sessions.size)G.tick(world,.1);},100);server.on('close',()=>clearInterval(timer));return {server,world,sessions};}
if(require.main===module){const port=Number(process.env.PORT)||8080,host=process.env.HOST||'0.0.0.0';const {server}=createServer();server.listen(port,host,()=>{console.log(`Dzikie Ziemie: http://localhost:${port}`);console.log('LAN: inni gracze wchodzą na adres IP hosta z tym samym portem. Nie wystawiaj serwera publicznie.');});}
module.exports={createServer};
