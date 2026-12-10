'use strict';
// v80: the fabricator window shows what the server has. A finished job used to stay on screen forever: the server
// leaves out a job that is done (job is null), and the page kept the last one it had. Real server and browser: queue
// three blocks, wait, and the window shows no job and an empty queue, while the three blocks lie at the item doors.
// Skipped without Playwright.
const assert=require('node:assert/strict'),{spawn}=require('node:child_process'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
let chromium;try{({chromium}=require('playwright'));}catch{console.log('SKIP: fabricator queue test (Playwright is not installed here).');process.exit(0);}
const root=path.resolve(__dirname,'..'),PORT=36000+Math.floor(Math.random()*900),dataDir=fs.mkdtempSync(path.join(os.tmpdir(),'fp-v80-')),TOKEN='v80-token-123456';
const srv=spawn(process.execPath,['server/server.cjs','--port',String(PORT)],{cwd:root,env:{...process.env,NEW_SHIP_ZONE:'freeport',DATA_DIR:dataDir,DEV_TOKEN:TOKEN}});let log='';srv.stdout.on('data',d=>log+=d);srv.stderr.on('data',d=>log+=d);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
(async()=>{let ok=false,b;try{
 for(let i=0;i<100&&!/listening/.test(log);i++)await sleep(100);
 try{b=await chromium.launch();}catch{console.log('SKIP: fabricator queue test (no browser).');ok=true;return;}
 const p=await b.newPage({viewport:{width:1200,height:800}});const errors=[];p.on('pageerror',e=>errors.push(e.message));p.on('dialog',d=>d.accept('Fab Ship'));
 await p.goto(`http://127.0.0.1:${PORT}/`);await p.waitForTimeout(600);await p.evaluate(()=>{const m=document.getElementById('modechooser');if(m)m.style.display='none';});
 await p.fill('#serverurl',`ws://127.0.0.1:${PORT}/play`);await p.fill('input[placeholder^="Host token"]',TOKEN);await p.click('text=Connect');await p.waitForTimeout(600);await p.click('text=New Ship');
 await p.waitForFunction(()=>typeof netState!=='undefined'&&netState?.crew?.length>0,null,{timeout:15000});await p.waitForTimeout(800);
 const ship=code=>p.evaluate(code=>new Promise(res=>runLiveCode('ship',code,res)),code);
 // Stand by the starter fabricator, open its window, queue three blocks.
 await ship(`(()=>{const f=terrainOfType('fabricator')[0],q=f.body.getPosition();for(const id of crew.keys()){bindCrew(id);piloting=false;player.setTransform(V(q.x,q.y+.8),0);storeCrew();}return 1;})()`);await p.waitForTimeout(800);
 await p.evaluate(()=>openCraft(terrainOfType('fabricator')[0]));await p.waitForTimeout(300);assert.ok(await p.evaluate(()=>el('craft').open),'the window is open');
 // Clicking a tile takes one off: queue ladders behind, click their tile twice.
 await p.evaluate(()=>{craft('block',3);craft('ladder',3);});await p.waitForFunction(()=>document.querySelectorAll('#queueview .qgroup').length===2,null,{timeout:4000});
 for(let k=0;k<2;k++){await p.click('#queueview .qgroup[data-group="1"]');await p.waitForTimeout(250);}
 await p.waitForFunction(()=>(activeFab?.queue||[]).filter(t=>t==='ladder').length===1,null,{timeout:3000});assert.match(await p.evaluate(()=>document.querySelector('#queueview .qgroup[data-group="1"] b').textContent),/^1x$/,'two ladders taken off by clicking their tile');
 await p.click('#queueview .qgroup[data-group="1"]');await p.waitForFunction(()=>!(activeFab?.queue||[]).includes('ladder'),null,{timeout:3000});
 await p.waitForFunction(()=>activeFab&&(activeFab.job||activeFab.queue.length),null,{timeout:4000});
 {const g=await p.evaluate(()=>[...document.querySelectorAll('#queueview .qgroup')].map(e=>e.querySelector('b').textContent+' '+e.title));assert.equal(g.length,1,'three blocks make one tile: '+g);assert.match(g[0],/^[123]x [123] × Block — click to take one off$/,'counted as in the game ("3x"): '+g[0]);}
 assert.ok(/Block/.test(await p.evaluate(()=>el('queuestatus').textContent)),'the job shows while it runs');
 // Blocks take 1 s each: after 5 s all three are done.
 await p.waitForTimeout(5000);
 const st=await p.evaluate(()=>({job:activeFab?.job??null,queue:activeFab?.queue?.length,open:el('craft').open,view:el('queueview').textContent,blocks:items.filter(i=>i.type==='block').reduce((n,i)=>n+i.count,0)}));
 const srvSide=JSON.parse(JSON.parse((await ship(`JSON.stringify({job:terrainOfType('fabricator')[0].job||null,queue:terrainOfType('fabricator')[0].queue.length})`)).result));
 assert.deepEqual(srvSide,{job:null,queue:0},'the server finished the queue');
 assert.equal(st.job,null,'no finished job left on the page: '+st.view);assert.equal(st.queue,0);assert.ok(st.open);assert.equal(await p.evaluate(()=>document.querySelectorAll('#queueview .qgroup').length),0,'no tiles left in the queue');
 assert.ok(st.blocks>=3,'the three blocks lie at the item doors ('+st.blocks+')');
 assert.deepEqual(errors,[]);ok=true;console.log('PASS: v80 — the fabricator window follows the server: a finished job and an emptied queue are cleared on the page.');
}catch(e){console.error(e);console.error(log.slice(-1500));}finally{try{await b?.close();}catch{}srv.kill('SIGTERM');await sleep(300);fs.rmSync(dataDir,{recursive:true,force:true});process.exit(ok?0:1);}})();
