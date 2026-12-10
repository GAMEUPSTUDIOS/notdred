'use strict';
// v81/v82: ladders. Touch one and press W or S to take hold; then you are locked to its centre — A / D do nothing —
// and climb with W / S. Space is the only way off (carried the way you hold A or D). Walking, falling or jumping into
// a ladder does nothing by itself.
const assert=require('node:assert/strict'),path=require('node:path');process.chdir(path.resolve(__dirname,'..'));
const {createRoom}=require('../server/room.cjs');
const r=createRoom(null,{});r.join('u','C',true,'captain');const run=c=>r.run(c);
run("for(let y=-3;y<=2;y++)if(!terrainAt({x:-1,y}))addTerrain('ladder',-1,y,0);bindCrew('u');piloting=false;player.setTransform(V(1,1.87),0);storeCrew();");
const tick=(keys,n)=>{for(let i=0;i<n;i++){r.command('u',{action:'input',keys,aim:{x:0,y:0}});r.tick(1/60);}};
const st=()=>JSON.parse(run("(bindCrew('u'),JSON.stringify({x:player.getPosition().x,y:player.getPosition().y,climbing}))"));
tick({},20);tick({a:true},40);assert.ok(st().x<-1.3&&!st().climbing,'walking into a ladder does not take hold of it');
run("bindCrew('u');player.setTransform(V(-1,-1),0);player.setLinearVelocity(V(2,0));climbing=false;storeCrew();");tick({d:true},20);assert.ok(!st().climbing&&st().x>-0.5,'falling into a ladder does not take hold of it');
run("bindCrew('u');player.setTransform(V(-1,1.87),0);player.setLinearVelocity(V(0,0));storeCrew();");tick({},10);tick({w:true},60);let s=st();assert.ok(s.climbing&&s.y<0,'W takes hold and climbs');
for(const k of ['d','a']){tick({[k]:true},40);s=st();assert.equal(s.x,-1,k.toUpperCase()+' does nothing on a ladder');assert.ok(s.climbing);}
tick({w:true,d:true},200);s=st();assert.equal(s.x,-1,'not even at the top');assert.ok(s.climbing,'still holding on at the top');
tick({s:true},300);assert.ok(st().y>1.8,'down to the floor');tick({d:true},40);s=st();assert.ok(s.climbing&&s.x===-1,'at the foot too: A / D do nothing');
tick({' ':true,d:true},3);tick({d:true},30);s=st();assert.ok(!s.climbing&&s.x>0,'Space lets go, to the side held');
run("bindCrew('u');player.setTransform(V(-1,1.87),0);player.setLinearVelocity(V(0,0));storeCrew();");tick({},10);tick({s:true},5);assert.ok(st().climbing,'S takes hold too');
r.dispose();console.log('PASS: v82 — ladders: W/S to take hold, locked (no A/D), Space to leave; walking or falling into one does nothing.');process.exit(0);
