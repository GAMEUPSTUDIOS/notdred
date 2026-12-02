'use strict';
// C++ core, stage 7b (ship side): shields and critical hits match the JavaScript game — shields draining and coming
// back (faster in Freeports), boosters, critical hits walking through the hull to the first tile (blocks, machines,
// grid pieces, turrets and thrusters), tiles breaking off as zone loot with what they held, the hull shrinking a row
// (refused at 8×8, by the helm or a starter item), loose cargo knocked about or blown out, rounds piercing a critical
// hull step by step, the tow home after staying critical, portals and dev travel. The same rooms run on a JavaScript
// ZoneBus and on the core (both builds), with the same dice.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const root=path.resolve(__dirname,'..');process.chdir(root);
const {createRoom}=require('../server/room.cjs'),{ZoneBus}=require('../server/zone-bus.cjs'),native=require('../server/core.cjs'),{loadCore}=require('../dist/core-wasm.js');
const base=(zone,extra={})=>({schema:27,name:'Target',bounds:{l:-8,r:8,t:-6,b:5},helm:{x:1,y:4},position:{x:0,y:0},zone,stacks:[{type:'wrench',count:1},null,null,null,null],
 blocks:[{x:-6,y:4},{x:-5,y:4},{x:-4,y:4},{x:3,y:0},{x:4,y:0},{x:-2,y:-3},{x:5,y:-4}],
 terrain:[{type:'walkway',x:-1,y:1},{type:'walkway',x:0,y:1},{type:'ladder',x:6,y:3},{type:'ladder',x:6,y:4},{type:'starter_hatch',x:-7,y:4},{type:'sign',x:2,y:-2,text:'hi'}],
 machines:[{type:'fabricator',kind:'engineering',x:-3.5,y:3,materials:{iron:12,explosives:3}}],
 mounts:[{type:'starter',side:'bottom',at:-8},{type:'starter',side:'bottom',at:8},{type:'turret',side:'top',at:-3,ammo:20},{type:'thruster',side:'left',at:-2,fuelItems:5},{type:'turret',side:'right',at:1,ammo:4,ammoType:'punch'}],
 items:[{type:'iron',count:8,x:2,y:4.6},{type:'flux',count:3,x:4,y:4.6},{type:'ammo',count:30,x:-1,y:4.6}],shipHP:1300,...extra});
const D=(amount,p,dir)=>['call','damageShip',[amount,p,dir||null]];
const crit=[['call','set',['shipHP',0]]];
const scenarios=[
 ['shields drain, regenerate after a pause, and go critical',base('sparrow'),[D(500,{x:0,y:-6}),D(500,{x:0,y:-6}),['tick',120],['tick',200],D(400,{x:8,y:0}),D(500,{x:8,y:0}),['tick',30]]],
 ['critical hits walk through the hull to the first tile; tiles break off as zone loot',base('sparrow'),[...crit,
   ['dice',Array(60).fill(.9)],D(200,{x:-8.6,y:0},{x:1,y:0}),D(200,{x:3,y:-6.6},{x:0,y:1}),D(900,{x:3,y:-6.6},{x:0,y:1}),D(900,{x:3,y:-6.6},{x:0,y:1}),D(900,{x:3,y:-6.6},{x:0,y:1}),
   D(900,{x:-3.5,y:-6.6},{x:0,y:1}),D(900,{x:-3.5,y:-6.6},{x:0,y:1}),D(900,{x:-2,y:-7.4},{x:0,y:1}),D(900,{x:-2,y:-7.4},{x:0,y:1}),D(900,{x:-2,y:-7.4},{x:0,y:1}),D(900,{x:-2,y:-7.4},{x:0,y:1}),
   D(900,{x:9.6,y:1},{x:-1,y:0}),D(900,{x:9.6,y:1},{x:-1,y:0}),D(900,{x:9.6,y:1},{x:-1,y:0}),D(900,{x:9.6,y:1},{x:-1,y:0}),['dice',[]],['tick',20]]],
 ['critical hits on machines and cargo; a shot that meets nothing flies out',base('sparrow'),[...crit,['dice',Array(40).fill(.9)],
   D(900,{x:-9,y:3},{x:1,y:0}),D(900,{x:-9,y:3},{x:1,y:0}),D(900,{x:-9,y:3},{x:1,y:0}),D(900,{x:-9,y:3},{x:1,y:0}),D(900,{x:-9,y:3},{x:1,y:0}),D(900,{x:-9,y:3},{x:1,y:0}),
   D(300,{x:0,y:-9},{x:0,y:1}),D(300,{x:-9,y:-5},{x:1,y:0}),['call','critCargoHit',[{x:2,y:4.4}]],['call','critCargoHit',[{x:-1.5,y:3.5}]],['dice',[]],['tick',30]]],
 ['the hull shrinks a row (refused by the helm, a starter item, or at 8×8)',base('sparrow'),[...crit,['dice',[.01]],D(100,{x:0,y:-6},{x:0,y:1}),['dice',[.01]],D(100,{x:0,y:-5},{x:0,y:1}),
   ['dice',[.01]],D(100,{x:8,y:0},{x:-1,y:0}),['dice',[.01]],D(100,{x:-8,y:0},{x:1,y:0}),['dice',[.01]],D(100,{x:0,y:5},{x:0,y:-1}),['call','shrinkFromDamage',['top']],['call','shrinkFromDamage',['top']],
   ['call','shrinkFromDamage',['right']],['call','shrinkFromDamage',['right']],['call','shrinkFromDamage',['right']],['dice',[]],['tick',30]]],
 ['dev damage hits the nearest tile; rounds pierce a critical hull step by step',base('sparrow'),[['cmd',{action:'dev',op:'damage'}],['cmd',{action:'dev',op:'damage'}],['cmd',{action:'dev',op:'damage'}],['cmd',{action:'dev',op:'damage'}],
   ['dice',Array(20).fill(.9)],['cmd',{action:'dev',op:'damage'}],['cmd',{action:'dev',op:'damage'}],['cmd',{action:'dev',op:'damage'}],
   ['call','pierceShip',[400,{x:-10,y:0},{x:-8,y:0}]],['call','pierceShip',[400,{x:-8,y:0},{x:-6,y:0}]],['call','pierceShip',[900,{x:-6,y:0},{x:0,y:0}]],['call','pierceShip',[900,{x:0,y:0},{x:6,y:0}]],
   ['call','pierceShip',[900,{x:6,y:0},{x:12,y:0}]],['call','pierceShip',[900,{x:-4,y:-9},{x:-4,y:-6.4}]],['call','hullEntryHit',[{x:3,y:-6}]],['dice',[]],['tick',10]]],
 ['shield boosters',base('freeport',{shipHP:200}),[['cmd',{action:'dev',op:'give',item:'booster',count:2}],['cmd',{action:'select',slot:1}],['cmd',{action:'edit',local:{x:0,y:0}}],['tick',60],['tick',60],['tick',300],
   ['cmd',{action:'edit',local:{x:0,y:0}}],['tick',130]]],
 ['towed home after staying critical; dev travel; portals',base('sparrow'),[...crit,['tick',5],['call','set',['criticalFor',599.95]],['dice',Array(10).fill(.33)],['tick',10],['dice',[]],
   ['cmd',{action:'dev',op:'finch'}],['tick',5],['cmd',{action:'dev',op:'freeport'}],['tick',5],['helm'],['call','placeShip',[{x:3,y:-26}]],['tick',3],['dice',Array(100).fill(.5)],['cmd',{action:'portal'}],['dice',[]],['tick',5],['cmd',{action:'portal'}],['tick',5]]]];
const jsRead=(r,bus)=>JSON.parse(r.game.run(`(()=>{const s=state();bindCrew('a');const o=JSON.stringify({shipHP,crit:criticalFor,zone,score:shipScore,boosterLeft,bounds:s.bounds,blocks:s.blocks,terrain:s.terrain.map(t=>({type:t.type,x:t.x,y:t.y,hp:t.hp})),
 machines:s.machines.map(m=>({type:m.type,hp:m.hp??100})),mounts:s.mounts.map(m=>({type:m.type,side:m.side,at:m.at,hp:m.hp??100,ammo:m.ammo})),items:s.items.map(i=>({type:i.type,count:i.count})),notices:currentCrew.notices||[],pos:ship.getPosition(),docked:!!docked});storeCrew();return o;})()`));
const sum=l=>{const m={};for(const i of l)m[i.type]=(m[i.type]||0)+i.count;return m;};
(async()=>{const wasm=await loadCore(fs.readFileSync('dist/core.wasm'),fs.readFileSync('dist/core-data.json','utf8'));let checks=0;
 for(const [label,saved,steps] of scenarios){
  const bus=new ZoneBus({random:()=>.5}),r={id:'T',name:'Target'};r.game=createRoom(JSON.parse(JSON.stringify(saved)),bus.hooksFor(r));r.game.join('a','A',true,'captain');const rooms=[r];
  const cores=[];for(const [name,core] of (process.env.NATIVE_ONLY?[['native',native]]:[['native',native],['wasm',wasm]])){const {bus:b}=core.call({op:'bus.new'});const {ship:s}=core.call({op:'ship.new',saved:JSON.parse(JSON.stringify(saved))});
   core.call({op:'bus.add',bus:b,ship:s,id:'T',name:'Target'});core.call({op:'ship.join',ship:s,uid:'a',name:'A',rank:'captain',admin:true});cores.push({name,core,bus:b,ship:s});}
  const tickAll=n=>{for(let i=0;i<n;i++){r.game.run('for(const m of crew.values())m.inputAt=Date.now()');r.game.tick(1/60);bus.step(rooms,1/60);}for(const c of cores){for(let i=0;i<n;i++){c.core.call({op:'ship.command',ship:c.ship,uid:'a',msg:{action:'input',keys:{}}});c.core.call({op:'bus.run',bus:c.bus,n:1});}}};
  // bots arrive with the zone simulation (stage 7b, zone side): none here yet
  const noBots=()=>{for(const sim of bus.sims.values())sim.run('for(const b of [...bots])world.destroyBody(b.body);bots=[];enemyShots=[];if(zoneData[zone])zoneData[zone].bots={};');};
  tickAll(1);noBots();for(const c of cores)for(const z of ['sparrow','finch'])c.core.call({op:'bus.zone',bus:c.bus,zone:z,fn:'clearBots'});let n=0,chaos=false;
  for(const st of steps){n++;let jsResult,coreResults=[];
   if(st[0]==='tick'){if([...bus.sims.values()].some(sim=>sim.run('worldLoot.length')))chaos=true;for(let i=0;i<st[1];i++){tickAll(1);noBots();}}
   else if(st[0]==='dice'){r.game.run(st[1].length?`{const d=${JSON.stringify(st[1])},R=Math.__real??=Math.random;Math.random=()=>d.length?d.shift():R();}`:`if(Math.__real)Math.random=Math.__real;`);for(const c of cores)c.core.call({op:'ship.call',ship:c.ship,fn:'dice',args:[],dice:st[1]});}
   else if(st[0]==='cmd'){r.game.command('a',st[1]);for(const c of cores)c.core.call({op:'ship.command',ship:c.ship,uid:'a',msg:st[1]});}
   else if(st[0]==='helm'){r.game.run(`bindCrew('a');player.setTransform(V(helm.x,helm.y-.15),0);storeCrew();`);r.game.command('a',{action:'interact'});for(const c of cores){c.core.call({op:'ship.place',ship:c.ship,uid:'a',x:1,y:3.85});c.core.call({op:'ship.command',ship:c.ship,uid:'a',msg:{action:'interact'}});}}
   else if(st[0]==='call'){const [,fn,args]=st;
    if(fn==='set')r.game.run(`${args[0]}=${args[1]}`);
    else if(fn==='placeShip')r.game.run(`ship.setTransform(V(${args[0].x},${args[0].y}),0);ship.setLinearVelocity(V(0,0));zonePlaced=true;`);
    else{const a=args.map(v=>v&&typeof v==='object'?`V(${v.x},${v.y})`:JSON.stringify(v));jsResult=JSON.parse(JSON.stringify(r.game.run(`(()=>{const o=${fn}(${a.join(',')});return o===undefined?null:o;})()`)??null));}
    for(const c of cores)coreResults.push(c.core.call({op:'ship.call',ship:c.ship,fn,args}).result);}
   if(process.env.TRACE&&n==+process.env.TRACE)console.log(r.game.run('JSON.stringify({b:bounds,e:shipExtents(),blocks:[...blocks.keys()],terrain:[...terrain.keys()],mounts:mounts.map(m=>m.side+m.at),hp:shipHP})'));
   const want=jsRead(r,bus);const lootJS=JSON.parse(bus.sims.get(want.zone)?.run('JSON.stringify(worldLoot.map(i=>({type:i.type,count:i.count,x:i.body.getPosition().x,y:i.body.getPosition().y})))')||'[]');
   for(const [k,c] of cores.entries()){const where=`${c.name} ${label} (step ${n}: ${JSON.stringify(st).slice(0,70)})`;
    if(st[0]==='call'&&!['set','placeShip'].includes(st[1])){const got=coreResults[k];if(st[1]==='damageShip')assert.deepEqual(got?{exit:{x:+got.exit.x.toFixed(6),y:+got.exit.y.toFixed(6)}}:null,jsResult?{exit:{x:+jsResult.exit.x.toFixed(6),y:+jsResult.exit.y.toFixed(6)}}:null,where+': result');else assert.deepEqual(got,jsResult,where+': result');}
    const cb=c.core.call({op:'ship.combat',ship:c.ship}),s=c.core.call({op:'ship.state',ship:c.ship}),ex=c.core.call({op:'ship.exterior',ship:c.ship});
    assert.ok(Math.abs(cb.shipHP-want.shipHP)<1e-9,`${where}: shields ${cb.shipHP}, JavaScript ${want.shipHP}`);assert.ok(Math.abs(cb.criticalFor-want.crit)<1e-9,where+': critical clock');assert.equal(cb.zone,want.zone,where+': zone');
    assert.equal(cb.score,want.score,where+': score');assert.ok(Math.abs(cb.boosterLeft-want.boosterLeft)<1e-9,where+': booster');
    assert.deepEqual(s.bounds,want.bounds,where+': bounds');assert.equal(JSON.stringify(s.blocks),JSON.stringify(want.blocks),where+': blocks');
    assert.deepEqual(s.terrain.map(t=>({type:t.type,x:t.x,y:t.y,hp:t.hp})),want.terrain,where+': tiles');assert.deepEqual(s.machines.map(m=>({type:m.type,hp:m.hp??100})),want.machines,where+': machines');
    assert.deepEqual(s.mounts.map(m=>({type:m.type,side:m.side,at:m.at,hp:m.hp,ammo:m.ammo})),want.mounts,where+': attachments');assert.deepEqual(sum(s.items),sum(want.items),where+': loose cargo');
    assert.deepEqual(s.crew.a.notices,want.notices,where+': notices');if(!chaos)assert.ok(Math.hypot(ex.x-want.pos.x,ex.y-want.pos.y)<.002,`${where}: ship at (${ex.x}, ${ex.y}), JavaScript (${want.pos.x}, ${want.pos.y})`);
    const loot=c.core.call({op:'bus.loot',bus:c.bus}).zones[want.zone]||[];assert.deepEqual(sum(loot),sum(lootJS),where+': zone loot');
    if(!chaos){const left=[...lootJS];for(const l of loot){const i=left.findIndex(j=>j.type===l.type&&j.count===l.count&&Math.hypot(j.x-l.x,j.y-l.y)<.01);assert.ok(i>=0,`${where}: zone loot ${l.count} ${l.type} at (${l.x}, ${l.y}) has no twin in ${JSON.stringify(left)}`);left.splice(i,1);}}
    checks++;}
   // loot thrown out of a breaking piece lands in a heap (each piece and what it held at one spot): how the heap
   // bursts apart (and shoves the hull) hangs on the solver's order — chaotic, like the interiors' overlapping spawns
   }
  if(process.env.SHOW){const w=jsRead(r,bus);console.log(label,'|',w.zone,JSON.stringify(w.bounds),w.shipHP,w.crit,w.boosterLeft,'blocks',w.blocks.length,'mounts',w.mounts.length,'|',w.notices.slice(-4).join(' / '));}
  r.game.dispose?.();for(const c of cores){c.core.call({op:'bus.dispose',bus:c.bus});c.core.call({op:'ship.dispose',ship:c.ship});}}
 console.log(`PASS: C++ core stage 7b (ship side) — shields, critical hits, tiles breaking off as zone loot, the hull shrinking, cargo blown out, piercing rounds, boosters, the tow home and portals match the JavaScript game in both builds (${scenarios.length} scenarios, ${checks} comparisons).`);process.exit(0);
})().catch(e=>{console.error(e.message||e);process.exit(1);});
