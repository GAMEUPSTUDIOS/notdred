'use strict';
// (harness from v70) new ships spawn in a random spawn zone (Finch I or II, ℵ17) at a random spot, never docked. Ships loaded
// from the ship list spawn in a Freeport (even one saved docked; one left in a combat zone comes back in the Freeport
// tied to that zone).
const assert=require('node:assert/strict'),{spawn}=require('node:child_process'),fs=require('node:fs'),os=require('node:os'),path=require('node:path'),{WebSocket}=require('ws');
const root=path.resolve(__dirname,'..');process.chdir(root);const era=require('../dist/modules/era.js');
const sleep=ms=>new Promise(r=>setTimeout(r,ms)),PORT=29000+Math.floor(Math.random()*900),dataDir=fs.mkdtempSync(path.join(os.tmpdir(),'fp-v70-')),DEV='v70-dev-token-123';
const log=[];let srv;const start=env=>{srv=spawn(process.execPath,['server/server.cjs','--port',String(PORT)],{cwd:root,env:{...process.env,NEW_SHIP_ZONE:'freeport',DATA_DIR:dataDir,DEV_TOKEN:DEV,SAVE_INTERVAL_MS:'250',...env}});srv.stderr.on('data',d=>log.push(String(d)));};start({IDLE_UNLOAD_MS:'500',SHIP_RETURN_MS:'3600000'});
let seq=0;
function client(name){return new Promise(res=>{const ws=new WebSocket(`ws://127.0.0.1:${PORT}/play`,{headers:{origin:`http://127.0.0.1:${PORT}`}});const c={name,ws,snap:null,waiting:new Map()};
 ws.on('message',raw=>{const m=JSON.parse(raw);if(m.type==='hello')ws.send(JSON.stringify({type:'hello',protocol:1,name,devToken:DEV}));if(m.type==='welcome')res(c);if(m.type==='joined'){c.room=m.room;c.snap=null;}if(m.type==='snapshot')c.snap=m.state;if(m.type==='evalResult'){const w=c.waiting.get(m.id);if(w){c.waiting.delete(m.id);w(m);}}});
 c.send=o=>ws.send(JSON.stringify(o));c.eval=code=>new Promise(r=>{const id=++seq;c.waiting.set(id,r);c.send({type:'eval',id,code});});});}
const until=async(f,ms=5000,label='condition')=>{const t=Date.now();while(!(await f())){if(Date.now()-t>ms)throw Error('Timed out: '+label);await sleep(40);}};
const val=async(c,code)=>{const r=await c.eval(code);if(!r.ok)throw Error(r.error);return JSON.parse(r.result);};
// Leave, wait until the server has unloaded the ship (it is then only a file), and join it again from the list.
const reload=async c=>{const room=c.room;c.send({type:'leave'});await until(async()=>{const list=await (await fetch(`http://127.0.0.1:${PORT}/health`)).json();return list.loaded===0;},6000,'ship unloaded');c.room=null;c.send({type:'join',room});await until(()=>c.room&&c.snap,5000,'rejoined');await sleep(300);};

const go=async(c,z)=>{await val(c,`zoneTo('${z}');1`);await until(()=>c.snap?.zone===z,5000,'in '+z);await sleep(400);};
(async()=>{let ok=false;try{await sleep(900);
 const c=await client('Cap');c.send({type:'create',name:'Respawn'});await until(()=>c.room&&c.snap,5000,'created');await sleep(300);
 // Despawned (left empty and unloaded), then loaded again from the ship list: the Freeport it was in, or the one tied to
 // the zone it was in — never Freeport I by default.
 for(const [z,want] of [['freeport2','freeport2'],['freeport3','freeport3'],['finch2','freeport2'],['sparrow','freeport3'],['finch','freeport'],['freeport2','freeport2']]){
  await go(c,z);await reload(c);const s=await val(c,'zone');assert.equal(s,want,'left in '+z+', it comes back in '+want);}
 // The derelict timer: an empty ship in a combat zone is returned home first, then unloaded; it comes back there.
 srv.kill('SIGTERM');await sleep(800);start({IDLE_UNLOAD_MS:'1500',SHIP_RETURN_MS:'400'});await sleep(1200);
 const d=await client('Cap2');const room=c.room;d.send({type:'join',room});await until(()=>d.room&&d.snap,6000,'joined after restart');await sleep(300);
 assert.equal(await val(d,'zone'),'freeport2','after a server restart it is still in Freeport II');
 await go(d,'sparrow');d.send({type:'leave'});await until(async()=>(await (await fetch(`http://127.0.0.1:${PORT}/health`)).json()).loaded===0,8000,'returned and unloaded');d.room=null;
 d.send({type:'join',room});await until(()=>d.room&&d.snap,5000,'rejoined');await sleep(300);assert.equal(await val(d,'zone'),'freeport3','returned to Freeport III, the one tied to Sparrow I');
 const errs=log.filter(l=>/Error|failed/.test(l));assert.equal(errs.length,0,errs.join(''));
 ok=true;console.log('PASS: v82 — ships come back in the Freeport they were in, or the one tied to their zone (after unloading, the derelict return, and a server restart).');
}catch(e){console.error(e);console.error(log.join(''));}finally{srv.kill('SIGTERM');await sleep(300);fs.rmSync(dataDir,{recursive:true,force:true});process.exit(ok?0:1);}})();
