/* Integrate an explicitly approved, immutable game snapshot into a clean stable checkout. */
'use strict';
const fs=require('node:fs'),path=require('node:path'),os=require('node:os');
const {execFileSync,spawnSync}=require('node:child_process');
const {validateCatalog,modKey,digest}=require('../desktop/mods.cjs');
const {validate:validateManifest,gamePage}=require('../desktop/updates.cjs');
const CATALOG='desktop/mods.json',HISTORY='desktop/mod-promotions.json',PACKAGE='desktop/package.json';
const GENERATED=['Dzikie_Ziemie.html','Dzikie_Ziemie_Native.html','desktop/update.json','desktop/Dzikie-Ziemie-Start.zip'];
const SHA=/^[a-f0-9]{40}$/;
const MAX=128*1024*1024;
/** Call Git with literal paths and no shell interpolation. */
function git(root,args,input){
 return execFileSync('git',['--literal-pathspecs',...args],{cwd:root,input,maxBuffer:MAX,stdio:['pipe','pipe','pipe']});
}
/** Decode a small Git response. */
function line(root,args){return git(root,args).toString('utf8').trim();}
/** Reject symbolic, abbreviated or option-like commit identifiers. */
function exactSha(value){
 if(typeof value!=='string'||!SHA.test(value))throw Error('Podaj pełny, 40-znakowy SHA commitu.');
 return value;
}
/** Read a committed file without executing any of its content. */
function blob(root,commit,name){return git(root,['show',exactSha(commit)+':'+name]);}
/** Check Git ancestry, distinguishing an ordinary negative result from an error. */
function ancestor(root,from,to){
 const r=spawnSync('git',['merge-base','--is-ancestor',exactSha(from),exactSha(to)],{cwd:root,encoding:'utf8'});
 if(r.status===0)return true;if(r.status===1)return false;
 throw Error(r.stderr||'Nie można sprawdzić historii Git.');
}
/** Increment the stable patch version, without trusting the snapshot's version number. */
function nextVersion(value){
 if(typeof value!=='string'||!/^\d{1,5}\.\d{1,5}\.\d{1,5}$/.test(value))throw Error('Niepoprawna wersja stabilna.');
 const n=value.split('.').map(Number);
 if(n[2]<99999)n[2]++;else if(n[1]<99999){n[1]++;n[2]=0;}else if(n[0]<99999){n[0]++;n[1]=0;n[2]=0;}else throw Error('Brak kolejnego numeru wersji.');
 return n.join('.');
}
/** Validate the append-only audit ledger before using previously promoted source ancestry. */
function history(bytes){
 const h=JSON.parse(bytes);
 if(h?.schema!==1||!Array.isArray(h.promotions))throw Error('Niepoprawna historia promocji.');
 for(const e of h.promotions){
  if(!e||typeof e.id!=='string'||!/^[a-z0-9][a-z0-9-]{0,47}$/.test(e.id)||!SHA.test(e.commit)||!SHA.test(e.base)||!SHA.test(e.sourceBase)||!(/^[a-f0-9]{64}$/.test(e.sha256))||typeof e.version!=='string'||!(/^\d{1,5}\.\d{1,5}\.\d{1,5}$/.test(e.version)))throw Error('Niepoprawny wpis historii promocji.');
 }
 if(h.blocked!==undefined&&(!Array.isArray(h.blocked)||h.blocked.some(e=>!e||typeof e.commit!=='string'||!SHA.test(e.commit)||typeof e.reason!=='string'||!e.reason.trim())))throw Error('Niepoprawna lista MOD tylko do testów.');
 if(new Set(h.promotions.map(e=>e.id+'--'+e.commit)).size!==h.promotions.length)throw Error('Powtórzony wpis historii promocji.');
 return h;
}
/** Classify the source delta: generated assets and test-only workflow reports are not imported. */
function classify(name){
 if(GENERATED.includes(name)||[CATALOG,HISTORY,PACKAGE].includes(name)||/^\.github\/workflows\/[a-zA-Z0-9_.-]+\.ya?ml$/.test(name)||
    /^[a-zA-Z0-9_-]+(?:-results|-verification|-preview)\.(?:txt|png)$/.test(name)||['wilderness-fpp.png'].includes(name))return 'ignore';
 if(name==='AGENTS.md'||name==='promote-mod.test.js')return 'protected';
 if(name==='desktop/controls.js'||name==='template.html'||name==='browser_test.py'||/^[a-zA-Z0-9_.-]+\.(?:js|css|md)$/.test(name)&&!name.startsWith('.')||
    /^[a-zA-Z0-9_-]+_browser_test\.py$/.test(name)||/^vendor\/[a-zA-Z0-9_-]+\.(?:js|mjs|txt)$/.test(name))return 'source';
 return 'protected';
}
/** Parse NUL-delimited changes with renames represented as separate additions/deletions. */
function changes(root,from,to){
 const raw=git(root,['diff','--name-status','-z','--no-renames',exactSha(from),exactSha(to)]).toString('utf8').split('\0').filter(Boolean);
 if(raw.length%2)throw Error('Niepoprawna lista zmian Git.');
 const result=[];
 for(let i=0;i<raw.length;i+=2)result.push({status:raw[i],name:raw[i+1]});
 return result;
}
/** Permit regular source files only; deletion/type-change of existing sources requires manual integration. */
function sourceDelta(root,from,to){
 const source=[],ignored=[];
 for(const c of changes(root,from,to)){
  const kind=classify(c.name);
  if(kind==='ignore'){ignored.push(c.name);continue;}
  if(kind!=='source'||!['A','M'].includes(c.status))throw Error('Wymagana ręczna integracja: '+c.status+' '+c.name);
  const entry=line(root,['ls-tree',to,'--',c.name]);
  if(!/^100(?:644|755) blob [a-f0-9]{40}\t/.test(entry))throw Error('Niedozwolony typ pliku: '+c.name);
  source.push(c.name);
 }
 return {source,ignored};
}
/** Prefer the newest already promoted ancestor of a subsequent snapshot, without guessing ambiguous histories. */
function sourceBase(root,base,commit,h){
 const common=line(root,['merge-base','--all',base,commit]).split('\n').filter(Boolean);
 if(common.length!==1)throw Error('Niejednoznaczna wspólna baza. Zintegruj MOD ręcznie.');
 let best=exactSha(common[0]);
 const candidates=[...new Set(h.promotions.map(e=>e.commit))].filter(sha=>{
  const exists=spawnSync('git',['cat-file','-e',sha+'^{commit}'],{cwd:root});
  return exists.status===0&&ancestor(root,best,sha)&&ancestor(root,sha,commit);
 });
 for(const sha of candidates){
  if(ancestor(root,best,sha))best=sha;
  else if(!ancestor(root,sha,best))throw Error('Niejednoznaczna historia poprzednich promocji.');
 }
 return best;
}
/** Treat explicit test-only metadata as a permanent promotion veto, including derived snapshots. */
function restricted(entry){
 for(const flag of ['testOnly','promotable'])if(Object.hasOwn(entry,flag)&&typeof entry[flag]!=='boolean')throw Error('Niepoprawna flaga polityki MOD: '+flag);
 return entry.testOnly===true||entry.promotable===false;
}
/** Check catalog flags and retired test-only revisions recorded in the stable audit ledger. */
function blocked(root,raw,h,commit){
 const deny=new Set([...raw.mods.filter(restricted).map(m=>m.commit),...(h.blocked||[]).map(e=>e.commit)]);
 for(const sha of deny){
  if(sha===commit)return true;
  if(spawnSync('git',['cat-file','-e',sha+'^{commit}'],{cwd:root}).status===0&&ancestor(root,sha,commit))return true;
 }
 return false;
}
/** Select exactly the catalogued SHA and authenticate its standalone HTML against the stable catalog. */
function inspect(root,base,id,commit){
 exactSha(base);exactSha(commit);
 const raw=JSON.parse(blob(root,base,CATALOG)),entries=validateCatalog(raw);
 const mod=entries.find(m=>m.id===id&&m.commit===commit);
 if(!mod)throw Error('Nie ma takiej rewizji MOD w katalogu stabilnym.');
 const h=history(blob(root,base,HISTORY));
 if(blocked(root,raw,h,commit))throw Error('MOD jest wyłącznie testowy (testOnly/promotable). Promocja zabroniona.');
 if(line(root,['rev-parse',commit+'^{commit}'])!==commit)throw Error('SHA nie wskazuje na commit.');
 if(digest(blob(root,commit,'Dzikie_Ziemie_Native.html'))!==mod.sha256)throw Error('Niezgodna suma SHA-256 MOD.');
 const pkg=JSON.parse(blob(root,base,PACKAGE));
 const result={base,id,commit,key:modKey(mod),sha256:mod.sha256,currentVersion:pkg.version};
 if(ancestor(root,commit,base)||h.promotions.some(e=>e.id===id&&e.commit===commit))return {...result,status:'already'};
 const from=sourceBase(root,base,commit,h);
 const delta=sourceDelta(root,from,commit);
 if(!delta.source.length)return {...result,status:'already',reason:'Brak nowych źródeł gry.'};
 return {...result,status:'ready',sourceBase:from,version:nextVersion(pkg.version),source:delta.source,ignored:delta.ignored};
}
/** Refuse dirty or unrelated checkouts before touching the index or files. */
function clean(root,base){
 if(line(root,['rev-parse','HEAD'])!==exactSha(base))throw Error('HEAD różni się od zatwierdzonego main.');
 if(line(root,['rev-parse','--is-shallow-repository'])==='true')throw Error('Promocja wymaga pełnej historii Git.');
 if(line(root,['status','--porcelain','--untracked-files=normal']))throw Error('Użyj czystej, roboczej kopii repozytorium.');
}
/** Apply the source patch with Git's three-way merge, retaining unrelated newer stable changes. */
function applySource(root,plan){
 const patch=git(root,['diff','--binary','--full-index','--no-renames','--no-ext-diff',plan.sourceBase,plan.commit,'--',...plan.source]);
 try{git(root,['apply','--3way','--index','-'],patch);}
 catch(e){throw Error('Konflikt integracji. Nie publikuję MOD. '+(e.stderr?.toString()||e.message));}
 if(line(root,['ls-files','-u']))throw Error('Konflikt integracji. Nie publikuję MOD.');
 return git(root,['diff','--cached','--name-only','-z']).toString('utf8').split('\0').filter(Boolean).sort();
}
/** Store JSON with stable formatting. */
function writeJson(file,data){fs.writeFileSync(file,JSON.stringify(data,null,2)+'\n');}
/** Stage exactly one owner-approved revision, leaving generated files for the real build. */
function prepare(root,base,id,commit){
 clean(root,base);
 const plan=inspect(root,base,id,commit);
 if(plan.status!=='ready')return plan;
 const applied=applySource(root,plan);
 if(!applied.length)return {...plan,status:'already',reason:'Zmiany źródłowe są już obecne.'};
 if(applied.some(p=>!plan.source.includes(p)))throw Error('Nieoczekiwany plik po integracji.');
 const pkg=JSON.parse(blob(root,base,PACKAGE));pkg.version=plan.version;
 writeJson(path.join(root,PACKAGE),pkg);
 const h=history(blob(root,base,HISTORY));
 h.promotions.push({id,commit,sha256:plan.sha256,base,sourceBase:plan.sourceBase,version:plan.version});
 writeJson(path.join(root,HISTORY),h);
 git(root,['add','--',PACKAGE,HISTORY]);
 return {...plan,applied,stagedTree:line(root,['write-tree'])};
}
/** Check the exact release bytes, using the unchanged stable updater's validation and overlay. */
function verifyRelease(read,version){
 const a=read(GENERATED[0]),b=read(GENERATED[1]);
 if(!a.equals(b))throw Error('HTML nie są identyczne.');
 const meta=validateManifest(JSON.parse(read('desktop/update.json')));
 if(meta.version!==version||JSON.parse(read(PACKAGE)).version!==version)throw Error('Nieaktualny manifest wydania.');
 for(const [name,sha] of Object.entries(meta.files))if(digest(read(name))!==sha)throw Error('Niezgodny hash pliku wydania: '+name);
 if(digest(gamePage(b,read('desktop/controls.js')))!==meta.game)throw Error('Niezgodny hash nakładki desktop.');
 if(read('desktop/Dzikie-Ziemie-Start.zip').subarray(0,4).toString('hex')!=='504b0304')throw Error('Brak poprawnego ZIP startowego.');
 return meta;
}
/** Seal the tested integration into a one-parent commit and a Git bundle, with no network or publication. */
function seal(root,plan,bundle){
 if(plan.status!=='ready'||line(root,['rev-parse','HEAD'])!==exactSha(plan.base)||line(root,['write-tree'])!==plan.stagedTree)throw Error('Źródła lub indeks zmieniły się podczas testów.');
 const dirty=git(root,['diff','--name-only','-z']).toString('utf8').split('\0').filter(Boolean);
 if(dirty.some(p=>!GENERATED.includes(p)&&classify(p)!=='ignore'))throw Error('Testy zmieniły śledzone źródła: '+dirty.join(', '));
 verifyRelease(n=>fs.readFileSync(path.join(root,n)),plan.version);
 git(root,['add','--',...GENERATED]);
 const tree=line(root,['write-tree']);
 const commit=line(root,['commit-tree',tree,'-p',plan.base,'-m','Promote MOD '+plan.id+' to '+plan.version+'\n\nApproved snapshot: '+plan.commit]);
 git(root,['update-ref','refs/heads/promotion-tested',commit]);
 git(root,['bundle','create',path.resolve(bundle),'refs/heads/promotion-tested','^'+plan.base]);
 return {...plan,candidate:exactSha(commit)};
}
/** Recheck the sealed commit against the original request, without checking out or executing candidate code. */
function verifyCandidate(root,plan,base,id,commit){
 if(plan.status!=='ready'||plan.base!==base||plan.id!==id||plan.commit!==commit||line(root,['rev-parse','HEAD'])!==exactSha(base))throw Error('Pakiet nie odpowiada zatwierdzonej rewizji.');
 const expected=inspect(root,base,id,commit);
 if(expected.status!=='ready'||expected.version!==plan.version||expected.sha256!==plan.sha256||expected.sourceBase!==plan.sourceBase)throw Error('Zmieniły się dane promocji.');
 const candidate=exactSha(plan.candidate);
 if(line(root,['show','-s','--format=%P',candidate])!==base)throw Error('Kandydat nie jest pojedynczym potomkiem zatwierdzonego main.');
 const delta=changes(root,base,candidate);
 const actual=delta.filter(c=>!GENERATED.includes(c.name)&&![PACKAGE,HISTORY].includes(c.name));
 if(!actual.length||actual.some(c=>!['A','M'].includes(c.status)||!expected.source.includes(c.name))||
    JSON.stringify(actual.map(c=>c.name).sort())!==JSON.stringify(plan.applied))throw Error('Kandydat zawiera niezatwierdzone zmiany.');
 for(const c of delta)if(!['A','M'].includes(c.status)||!/^100(?:644|755) blob [a-f0-9]{40}\t/.test(line(root,['ls-tree',candidate,'--',c.name])))throw Error('Nieprawidłowy plik kandydata: '+c.name);
 const h=history(blob(root,base,HISTORY));
 h.promotions.push({id,commit,sha256:expected.sha256,base,sourceBase:expected.sourceBase,version:expected.version});
 if(JSON.stringify(history(blob(root,candidate,HISTORY)))!==JSON.stringify(h))throw Error('Niezgodna historia promocji.');
 const pkg=JSON.parse(blob(root,base,PACKAGE));pkg.version=expected.version;
 if(JSON.stringify(JSON.parse(blob(root,candidate,PACKAGE)))!==JSON.stringify(pkg))throw Error('Niezgodna konfiguracja aplikacji.');
 verifyRelease(n=>blob(root,candidate,n),expected.version);
 verifySourceTree(root,plan,candidate);
 return candidate;
}
/** Reproduce the approved source merge in a temporary worktree; do not execute candidate modules. */
function verifySourceTree(root,plan,candidate){
 const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'dz-promotion-verify-')),dir=path.join(tmp,'work');
 try{
  git(root,['worktree','add','--detach',dir,plan.base]);
  const reproduced=prepare(dir,plan.base,plan.id,plan.commit);
  if(reproduced.status!=='ready'||reproduced.stagedTree!==plan.stagedTree)throw Error('Nie można odtworzyć zatwierdzonych źródeł.');
  const difference=git(root,['diff','--name-only','-z',reproduced.stagedTree,candidate]).toString('utf8').split('\0').filter(Boolean);
  if(difference.some(p=>!GENERATED.includes(p)))throw Error('Kandydat różni się od odtworzonej integracji źródeł.');
 }finally{
  if(fs.existsSync(dir))git(root,['worktree','remove','--force',dir]);
  fs.rmSync(tmp,{recursive:true,force:true});
 }
}
/** Confirm publication is an explicit manual dispatch by the repository owner, including reruns. */
function authorized(env){
 return env.GITHUB_ACTIONS==='true'&&env.GITHUB_REPOSITORY==='sliferek2-cmyk/vg2_dzikieziemie'&&
  env.GITHUB_REF==='refs/heads/main'&&env.GITHUB_EVENT_NAME==='workflow_dispatch'&&
  env.GITHUB_ACTOR==='sliferek2-cmyk'&&env.GITHUB_TRIGGERING_ACTOR==='sliferek2-cmyk'&&env.PROMOTION_APPROVED==='true';
}
/** Read the actual remote main ref, not a possibly stale tracking branch. */
function remoteHead(root,remote){
 const output=line(root,['ls-remote','--refs',remote,'refs/heads/main']);
 const match=output.match(/^([a-f0-9]{40})\trefs\/heads\/main$/);
 if(!match)throw Error('Brak jednoznacznego main na zdalnym repozytorium.');
 return match[1];
}
/** Publish the exact tested commit using only non-force pushes; reject any intervening stable changes. */
function pushCandidate(root,base,candidate,branch,remote='origin'){
 exactSha(base);exactSha(candidate);
 if(!/^chatgpt\/promote-mod-\d+-\d+$/.test(branch))throw Error('Niepoprawna gałąź publikacji.');
 if(line(root,['show','-s','--format=%P',candidate])!==base||remoteHead(root,remote)!==base)throw Error('Main zmienił się. Uruchom ponowne testy.');
 git(root,['push',remote,candidate+':refs/heads/'+branch]);
 if(remoteHead(root,remote)!==base)throw Error('Main zmienił się podczas publikacji. Kandydat pozostał na gałęzi '+branch);
 // The server rejects a non-fast-forward push if another writer moves main in this interval.
 git(root,['push',remote,candidate+':refs/heads/main']);
 if(remoteHead(root,remote)!==candidate)throw Error('Main zmienił się po publikacji; sprawdź stan repozytorium.');
 return {candidate,branch};
}
/** Display catalog entries and integration status without making changes. */
function list(root,base){
 const h=history(blob(root,base,HISTORY));
 const raw=JSON.parse(blob(root,base,CATALOG));
 return validateCatalog(raw).map(m=>{
  const exists=spawnSync('git',['cat-file','-e',m.commit+'^{commit}'],{cwd:root}).status===0;
  return {...m,status:blocked(root,raw,h,m.commit)?'test-only':h.promotions.some(e=>e.id===m.id&&e.commit===m.commit)||exists&&ancestor(root,m.commit,base)?'already':'test'};
 });
}
/** CLI stages and verifies disposable checkouts; only the separate owner-approved CI job may publish. */
function main(args,root=process.cwd()){
 const [command,...rest]=args;
 if(command==='list'&&rest.length===0)return list(root,line(root,['rev-parse','HEAD']));
 if(command==='plan'&&rest.length===3)return inspect(root,rest[0],rest[1],rest[2]);
 if(command==='prepare'&&rest.length===4){
  const [base,id,commit,file]=rest,result=prepare(root,base,id,commit);writeJson(file,result);return result;
 }
 if(command==='seal'&&rest.length===2){
  const [file,bundle]=rest,result=seal(root,JSON.parse(fs.readFileSync(file)),bundle);writeJson(file,result);return result;
 }
 if(command==='verify'&&rest.length===4){
  const [file,base,id,commit]=rest;return {candidate:verifyCandidate(root,JSON.parse(fs.readFileSync(file)),base,id,commit)};
 }
 if(command==='publish'&&rest.length===5){
  if(!authorized(process.env))throw Error('Publikacja wymaga jawnego zatwierdzenia przez właściciela w GitHub Actions.');
  const [file,base,id,commit,branch]=rest,candidate=verifyCandidate(root,JSON.parse(fs.readFileSync(file)),base,id,commit);
  return pushCandidate(root,base,candidate,branch);
 }
 throw Error('Użycie: list | plan BASE ID SHA | prepare BASE ID SHA PLAN.json | seal PLAN.json BUNDLE | verify PLAN.json BASE ID SHA | publish PLAN.json BASE ID SHA BRANCH (tylko zatwierdzony CI)');
}
if(require.main===module){
 try{console.log(JSON.stringify(main(process.argv.slice(2)),null,2));}
 catch(e){console.error(e.message);process.exitCode=1;}
}
module.exports={git,line,exactSha,blob,ancestor,nextVersion,history,classify,changes,sourceDelta,sourceBase,restricted,blocked,inspect,clean,applySource,writeJson,prepare,verifyRelease,seal,verifyCandidate,verifySourceTree,authorized,remoteHead,pushCandidate,list,main,GENERATED};
