'use strict';
// C++ core, stage 7b-2/3: combat in a shared zone matches the JavaScript server — RC turrets fired from the helm in a
// wave, rounds flying under the zone's gravity, mining rock (damage, health shown, drops by the same dice, score),
// a red bot hunting and firing volleys at a ship, two ships in PvP (shields, punch knockback, notices, score), and a
// turret controller working burst turrets, an ejector throwing stacks out and hatches drawing zone loot back in. Rooms run on a
// JavaScript ZoneBus and on the core (both builds); the zone's dice are scripted the same on both sides.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const root=path.resolve(__dirname,'..');process.chdir(root);
const {createRoom}=require('../server/room.cjs'),{ZoneBus}=require('../server/zone-bus.cjs'),native=require('../server/core.cjs'),{loadCore}=require('../dist/core-wasm.js');
const ship=(name,x,extra={})=>({schema:27,name,bounds:{l:-6,r:6,t:-4,b:3},helm:{x:1,y:2},position:{x,y:0},zone:'sparrow',stacks:[{type:'wrench',count:1},null,null,null,null],
 mounts:[{type:'starter',side:'bottom',at:-6},{type:'starter',side:'bottom',at:6},{type:'turret',side:'right',at:-2,ammo:16},{type:'turret',side:'right',at:1,ammo:16}],...extra});
const fire=(who,x,y)=>['cmd',who,{action:'edit',aim:{x,y}}];
const scenarios=[
 ['mining rock with RC turrets fired from the helm',[{id:'A',saved:ship('Alpha',70)}],[['arena',150,40,{keepRock:true}],['helm','A'],['zdice',Array(30).fill(.1)],
   ...Array.from({length:8},()=>[fire('A',108,-3),['tick',26]]).flat(),['tick',90]]],
 ['a red bot hunts a ship and fires volleys',[{id:'A',saved:ship('Alpha',60,{shipHP:400})}],[['arena',150,40],['zdice',Array(200).fill(.5)],['bot','red',95,-8],['ai'],['tick',400],['tick',400]]],
 ['PvP: rounds, shields, punch knockback, notices and score',[{id:'A',saved:ship('Alpha',40)},{id:'B',saved:ship('Bravo',75,{shipHP:500,mounts:[{type:'starter',side:'bottom',at:-6},{type:'starter',side:'bottom',at:6}]})}],
   [['arena',150,40],['zdice',Array(100).fill(.6)],['helm','A'],fire('A',75,0),['tick',40],fire('A',75,0),['tick',40],['load','A','punch'],fire('A',75,0),['tick',40],fire('A',75,0),['tick',60],fire('A',75,0),['tick',60]]],
 ['a turret controller works the burst turrets on its wall',[{id:'A',saved:ship('Alpha',60,{bounds:{l:-6,r:6,t:-4,b:6},helm:{x:1,y:5},mounts:[{type:'starter',side:'bottom',at:-6},{type:'starter',side:'bottom',at:6},{type:'turret',kind:'burst',side:'right',at:-3,ammo:32},{type:'turret',kind:'burst',side:'right',at:0,ammo:32},{type:'turret_controller',side:'right',at:3}]})}],
   [['arena',150,40],['zdice',Array(100).fill(.6)],['place','A',5,4.85],['cmd','A',{action:'interact'}],['held','A',{x:120,y:-4}],['tick',50],['held','A',null],['tick',30],['held','A',{x:110,y:6}],['tick',40],['held','A',null],['tick',30]]],
 ['an ejector throws a stack out; a hatch draws zone loot back in',[{id:'A',saved:ship('Alpha',60,{blocks:[{x:-1,y:-1},{x:0,y:-1},{x:1,y:-1}],terrain:[{type:'starter_hatch',x:-5,y:0},{type:'hatch',x:4,y:0,filterMode:'all'}],mounts:[{type:'starter',side:'bottom',at:-6},{type:'starter',side:'bottom',at:6},{type:'ejector',side:'top',at:-1}]})}],
   [['arena',150,40],['zdice',Array(100).fill(.6)],['place','A',0,-2.15],['tick',20],['cmd','A',{action:'dev',op:'give',item:'iron',count:20}],['cmd','A',{action:'select',slot:1}],['cmd','A',{action:'edit',local:{x:0,y:-4}}],['tick',20],['tick',100],['tick',120],
    ['cmd','A',{action:'dev',op:'give',item:'flux',count:6}],['cmd','A',{action:'select',slot:1}],['cmd','A',{action:'edit',local:{x:0,y:-4}}],['tick',200]]]];
const jsShip=r=>JSON.parse(r.game.run(`(()=>{bindCrew('${r.id}-crew');const o=JSON.stringify({hp:shipHP,score:shipScore,pos:ship.getPosition(),vel:ship.getLinearVelocity(),mounts:mounts.map(m=>({type:m.type,at:m.at,ammo:m.ammo||0})),items:items.map(i=>({type:i.type,count:i.count})),hands:slots.map((t,i)=>t?t+stackCounts[i]:''),notices:currentCrew.notices||[],manning:manning||''});storeCrew();return o;})()`));
const jsZone=sim=>JSON.parse(sim.run(`JSON.stringify({bots:bots.map(b=>[b.species,b.index,b.hp,b.body.getPosition().x,b.body.getPosition().y]),shots:shots.map(s=>[s.type,s.p.x,s.p.y,s.v.x,s.v.y,s.life,s.owner]),enemyShots:enemyShots.map(s=>[s.type,s.p.x,s.p.y,s.life]),rocks:rocks.size,
 mined:zoneData[zone].mined,rockHp:[...hurtRocks].filter(k=>rocks.get(k)).map(k=>[k,rocks.get(k).hp]),loot:worldLoot.map(i=>({type:i.type,count:i.count,x:i.body.getPosition().x,y:i.body.getPosition().y}))})`));
const sum=l=>{const m={};for(const i of l)m[i.type]=(m[i.type]||0)+i.count;return m;};
(async()=>{const wasm=await loadCore(fs.readFileSync('dist/core.wasm'),fs.readFileSync('dist/core-data.json','utf8'));let checks=0,worst=0;
 for(const [label,defs,steps] of scenarios){
  const bus=new ZoneBus({random:()=>.5});const rooms=defs.map(d=>{const r={id:d.id,name:d.saved.name};r.game=createRoom(JSON.parse(JSON.stringify(d.saved)),bus.hooksFor(r));r.game.join(d.id+'-crew',d.saved.name,true,'captain');return r;});
  const cores=[];for(const [name,core] of (process.env.NATIVE_ONLY?[['native',native]]:[['native',native],['wasm',wasm]])){const {bus:b}=core.call({op:'bus.new'});const ids={};
   for(const d of defs){const {ship:s}=core.call({op:'ship.new',saved:JSON.parse(JSON.stringify(d.saved))});ids[d.id]=s;core.call({op:'bus.add',bus:b,ship:s,id:d.id,name:d.saved.name});core.call({op:'ship.join',ship:s,uid:d.id+'-crew',name:d.saved.name,rank:'captain',admin:true});}
   cores.push({name,core,bus:b,ids});}
  const held={};
  const tick=()=>{for(const r of rooms){r.game.run('for(const m of crew.values())m.inputAt=Date.now()');r.game.command(r.id+'-crew',held[r.id]?{action:'input',keys:{},held:true,aim:held[r.id]}:{action:'input',keys:{}});r.game.tick(1/60);}bus.step(rooms,1/60);
   for(const c of cores){for(const r of rooms)c.core.call({op:'ship.command',ship:c.ids[r.id],uid:r.id+'-crew',msg:held[r.id]?{action:'input',keys:{},held:true,aim:held[r.id]}:{action:'input',keys:{}}});c.core.call({op:'bus.run',bus:c.bus,n:1});}};
  tick();let n=0,chaos=false;
  for(const st of steps){n++;
   if(st[0]==='tick'){if(bus.sims.get('sparrow').run('worldLoot.length'))chaos=true;for(let i=0;i<st[1];i++){tick();}}
   else if(st[0]==='arena'){const [,w,h,o]=st;bus.sims.get('sparrow').run(`botsPaused=true;for(const b of [...bots])world.destroyBody(b.body);bots=[];enemyShots=[];shots=[];zoneData[zone].bots={};for(const b of [...boulders])world.destroyBody(b.body);boulders=[];${o?.keepRock?'':`for(const [id,k] of [...rocks])if(Math.abs(k.x)<${w}&&Math.abs(k.y)<${h})removeRock(id,false);rebuildDirtyRockChunks();`}`);
    for(const c of cores){if(o?.keepRock){c.core.call({op:'bus.zone',bus:c.bus,zone:'sparrow',fn:'clearArena',args:[0,0]});}else c.core.call({op:'bus.zone',bus:c.bus,zone:'sparrow',fn:'clearArena',args:[w,h]});}}
   else if(st[0]==='bot'){bus.sims.get('sparrow').run(`spawnBotAt('${st[1]}',${st[2]},${st[3]})`);for(const c of cores)c.core.call({op:'bus.zone',bus:c.bus,zone:'sparrow',fn:'spawnBotAt',args:[st[1],st[2],st[3]]});}
   else if(st[0]==='ai'){bus.sims.get('sparrow').run('botsPaused=!botsPaused');for(const c of cores)c.core.call({op:'bus.zone',bus:c.bus,zone:'sparrow',fn:'pause'});}
   else if(st[0]==='zdice'){bus.sims.get('sparrow').run(`{const d=${JSON.stringify(st[1])},R=Math.__real??=Math.random;Math.random=()=>d.length?d.shift():R();}`);for(const c of cores)c.core.call({op:'bus.zone',bus:c.bus,zone:'sparrow',fn:'state',dice:st[1]});}
   else if(st[0]==='helm'){const r=rooms.find(x=>x.id===st[1]);r.game.run(`bindCrew('${st[1]}-crew');player.setTransform(V(helm.x,helm.y-.15),0);storeCrew();`);r.game.command(st[1]+'-crew',{action:'interact'});
    for(const c of cores){c.core.call({op:'ship.place',ship:c.ids[st[1]],uid:st[1]+'-crew',x:1,y:1.85});c.core.call({op:'ship.command',ship:c.ids[st[1]],uid:st[1]+'-crew',msg:{action:'interact'}});}}
   else if(st[0]==='place'){const r=rooms.find(x=>x.id===st[1]);r.game.run(`bindCrew('${st[1]}-crew');player.setTransform(V(${st[2]},${st[3]}),0);player.setLinearVelocity(V(0,0));storeCrew();`);for(const c of cores)c.core.call({op:'ship.place',ship:c.ids[st[1]],uid:st[1]+'-crew',x:st[2],y:st[3]});}
   else if(st[0]==='held')held[st[1]]=st[2];
   else if(st[0]==='load'){const r=rooms.find(x=>x.id===st[1]);r.game.run(`for(const m of mounts)if(m.type==='turret'){m.ammoType='${st[2]}';}`);for(const c of cores)c.core.call({op:'ship.call',ship:c.ids[st[1]],fn:'ammoType',args:[st[2]]});}
   else if(st[0]==='cmd'){const r=rooms.find(x=>x.id===st[1]);r.game.command(st[1]+'-crew',st[2]);for(const c of cores)c.core.call({op:'ship.command',ship:c.ids[st[1]],uid:st[1]+'-crew',msg:st[2]});}
   const zw=jsZone(bus.sims.get('sparrow'));
   for(const c of cores){const where=`${c.name} ${label} (step ${n}: ${JSON.stringify(st).slice(0,60)})`;const zc=c.core.call({op:'bus.zone',bus:c.bus,zone:'sparrow',fn:'state'});
    assert.equal(zc.rocks,zw.rocks,where+': rock left');assert.deepEqual(zc.mined,zw.mined,where+': mined rock');assert.deepEqual(zc.rockHp,zw.rockHp,where+': rock health');
    assert.deepEqual(zc.bots.map(b=>b.slice(0,3)),zw.bots.map(b=>b.slice(0,3)),where+': bots');zc.bots.forEach((b,k)=>{const d=Math.hypot(b[3]-zw.bots[k][3],b[4]-zw.bots[k][4]);worst=Math.max(worst,d);assert.ok(d<.05,`${where}: bot at (${b[3]}, ${b[4]}), JavaScript (${zw.bots[k][3]}, ${zw.bots[k][4]})`);});
    assert.equal(zc.shots.length,zw.shots.length,where+': rounds in flight');zc.shots.forEach((s,k)=>{const w=zw.shots[k];assert.equal(s[0],w[0]);assert.equal(s[6],w[6]);assert.ok(Math.hypot(s[1]-w[1],s[2]-w[2])<.01,`${where}: round at (${s[1]}, ${s[2]}), JavaScript (${w[1]}, ${w[2]})`);});
    assert.equal(zc.enemyShots.length,zw.enemyShots.length,where+': bot rounds in flight');
    const loot=c.core.call({op:'bus.loot',bus:c.bus}).zones.sparrow||[];assert.deepEqual(sum(loot),sum(zw.loot),where+': zone loot');
    for(const r of rooms){const want=jsShip(r),ex=c.core.call({op:'ship.exterior',ship:c.ids[r.id]}),cb=c.core.call({op:'ship.combat',ship:c.ids[r.id]}),s=c.core.call({op:'ship.state',ship:c.ids[r.id]});
     assert.ok(Math.abs(cb.shipHP-want.hp)<1e-6,`${where}: ${r.id} shields ${cb.shipHP}, JavaScript ${want.hp}`);assert.equal(cb.score,want.score,`${where}: ${r.id} score`);
     assert.deepEqual(s.mounts.map(m=>({type:m.type,at:m.at,ammo:m.ammo})),want.mounts,`${where}: ${r.id} turrets`);assert.deepEqual(s.crew[r.id+'-crew'].notices,want.notices,`${where}: ${r.id} notices`);assert.deepEqual(sum(s.items),sum(want.items),`${where}: ${r.id} cargo aboard`);assert.deepEqual(s.crew[r.id+'-crew'].stacks.map(x=>x?x.type+x.count:''),want.hands,`${where}: ${r.id} hands`);
     if(!chaos){const d=Math.hypot(ex.x-want.pos.x,ex.y-want.pos.y);worst=Math.max(worst,d);assert.ok(d<.01,`${where}: ${r.id} at (${ex.x}, ${ex.y}), JavaScript (${want.pos.x}, ${want.pos.y})`);}}
    checks++;}}
  if(process.env.SHOW){const zw=jsZone(bus.sims.get('sparrow'));console.log(label,'| rocks',zw.rocks,'mined',zw.mined.length,'bots',JSON.stringify(zw.bots.map(b=>b.slice(0,3))),'loot',JSON.stringify(sum(zw.loot)),'|',rooms.map(r=>{const w=jsShip(r);return r.id+' hp '+w.hp+' score '+w.score+' '+w.notices.slice(-2).join(' / ');}).join(' || '));}
  for(const r of rooms)r.game.dispose?.();for(const c of cores){c.core.call({op:'bus.dispose',bus:c.bus});for(const s of Object.values(c.ids))c.core.call({op:'ship.dispose',ship:s});}}
 console.log(`PASS: C++ core stage 7b-2 — turrets, rounds, mining, bots, PvP, ejectors and hatches match the JavaScript server in both builds (${scenarios.length} scenarios, ${checks} comparisons, worst ${(worst*1000).toFixed(2)} mm).`);process.exit(0);
})().catch(e=>{console.error(e.message||e);process.exit(1);});
