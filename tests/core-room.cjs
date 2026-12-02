'use strict';
// C++ core, stage 8: the room as pages and the server see it matches the JavaScript server — state(), durableState(),
// migrationState() and adoptState(), every member's snapshot (one-off and per pass: the shared part, each member's
// own part with item, loot, tile and turret changes), what other ships see (layout, machines, live view, crew), the
// zone's part of a snapshot (rock health, bots, rounds, loot, boulders), the ship's record of its zones (seed, mined
// rock, regeneration timers, treasure, the room's copy of the boulders) and renaming. Rooms run on a JavaScript
// ZoneBus and on the core (both builds); numbers may differ by float rounding only (0.011).
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const root=path.resolve(__dirname,'..');process.chdir(root);
const {createRoom}=require('../server/room.cjs'),{ZoneBus}=require('../server/zone-bus.cjs'),native=require('../server/core.cjs'),{loadCore}=require('../dist/core-wasm.js');
const ship=(name,x,extra={})=>({schema:27,name,bounds:{l:-6,r:6,t:-4,b:3},helm:{x:1,y:2},position:{x,y:0},zone:'sparrow',stacks:[{type:'wrench',count:1},null,null,null,null],
 mounts:[{type:'starter',side:'bottom',at:-6},{type:'starter',side:'bottom',at:6},{type:'turret',side:'right',at:-2,ammo:16},{type:'turret',side:'right',at:1,ammo:16}],...extra});
const fire=(who,x,y)=>['cmd',who,{action:'edit',aim:{x,y}}];
const every=['state','durableState','migrationState','layout','machines','live','crew','snap','pass'];
const scenarios=[
 ['two crew aboard in a Freeport: hands, cargo, tiles, machines and their snapshots',
  [{id:'A',saved:{...ship('Alpha',0),zone:'freeport',position:{x:60,y:60},blocks:[{x:-1,y:-1},{x:0,y:-1,rotation:1}],terrain:[{type:'sign',x:-3,y:0,text:'hi'},{type:'paint',x:-4,y:0,color:'#e53935'},{type:'hatch',x:4,y:0,filterMode:'all'},{type:'ladder',x:-2,y:1}],
    items:[{type:'iron',count:4,x:-2,y:1},{type:'flux',count:2,x:2,y:1}],mounts:[{type:'starter',side:'bottom',at:-6},{type:'starter',side:'bottom',at:6},{type:'thruster',side:'left',at:0,fuelItems:3}]},crew:['A2']}],
  [['check'],['cmd','A',{action:'dev',op:'give',item:'iron',count:20}],['cmd','A2',{action:'select',slot:2}],['tick',5],['check'],['cmd','A',{action:'select',slot:1}],['cmd','A',{action:'drop'}],['tick',30],['check'],
   ['cmd','A2',{action:'rename',name:'Nope'}],['cmd','A',{action:'rename',name:'  Big   <Barge> '}],['cmd','A',{action:'rename',name:'Again'}],['tick',2],['check'],['leave','A2'],['tick',3],['check']]],
 ['mining in Sparrow: rock health, rounds, zone loot and the mined list in snapshots',[{id:'A',saved:ship('Alpha',70)}],[['arena',150,40,{keepRock:true}],['helm','A'],['zdice',Array(60).fill(.1)],['check'],
   ...Array.from({length:6},()=>[fire('A',108,-3),['tick',13],['check'],['tick',13]]).flat(),['tick',61],['check'],['tick',60],['check']]],
 ['a red bot and PvP in snapshots: bots, enemy rounds, damage seen by the other ship',[{id:'A',saved:ship('Alpha',40,{shipHP:400})},{id:'B',saved:ship('Bravo',75,{shipHP:500})}],
   [['arena',150,40],['zdice',Array(200).fill(.5)],['bot','red',95,-8],['ai'],['helm','A'],fire('A',75,0),['tick',20],['check'],['tick',100],['check'],fire('A',75,0),['tick',40],['check'],['tick',200],['check']]],
 ['a ship saved in a closed mission zone (the Pits): its record there, then sent home',[{id:'A',saved:{...ship('Alpha',0),zone:'pits',zoneData:{pits:{seed:7,mined:['1,2'],loot:[],treasure:9}}}}],
   [['check',['state','durableState','snap']],['tick',1],['check'],['tick',70],['check']]],
 ['the bus: regeneration timers, a regenerated zone, a mission started, treasure and its end',[{id:'A',saved:{...ship('Alpha',0),zoneData:{sparrow:{seed:0,mined:[],loot:[{type:'iron',count:40,x:5,y:6}],bots:{red:[{dead:false,bot:{hp:100,x:1,y:2}}],purple:[]},treasure:3}}}}],
   [['arena',150,40,{keepRock:true}],['zdice',Array(20000).fill(.5)],['check',['state','snap']],['tick',61],['check'],['cmd','A',{action:'dev',op:'regen'}],['tick',2],['check'],['tick',60],['check',['state','snap']],
    ['cmd','A',{action:'dev',op:'mission',zone:'pits'}],['tick',2],['check',['state','snap']],['cmd','A',{action:'dev',op:'treasure'}],['tick',1],['check',['snap']],
    ['cmd','A',{action:'dev',op:'endmission'}],['tick',2],['check',['state','snap']],['cmd','A',{action:'dev',op:'mission',zone:'nowhere'}],['tick',2],['check',['snap']]]]];
// ---- comparing ----
function same(a,b,where,tol=.011){if(typeof a==='number'&&typeof b==='number'){if(!(Math.abs(a-b)<=tol||a===b))assert.fail(`${where}: core ${a}, JavaScript ${b}`);return;}
 if(a===null||b===null||typeof a!=='object'||typeof b!=='object'){if(a!==b)assert.fail(`${where}: core ${JSON.stringify(a)?.slice(0,200)}, JavaScript ${JSON.stringify(b)?.slice(0,200)}`);return;}
 if(Array.isArray(a)!==Array.isArray(b))assert.fail(`${where}: array against object`);
 if(Array.isArray(a)){if(a.length!==b.length)assert.fail(`${where}: core ${a.length} entries, JavaScript ${b.length}: ${JSON.stringify(a).slice(0,300)} / ${JSON.stringify(b).slice(0,300)}`);a.forEach((x,i)=>same(x,b[i],where+'['+i+']',tol));return;}
 const ka=Object.keys(a).sort(),kb=Object.keys(b).sort();if(ka.join()!==kb.join())assert.fail(`${where}: core keys ${ka}, JavaScript keys ${kb}`);for(const k of ka)same(a[k],b[k],where+'.'+k,tol);}
const plain=v=>v===undefined?undefined:JSON.parse(JSON.stringify(v));
(async()=>{const wasm=await loadCore(fs.readFileSync('dist/core.wasm'),fs.readFileSync('dist/core-data.json','utf8'));let checks=0;
 for(const [label,defs,steps] of scenarios){
  const seq=[.5,.25,.75,.125];let k=0;const bus=new ZoneBus({random:()=>seq[k++%seq.length]});const rooms=defs.map(d=>{const r={id:d.id,name:d.saved.name};r.game=createRoom(JSON.parse(JSON.stringify(d.saved)),bus.hooksFor(r));r.game.join(d.id+'-crew',d.saved.name,true,'captain');for(const c of d.crew||[])r.game.join(c+'-crew',c,false,'crew');return r;});
  const cores=[];for(const [name,core] of (process.env.NATIVE_ONLY?[['native',native]]:[['native',native],['wasm',wasm]])){const {bus:b}=core.call({op:'bus.new',random:seq});const ids={};
   for(const d of defs){const {ship:s}=core.call({op:'ship.new',saved:JSON.parse(JSON.stringify(d.saved))});ids[d.id]=s;core.call({op:'bus.add',bus:b,ship:s,id:d.id,name:d.saved.name});core.call({op:'ship.join',ship:s,uid:d.id+'-crew',name:d.saved.name,rank:'captain',admin:true});
    for(const c of d.crew||[]){ids[c]=s;core.call({op:'ship.join',ship:s,uid:c+'-crew',name:c,rank:'crew',admin:false});}}
   cores.push({name,core,bus:b,ids});}
  const roomOf=id=>rooms.find(r=>r.id===id)||rooms.find(r=>defs.find(d=>d.id===r.id).crew?.includes(id));
  const members=r=>[r.id+'-crew',...(defs.find(d=>d.id===r.id).crew||[]).map(c=>c+'-crew')];const gone=new Set();
  const tick=()=>{for(const r of rooms){r.game.run('for(const m of crew.values())m.inputAt=Date.now()');for(const u of members(r))if(!gone.has(u))r.game.command(u,{action:'input',keys:{}});r.game.tick(1/60);}bus.step(rooms,1/60);
   for(const c of cores){for(const r of rooms)for(const u of members(r))if(!gone.has(u))c.core.call({op:'ship.command',ship:c.ids[r.id],uid:u,msg:{action:'input',keys:{}}});c.core.call({op:'bus.run',bus:c.bus,n:1});}};
  const sim=()=>bus.sim('sparrow');let n=0;
  for(const st of steps){n++;if(process.env.SHOW)console.log(label.slice(0,20),n,JSON.stringify(st).slice(0,60),Date.now()%100000);
   if(st[0]==='tick'){for(let i=0;i<st[1];i++)tick();}
   else if(st[0]==='arena'){const [,w,h,o]=st;sim().run(`botsPaused=true;for(const b of [...bots])world.destroyBody(b.body);bots=[];enemyShots=[];shots=[];zoneData[zone].bots={};for(const b of [...boulders])world.destroyBody(b.body);boulders=[];${o?.keepRock?'':`for(const [id,k] of [...rocks])if(Math.abs(k.x)<${w}&&Math.abs(k.y)<${h})removeRock(id,false);rebuildDirtyRockChunks();`}`);
    for(const c of cores)c.core.call({op:'bus.zone',bus:c.bus,zone:'sparrow',fn:'clearArena',args:o?.keepRock?[0,0]:[w,h]});}
   else if(st[0]==='bot'){sim().run(`spawnBotAt('${st[1]}',${st[2]},${st[3]})`);for(const c of cores)c.core.call({op:'bus.zone',bus:c.bus,zone:'sparrow',fn:'spawnBotAt',args:[st[1],st[2],st[3]]});}
   else if(st[0]==='ai'){sim().run('botsPaused=!botsPaused');for(const c of cores)c.core.call({op:'bus.zone',bus:c.bus,zone:'sparrow',fn:'pause'});}
   else if(st[0]==='zdice'){sim().run(`{const d=${JSON.stringify(st[1])},R=Math.__real??=Math.random;Math.random=()=>d.length?d.shift():R();}`);for(const c of cores)c.core.call({op:'bus.zone',bus:c.bus,zone:'sparrow',fn:'state',dice:st[1]});}
   else if(st[0]==='helm'){const r=roomOf(st[1]);r.game.run(`bindCrew('${st[1]}-crew');player.setTransform(V(helm.x,helm.y-.15),0);storeCrew();`);r.game.command(st[1]+'-crew',{action:'interact'});
    for(const c of cores){c.core.call({op:'ship.place',ship:c.ids[st[1]],uid:st[1]+'-crew',x:1,y:1.85});c.core.call({op:'ship.command',ship:c.ids[st[1]],uid:st[1]+'-crew',msg:{action:'interact'}});}}
   else if(st[0]==='cmd'){const r=roomOf(st[1]);r.game.command(st[1]+'-crew',st[2]);for(const c of cores)c.core.call({op:'ship.command',ship:c.ids[st[1]],uid:st[1]+'-crew',msg:st[2]});}
   else if(st[0]==='leave'){const r=roomOf(st[1]);r.game.leave(st[1]+'-crew');gone.add(st[1]+'-crew');for(const c of cores)c.core.call({op:'ship.leave',ship:c.ids[st[1]],uid:st[1]+'-crew'});}
   else if(st[0]==='check'){const what=st[1]||every;
    for(const r of rooms){const us=members(r).filter(u=>!gone.has(u));const want={};
     // the JavaScript side first, all of it (a snapshot changes what the next one sends: compare pass by pass)
     if(what.includes('state'))want.state=plain(r.game.state());if(what.includes('durableState'))want.durableState=plain(r.game.run('durableState()'));if(what.includes('migrationState'))want.migrationState=plain(r.game.run('migrationState()'));
     if(what.includes('layout'))want.layout=plain(r.game.zone.exteriorLayout());if(what.includes('machines'))want.machines=plain(r.game.zone.exteriorMachines());if(what.includes('live'))want.live=plain(r.game.zone.exteriorLive());if(what.includes('crew'))want.crew=plain(r.game.zone.exteriorCrew());
     if(what.includes('snap'))want.snap=us.map(u=>plain(r.game.snapshot(u)));if(what.includes('pass')){const p=r.game.snapshotPass(us);want.pass={shared:JSON.parse(p.shared),own:plain(p.own)};}
     for(const c of cores){const where=`${c.name} ${label} (step ${n}) ${r.id}`;const room=(fn,...args)=>c.core.call({op:'ship.room',ship:c.ids[r.id],fn,args}).result;
      if(want.state)same(room('state'),want.state,where+' state()');if(want.durableState)same(room('durableState'),want.durableState,where+' durableState()');if(want.migrationState)same(room('migrationState'),want.migrationState,where+' migrationState()');
      if(want.layout)same(room('exteriorLayout'),want.layout,where+' exteriorLayout()');if(want.machines)same(room('exteriorMachines'),want.machines,where+' exteriorMachines()');if(want.live)same(room('exteriorLive'),want.live,where+' exteriorLive()');if(want.crew)same(room('exteriorCrew'),want.crew,where+' exteriorCrew()');
      if(want.snap)us.forEach((u,k)=>same(room('snapshot',u),want.snap[k],where+' snapshot('+u+')'));
      if(want.pass){const p=room('snapshotPass',us);same(JSON.parse(p.shared),want.pass.shared,where+' snapshotPass shared');same(p.own,want.pass.own,where+' snapshotPass own');}
      checks++;}}}}
  for(const r of rooms)r.game.dispose?.();for(const c of cores){c.core.call({op:'bus.dispose',bus:c.bus});for(const s of new Set(Object.values(c.ids)))c.core.call({op:'ship.dispose',ship:s});}}
 console.log(`PASS: C++ core stage 8 — the room's state, snapshots, exterior views and zone records match the JavaScript server in both builds (${scenarios.length} scenarios, ${checks} comparisons).`);process.exit(0);
})().catch(e=>{console.error(process.env.STACK?e.stack:e.message||e);process.exit(1);});
