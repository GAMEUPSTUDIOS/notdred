#include "api.h"
#include "rules.h"
#include "ship.h"
#include "zonegen.h"
#include "jsmath.h"
#include "zone.h"
#include "bus.h"
#include <cstring>
#include <memory>
namespace nd {
#ifdef ND_NO_EXCEPTIONS
}
#include <cstdio>
#include <cstdlib>
namespace nd {
void fail(const std::string& why){std::fprintf(stderr,"core error: %s\n",why.c_str());std::fflush(stderr);std::abort();}
#endif
static Bounds boundsOf(const J& b){Bounds o;if(b.is_object()){o.l=val(b,"l",o.l);o.r=val(b,"r",o.r);o.t=val(b,"t",o.t);o.b=val(b,"b",o.b);}return o;}
// Safe readers for request fields (a wrong type must not abort the WebAssembly build).
static double num(const J& q,const char* k,double d){auto it=q.find(k);return it!=q.end()&&it->is_number()?it->get<double>():d;}
static bool flag(const J& q,const char* k){auto it=q.find(k);return it!=q.end()&&it->is_boolean()&&it->get<bool>();}
static J field(const J& q,const char* k,J d=J()){auto it=q.find(k);return it!=q.end()?*it:d;}
static std::string str(const J& v){if(v.is_string())return v.get<std::string>();if(v.is_null())return "";return v.dump();}
// Rules exposed one by one, so tests can compare each with its JavaScript original.
static J rule(const std::string& fn,const J& a){
 auto s=[&](size_t i){return i<a.size()?str(a[i]):std::string();};
 if(fn=="zoneHalf"){Half h=zoneHalf(s(0));return {{"w",h.w},{"h",h.h}};}
 if(fn=="isCombatZone")return isCombatZone(s(0));
 if(fn=="zoneDef")return zoneDef(s(0));
 if(fn=="shipMaxHP")return shipMaxHP(boundsOf(a.at(0)));
 if(fn=="shipSize")return shipSize(boundsOf(a.at(0)));
 if(fn=="shipExpansions")return shipExpansions(boundsOf(a.at(0)));
 if(fn=="pvpMultiplier")return pvpMultiplierFor(a.at(0).get<double>(),s(1));
 if(fn=="turretReload"){const J& m=a.at(0);return turretReload(val(m,"starterRC",false),str(val(m,"kind",J())),str(val(m,"ammoType",J())));}
 if(fn=="turretCapacity"){const J& m=a.at(0);return turretCapacity(val(m,"starterRC",false),str(val(m,"kind",J())));}
 if(fn=="itemMaxHp")return itemMaxHp(s(0));
 if(fn=="isAmmo")return isAmmo(s(0));
 if(fn=="recipeNeeds")return recipeNeeds(s(0));
 if(fn=="cleanShipName")return cleanShipName(s(0));
 if(fn=="jsNum")return jsNum(a.at(0).get<double>());
 if(fn=="jsFixed")return jsFixed(a.at(0).get<double>(),(int)a.at(1).get<double>());
 fail("unknown rule "+fn);return J();}
static std::unordered_map<int,std::unique_ptr<Ship>> ships;static int nextShip=1;
static Ship& shipOf(const J& q){int id=(int)num(q,"ship",0);auto it=ships.find(id);if(it==ships.end())fail("no such ship");return *it->second;}
static J shipOp(const std::string& op,const J& q){
 if(op=="ship.new"){int id=nextShip++;ships[id]=std::make_unique<Ship>(field(q,"saved",J::object()));return {{"ship",id}};}
 if(op=="ship.dispose"){ships.erase((int)num(q,"ship",0));return {{"ok",true}};}
 Ship& s=shipOf(q);
 if(op=="ship.join"){Crew& c=s.newCrew(str(field(q,"uid")),str(field(q,"name")));c.admin=flag(q,"admin");s.setRank(c.id,str(field(q,"rank",J("guest"))));s.spawnKit(c);return {{"ok",true}};}
 if(op=="ship.command"){s.command(str(field(q,"uid")),field(q,"msg",J::object()));return {{"ok",true}};}
 // combat and travel entry points the zone (stage 7b) will call, for the tests until then
 if(op=="ship.call"){const std::string fn=str(field(q,"fn"));const J a=field(q,"args",J::array());auto arg=[&](size_t i){return i<a.size()?a[i]:J();};auto n=[&](size_t i){return arg(i).is_number()?arg(i).get<double>():0.0;};
  auto pt=[&](size_t i){const J& v=arg(i);return V2(val(v,"x",0.0),val(v,"y",0.0));};
  if(q.contains("dice")&&q["dice"].is_array()){s.dice.clear();s.diceAt=0;for(auto& d:q["dice"])if(d.is_number())s.dice.push_back(d.get<double>());}
  if(fn=="damageShip"){V2 d=pt(2),ex;const bool hasDir=arg(2).is_object();const bool through=s.damageShip(n(0),pt(1),hasDir?&d:nullptr,&ex);return {{"result",through?J({{"exit",{{"x",ex.x},{"y",ex.y}}}}):J()}};}
  if(fn=="pierceShip")return {{"result",s.pierceShip(n(0),pt(1),pt(2))}};
  if(fn=="hullEntryHit"){s.hullEntryHit(pt(0));return {{"result",nullptr}};}
  if(fn=="shrinkFromDamage")return {{"result",s.shrinkFromDamage(str(arg(0)))}};
  if(fn=="critCargoHit"){s.critCargoHit(pt(0));return {{"result",nullptr}};}
  if(fn=="returnToFreeport")return {{"result",s.returnToFreeport(str(arg(0)))}};
  if(fn=="spawnInFreeport")return {{"result",s.spawnInFreeport()}};
  if(fn=="placeShip"){s.shipPos=pt(0);s.shipVel={0,0};s.zonePlaced=true;return {{"result",nullptr}};}
  if(fn=="dice")return {{"result",nullptr}};
  if(fn=="ammoType"){for(auto& m:s.mounts)if(m.type=="turret")m.ammoType=str(arg(0));return {{"result",nullptr}};}   // just set the dice (for the next tick)
  if(fn=="set"){const std::string k=str(arg(0));if(k=="shipHP")s.shipHP=n(1);else if(k=="criticalFor")s.criticalFor=n(1);else if(k=="lastShieldHit")s.lastShieldHit=n(1);else fail("unknown field "+k);return {{"result",nullptr}};}
  fail("unknown ship call "+fn);}
 if(op=="ship.combat")return {{"shipHP",s.shipHP},{"maxHP",s.maxHP()},{"criticalFor",s.criticalFor},{"score",s.shipScore},{"boosterLeft",s.boosterLeft},{"boosterTotal",s.boosterTotal},{"lastShieldHit",s.lastShieldHit},{"zone",s.zone},{"name",s.shipName},{"used",s.diceAt}};
 if(op=="ship.exterior"){J o=s.exterior(true);J d=J::object();if(s.docked.on){d["side"]=s.docked.side;d["at"]=s.docked.at;if(s.docked.range){d["lo"]=s.docked.lo;d["hi"]=s.docked.hi;}}o["dock"]=d;o["undockCooldown"]=s.undockCooldown;return o;}
 if(op=="ship.state"){J st=s.state();J hands=J::object();for(auto& [id,c]:s.crew){J h=J::array();for(int i=0;i<5;i++)h.push_back(c.slots[i].empty()?J():J({{"type",c.slots[i]},{"count",c.counts[i]}}));hands[id]={{"stacks",h},{"selected",c.selected},{"tool",c.tool},{"notices",c.notices},{"piloting",c.piloting},{"buildRotation",c.buildRotation},{"manning",c.manning},{"activeFab",c.activeFab}};}st["crew"]=hands;return st;}
 // Internal rules one at a time, for the differential tests.
 if(op=="ship.query"){const std::string fn=str(field(q,"fn"));const J a=field(q,"args",J::array());auto n=[&](size_t i){return i<a.size()&&a[i].is_number()?a[i].get<double>():0.0;};auto t=[&](size_t i){return i<a.size()?str(a[i]):std::string();};
  if(fn=="mountHit"){const Mount* m=s.mountHit({n(0),n(1)});if(!m)return {{"result",nullptr}};return {{"result",{{"side",m->side},{"at",m->at},{"type",m->type}}}};}
  if(fn=="mountAt"){Mount m;if(!s.mountAt({n(0),n(1)},t(2),m))return {{"result",nullptr}};J o={{"type",m.type},{"starterRC",m.starterRC}};if(!m.kind.empty())o["kind"]=m.kind;o["side"]=m.side;o["at"]=m.at;o["active"]=false;return {{"result",o}};}
  if(fn=="mountValidAt"){Mount m;if(!s.mountAt({n(0),n(1)},t(2),m))return {{"result",false}};return {{"result",s.mountValid(m)}};}
  if(fn=="mountPoint"){if((size_t)n(0)>=s.mounts.size())return {{"result",nullptr}};V2 p=s.mountPoint(s.mounts[(size_t)n(0)]);return {{"result",{{"x",p.x},{"y",p.y}}}};}
  if(fn=="machineSpace"){Crew* c=s.crew.size()?&s.crew.begin()->second:nullptr;return {{"result",s.machineSpace(t(0),{n(1),n(2)},c)}};}
  if(fn=="fabFits")return {{"result",s.fabFits((int)n(0),(int)n(1),!(a.size()>2&&a[2].is_boolean()&&!a[2].get<bool>()),a.size()>3?t(3):std::string("fabricator"))}};
  if(fn=="machineOnTop"){const Tile* m=s.machineOnTop((int)n(0),(int)n(1));return {{"result",m?J(m->type):J()}};}
  if(fn=="supportsMachine")return {{"result",s.supportsMachine((int)n(0),(int)n(1))}};
  if(fn=="terrainAt"){const Tile* m=s.terrainAt((int)n(0),(int)n(1));return {{"result",m?J(m->type):J()}};}
  if(fn=="boxSpace"){Crew* c=s.crew.size()?&s.crew.begin()->second:nullptr;return {{"result",s.boxSpace({n(0),n(1)},n(2),nullptr,false,c)}};}
  if(fn=="safeCell"){V2 p=s.safeCell({n(0),n(1)},a.size()>2&&a[2].is_boolean()&&a[2].get<bool>());return {{"result",{{"x",p.x},{"y",p.y}}}};}
  fail("unknown query "+fn);}
 if(op=="ship.boxInsert"){size_t k=(size_t)num(q,"box",0);if(k>=s.boxes.size())fail("no such box");return {{"inserted",s.boxInsert(*s.boxes[k],str(field(q,"type")),(int)num(q,"n",0))}};}
 if(op=="ship.leave"){s.removeCrew(str(field(q,"uid")));return {{"ok",true}};}
 if(op=="ship.input"){Crew* c=s.crew.get(str(field(q,"uid")));if(c){c->keys=Keys::from(field(q,"keys",J::object()));c->inputAge=0;}return {{"ok",c!=nullptr}};}
 if(op=="ship.place"){Crew* c=s.crew.get(str(field(q,"uid")));if(!c)fail("no such crew member");c->body->SetTransform(b2Vec2((float)num(q,"x",0),(float)num(q,"y",0)),0);c->body->SetLinearVelocity(b2Vec2((float)num(q,"vx",0),(float)num(q,"vy",0)));c->body->SetAwake(true);return {{"ok",true}};}
 if(op=="ship.tick"){int n=std::max(1,std::min(100000,(int)num(q,"n",1)));double dt=clamp(num(q,"dt",1.0/60),0,1.0/15);J trace=J::array();bool tr=flag(q,"trace");
  for(int i=0;i<n;i++){s.tick(dt);if(tr)trace.push_back(s.crewState());}return tr?J({{"trace",trace}}):J({{"ok",true}});}
 if(op=="ship.crew")return {{"crew",s.crewState()}};
 // the room (room-runtime.js): state, durableState, migrationState/adoptState, snapshots, what other ships see, names
 if(op=="ship.room"){const std::string fn=str(field(q,"fn"));const J a=field(q,"args",J::array());auto arg=[&](size_t i){return i<a.size()?a[i]:J();};
  if(fn=="state")return {{"result",s.fullState()}};if(fn=="durableState")return {{"result",s.durableState()}};if(fn=="migrationState")return {{"result",s.migrationState()}};
  if(fn=="adoptState"){s.adoptState(arg(0));return {{"ok",true}};}
  if(fn=="snapshot")return {{"result",s.snapshot(str(arg(0)))}};
  if(fn=="snapshotPass"){std::vector<std::string> ids;if(arg(0).is_array())for(auto& x:arg(0))ids.push_back(str(x));return {{"result",s.snapshotPass(ids)}};}
  if(fn=="exteriorLayout")return {{"result",s.exteriorLayout()}};if(fn=="exteriorMachines")return {{"result",s.exteriorMachines()}};if(fn=="exteriorLive")return {{"result",s.exteriorLive()}};if(fn=="exteriorCrew")return {{"result",s.exteriorCrew()}};
  if(fn=="renameShip")return {{"result",s.renameShip(str(arg(0)))}};if(fn=="setName"){s.setName(str(arg(0)));return {{"ok",true}};}
  if(fn=="setRegenTimer"){auto n=[&](size_t i){return arg(i).is_number()?arg(i).get<double>():NAN;};s.setRegenTimer(n(0),n(1));return {{"ok",true}};}
  fail("unknown room function "+fn);}
 fail("unknown op "+op);return J();}
// ---- Zones (tests drive them directly until the zone sim and rooms move into the core) ------------------------------
struct ZoneRec{std::unique_ptr<MissionState> mission=std::make_unique<MissionState>();std::unique_ptr<Zone> zone;};
static std::unordered_map<int,ZoneRec> zones;static int nextZone=1;
static ShipExt extOf(const J& e){ShipExt o;if(e.is_object()){o.l=val(e,"l",o.l);o.r=val(e,"r",o.r);o.t=val(e,"t",o.t);o.b=val(e,"b",o.b);}return o;}
static V2 v2Of(const J& p){return p.is_object()?V2(val(p,"x",0.0),val(p,"y",0.0)):V2();}
static std::vector<OtherShip> othersOf(const J& a){std::vector<OtherShip> out;if(a.is_array())for(auto& o:a)if(o.is_object())out.push_back({val(o,"x",0.0),val(o,"y",0.0),extOf(val(o,"ext",J()))});return out;}
static J pj(V2 p){return {{"x",p.x},{"y",p.y}};}
static J fixturesOf(b2Body* b){J out=J::array();if(!b)return out;for(b2Fixture* f=b->GetFixtureList();f;f=f->GetNext()){J o;if(f->GetType()==b2Shape::e_circle){auto* c=(b2CircleShape*)f->GetShape();o={{"circle",c->m_radius},{"x",c->m_p.x},{"y",c->m_p.y}};}
  else if(f->GetType()==b2Shape::e_polygon){auto* s=(b2PolygonShape*)f->GetShape();J vs=J::array();for(int i=0;i<s->m_count;i++)vs.push_back({s->m_vertices[i].x,s->m_vertices[i].y});o={{"poly",vs}};}
  o["friction"]=f->GetFriction();o["density"]=f->GetDensity();o["restitution"]=f->GetRestitution();out.push_back(o);}return out;}
// ---- Buses: rooms (ships) ticking together in shared zones, in the server's order -------------------------------------
struct BusRec{std::unique_ptr<Bus> bus=std::make_unique<Bus>();std::vector<Room> rooms;std::vector<int> shipIds;};
static std::unordered_map<int,BusRec> buses;static int nextBus=1;
static J busOp(const std::string& op,const J& q){
 if(op=="bus.new"){const int id=nextBus++;auto& B=buses[id];if(q.contains("random")&&q["random"].is_number()){const double r=q["random"].get<double>();B.bus->random=[r]{return r;};}else if(q.contains("random")&&q["random"].is_array()&&!q["random"].empty()){std::vector<double> l;for(auto& v:q["random"])l.push_back(v.is_number()?v.get<double>():0);auto k=std::make_shared<size_t>(0);B.bus->random=[l,k]{return l[(*k)++%l.size()];};}if(q.contains("authority")&&q["authority"].is_boolean())B.bus->authority=q["authority"].get<bool>();return {{"bus",id}};}
 auto it=buses.find((int)num(q,"bus",0));if(it==buses.end())fail("no such bus");BusRec& B=it->second;
 if(op=="bus.dispose"){buses.erase(it);return {{"ok",true}};}
 if(op=="bus.add"){auto s=ships.find((int)num(q,"ship",0));if(s==ships.end())fail("no such ship");Room r{str(field(q,"id")),str(field(q,"name")),s->second.get()};B.rooms.push_back(r);B.shipIds.push_back(s->first);B.bus->hook(B.rooms.back());return {{"ok",true}};}
 if(op=="bus.run"){const int n=std::max(1,std::min(100000,(int)num(q,"n",1)));const double dt=num(q,"dt",1.0/60);J trace=J::array();const bool tr=flag(q,"trace");
  for(int i=0;i<n;i++){for(auto& r:B.rooms)r.game->tick(dt);B.bus->step(B.rooms,dt);
   if(tr){J t=J::object();for(auto& r:B.rooms)t[r.id]=r.game->exterior(true);trace.push_back(t);}}
  return {{"trace",trace}};}
 // a zone's world, for the tests (what the JavaScript tests reached into the zone sim for)
 if(op=="bus.zone"){Zone& z=B.bus->sim(str(field(q,"zone")));const std::string fn=str(field(q,"fn"));const J a=field(q,"args",J::array());auto n=[&](size_t i){return i<a.size()&&a[i].is_number()?a[i].get<double>():0.0;};
  if(q.contains("dice")&&q["dice"].is_array()){z.dice.clear();z.diceAt=0;for(auto& d:q["dice"])if(d.is_number())z.dice.push_back(d.get<double>());}
  if(fn=="clearBots"){for(auto& b:z.bots){z.tags.erase(b->body);z.world->destroy(b->body);}z.bots.clear();z.enemyShots.clear();z.st["bots"]=J::object();return {{"ok",true}};}
  if(fn=="clearArena"){const double w=n(0),h=n(1);for(auto& b:z.bots){z.tags.erase(b->body);z.world->destroy(b->body);}z.bots.clear();z.enemyShots.clear();z.shots.clear();z.st["bots"]=J::object();z.botsPaused=true;
   for(auto& b:z.boulders){z.tags.erase(b.body);z.world->destroy(b.body);}z.boulders.clear();std::vector<std::string> gone;for(auto& [k,r]:z.rocks)if(std::fabs(r.x)<w&&std::fabs(r.y)<h)gone.push_back(k);for(auto& k:gone)z.removeRock(k,false);z.rebuildDirtyRockChunks();return {{"ok",true}};}
  if(fn=="spawnBotAt"){/* the zone's dev helper: a new bot of that species, at that spot if it is clear */J& list=z.st["bots"][str(a[0])];if(!list.is_array())list=J::array();const int i=(int)list.size();list.push_back({{"dead",false}});const J at={{"x",n(1)},{"y",n(2)}};Bot* b=z.spawnBot(str(a[0]),&at,i);return {{"index",b?b->index:-1}};}
  if(fn=="pause"){z.botsPaused=!z.botsPaused;return {{"paused",z.botsPaused}};}
  if(fn=="state"){J bots=J::array();for(auto& b:z.bots){const V2 p=vv(b->body->GetPosition());bots.push_back({b->species,b->index,b->hp,p.x,p.y});}J shots=J::array();for(auto& s:z.shots)shots.push_back({s.type,s.p.x,s.p.y,s.v.x,s.v.y,s.life,s.owner});
   J es=J::array();for(auto& s:z.enemyShots)es.push_back({s.type,s.p.x,s.p.y,s.life});J mined=J::array();if(ZoneRecord* r=B.bus->zone(z.id))for(auto& m:r->mined)mined.push_back(m);
   J hp=J::array();for(auto& [k,v]:z.hurtRocks)if(Rock* r=z.rocks.get(k))hp.push_back({k,r->hp});return {{"bots",bots},{"shots",shots},{"enemyShots",es},{"rocks",z.rocks.size()},{"mined",mined},{"rockHp",hp},{"used",z.diceAt}};}
  fail("unknown zone fn "+fn);}
 if(op=="bus.loot"){J out=J::object();for(auto& [zid,s]:B.bus->sims){J l=J::array();for(auto& i:s->worldLoot){const V2 p=vv(i->body->GetPosition()),v=vv(i->body->GetLinearVelocity());l.push_back({{"type",i->type},{"count",i->count},{"x",p.x},{"y",p.y},{"vx",v.x},{"vy",v.y},{"grace",i->grace}});}out[zid]=l;}return {{"zones",out}};}
 if(op=="bus.fleet"){J out=J::object();for(auto& [zid,s]:B.bus->sims){J f=J::object();for(auto& [sid,x]:s->fleet){const V2 p=vv(x.body->GetPosition()),v=vv(x.body->GetLinearVelocity());
    f[sid]={{"x",p.x},{"y",p.y},{"vx",v.x},{"vy",v.y},{"mass",x.mass},{"docked",x.docked},{"static",x.body->GetType()==b2_staticBody},{"ext",{{"l",x.ext.l},{"r",x.ext.r},{"t",x.ext.t},{"b",x.ext.b}}}};}out[zid]=f;}return {{"zones",out}};}
 fail("unknown op "+op);return J();}
static J zoneOp(const std::string& op,const J& q){
 if(op=="zone.new"){const int id=nextZone++;ZoneRec& r=zones[id];const J m=field(q,"mission",J::object());if(m.is_object()){r.mission->active=str(val(m,"active",J()));r.mission->elapsed=val(m,"elapsed",0.0);}
  r.zone=std::make_unique<Zone>(str(field(q,"id")),num(q,"seed",0),field(q,"mined",J::array()),field(q,"saved",J::object()),r.mission.get());return {{"zone",id}};}
 auto it=zones.find((int)num(q,"zone",0));if(it==zones.end())fail("no such zone");Zone& z=*it->second.zone;
 if(op=="zone.dispose"){zones.erase(it);return {{"ok",true}};}
 if(op=="zone.mission"){MissionState& m=*it->second.mission;m.active=str(field(q,"active"));m.elapsed=num(q,"elapsed",0);return {{"ok",true}};}
 if(op=="zone.state"){J rocks=J::array();for(auto& [k,r]:z.rocks)rocks.push_back({r.id,r.x,r.y,r.kind,r.ore,r.hp,r.maxhp,r.chunk});
  J chunks=J::object();for(auto& [k,ch]:z.rockChunks){J cells=J::array();for(auto& c:ch.cells)cells.push_back(c);chunks[k]={{"cells",cells},{"fixtures",fixturesOf(ch.body)}};}
  J portals=J::array();for(auto& p:z.zonePortals()){J o={{"to",p.to},{"x",p.x},{"y",p.y}};if(p.mission)o["mission"]=true;portals.push_back(o);}
  J loot=J::array();for(auto& l:z.worldLoot){const V2 p=vv(l->body->GetPosition()),v=vv(l->body->GetLinearVelocity());loot.push_back({{"type",l->type},{"count",l->count},{"x",p.x},{"y",p.y},{"vx",v.x},{"vy",v.y},{"grace",l->grace}});}
  J boulders=J::array();for(auto& b:z.boulders){const V2 p=vv(b.body->GetPosition());boulders.push_back({{"id",b.id},{"r",b.r},{"x",p.x},{"y",p.y},{"a",b.body->GetAngle()},{"fixtures",fixturesOf(b.body)}});}
  return {{"id",z.id},{"seed",z.seed},{"rocks",rocks},{"chunks",chunks},{"portals",portals},{"loot",loot},{"boulders",boulders},{"treasure",val(z.st,"treasure",J())},{"dock",fixturesOf(z.dockBody)},{"edge",fixturesOf(z.edge)}};}
 if(op=="zone.query"){const std::string fn=str(field(q,"fn"));const J a=field(q,"args",J::array());auto arg=[&](size_t i){return i<a.size()?a[i]:J();};
  auto n=[&](size_t i){return arg(i).is_number()?arg(i).get<double>():0.0;};
  if(q.contains("dice")&&q["dice"].is_array()){z.dice.clear();z.diceAt=0;for(auto& d:q["dice"])if(d.is_number())z.dice.push_back(d.get<double>());}
  if(fn=="zoneSolid")return {{"result",z.zoneSolid(n(0),n(1))}};
  if(fn=="rockAtHit"){std::string r=z.rockAtHit(v2Of(arg(0)),v2Of(arg(1)));return {{"result",r.empty()?J():J(r)}};}
  if(fn=="shipOverlapsRock")return {{"result",z.shipOverlapsRock(v2Of(arg(0)),extOf(arg(1)))}};
  if(fn=="shipClashes")return {{"result",z.shipClashes(v2Of(arg(0)),extOf(arg(1)),othersOf(arg(2)))}};
  if(fn=="randomArrival"){V2 p;bool ok=z.randomArrival(extOf(arg(0)),othersOf(arg(1)),p);return {{"result",ok?pj(p):J()},{"used",z.diceAt}};}
  if(fn=="randomBerth")return {{"result",pj(z.randomBerth(extOf(arg(0)),othersOf(arg(1))))},{"used",z.diceAt}};
  if(fn=="safeArrival")return {{"result",pj(z.safeArrival(extOf(arg(0)),othersOf(arg(1))))}};
  if(fn=="freeportFits")return {{"result",z.freeportFits(v2Of(arg(0)),extOf(arg(1)))}};
  if(fn=="freeportBerthOK")return {{"result",z.freeportBerthOK(v2Of(arg(0)),extOf(arg(1)))}};
  if(fn=="insideFreeport")return {{"result",z.insideFreeport(n(0),n(1),n(2))}};
  if(fn=="freeportLayout"){FreeportLayout L=z.freeportLayout();auto rects=[](const std::vector<DockRect>& v){J o=J::array();for(auto& r:v)o.push_back({{"x0",r.x0},{"y0",r.y0},{"x1",r.x1},{"y1",r.y1},{"part",r.part}});return o;};
   J c=J::array();for(auto& [p,q2]:L.corners)c.push_back({{p.x,p.y},{q2.x,q2.y}});return {{"result",{{"w",L.w},{"h",L.h},{"docks",rects(L.docks)},{"walls",rects(L.walls)},{"corners",c}}}};}
  if(fn=="treasureRanks")return {{"result",z.treasureRanks()}};
  if(fn=="exposedRocks"){J o=J::array();for(auto& e:z.exposedRocks())o.push_back({e.r->id,e.open.x,e.open.y,e.dx,e.dy});return {{"result",o}};}
  if(fn=="nearestPortal"){Portal p;double d=0;if(!z.nearestPortal(v2Of(arg(0)),p,d))return {{"result",nullptr}};J o={{"to",p.to},{"x",p.x},{"y",p.y}};if(p.mission)o["mission"]=true;o["distance"]=d;return {{"result",o}};}
  if(fn=="removeRock")return {{"result",z.removeRock(str(arg(0)),arg(1).is_boolean()?arg(1).get<bool>():true)}};
  if(fn=="refreshTreasure"){z.refreshTreasure();return {{"result",val(z.st,"treasure",J())}};}
  if(fn=="boulderState")return {{"result",z.boulderState(arg(0).is_boolean()?arg(0).get<bool>():true)}};
  if(fn=="terrainHash")return {{"result",terrainHash(n(0),n(1))}};
  if(fn=="finchNoise")return {{"result",finchNoise(n(0),n(1))}};
  fail("unknown zone query "+fn);}
 fail("unknown op "+op);return J();}
static J dispatch(const J& q){const std::string op=str(field(q,"op",J("")));
 if(op.rfind("ship.",0)==0)return shipOp(op,q);
 if(op.rfind("zone.",0)==0&&op!="zone.generate")return zoneOp(op,q);
 if(op.rfind("bus.",0)==0)return busOp(op,q);
 if(op=="init"){const J d=field(q,"data");if(d.is_null())fail("init needs data");loadData(d.is_string()?d.get<std::string>():d.dump());return {{"ok",true}};}
 if(op=="rule"){J a=field(q,"args",J::array());return {{"result",rule(str(field(q,"fn")),a.is_array()?a:J::array())}};}
 if(op=="version")return {{"core",1}};
 // Math functions over doubles given as 16 hex digits (exact, and NaN/Infinity survive), for the jsmath tests.
 if(op=="math"){const std::string fn=str(field(q,"fn"));const J a=field(q,"a",J::array()),b=field(q,"b",J::array());
  auto bits=[](const J& v){double d=0;if(v.is_string()){unsigned long long u=std::strtoull(v.get<std::string>().c_str(),nullptr,16);std::memcpy(&d,&u,8);}return d;};
  auto hex=[](double d){unsigned long long u;std::memcpy(&u,&d,8);char t[17];std::snprintf(t,sizeof t,"%016llx",u);return std::string(t);};
  using F1=double(*)(double);using F2=double(*)(double,double);F1 f1=nullptr;F2 f2=nullptr;
  static const std::pair<const char*,F1> one[]={{"round",jsRound},{"acos",jsmath::acos},{"acosh",jsmath::acosh},{"asin",jsmath::asin},{"asinh",jsmath::asinh},{"atan",jsmath::atan},{"cos",jsmath::cos},{"exp",jsmath::exp},{"atanh",jsmath::atanh},{"log",jsmath::log},{"log1p",jsmath::log1p},{"log2",jsmath::log2},{"log10",jsmath::log10},{"expm1",jsmath::expm1},{"cbrt",jsmath::cbrt},{"sin",jsmath::sin},{"tan",jsmath::tan},{"cosh",jsmath::cosh},{"sinh",jsmath::sinh},{"tanh",jsmath::tanh}};
  static const std::pair<const char*,F2> two[]={{"atan2",jsmath::atan2},{"pow",jsmath::pow},{"hypot",jsmath::hypot}};
  for(auto& [n,f]:one)if(fn==n)f1=f;for(auto& [n,f]:two)if(fn==n)f2=f;if(!f1&&!f2)fail("unknown math function "+fn);
  J r=J::array();for(size_t i=0;i<a.size();i++)r.push_back(hex(f1?f1(bits(a[i])):f2(bits(a[i]),i<b.size()?bits(b[i]):0)));return {{"r",r}};}
 if(op=="zone.generate"){ZoneGrid g=generateZone(num(q,"seed",0),field(q,"opts",J::object()));return g.toJSON(true);}
 fail("unknown op "+op);return J();}
// Replies are written as JSON.stringify would: -0 is 0 (and NaN/Infinity are null, as nlohmann already does).
// Replies read as JSON.stringify would write them: -0 as 0, undefined (a discarded value) left out of objects and null in arrays.
static void jsonLike(J& v){if(v.is_number_float()){if(v.get<double>()==0)v=0.0;}
 else if(v.is_object()){std::vector<std::string> gone;for(auto& [k,e]:v.items())if(e.is_discarded())gone.push_back(k);for(auto& k:gone)v.erase(k);for(auto& e:v)jsonLike(e);}
 else if(v.is_array())for(auto& e:v){if(e.is_discarded())e=nullptr;else jsonLike(e);}}
static std::string reply(J v){jsonLike(v);return v.dump(-1,' ',false,J::error_handler_t::replace);}
std::string call(const std::string& request){
 J q=J::parse(request,nullptr,false);if(q.is_discarded()||!q.is_object())return R"({"error":"request is not a JSON object"})";
#ifdef ND_NO_EXCEPTIONS
 return reply(dispatch(q));
#else
 try{return reply(dispatch(q));}catch(const std::exception& e){return J({{"error",e.what()}}).dump(-1,' ',false,J::error_handler_t::replace);}
#endif
}
}
