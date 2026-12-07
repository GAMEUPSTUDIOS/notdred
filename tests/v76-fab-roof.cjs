'use strict';
// v76: a fabricator (2×3) fits a space exactly three tiles tall — on blocks right under the roof, as on the floor.
// It used to be refused there: it is set .01 above what it stands on, so its top poked .01 into the roof.
const assert=require('node:assert/strict'),path=require('node:path');process.chdir(path.resolve(__dirname,'..'));
const {createRoom}=require('../server/room.cjs');
const saved={schema:27,name:'Roof',bounds:{l:-6,r:6,t:-4,b:3},helm:{x:4,y:2},zone:'freeport',position:{x:0,y:0},blocks:[-3,-2,-1,0,1].map(x=>({x,y:0})),stacks:[{type:'wrench',count:1},{type:'fabricator',count:1},null,null,null]};
const r=createRoom(saved);r.join('u','Builder',true,'captain');
r.run("bindCrew('u');player.setTransform(V(0.9,-1.1),0);storeCrew();");
const ship=r.run('(()=>{const p=ship.getPosition();return {x:p.x,y:p.y};})()');
r.command('u',{action:'select',slot:1});
for(let i=0;i<3;i++){r.run('for(const m of crew.values())m.inputAt=Date.now()');r.tick(1/60);}
r.command('u',{action:'edit',aim:{x:ship.x-1.5,y:ship.y-2},local:{x:-1.5,y:-2}});
for(let i=0;i<300;i++){r.run('for(const m of crew.values())m.inputAt=Date.now()');r.tick(1/60);}
const fabs=r.state().machines.filter(m=>m.type==='fabricator').map(m=>[+m.x.toFixed(2),+m.y.toFixed(2)]);
assert.equal(fabs.length,1,'the fabricator was placed on the blocks under the roof');
assert.deepEqual(fabs[0],[-1.5,-2.01],'standing on the blocks, filling the three rows up to the roof');
console.log('PASS: v76 — a fabricator fits a 2×3 space on blocks right under the roof.');process.exit(0);
