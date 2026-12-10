'use strict';
// v84: the main menu works on phones. On a touch device (portrait and landscape): every button and field is big enough
// to tap (44 px), nothing sticks out sideways, the menu scrolls, and once connected the ship list is first, at the top —
// tapping Create starts a ship. Skipped without Playwright.
const assert=require('node:assert/strict'),{spawn}=require('node:child_process'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
let chromium,devices;try{({chromium,devices}=require('playwright'));}catch{console.log('SKIP: mobile lobby test (Playwright is not installed here).');process.exit(0);}
const root=path.resolve(__dirname,'..'),PORT=39000+Math.floor(Math.random()*900),dataDir=fs.mkdtempSync(path.join(os.tmpdir(),'fp-v84-'));
const srv=spawn(process.execPath,['server/server.cjs','--port',String(PORT)],{cwd:root,env:{...process.env,NEW_SHIP_ZONE:'freeport',QUIET_LOG:'1',DATA_DIR:dataDir}});let log='';srv.stdout.on('data',d=>log+=d);srv.stderr.on('data',d=>log+=d);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
(async()=>{let ok=false,b;try{for(let i=0;i<100&&!/listening/.test(log);i++)await sleep(100);
 try{b=await chromium.launch();}catch{console.log('SKIP: mobile lobby test (no browser).');ok=true;return;}
 for(const dev of ['iPhone 13','iPhone 13 landscape']){const ctx=await b.newContext({...devices[dev]});const p=await ctx.newPage();const errors=[];p.on('pageerror',e=>errors.push(e.message));p.on('dialog',d=>d.accept('Phone Ship'));
  await p.goto(`http://127.0.0.1:${PORT}/`);await p.waitForTimeout(900);const mc=await p.$('#modechooser button');if(mc&&await mc.isVisible())await mc.tap();await p.waitForTimeout(300);
  assert.ok(await p.evaluate(()=>document.body.classList.contains('touch')),dev+': touch layout');
  await p.fill('#serverurl',`ws://127.0.0.1:${PORT}/play`);await p.tap('#connectserver');await p.waitForFunction(()=>document.getElementById('lobby').classList.contains('connected'),null,{timeout:6000});await p.waitForTimeout(500);
  const r=await p.evaluate(()=>{const L=document.getElementById('lobby'),W=innerWidth,bad=[];for(const e of L.querySelectorAll('button,input,select')){const cs=getComputedStyle(e);if(cs.display==='none'||cs.visibility==='hidden'||e.offsetParent===null)continue;const q=e.getBoundingClientRect();if(e.type==='checkbox'){if(q.width<24)bad.push('checkbox '+q.width);continue;}if(q.height<43.5)bad.push((e.id||e.textContent||e.placeholder).trim().slice(0,20)+' '+Math.round(q.height)+'px tall');if(q.right>W+1||q.left<-1)bad.push((e.id||e.textContent).trim().slice(0,20)+' off screen');}
   const ships=document.getElementById('shipcards').getBoundingClientRect(),server=document.getElementById('connectserver').getBoundingClientRect();return {bad,scrolls:L.scrollHeight>L.clientHeight&&getComputedStyle(L).overflowY!=='hidden',shipsTop:ships.top,serverTop:server.top,H:innerHeight,wide:document.documentElement.scrollWidth>W+1};});
  assert.deepEqual(r.bad,[],dev+': tap targets');assert.ok(r.scrolls,dev+': the menu scrolls');assert.ok(!r.wide,dev+': no sideways scrolling');assert.ok(r.shipsTop<r.serverTop&&r.shipsTop<r.H,dev+': the ship list comes first, on screen ('+JSON.stringify(r)+')');
  await p.tap('#shipcards button');await p.waitForFunction(()=>typeof netState!=='undefined'&&netState?.crew?.length>0,null,{timeout:15000});await p.waitForTimeout(300);assert.equal(await p.evaluate(()=>getComputedStyle(document.getElementById('lobby')).display),'none',dev+': the menu is gone once aboard (not covering the game)');assert.deepEqual(errors,[]);await ctx.close();}
 ok=true;console.log('PASS: v84 — the main menu on phones: big tap targets, no sideways scroll, scrolls, ship list first; tapping Create starts a ship.');
}catch(e){console.error(e);console.error(log.slice(-1500));}finally{try{await b?.close();}catch{}srv.kill('SIGTERM');await sleep(300);fs.rmSync(dataDir,{recursive:true,force:true});process.exit(ok?0:1);}})();
