'use strict';
// v76: joining a ship that has loose cargo aboard leaves no invisible copies behind. The first snapshot lists the
// stacks plainly and the page made bodies for them; the next one (changes by id) made them again and only forgot the
// first ones — solid, invisible stacks that the joining player walked into and got stuck on. Real server, two
// browsers: the second page, after joining, has exactly one body per stack it shows. Skipped without Playwright.
const assert=require('node:assert/strict'),{spawn}=require('node:child_process'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
let chromium;try{({chromium}=require('playwright'));}catch{console.log('SKIP: join ghosts test (Playwright is not installed here).');process.exit(0);}
const root=path.resolve(__dirname,'..'),PORT=35000+Math.floor(Math.random()*900),dataDir=fs.mkdtempSync(path.join(os.tmpdir(),'fp-v76-')),TOKEN='v76-token-123456';
const srv=spawn(process.execPath,['server/server.cjs','--port',String(PORT)],{cwd:root,env:{...process.env,NEW_SHIP_ZONE:'freeport',DATA_DIR:dataDir,DEV_TOKEN:TOKEN}});let log='';srv.stdout.on('data',d=>log+=d);srv.stderr.on('data',d=>log+=d);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
async function open(b,name){const ctx=await b.newContext({viewport:{width:1200,height:800}});const p=await ctx.newPage();const errors=[];p.on('pageerror',e=>errors.push(e.message));p.on('dialog',d=>d.accept(name));
 await p.goto(`http://127.0.0.1:${PORT}/`);await p.waitForTimeout(600);await p.evaluate(()=>{const m=document.getElementById('modechooser');if(m)m.style.display='none';});
 await p.fill('#serverurl',`ws://127.0.0.1:${PORT}/play`);await p.fill('input[placeholder^="Host token"]',TOKEN);await p.click('text=Connect');await p.waitForTimeout(600);return {p,errors};}
// Bodies in the page's ship world that nothing it shows owns.
const orphans=p=>p.evaluate(()=>{const own=new Set([interior,skinBody,player,...items.map(i=>i.body),...boxes.map(b=>b.body),...[...terrain.values()].map(t=>t.body).filter(Boolean)]);const out=[];
 for(let b=inside.getBodyList();b;b=b.getNext())if(!own.has(b)){const q=b.getPosition();out.push(b.getType()+'@'+q.x.toFixed(2)+','+q.y.toFixed(2));}return out;});
(async()=>{let ok=false,b;try{
 for(let i=0;i<100&&!/listening/.test(log);i++)await sleep(100);
 try{b=await chromium.launch();}catch{console.log('SKIP: join ghosts test (no browser).');ok=true;return;}
 const A=await open(b,'Cargo Ship');await A.p.click('text=New Ship');await A.p.waitForFunction(()=>netState&&netState.crew?.length>0,null,{timeout:15000});await A.p.waitForTimeout(600);
 await A.p.evaluate(()=>{el('devitem').value='iron';el('devamount').value='40';devAction('give');el('devitem').value='explosives';el('devamount').value='20';devAction('give');});await A.p.waitForTimeout(600);
 for(const t of ['iron','explosives']){await A.p.evaluate(t=>selectSlot(slots.indexOf(t)),t);await A.p.waitForTimeout(250);await A.p.evaluate(()=>dropItem(false));await A.p.waitForTimeout(400);}
 await A.p.waitForFunction(()=>items.length>=2,null,{timeout:5000});
 const B=await open(b,'Joiner');let joined=false;
 for(let i=0;i<20&&!joined;i++){joined=await B.p.evaluate(()=>{const j=[...document.querySelectorAll('button.joinbtn')].find(x=>/Cargo Ship/.test(x.closest('div')?.parentElement?.textContent||''));if(j){j.click();return true;}[...document.querySelectorAll('#lobby button')].find(x=>/Refresh/.test(x.textContent))?.click();return false;});if(!joined)await sleep(500);}
 assert.ok(joined,'the second player found the ship in the list');
 await B.p.waitForFunction(()=>netState&&netState.crew?.length>=2,null,{timeout:15000});await B.p.waitForTimeout(2000);
 const shown=await B.p.evaluate(()=>items.length);assert.ok(shown>=2,'the joining page shows the stacks ('+shown+')');
 assert.deepEqual(await orphans(B.p),[],'no invisible stacks on the joining page');
 assert.deepEqual(await orphans(A.p),[],'nor on the first page');
 // and still none after more changes (pick one up, drop it again)
 await A.p.evaluate(()=>{const i=items[0];const q=ship.getWorldPoint(i.body.getPosition());mouse={x:(q.x-cam.x)*zoom+W/2,y:(q.y-cam.y)*zoom+H/2,active:true};selectSlot(slots.findIndex(s=>!s));edit();});await A.p.waitForTimeout(800);
 await A.p.evaluate(()=>dropItem(false));await A.p.waitForTimeout(1200);
 assert.deepEqual(await orphans(B.p),[],'none after the cargo changes');
 assert.deepEqual([...A.errors,...B.errors],[],'no page errors');
 ok=true;console.log('PASS: v76 — joining a ship with loose cargo leaves no invisible stacks behind.');
}catch(e){console.error(e.message);console.error(log.slice(-1200));}finally{await b?.close();srv.kill();fs.rmSync(dataDir,{recursive:true,force:true});process.exit(ok?0:1);}})();
