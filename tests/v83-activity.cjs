'use strict';
// v83: the server's terminal shows who connects and leaves, and what each player does aboard — builds, dismantles,
// crafts, clicks, items carried in and out, the helm, zones, chat.
const assert=require('node:assert/strict'),{spawn}=require('node:child_process'),fs=require('node:fs'),os=require('node:os'),path=require('node:path');process.chdir(path.resolve(__dirname,'..'));
const {createRoom}=require('../server/room.cjs'),WebSocket=require('ws');
// ---- In a ship: each action becomes one line of activity, credited to its player.
{const r=createRoom(null,{});r.join('u','Alice',true,'captain');const run=c=>r.run(c);
 run("bindCrew('u');piloting=false;player.setActive(true);player.setTransform(V(0.5,1.87),0);giveItem('block',2);storeCrew();");r.drainActivity();
 const ship=JSON.parse(run('JSON.stringify(ship.getPosition())')),settle=n=>{for(let i=0;i<n;i++){run('for(const m of crew.values())m.inputAt=Date.now()');r.tick(1/60);}};
 r.command('u',{action:'select',slot:JSON.parse(run("(bindCrew('u'),slots.indexOf('block'))"))});r.command('u',{action:'edit',aim:{x:ship.x+3,y:ship.y+2},local:{x:3,y:2}});settle(20);
 r.command('u',{action:'select',slot:0});r.command('u',{action:'remove',aim:{x:ship.x+3,y:ship.y+2},local:{x:3,y:2}});settle(20);
 run("bindCrew('u');globalThis.F=terrainOfType('fabricator')[0];F.materials={iron:20};activeFab=F;storeCrew();");run("bindCrew('u');craft('block',3);storeCrew();");r.command('u',{action:'select',slot:JSON.parse(run("(bindCrew('u'),slots.indexOf('block'))"))});r.command('u',{action:'drop'});
 const lines=r.drainActivity().map(a=>a.id+': '+a.text);
 for(const re of [/^u: selected slot \d \(Block\)$/,/^u: clicked \(3,2\) holding Block$/,/^u: built Block at \(3,2\)$/,/^u: right-clicked \(3,2\)$/,/^u: dismantled Block at \(3,2\); ?|^u: dismantled Block at \(3,2\)$/,/dropped an item; carried −\d+ Block/,/^u: queued 3× Block at the /])assert.ok(lines.some(l=>re.test(l)),re+' in:\n'+lines.join('\n'));
 assert.equal(r.drainActivity().length,0,'drained');r.dispose();}
// ---- Real server: the terminal.
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'fp-v83-')),PORT=37000+Math.floor(Math.random()*900);const out=[];
const srv=spawn(process.execPath,['server/server.cjs','--port',String(PORT)],{cwd:process.cwd(),env:{...process.env,NEW_SHIP_ZONE:'freeport',DATA_DIR:dir,QUIET_LOG:''}});srv.stdout.on('data',d=>out.push(String(d)));srv.stderr.on('data',d=>out.push(String(d)));
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
(async()=>{let ok=false;try{for(let i=0;i<60&&!/listening/.test(out.join(''));i++)await sleep(100);
 const ws=new WebSocket(`ws://127.0.0.1:${PORT}/play`,{headers:{origin:`http://127.0.0.1:${PORT}`}});let snap=null,seq=0;
 ws.on('message',raw=>{const m=JSON.parse(raw);if(m.type==='hello')ws.send(JSON.stringify({type:'hello',protocol:1,name:'Alice'}));if(m.type==='welcome')ws.send(JSON.stringify({type:'create',name:'Logger'}));if(m.type==='snapshot')snap=m.state;});
 for(let i=0;i<80&&!snap;i++)await sleep(50);const act=o=>ws.send(JSON.stringify({type:'action',seq:++seq,aim:{x:0,y:0},...o}));
 act({action:'interact'});await sleep(300);act({action:'select',slot:0});await sleep(300);ws.send(JSON.stringify({type:'chat',text:'hello there'}));await sleep(400);ws.close();await sleep(900);
 const t=out.join('');for(const re of [/\d{4}-\d\d-\d\d \d\d:\d\d:\d\d Alice #\S+ connected/,/Alice #\S+ joined the ship\. \{Logger · Freeport I\}/,/Alice #\S+ selected slot 1/,/Alice #\S+: hello there \{Logger · Freeport I\}/,/Alice #\S+ disconnected \(was on Logger\)/,/Alice #\S+ left the ship\./])assert.match(t,re);
 ok=true;console.log('PASS: v83 — the server terminal logs connects, joins, leaves, chat and every player action (built, dismantled, queued, carried, clicked).');
}catch(e){console.error(e);console.error(out.join('').slice(-2000));}finally{srv.kill('SIGTERM');await sleep(300);fs.rmSync(dir,{recursive:true,force:true});process.exit(ok?0:1);}})();
