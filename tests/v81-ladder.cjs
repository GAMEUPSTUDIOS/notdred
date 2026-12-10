'use strict';
// v81: on a ladder you are locked to its centre. W / S climb; A / D do nothing (they used to step you off at the top);
// Space jumps off, the way you hold. You take hold of a ladder you fall or jump into, so you never slide sideways or
// drop past one in mid-air; on the floor you walk past a ladder's foot, and walk away from it after climbing down.
const assert=require('node:assert/strict'),path=require('node:path');process.chdir(path.resolve(__dirname,'..'));
const {createRoom}=require('../server/room.cjs');
const r=createRoom(null,{});r.join('u','C',true,'captain');const run=c=>r.run(c);
run("for(let y=-3;y<=2;y++)if(!terrainAt({x:-1,y}))addTerrain('ladder',-1,y,0);bindCrew('u');piloting=false;player.setTransform(V(1,1.87),0);storeCrew();");
const tick=(keys,n)=>{for(let i=0;i<n;i++){r.command('u',{action:'input',keys,aim:{x:0,y:0}});r.tick(1/60);}};
const st=()=>JSON.parse(run("(bindCrew('u'),JSON.stringify({x:player.getPosition().x,y:player.getPosition().y,climbing}))"));
tick({},20);tick({a:true},40);assert.ok(st().x<-1.3&&!st().climbing,'walks along the floor past the ladder foot');
run("bindCrew('u');player.setTransform(V(-1,1.87),0);storeCrew();");tick({},10);tick({w:true},60);let s=st();assert.ok(s.climbing&&s.y<0,'climbs');
for(const k of ['d','a']){tick({[k]:true},40);s=st();assert.equal(s.x,-1,k.toUpperCase()+' does nothing on a ladder');assert.ok(s.climbing);}
tick({w:true,d:true},200);s=st();assert.equal(s.x,-1,'not even at the top');assert.ok(s.climbing,'still holding on at the top');
tick({s:true},300);assert.ok(st().y>1.8,'down to the floor');tick({d:true},40);assert.ok(st().x>0&&!st().climbing,'walks away from the foot');
run("bindCrew('u');player.setTransform(V(-1,-1),0);player.setLinearVelocity(V(2,0));climbing=false;storeCrew();");tick({d:true},20);s=st();assert.ok(s.climbing&&s.x===-1,'catches a ladder in mid-air instead of sliding or falling past it');
// S at the bottom end of a ladder with nothing under you lets go.
{const r2=createRoom(null,{});r2.join('v','V',true,'captain');r2.run("for(let y=-3;y<=-1;y++)addTerrain('ladder',0,y,0);bindCrew('v');piloting=false;player.setTransform(V(0,-2),0);climbing=true;ladderX=0;player.setGravityScale(0);storeCrew();");
 for(let i=0;i<120;i++){r2.command('v',{action:'input',keys:{s:true},aim:{x:0,y:0}});r2.tick(1/60);}const q=JSON.parse(r2.run("(bindCrew('v'),JSON.stringify({y:player.getPosition().y,climbing}))"));assert.ok(!q.climbing&&q.y>1,'drops off the bottom end: '+JSON.stringify(q));r2.dispose();}
tick({' ':true,d:true},3);tick({d:true},30);s=st();assert.ok(!s.climbing&&s.x>0,'Space jumps off, to the side held');
r.dispose();console.log('PASS: v81 — locked to a ladder: no A/D, Space jumps off, caught in mid-air, walk past or away on the floor.');process.exit(0);
