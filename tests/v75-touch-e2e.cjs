'use strict';
// v75: phones and tablets. A real server and a real browser as a phone (touch screen, landscape and upright) and as a
// desktop. The touch controls appear only on the phone; the stick walks the player, a tap on the helm takes it (the
// buttons turn into Brake / Portal / Leave) and Leave lets go of it, a held finger is a right click, a tap is a left
// click where the finger lifts, two fingers zoom, holding a hotbar slot and tapping another moves the stack, the
// buttons press the game's keys (Drop, Shift), the menu opens, and the minimap moves clear of the buttons.
// Skipped without Playwright.
const assert=require('node:assert/strict'),{spawn}=require('node:child_process'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');
let chromium,devices;try{({chromium,devices}=require('playwright'));}catch{console.log('SKIP: touch test (Playwright is not installed here).');process.exit(0);}
const root=path.resolve(__dirname,'..'),PORT=36000+Math.floor(Math.random()*900),dataDir=fs.mkdtempSync(path.join(os.tmpdir(),'fp-v75-')),TOKEN='v75-token-123456';
const srv=spawn(process.execPath,['server/server.cjs','--port',String(PORT)],{cwd:root,env:{...process.env,NEW_SHIP_ZONE:'freeport',DATA_DIR:dataDir,DEV_TOKEN:TOKEN}});let log='';srv.stdout.on('data',d=>log+=d);srv.stderr.on('data',d=>log+=d);
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
async function join(p,name,touch){p.on('dialog',d=>d.accept(name));await p.goto(`http://127.0.0.1:${PORT}/`);await p.waitForTimeout(800);await p.evaluate(()=>{const m=document.getElementById('modechooser');if(m)m.style.display='none';});
 await p.fill('#serverurl',`ws://127.0.0.1:${PORT}/play`);await p.fill('input[placeholder^="Host token"]',TOKEN);
 const press=async s=>touch?p.tap(s):p.click(s);await press('text=Connect');await p.waitForTimeout(800);await press('text=New Ship');
 await p.waitForFunction(()=>typeof netState!=='undefined'&&netState&&netState.crew&&netState.crew.length>0,null,{timeout:15000});await p.waitForTimeout(800);
 await p.evaluate(()=>document.getElementById('motdhide')?.click());}
(async()=>{let ok=false,b;try{
 for(let i=0;i<100&&!/listening/.test(log);i++)await sleep(100);
 try{b=await chromium.launch();}catch{console.log('SKIP: touch test (no browser).');ok=true;return;}
 // ---- a desktop: nothing changes ----
 {const ctx=await b.newContext({viewport:{width:1280,height:800}});const p=await ctx.newPage();const errors=[];p.on('pageerror',e=>errors.push(e.message));await join(p,'Desk Ship',false);
  const d=await p.evaluate(()=>({touch:document.body.classList.contains('touch'),flag:window.NOTDRED_TOUCH,ui:!!document.getElementById('touchui'),nav:getComputedStyle(document.querySelector('body>nav')).display}));
  assert.deepEqual(d,{touch:false,flag:false,ui:false,nav:'flex'},'a desktop gets the mouse-and-keyboard page');assert.deepEqual(errors,[]);await ctx.close();}
 // ---- a phone held sideways ----
 const ctx=await b.newContext({...devices['Pixel 7 landscape']});const p=await ctx.newPage();const errors=[];p.on('pageerror',e=>errors.push(e.message));
 await p.goto(`http://127.0.0.1:${PORT}/`);await p.waitForTimeout(600);
 assert.equal(await p.evaluate(()=>!!document.querySelector('#touchui')?.hidden),true,'no touch controls over the main menu');
 await join(p,'Phone Ship',true);const cdp=await ctx.newCDPSession(p);
 const touch=(type,pts)=>cdp.send('Input.dispatchTouchEvent',{type,touchPoints:pts.map(([x,y],i)=>({x,y,id:i+1}))});
 const center=sel=>p.evaluate(s=>{const r=document.querySelector(s).getBoundingClientRect();return [r.left+r.width/2,r.top+r.height/2];},sel);
 const st=()=>p.evaluate(()=>({x:player.getPosition().x,y:player.getPosition().y,piloting,manning:!!manning,shift:!!keys.shift,zoom:zoomWanted,jump:document.querySelector('.tbig').textContent,drop:document.querySelector('.tbtn:nth-child(2)').textContent,leave:!document.querySelector('.tleave').hidden,ui:!document.querySelector('#touchui').hidden}));
 assert.equal(await p.evaluate(()=>document.body.classList.contains('touch')&&window.NOTDRED_TOUCH),true,'a phone gets the touch page');
 let s=await st();assert.equal(s.ui,true,'touch controls show once aboard');assert.equal(s.jump,'Jump');assert.equal(s.leave,false);
 // the stick: hold it to the right, then to the left
 const [sx,sy]=await center('.tstick');const x0=s.x;
 await touch('touchStart',[[sx,sy]]);await touch('touchMove',[[sx+60,sy]]);await p.waitForTimeout(900);
 assert.equal(await p.evaluate(()=>!!keys.d&&!keys.a),true,'the stick holds D');let s1=await st();await touch('touchEnd',[]);await p.waitForTimeout(300);
 assert.equal(await p.evaluate(()=>!keys.d&&!keys.a),true,'letting go of the stick lets go of D');
 assert.ok(s1.x>x0+.5,`the stick walks the player right (${x0.toFixed(2)} → ${s1.x.toFixed(2)})`);
 await touch('touchStart',[[sx,sy]]);await touch('touchMove',[[sx-60,sy]]);await p.waitForTimeout(700);const s2=await st();await touch('touchEnd',[]);await p.waitForTimeout(300);
 assert.ok(s2.x<s1.x-.3,'and left');
 // a tap is a left click where the finger lifts; a held finger is a right click
 await p.evaluate(()=>{window.__clicks=[];window.__real={edit,secondaryAt};edit=function(){__clicks.push(['edit',mouse.x,mouse.y]);};secondaryAt=function(c){__clicks.push(['secondary',c.x,c.y]);};});
 await touch('touchStart',[[300,200]]);await touch('touchMove',[[310,205]]);await p.waitForTimeout(100);await touch('touchEnd',[]);
 await touch('touchStart',[[320,210]]);await p.waitForTimeout(700);await touch('touchEnd',[]);await p.waitForTimeout(100);
 const clicks=await p.evaluate(()=>{const c=__clicks;edit=__real.edit;secondaryAt=__real.secondaryAt;return c;});
 assert.deepEqual(clicks.map(c=>c[0]),['edit','secondary'],'tap = click, hold = right click (once each)');assert.deepEqual(clicks[0].slice(1),[310,205],'the click lands where the finger lifted');
 // two fingers zoom
 const z0=(await st()).zoom;await touch('touchStart',[[300,200],[400,200]]);await touch('touchMove',[[250,200],[450,200]]);await touch('touchEnd',[]);
 const z1=(await st()).zoom;assert.ok(Math.abs(z1-z0*2)<.5||z1===65,`pinching out zooms in (${z0} → ${z1})`);await p.evaluate(()=>zoomWanted=34);
 // the helm: tap it
 const hp=await p.evaluate(()=>{const c=helmCells()[0],w=ship.getWorldPoint(V(c.x,c.y));return [(w.x-cam.x)*zoom+W/2,(w.y-cam.y)*zoom+H/2];});
 await touch('touchStart',[hp]);await p.waitForTimeout(80);await touch('touchEnd',[]);
 await p.waitForFunction(()=>piloting,null,{timeout:5000});await p.waitForTimeout(200);s=await st();
 assert.deepEqual([s.jump,s.drop,s.leave],['Brake','Portal',true],'at the helm the buttons say Brake, Portal and Leave');
 const [lx,ly]=await center('.tleave');await touch('touchStart',[[lx,ly]]);await touch('touchEnd',[]);
 await p.waitForFunction(()=>!piloting,null,{timeout:5000});await p.waitForTimeout(200);s=await st();assert.deepEqual([s.jump,s.leave],['Jump',false],'Leave lets go of the helm');
 // Shift stays on; Drop presses Q; the menu opens
 const [fx,fy]=await center('.ttoggle');await touch('touchStart',[[fx,fy]]);await touch('touchEnd',[]);assert.equal((await st()).shift,true,'Shift stays on');
 await touch('touchStart',[[fx,fy]]);await touch('touchEnd',[]);assert.equal((await st()).shift,false,'and off');
 await p.evaluate(()=>{window.__drops=0;window.__realDrop=dropItem;dropItem=function(){__drops++;};});const [dx,dy]=await center('.tbtn:nth-child(2)');await touch('touchStart',[[dx,dy]]);await touch('touchEnd',[]);
 assert.equal(await p.evaluate(()=>{dropItem=__realDrop;return __drops;}),1,'Drop drops the selected stack once');
 const [mx,my]=await center('.tmenu');await touch('touchStart',[[mx,my]]);await touch('touchEnd',[]);
 assert.equal(await p.evaluate(()=>getComputedStyle(document.querySelector('body>nav')).display),'flex','the menu opens');
 await touch('touchStart',[[mx,my]]);await touch('touchEnd',[]);assert.equal(await p.evaluate(()=>getComputedStyle(document.querySelector('body>nav')).display),'none','and closes');
 // hold a slot, tap another: the stack moves
 await p.evaluate(()=>{el('devitem').value='iron';el('devamount').value='16';devAction('give');});await p.waitForFunction(()=>slots.includes('iron'),null,{timeout:5000});
 const from=await p.evaluate(()=>slots.indexOf('iron'));const to=from===4?3:4;
 const [ax,ay]=await center(`[data-slot="${from}"]`),[bx,by]=await center(`[data-slot="${to}"]`);
 await touch('touchStart',[[ax,ay]]);await p.waitForTimeout(650);await touch('touchEnd',[]);await p.waitForTimeout(100);
 assert.equal(await p.evaluate(f=>document.querySelector(`[data-slot="${f}"]`).classList.contains('tmoving'),from),true,'holding a slot picks its stack up');
 await touch('touchStart',[[bx,by]]);await touch('touchEnd',[]);await p.waitForFunction(t=>slots[t]==='iron',to,{timeout:5000});
 assert.equal(await p.evaluate(f=>slots[f],from),null,'tapping another slot moves the stack there');
 // hints speak of taps
 await p.evaluate(()=>{el('toast').textContent='Click the helm to pilot · B inventory · F2 dev menu';});await p.waitForTimeout(50);
 assert.equal(await p.evaluate(()=>el('toast').textContent),'Tap the helm to pilot','notices say tap');
 // held upright, the controls still fit: nothing overlaps the hotbar
 await p.setViewportSize({width:412,height:860});await p.waitForTimeout(400);
 const overlap=await p.evaluate(()=>{const f=document.querySelector('footer .toolbox').getBoundingClientRect();return [...document.querySelectorAll('#touchui .tbtn:not([hidden]),.tstick')].filter(e=>{const r=e.getBoundingClientRect();return r.width&&!(r.right<=f.left||r.left>=f.right||r.bottom<=f.top||r.top>=f.bottom);}).map(e=>e.className);});
 assert.deepEqual(overlap,[],'upright, no control covers the hotbar');
 assert.deepEqual(errors,[],'no page errors');
 ok=true;console.log('PASS: v75 — phones and tablets get touch controls (stick, tap, hold, pinch, helm, buttons, hotbar moves); desktops are unchanged.');
}catch(e){console.error(e.message);console.error(log.slice(-1500));}finally{await b?.close();srv.kill();fs.rmSync(dataDir,{recursive:true,force:true});process.exit(ok?0:1);}})();
