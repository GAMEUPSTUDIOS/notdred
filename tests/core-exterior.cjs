'use strict';
// C++ core, stage 7a: ships outside — piloting (thrusters and starter gimbals, braking), mass and drag, arriving in a
// Freeport (moved off a pier, never inside another ship), docking against a dock piece and thrusting away, and the
// zone bus moving every hull in its zone's shared world. The same rooms and inputs run through the JavaScript server
// pieces (server/room.cjs rooms on a server/zone-bus.cjs ZoneBus, in the server's tick order) and both core builds;
// ship poses are compared every tick.
const assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const root=path.resolve(__dirname,'..');process.chdir(root);
const {createRoom}=require('../server/room.cjs'),{ZoneBus}=require('../server/zone-bus.cjs'),native=require('../server/core.cjs'),{loadCore}=require('../dist/core-wasm.js');
const ship=(name,zone,extra={})=>({schema:27,name,bounds:{l:-6,r:6,t:-4,b:3},helm:{x:1,y:2},position:{x:0,y:0},zone,stacks:[{type:'wrench',count:1},null,null,null,null],
 mounts:[{type:'starter',side:'bottom',at:-6},{type:'starter',side:'bottom',at:6},{type:'thruster',side:'left',at:-1,fuelItems:20},{type:'thruster',side:'top',at:-2,fuelItems:20}],...extra});
// keys held for n ticks (re-sent every 10 ticks, as a page does)
const hold=(who,keys,n)=>['hold',who,keys,n];
const scenarios=[
 ['Freeport: one ship flies, turns, brakes',[{id:'A',saved:ship('Alpha','freeport')}],[hold('A',{d:true},90),hold('A',{w:true},60),hold('A',{a:true,s:true},60),hold('A',{' ':true},90),hold('A',{},30)]],
 ['Freeport: a second ship arriving where the first is moves aside',[{id:'A',saved:ship('Alpha','freeport')},{id:'B',saved:ship('Bravo','freeport')}],[hold('A',{d:true},40),hold('B',{a:true},40),hold('A',{},20)]],
 ['Freeport: docking on a pier and thrusting away',[{id:'A',saved:ship('Alpha','freeport',{position:{x:-60,y:-60}})}],[hold('A',{s:true},240),hold('A',{},30),hold('A',{w:true},40),hold('A',{},30)]],
 ['Sparrow I: flying in the caves',[{id:'A',saved:ship('Alpha','sparrow')}],[hold('A',{d:true},120),hold('A',{s:true,d:true},90),hold('A',{' ':true},60)]]];
(async()=>{const wasm=await loadCore(fs.readFileSync('dist/core.wasm'),fs.readFileSync('dist/core-data.json','utf8'));let checks=0,worst=0;
 for(const [label,defs,steps] of scenarios){
  const bus=new ZoneBus({random:()=>.5});const rooms=defs.map(d=>{const r={id:d.id,name:d.saved.name};r.game=createRoom(JSON.parse(JSON.stringify(d.saved)),bus.hooksFor(r));r.game.join(d.id+'-crew',d.saved.name,true,'captain');return r;});
  // the JavaScript pilot takes the helm by walking to it: put them there first
  for(const r of rooms){r.game.run(`bindCrew('${r.id}-crew');player.setTransform(V(helm.x,helm.y-.15),0);storeCrew();`);r.game.command(r.id+'-crew',{action:'interact'});}
  const cores=[];for(const [name,core] of (process.env.NATIVE_ONLY?[['native',native]]:[['native',native],['wasm',wasm]])){const {bus:b}=core.call({op:'bus.new'});const ids={};
   for(const d of defs){const {ship:s}=core.call({op:'ship.new',saved:JSON.parse(JSON.stringify(d.saved))});ids[d.id]=s;core.call({op:'bus.add',bus:b,ship:s,id:d.id,name:d.saved.name});
    core.call({op:'ship.join',ship:s,uid:d.id+'-crew',name:d.saved.name,rank:'captain',admin:true});core.call({op:'ship.place',ship:s,uid:d.id+'-crew',x:1,y:2-.15});core.call({op:'ship.command',ship:s,uid:d.id+'-crew',msg:{action:'interact'}});}
   cores.push({name,core,bus:b,ids});}
  const jsPose=r=>{const x=r.game.zone.exterior(true);return {x:x.x,y:x.y,vx:x.vx,vy:x.vy,docked:r.game.run('docked?JSON.stringify(docked):null'),piloting:r.game.run(`(()=>{bindCrew('${r.id}-crew');const p=piloting;storeCrew();return p;})()`)};};
  for(const r of rooms)assert.equal(jsPose(r).piloting,true,`${label}: JavaScript ${r.id} at the helm`);
  const held={};let tick=0;
  for(const st of steps){const [,who,keys,n]=st;held[who]=keys;
   for(let i=0;i<n;i++,tick++){
    if(i%10===0)for(const [w,k] of Object.entries(held)){rooms.find(r=>r.id===w).game.command(w+'-crew',{action:'input',keys:k});for(const c of cores)c.core.call({op:'ship.command',ship:c.ids[w],uid:w+'-crew',msg:{action:'input',keys:k}});}
    // the JavaScript rooms time input out on the wall clock (half a second): this test runs slower than real time
    for(const r of rooms){r.game.run('for(const m of crew.values())m.inputAt=Date.now()');r.game.tick(1/60);}bus.step(rooms,1/60);
    for(const c of cores){const {trace}=c.core.call({op:'bus.run',bus:c.bus,n:1,trace:true});const t=trace[0];
     for(const r of rooms){const want=jsPose(r),got=t[r.id],d=Math.hypot(got.x-want.x,got.y-want.y);worst=Math.max(worst,d);
      assert.ok(d<.002&&Math.hypot(got.vx-want.vx,got.vy-want.vy)<.005,`${c.name} ${label}, tick ${tick}: ${r.id} at (${got.x}, ${got.y}) v (${got.vx}, ${got.vy}); JavaScript (${want.x}, ${want.y}) v (${want.vx}, ${want.vy})`);
      const dock=c.core.call({op:'ship.exterior',ship:c.ids[r.id]});assert.equal(dock.docked?JSON.stringify(dock.dock):null,want.docked,`${c.name} ${label}, tick ${tick}: ${r.id} docking`);checks++;}}}
   if(process.env.SHOW)console.log(label,JSON.stringify(rooms.map(r=>jsPose(r))));}
  for(const r of rooms)r.game.dispose?.();for(const c of cores){c.core.call({op:'bus.dispose',bus:c.bus});for(const s of Object.values(c.ids))c.core.call({op:'ship.dispose',ship:s});}}
 console.log(`PASS: C++ core stage 7a — piloting, Freeport arrivals and docking, and the zone bus match the JavaScript server in both builds (${scenarios.length} scenarios, ${checks} poses, worst ${(worst*1000).toFixed(2)} mm).`);process.exit(0);
})().catch(e=>{console.error(e.message||e);process.exit(1);});
