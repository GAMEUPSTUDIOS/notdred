'use strict';
// v78: the build matches drednot.io's changelog at ℵ30 (5 Sep 2019), value by value. Each check names its entry.
const assert=require('node:assert/strict'),path=require('node:path');process.chdir(path.resolve(__dirname,'..'));
const {createRoom}=require('../server/room.cjs'),era=require('../dist/modules/era.js'),codec=require('../dist/modules/save-codec.js');
const r=createRoom(null,{});r.join('u','Cap',true,'captain');const run=c=>r.run(c);
const settle=n=>{for(let i=0;i<n;i++){run('for(const m of crew.values())m.inputAt=Date.now()');r.tick(1/60);}};

// ℵ29+: "Blocks can be placed or destroyed in 0.2 seconds, and other objects in 1 second. Expanding or shrinking a ship takes 1 second."
for(const t of ['block','wedge','walkway','ladder','net','paint','sign'])assert.equal(era.buildSeconds(t),.2,t);
for(const t of ['door','hatch','fab_engineering','turret','thruster','recycler','storage'])assert.equal(era.buildSeconds(t),1,t);
assert.equal(era.buildSeconds('embiggener'),1);assert.equal(era.buildSeconds('shrinker'),1);
run("bindCrew('u');piloting=false;player.setTransform(V(0.5,1.87),0);giveItem('block',1);storeCrew();");
const ship=JSON.parse(run('JSON.stringify(ship.getPosition())'));
r.command('u',{action:'select',slot:JSON.parse(run("(bindCrew('u'),slots.indexOf('block'))"))});settle(2);
r.command('u',{action:'edit',aim:{x:ship.x+3,y:ship.y+2},local:{x:3,y:2}});settle(6);assert.ok(!run('blocks.has(key(3,2))'),'not yet at 0.1 s');settle(10);assert.ok(run('blocks.has(key(3,2))'),'a block goes up in 0.2 s');
// …and comes down in 0.2 s with the wrench.
r.command('u',{action:'select',slot:0});settle(2);r.command('u',{action:'remove',aim:{x:ship.x+3,y:ship.y+2},local:{x:3,y:2}});settle(6);assert.ok(run('blocks.has(key(3,2))'),'dismantling takes time');settle(10);assert.ok(!run('blocks.has(key(3,2))'),'a block comes down in 0.2 s');

// ℵ30: "Added a limit of 32 signs per ship."
assert.equal(era.SIGN_LIMIT,32);run("bindCrew('u');for(let i=0;i<32;i++)terrain.set('s'+i,{type:'sign',x:-50-i,y:-50,rotation:0,text:''});storeCrew();");
assert.equal(run("(bindCrew('u'),validity({x:-2,y:2},'sign'))"),'A ship can have at most 32 signs.');run("for(let i=0;i<32;i++)terrain.delete('s'+i)");

// ℵ31: colored panels — "The color can be selected with R, or copied from another colored panel."
r.command('u',{action:'paint',brush:true,color:'#123456'});run("bindCrew('u');addTerrain('paint',-3,2);storeCrew();");assert.equal(run("paintCells.get(key(-3,2)).color"),'#123456','R picks the colour of new panels');
run("bindCrew('u');paintBrush='#9e9e9e';paintCells.get(key(-3,2)).color='#abcdef';giveItem('paint',1);selectSlot(slots.indexOf('paint'));beginBuild({x:-3,y:2},'paint');addTerrain('paint',-4,2);storeCrew();");
assert.equal(run("paintCells.get(key(-4,2)).color"),'#abcdef','clicking a panel copies its colour');

// ℵ16: "Added a minimum ship size (4x4 ship blocks)"; the save codec takes it.
assert.deepEqual([era.SHIP_LIMITS.minW,era.SHIP_LIMITS.minH],[4,4]);
{const s=JSON.parse(JSON.stringify(r.state()));s.bounds={l:-2,r:2,t:-2,b:2};s.blocks=[];s.terrain=[];s.items=[];s.boxes=[];s.machines=[];s.mounts=[];s.helm={x:0,y:1};assert.doesNotThrow(()=>codec.encode(s));}

// ℵ28: thrust "significantly reduced while a ship is critical" (a 50% acceleration penalty, per ℵ31+).
assert.equal(era.CRITICAL.thrustFactor,.5);
// ℵ26: objects hit 33% of the time, 10% of destroyed objects deleted; starters never destroyed.
assert.equal(era.CRITICAL.objectHitChance,.33);assert.equal(era.CRITICAL.deleteChance,.1);

// ℵ25: drop boxes — 300 HP, 5 s before they can be damaged, 1 HP every 2 s (10 minutes), never by bots.
{const z=createRoom(null,{});z.join('z','Z',true,'captain');const zr=c=>z.run(c);zr("snapshotZone();zone='finch';setupZone(true);worldLoot.splice(0);botsPaused=true;globalThis.lb=addWorldLoot('iron',V(ship.getPosition().x,ship.getPosition().y-60),16)");
 assert.equal(zr('lb.hp'),300);zr('damageLootBox(lb,100)');assert.equal(zr('lb.hp'),300,'not in the first 5 s');
 zr('tickLootBoxes(6)');assert.equal(zr('lb.hp'),297,'1 HP per 2 s');zr('damageLootBox(lb,100)');assert.equal(zr('lb.hp'),197,'player rounds damage it after 5 s');
 zr('tickLootBoxes(400)');assert.equal(zr('worldLoot.includes(lb)'),false,'gone when its HP runs out');
 zr('globalThis.lb2=addWorldLoot("iron",V(0,0),16);tickLootBoxes(599)');assert.ok(zr('worldLoot.includes(lb2)'));zr('tickLootBoxes(1.1)');assert.ok(!zr('worldLoot.includes(lb2)'),'despawns after 10 minutes');
 // ℵ19/ℵ28: rare items — blue bots, and red bots at a third of their rate.
 assert.ok(Math.abs(era.BOT_RARE.red*3-era.BOT_RARE.blue)<1e-12);zr('Math.random=()=>0;damageBot(1e9,"red",botsOf("red")[0].index)');assert.ok(zr('worldLoot.some(i=>["turret","turret_burst","turret_auto"].includes(i.type))'),'a rare RC/burst/auto turret');
 z.dispose();}

// ℵ27++ combat rating, ℵ30 60% fire-rate penalty in Finch for ships over 2500.
assert.equal(era.combatRating(2,4,{l:-10,r:10,t:-5,b:5}),2*400+4*100+(21+11)*20);
run("bindCrew('u');globalThis.b0=bounds;bounds={l:-30,r:30,t:-20,b:20};zone='finch2';");const slow=run('turretReload(mounts.find(m=>m.type==="turret"))'),k=run('fireRateFactor()');run("zone='sparrow';");const fast=run('turretReload(mounts.find(m=>m.type==="turret"))');run("bounds=b0;zone='freeport';");
assert.equal(k,1.6);assert.ok(Math.abs(slow-fast*1.6)<1e-9,'turrets 60% slower in Finch II');

// ℵ16 derelict timer; ℵ33 15-minute missions; ℵ25 recycler 80%; ℵ21 two turrets per controller; ℵ6 16 rounds in every turret.
assert.deepEqual(era.DERELICT_SECONDS,{safe:30,other:300});assert.equal(era.MISSIONS.durationSeconds,900);assert.equal(era.RECYCLE_RETURN,.8);
assert.equal(era.TURRET_CONTROLLER.turrets,2);for(const t of Object.values(era.TURRETS))assert.equal(t.capacity,16);
// ℵ17: new ships spawn in Finch I or II.
assert.deepEqual(era.SPAWN_ZONES,['finch','finch2']);
// Mission zones fit several of the biggest (80×80) ships at once.
{const G=require('../dist/zone-generator.js'),ship=2*era.SHIP_CLEARANCE[0]+1;/* cells a max-size ship needs */
 const p=G.generate(3,era.ZONES.pits.gen),H=p.pit.hall;assert.ok(H.y1-H.y0+1>=3*ship&&H.x1-H.x0+1>=10*ship,'The Pits\' hall fits many max-size ships');
 for(let y=p.pit.holes.top;y<=p.pit.holes.bottom;y++){let c=0;for(let x=0;x<p.width;x++)c+=p.centers[y*p.width+x];assert.ok(c>=3,'a max-size ship fits down every hole, row '+y);}
 const c=G.generate(3,era.ZONES.canary.gen);assert.ok(era.ZONES.canary.gen.ring>=3*ship,'Canary\'s ring is three max-size ships wide');assert.ok(c.width%2===1,'odd size, so the grid stays centred');}
r.dispose();console.log('PASS: v78 — build/dismantle times (ℵ29+), 32 signs (ℵ30), panel colours by R or copy (ℵ31), 4×4 minimum (ℵ16), critical rules (ℵ26/ℵ28), drop boxes (ℵ25), rare drops (ℵ19/ℵ28), combat rating penalty (ℵ27++/ℵ30), derelict timer, missions, recycler, turret controllers, spawn zones; mission zones fit several max-size ships.');process.exit(0);
