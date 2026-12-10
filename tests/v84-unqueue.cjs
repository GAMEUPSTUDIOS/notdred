'use strict';
// v84: clicking a tile in a fabricator's queue takes one of that item off (the last of that run). If the run is only
// the item being made, that job stops and its materials go back into the fabricator's bins.
const assert=require('node:assert/strict'),path=require('node:path');process.chdir(path.resolve(__dirname,'..'));
const {createRoom}=require('../server/room.cjs');
const r=createRoom(null,{});r.join('u','C',true,'captain');const run=c=>r.run(c);
run("bindCrew('u');globalThis.F=terrainOfType('fabricator')[0];piloting=false;player.setActive(true);player.setTransform(V(F.body.getPosition().x,F.body.getPosition().y+.8),0);F.materials={iron:30};F.queue=[];F.job=null;activeFab=F;craft('block',3);craft('ladder',2);craft('block',1);storeCrew();");
const q=()=>JSON.parse(run('JSON.stringify({job:F.job&&F.job.type,queue:F.queue,iron:F.materials.iron})'));
for(let i=0;i<3;i++)r.tick(1/60);let s=q();assert.equal(s.job,'block');assert.deepEqual(s.queue,['block','block','ladder','ladder','block']);
const fab=run('F.id');
r.command('u',{action:'unqueue',group:1,fab});s=q();assert.deepEqual(s.queue,['block','block','ladder','block'],'one ladder off');
r.command('u',{action:'unqueue',group:0,fab});s=q();assert.deepEqual(s.queue,['block','ladder','block'],'one block off the first run (the queued ones go first)');
r.command('u',{action:'unqueue',group:0,fab});s=q();assert.deepEqual(s.queue,['ladder','block']);assert.equal(s.job,'block','the job keeps going');
const iron=s.iron;r.command('u',{action:'unqueue',group:0,fab});s=q();assert.equal(s.job,null,'the job alone: it stops');assert.equal(s.iron,iron+run("recipeNeeds('block').iron||0"),'its materials go back into the bins');
r.command('u',{action:'unqueue',group:9,fab});assert.deepEqual(q().queue,['ladder','block'],'a tile that is not there changes nothing');
r.dispose();console.log('PASS: v84 — click a queue tile to take one of that item off; the job alone is cancelled and refunded to the bins.');process.exit(0);
