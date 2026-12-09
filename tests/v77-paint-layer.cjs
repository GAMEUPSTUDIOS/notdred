'use strict';
// v77: paint is the ship's background layer — a flat colour behind everything, not a solid tile. Crew walk through
// painted cells, a ladder (or anything else) can stand on one, and dismantling takes the piece on top first, then the paint.
const assert=require('node:assert/strict'),path=require('node:path');process.chdir(path.resolve(__dirname,'..'));
const {createRoom}=require('../server/room.cjs');const codec=require('../dist/modules/save-codec.js');
const saved={schema:27,name:'Paint',bounds:{l:-6,r:6,t:-4,b:3},helm:{x:4,y:2},zone:'freeport',position:{x:0,y:0},blocks:[],stacks:[{type:'wrench',count:1},{type:'paint',count:3},{type:'ladder',count:2},null,null]};
const r=createRoom(saved);r.join('u','Painter',true,'captain');
r.run("bindCrew('u');player.setTransform(V(0.5,2.4),0);storeCrew();");
const ship=r.run('(()=>{const p=ship.getPosition();return {x:p.x,y:p.y};})()');
const settle=n=>{for(let i=0;i<n;i++){r.run('for(const m of crew.values())m.inputAt=Date.now()');r.tick(1/60);}};
const at=(x,y)=>({aim:{x:ship.x+x,y:ship.y+y},local:{x,y}});   // tiles are centred on whole numbers
const fixtures=()=>r.run('(()=>{let n=0;for(let f=interior.getFixtureList();f;f=f.getNext())n++;return n;})()');
// A ladder first, then paint the same cell behind it.
r.command('u',{action:'select',slot:2});settle(3);r.command('u',{action:'edit',...at(-2,1)});settle(200);
assert.equal(r.run('terrainAt({x:-2,y:1})?.type'),'ladder','the ladder went up');
const before=fixtures();
r.command('u',{action:'select',slot:1});settle(3);r.command('u',{action:'edit',...at(-2,1)});settle(200);
assert.ok(r.run('paintCells.has(key(-2,1))'),'paint goes behind the ladder');assert.equal(r.run('terrainAt({x:-2,y:1})?.type'),'ladder','the ladder stays');
r.command('u',{action:'edit',...at(1,2)});settle(200);
assert.ok(r.run('paintCells.has(key(1,2))'),'paint on an open floor cell');
assert.equal(fixtures(),before,'paint adds no physics: nothing collides with it');
assert.equal(r.run("validity({x:1,y:2},'paint')"),'This cell is already painted.');
// Crew walk straight through a painted cell (it used to be a solid block).
r.run("bindCrew('u');player.setTransform(V(-0.5,1.87),0);storeCrew();");for(let i=0;i<40;i++){r.run("bindCrew('u');player.setLinearVelocity(V(5,player.getLinearVelocity().y));storeCrew();");settle(1);}
assert.ok(r.run("(()=>{bindCrew('u');return player.getPosition().x;})()")>1.6,'walked through the painted cell');
// The captain recolours it; it is saved, restored and shown to other ships.
r.command('u',{action:'paint',cell:{x:1,y:2},color:'#3366cc'});
assert.equal(r.run('paintCells.get(key(1,2)).color'),'#3366cc');
const L=JSON.parse(JSON.stringify(r.run('exteriorLayout()')));assert.deepEqual(L.terrain[0],['paint',-2,1,0,{color:'#9e9e9e'}],'paint is listed first, so it is drawn behind');
assert.ok(L.terrain.some(t=>t[0]==='paint'&&t[4].color==='#3366cc'));
const sv=codec.decode(codec.encode(JSON.parse(JSON.stringify(r.state()))));const r2=createRoom(sv,{});r2.join('c','Cap',true,'captain');
assert.equal(r2.run('paintCells.get(key(1,2)).color'),'#3366cc','saved and restored');assert.ok(r2.run('paintCells.has(key(-2,1))')&&r2.run("terrainAt({x:-2,y:1})?.type")==='ladder','ladder and paint share the cell after a reload');
assert.equal(r2.run('terrainAt({x:1,y:2})'),undefined,'restored paint is still not a tile');
// Shrinking the ship across a painted column is refused, as it was when paint was a tile.
assert.equal(r.run("(()=>{bindCrew('u');player.setTransform(V(-4.5,1.87),0);inventory.shrinker=1;buildRotation=0;const w=bounds.r-bounds.l,said=[],t0=toast;toast=m=>said.push(m);resizeCut({x:1,y:2},false);toast=t0;inventory.shrinker=0;storeCrew();return bounds.r-bounds.l===w&&paintCells.has(key(1,2))&&said[0];})()"),'Clear this cut before resizing.','the painted strip must be cleared first');
// Dismantling: the ladder first, then the paint behind it, each refunded.
r.run("bindCrew('u');player.setTransform(V(0.5,2.4),0);storeCrew();");
r.command('u',{action:'select',slot:0});settle(3);
const count=t=>r.run(`(()=>{bindCrew('u');return inventory.${t}||0;})()`);const p0=count('paint'),l0=count('ladder');
r.run("bindCrew('u');removeAt({x:-2,y:1});storeCrew();");
assert.equal(r.run('terrainAt({x:-2,y:1})'),undefined);assert.ok(r.run('paintCells.has(key(-2,1))'),'the ladder comes off first');
r.run("bindCrew('u');removeAt({x:-2,y:1});storeCrew();");
assert.ok(!r.run('paintCells.has(key(-2,1))'),'then the paint');
assert.equal(count('ladder'),l0+1);assert.equal(count('paint'),p0+1);
console.log('PASS: v77 — paint is a flat background layer: not solid, behind other pieces, saved, shown to other ships, dismantled last.');process.exit(0);
