'use strict';
// Phones and tablets: touch controls, switched on by themselves when the page finds a touch screen as the main pointer
// (or ?touch=1 / ?touch=0, or the choice saved from the menu). Nothing here runs with a mouse and keyboard.
//
// Every control works through the game's own inputs, so it does exactly what the keyboard or mouse would:
//  · the stick holds A/D/W/S (walk, climb ladders, thrust at the helm), the round buttons press Space, Q, R, B, Esc, H,
//    Tab, / and Enter as key events;
//  · a finger on the ship is the mouse: tap = left click where you lift it (slide first to aim the build preview),
//    hold still = right click (dismantle, hatch filters), and at the helm, on a turret or with a pusher the click
//    happens as you touch and lasts while you hold; two fingers pinch to zoom;
//  · hold a hotbar slot, then tap another, to move a stack (Shift splits it).
(function(){
 const ua=navigator.userAgent||'';let pref=null;try{pref=localStorage.getItem('notdred-touch');}catch{}
 const asked=new URLSearchParams(location.search).get('touch');
 const coarse=!!(window.matchMedia&&matchMedia('(pointer:coarse)').matches),points=navigator.maxTouchPoints||0;
 const auto=(coarse&&points>0)||(points>0&&/Android|iPhone|iPad|iPod|Mobile|Silk|Kindle|Tablet/i.test(ua))||(navigator.platform==='MacIntel'&&points>1);
 const on=asked==='1'?true:asked==='0'?false:pref==='on'?true:pref==='off'?false:auto;
 window.NOTDRED_TOUCH=on;
 const setMode=v=>{try{localStorage.setItem('notdred-touch',v?'on':'off');}catch{}const u=new URL(location.href);u.searchParams.delete('touch');location.href=u.href;};
 // A touch-screen laptop with a mouse starts in mouse mode: it can switch from the main menu.
 if(!on){if(points>0){const box=document.querySelector('#lobby .litetoggle');if(box){const b=document.createElement('button');b.type='button';b.textContent='Use touch controls';b.className='touchswitch';b.onclick=()=>setMode(true);box.after(b);}}return;}

 const $=(tag,cls,html)=>{const e=document.createElement(tag);if(cls)e.className=cls;if(html!=null)e.innerHTML=html;return e;};
 const small=()=>Math.min(innerWidth,innerHeight)<540;
 document.body.classList.add('touch');
 const vp=document.querySelector('meta[name=viewport]');if(vp)vp.content='width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no,viewport-fit=cover';
 for(const ev of ['gesturestart','gesturechange'])document.addEventListener(ev,e=>e.preventDefault());
 // A phone's screen is a third of a desktop's: start a little further out (pinch to change).
 if(small())zoomWanted=34;

 // Key events: the game's own keyboard code does the rest (it also sees Shift as held while that toggle is on).
 const busy=()=>inLobby||modalOpen()||el('craft').open||['INPUT','TEXTAREA','SELECT'].includes(document.activeElement?.tagName);
 const keyName={' ':' ',escape:'Escape',enter:'Enter',tab:'Tab'};
 const send=(type,k)=>window.dispatchEvent(new KeyboardEvent(type,{key:keyName[k]||k,shiftKey:!!keys.shift,bubbles:true,cancelable:true}));
 const press=k=>{send('keydown',k);send('keyup',k);};
 const held=new Set();   // keys a control is holding down now
 const hold=k=>{if(held.has(k))return;held.add(k);send('keydown',k);};
 const release=k=>{if(!held.delete(k))return;send('keyup',k);};

 // ---- the screen's controls ----
 const ui=$('div','touchui');ui.id='touchui';
 const stick=$('div','tstick'),knob=$('div','tknob');stick.appendChild(knob);
 const pad=$('div','tpad');
 const btn=(label,cls,title)=>{const b=$('button','tbtn '+(cls||''),label);b.type='button';if(title)b.title=title;pad.appendChild(b);return b;};
 const jump=btn('Jump','tbig','Space: jump · brake at the helm');
 const drop=btn('Drop','','Q: drop the selected stack · use a portal at the helm');
 const rotate=btn('⟳','','R: rotate');
 const bag=btn('Bag','','B: inventory');
 const shift=btn('Shift','ttoggle','Shift: split stacks, eject ammo, queue 8…');
 const leave=btn('Leave','tleave','Esc: leave the helm or turret');
 const chat=btn('Chat','','Enter: chat');
 const board=btn('War','','Hold: war scoreboard (Tab)');
 const menu=$('button','tmenu','☰');menu.type='button';menu.title='Menu';
 const turn=$('div','tturn','Turn your phone sideways for a wider view. <button type="button">OK</button>');
 ui.append(stick,pad,menu,turn);document.body.appendChild(ui);

 // Buttons act on touch (no 300 ms click delay, no focus stealing the keyboard focus).
 const tap=(b,fn)=>{b.addEventListener('touchstart',e=>{e.preventDefault();b.classList.add('down');if(!busy()||b===menu)fn();},{passive:false});b.addEventListener('touchend',e=>{e.preventDefault();b.classList.remove('down');},{passive:false});b.addEventListener('click',fn);};
 const holdBtn=(b,k)=>{b.addEventListener('touchstart',e=>{e.preventDefault();b.classList.add('down');if(!busy())hold(k);},{passive:false});for(const ev of ['touchend','touchcancel'])b.addEventListener(ev,e=>{e.preventDefault();b.classList.remove('down');release(k);},{passive:false});};
 holdBtn(jump,' ');holdBtn(board,'tab');
 tap(drop,()=>press('q'));tap(rotate,()=>press('r'));tap(bag,()=>press('b'));tap(leave,()=>press('escape'));
 tap(chat,()=>{if(typeof openChat==='function'&&typeof netActive!=='undefined'&&netActive)openChat();else press('enter');});
 tap(shift,()=>{keys.shift=!keys.shift;});
 turn.querySelector('button').onclick=()=>{turn.dataset.seen='1';try{sessionStorage.setItem('notdred-turn','1');}catch{}};
 try{if(sessionStorage.getItem('notdred-turn'))turn.dataset.seen='1';}catch{}

 // The menu: the bottom-right buttons of the desktop page, plus what had only a key.
 const nav=document.querySelector('body>nav');
 const extra=[['Ship list [/]',()=>press('/')],['Move helm [H]',()=>press('h')],['Vessel info',()=>document.body.classList.toggle('tinfo')],
  ['Full screen',()=>{const d=document;if(d.fullscreenElement)d.exitFullscreen?.();else d.documentElement.requestFullscreen?.().then(()=>screen.orientation?.lock?.('landscape').catch(()=>{})).catch(()=>{});}],
  ['Mouse & keyboard',()=>setMode(false)]];
 if(nav){for(const [t,fn] of extra.reverse()){const b=$('button','tmenuitem',t);b.type='button';b.onclick=()=>{document.body.classList.remove('tmenuopen');fn();};nav.prepend(b);}
  nav.addEventListener('click',e=>{if(e.target.closest('button,a'))document.body.classList.remove('tmenuopen');});}
 tap(menu,()=>document.body.classList.toggle('tmenuopen'));
 if(!document.fullscreenEnabled)for(const b of document.querySelectorAll('.tmenuitem'))if(b.textContent==='Full screen')b.remove();

 // ---- the stick: A/D/W/S ----
 let stickId=null,sx=0,sy=0;const R=()=>stick.offsetWidth/2;
 const setStick=(x,y)=>{const r=R(),d=Math.hypot(x,y)||1,m=Math.min(1,d/r);const nx=x/d*m,ny=y/d*m;knob.style.transform=`translate(${nx*r*.6}px,${ny*r*.6}px)`;
  const want={a:nx<-.38,d:nx>.38,w:ny<-.38,s:ny>.38};for(const [k,v] of Object.entries(want))if(v&&!busy())hold(k);else release(k);};
 stick.addEventListener('touchstart',e=>{e.preventDefault();const t=e.changedTouches[0];stickId=t.identifier;const b=stick.getBoundingClientRect();sx=b.left+b.width/2;sy=b.top+b.height/2;setStick(t.clientX-sx,t.clientY-sy);},{passive:false});
 stick.addEventListener('touchmove',e=>{e.preventDefault();for(const t of e.changedTouches)if(t.identifier===stickId)setStick(t.clientX-sx,t.clientY-sy);},{passive:false});
 for(const ev of ['touchend','touchcancel'])stick.addEventListener(ev,e=>{e.preventDefault();for(const t of e.changedTouches)if(t.identifier===stickId){stickId=null;setStick(0,0);}},{passive:false});

 // ---- fingers on the ship: the mouse ----
 const pts=new Map();let main=null,startX=0,startY=0,longTimer=0,now=false,done=false,pinch=null;
 const aimAt=t=>{mouse={x:t.clientX,y:t.clientY,active:true};};
 const endPress=()=>{clearTimeout(longTimer);pusherHeld=false;};
 canvas.addEventListener('touchstart',e=>{e.preventDefault();for(const t of e.changedTouches)pts.set(t.identifier,{x:t.clientX,y:t.clientY});
  if(pts.size>=2){// two fingers: zoom, and whatever the first finger began is cancelled
   endPress();done=true;const [a,b]=[...pts.values()];pinch={d:Math.hypot(a.x-b.x,a.y-b.y)||1,z:zoomWanted};return;}
  const t=e.changedTouches[0];main=t.identifier;startX=t.clientX;startY=t.clientY;aimAt(t);done=false;pinch=null;if(busy())return;
  // At the helm, on a turret or with a pusher a click acts as you touch (and the beam or gun keeps going while you hold).
  now=piloting||!!manning||tool==='pusher';
  if(now){pusherHeld=tool==='pusher'||!!manning;edit();done=true;return;}
  longTimer=setTimeout(()=>{if(done||busy())return;done=true;navigator.vibrate?.(25);if(openHatchMenu(cursorCell()))return;secondaryAt(cursorCell());},480);},{passive:false});
 canvas.addEventListener('touchmove',e=>{e.preventDefault();for(const t of e.changedTouches)if(pts.has(t.identifier))pts.set(t.identifier,{x:t.clientX,y:t.clientY});
  if(pinch&&pts.size>=2){const [a,b]=[...pts.values()];zoomWanted=clamp(pinch.z*(Math.hypot(a.x-b.x,a.y-b.y)||1)/pinch.d,4,65);return;}
  for(const t of e.changedTouches)if(t.identifier===main){aimAt(t);if(Math.hypot(t.clientX-startX,t.clientY-startY)>12)clearTimeout(longTimer);}},{passive:false});
 const lift=e=>{e.preventDefault();for(const t of e.changedTouches){pts.delete(t.identifier);if(t.identifier!==main)continue;main=null;aimAt(t);
   if(!done&&!busy()&&e.type==='touchend'){done=true;edit();}endPress();mouse.active=false;}
  if(pts.size<2)pinch=null;};
 canvas.addEventListener('touchend',lift,{passive:false});canvas.addEventListener('touchcancel',lift,{passive:false});

 // ---- the hotbar: hold a slot, then tap another, to move a stack ----
 let moving=null,slotTimer=0,armedAt=0;
 document.querySelectorAll('[data-slot]').forEach(b=>{b.draggable=false;
  b.addEventListener('touchstart',()=>{clearTimeout(slotTimer);if(moving!=null)return;slotTimer=setTimeout(()=>{moving=+b.dataset.slot;armedAt=performance.now();b.classList.add('tmoving');navigator.vibrate?.(25);toast('Tap a slot to move this stack there'+(keys.shift?' (half)':'')+'.');},500);},{passive:true});
  for(const ev of ['touchend','touchmove','touchcancel'])b.addEventListener(ev,()=>clearTimeout(slotTimer),{passive:true});
  b.addEventListener('click',e=>{if(moving==null)return;e.stopImmediatePropagation();e.preventDefault();
   if(performance.now()-armedAt<900&&+b.dataset.slot===moving)return;   // the click that ends the hold itself
   const from=moving;moving=null;document.querySelectorAll('.tmoving').forEach(x=>x.classList.remove('tmoving'));
   const to=+b.dataset.slot;if(to!==from)moveStack(from,to,!!keys.shift);},true);
  b.addEventListener('contextmenu',e=>e.preventDefault());});

 // ---- how-to, in the Controls page ----
 const guide=el('guide');if(guide){const box=$('div','touchhelp','<h3>Touch controls</h3><dl>'+[
   ['Left stick','Walk; up/down climbs ladders; thrust at the helm'],['Jump','Jump (hold for height); brake at the helm'],
   ['Tap','Use, build or pick up what you tap — slide your finger first to line up the preview'],['Hold','Dismantle (wrench), hatch filters, recycle'],
   ['Two fingers','Pinch to zoom'],['At the helm','Tap outside the ship to aim and fire; Drop uses a portal'],['Hold a slot','…then tap another slot to move the stack (Shift: half)'],
   ['Shift','Stays on until tapped again'],['☰','Menu: ship list, move helm, save, full screen…']].map(([a,b])=>`<dt>${a}</dt><dd>${b}</dd>`).join('')+'</dl>');
  guide.insertBefore(box,guide.querySelector('dl'));}

 // ---- the minimap moves to the top-right corner (the buttons have the bottom), smaller on a phone ----
 const mmScale=()=>Math.min(1,H*.36/(minimapHeight()+40),W*(W<H?.3:.4)/215);
 const atTop=fn=>function(){const s=mmScale(),top=H-minimapHeight()-65-(isCombatZone()?36:20)-16;ctx.save();ctx.translate(W-8-s*(W-14),44-s*top);ctx.scale(s,s);try{return fn.apply(this,arguments);}finally{ctx.restore();}};
 drawMinimap=atTop(drawMinimap);drawMissionStatus=atTop(drawMissionStatus);

 // ---- hints and notices speak of taps, not clicks and keys ----
 const word=t=>t.replace(/\bright-click(s|ing)?\b/g,'hold').replace(/\bRight-click(s|ing)?\b/g,'Hold').replace(/\bclick(s|ing|ed)?\b/g,'tap$1').replace(/\bClick(s|ing|ed)?\b/g,'Tap$1').replace(/ · (B inventory|F2 dev menu|F2 dev)\b/g,'');
 for(const id of ['hint','toast']){const n=el(id);if(n)new MutationObserver(()=>{const t=n.textContent,w=word(t);if(w!==t)n.textContent=w;}).observe(n,{childList:true,characterData:true,subtree:true});}

 // ---- what the buttons say follows what you are doing ----
 function update(){const pilot=typeof piloting!=='undefined'&&piloting,man=typeof manning!=='undefined'&&!!manning;
  jump.textContent=pilot?'Brake':'Jump';drop.textContent=pilot?'Portal':'Drop';
  leave.hidden=!(pilot||man);board.hidden=!(typeof netWar!=='undefined'&&netWar);chat.hidden=!(typeof netActive!=='undefined'&&netActive);
  shift.classList.toggle('on',!!keys.shift);ui.hidden=!!inLobby;
  // a key a control holds stays held even if something cleared the keys (a dialog closing does that)
  if(!busy())for(const k of held)keys[k]=true;
  turn.hidden=!!turn.dataset.seen||inLobby||!small()||innerWidth>innerHeight;
  requestAnimationFrame(update);}
 requestAnimationFrame(update);
 // Leaving the page or opening a dialog lets go of everything.
 window.addEventListener('blur',()=>{for(const k of [...held])release(k);setStick(0,0);endPress();});
})();
