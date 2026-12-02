// The zone bus (server/zone-bus.cjs), ported one for one: see bus.h.
#include "bus.h"
namespace nd {
static bool truthyKey0(const J& o,const char* k){if(!o.is_object()||!o.contains(k))return false;const J& v=o[k];return v.is_number()?v.get<double>()!=0:v.is_boolean()?v.get<bool>():!v.is_null();}
static ShipInfo infoOf(const J& x,const std::string& name){ShipInfo s;s.x=val(x,"x",0.0);s.y=val(x,"y",0.0);s.vx=val(x,"vx",0.0);s.vy=val(x,"vy",0.0);
 const J& e=x["ext"];s.ext={val(e,"l",0.0),val(e,"r",0.0),val(e,"t",0.0),val(e,"b",0.0)};s.size=val(x,"size",0.0);s.mass=val(x,"mass",0.0);s.damping=val(x,"damping",NAN);
 s.docked=val(x,"docked",false);s.noclip=val(x,"noclip",false);s.name=name;return s;}
Bus::Bus(){mission.nextIn=data().raw.at("MISSIONS").at("intervalSeconds").get<double>();
 random=[st=std::make_shared<uint64_t>(0x9e3779b97f4a7c15ull)]{uint64_t& x=*st;x^=x<<13;x^=x>>7;x^=x<<17;return (double)(x>>11)/9007199254740992.0;};}
ZoneRecord Bus::fresh(const std::string& id,double seed){ZoneRecord z;z.id=id;z.seed=seed;const J& def=zoneDef(id);
 auto it=def.find("mission");const bool mission=it!=def.end()&&!it->is_null()&&!(it->is_boolean()&&!it->get<bool>());
 if(!mission){const double r=val(data().raw,"ZONE_RESET_SECONDS",0.0);z.resetIn=r?r:NAN;}
 const ZoneGrid g=generateZone(seed,def["gen"]);for(auto v:g.solid)z.total+=v;z.mineable=g.extra.contains("mineable")&&g.extra["mineable"].is_number()?g.extra["mineable"].get<double>():0;return z;}
ZoneRecord* Bus::zone(const std::string& id){const J& def=zoneDef(id);if(!data().zones.contains(id)||!def.contains("gen"))return nullptr;ZoneRecord* z=zones.get(id);if(!z)z=&zones.set(id,fresh(id,0));return z;}
Zone& Bus::sim(const std::string& id){if(auto* s=sims.get(id))return **s;ZoneRecord* z=zone(id);J mined=J::array();if(z)for(auto& m:z->mined)mined.push_back(m);
 Zone& s=*sims.set(id,std::make_unique<Zone>(id,z?z->seed:0,mined,J::object(),&mission,false));wire(s);s.setupDungeonActors();return s;}
// The sim's hooks (zone-bus.cjs sim()): damage, PvP, piercing rounds, score, notices and mined rock reach the ships.
Room* Bus::roomById(const std::string& id){for(auto& r:lastRooms)if(r.id==id)return &r;return nullptr;}
void Bus::wire(Zone& s){const std::string id=s.id;
 s.host.damage=[this](const std::string& sid,double amount,V2 lp,const V2* dir,const std::string&)->J{Room* r=roomById(sid);if(!r||!r->game)return nullptr;return r->game->zoneDamage(amount,lp,dir);};
 s.host.pvpHit=[this,id](const std::string& target,double amount,V2 lp,V2 dir,const std::string& ammo,const std::string& shooter)->J{const bool self=target==shooter;const J& def=zoneDef(id);
  if(!self&&!(def.contains("pvp")&&def["pvp"].is_object()))return nullptr;Room* r=roomById(target);Room* from=roomById(shooter);if(!r||!r->game)return nullptr;
  double most=0;for(auto& [k,a]:data().ammo.items())most=std::max(most,val(a,"damage",0.0));amount=std::min(std::isnan(amount)?0:amount,most);if(!(amount>0))return nullptr;
  return r->game->pvpHit(amount,lp,dir,ammo,self?"":from?from->name:"another ship");};
 s.host.pierce=[this](const std::string& sid,double amount,V2 a,V2 b)->J{Room* r=roomById(sid);if(!r||!r->game)return {{"exit",true}};return r->game->pierceShip(amount,a,b);};
 s.host.score=[this](const std::string& sid,double n){if(Room* r=roomById(sid))if(r->game)r->game->addScore(n);};
 s.host.toast=[this,id](const std::string& m){Zone* z=sims.has(id)?sims.get(id)->get():nullptr;if(!z)return;for(auto& r:lastRooms)if(z->fleet.has(r.id)&&r.game)r.game->toastAll(m);};
 s.host.mined=[this,id](const std::string& rid,double seed){ZoneRecord* z=zone(id);if(!z||z->seed!=seed||z->minedSet.count(rid))return;z->minedSet.insert(rid);z->mined.push_back(rid);
  Zone* sz=sims.has(id)?sims.get(id)->get():nullptr;if(!sz)return;for(auto& r:lastRooms)if(sz->fleet.has(r.id)&&r.game)r.game->remoteMined(rid);};}
Zone* Bus::simOf(const std::string& roomId){for(auto& [k,s]:sims)if(s->fleet.has(roomId))return s.get();return nullptr;}
// occupiedByShips: the other simulating ships in that zone, as they are right now (two ships arriving in the same tick
// still see each other).
std::vector<OtherShip> Bus::occupiedByShips(const Room& self,const std::string& zid){std::vector<OtherShip> out;
 for(auto& r:lastRooms){if(r.id==self.id||!r.game)continue;const J x=r.game->exterior(true);if(x["zone"]==zid){const J& e=x["ext"];out.push_back({x["x"],x["y"],{e["l"],e["r"],e["t"],e["b"]}});}}return out;}
void Bus::hook(Room& r){Room self=r;r.game->otherShips=[this,self](){return occupiedByShips(self,self.game->zone);};r.game->roomId=r.id;r.game->mission=&mission;
 r.game->zoneProvider=[this](const std::string& id)->Zone*{return &sim(id);};
 r.game->authoritative=[this](const std::string& zid)->const ZoneRecord*{return zone(zid);};
 r.game->zoneEvent=[this,id=r.id](const J& e){queue.push_back({id,e});};
 // one snapshot of a zone's shared contents per tick, shared by every ship's snapshot (simSnapshot)
 r.game->zoneSnapshot=[this,id=r.id]()->J{Zone* s=simOf(id);if(!s)return J();if(s->snapTick!=tickNo){s->snap=s->zsSnapshot();s->snapTick=tickNo;}return s->snap;};
 // the JavaScript room was made with these hooks, so its first setupZone already read the bus's record of the zone
 r.game->syncZoneData(true);}
// Called once per server tick with the rooms that are currently simulating.
void Bus::step(std::vector<Room>& rooms,double dt){clock+=dt;tickNo++;lastRooms=rooms;
 // 1. Where is every ship, and which zone is it in?
 std::vector<std::pair<Room*,J>> ext;for(auto& r:rooms)ext.push_back({&r,r.game->exterior(false)});
 auto extOf=[&](const std::string& id)->J*{for(auto& [r,x]:ext)if(r->id==id)return &x;return nullptr;};
 // 2. Shared worlds: each ship's hull joins its zone's world (leaving the one it was in) and hands over its thrust.
 for(auto& [zid,s]:sims){std::vector<std::string> gone;for(auto& [sid,f]:s->fleet){J* x=extOf(sid);if(!x||(*x)["zone"]!=zid)gone.push_back(sid);}for(auto& g:gone)s->zsRemoveShip(g);}
 // A ship arriving in a world (new, reloaded, or after a restart) never appears inside another ship.
 for(auto& [r,x]:ext){Zone* s0=sims.has(x["zone"])?sims.get(x["zone"])->get():nullptr;if(s0&&s0->fleet.has(r->id))continue;r->game->outside=s0;if(r->game->clearSpawnSpot())x=r->game->exterior(false);}
 for(auto& [r,x]:ext){Zone& s=sim(x["zone"]);r->game->outside=&s;const ShipInfo info=infoOf(x,r->name);
  if(!s.fleet.has(r->id))s.zsAddShip(r->id,info);else{s.zsUpdateShip(r->id,info);if(val(x,"placed",false))s.zsPlaceShip(r->id,info);}
  s.zsForces(r->id,std::move(r->game->shipForces),std::move(r->game->shipImpulses));r->game->shipForces.clear();r->game->shipImpulses.clear();}
 // 3. Apply queued room events: regeneration requests, missions, developer operations.
 {auto events=std::move(queue);queue.clear();for(auto& [rid,e]:events){const std::string type=val(e,"type","");
   if(type=="regenRequest")regenerate(val(e,"zone",""),&ext);
   else if(!authority&&(type=="missionStart"||type=="endmission"||type=="treasure")){}   // (another shard's schedule: onMissionEvent)
   else if(type=="missionStart")startMission(val(e,"zone",""),&ext);
   else if(type=="endmission"){if(!mission.active.empty())mission.endsIn=0;}
   else if(type=="sunk"){}   // TODO stage 8b: the war record (warSunk)
   else if(type=="treasure"){if(!mission.active.empty()){const double every=data().raw.at("MISSIONS").at("treasureEverySeconds").get<double>();mission.elapsed+=every;mission.endsIn=std::max(30.0,mission.endsIn-every);}}}}
 // 4. Step every shared world that has ships, then hand each ship back its position.
 for(auto& [zid,s]:sims){if(!s->fleet.size())continue;s->zsStep(dt);}
 for(auto& [r,x]:ext){Zone* s=simOf(r->id);ShipInfo p;double kx=0,ky=0;if(s&&s->zsShip(r->id,p,kx,ky)&&!val(x,"docked",false))r->game->setPose(p.x,p.y,p.vx,p.vy,kx,ky);}
 lastExteriors=ext;
 // Mission schedule (ℵ33): one for the whole server. Ships left in a closed mission zone send themselves home.
 // Canary-style missions also end once enough of the zone is mined (clearToEnd), and report progress.
 const J& MI=data().raw.at("MISSIONS");MissionState& m=mission;
 if(authority){m.nextIn-=dt;if(!m.active.empty()){m.elapsed+=dt;m.endsIn-=dt;const J& def=zoneDef(m.active);ZoneRecord* z=zones.get(m.active);
   if(truthyKey0(def,"clearToEnd")&&z){m.cleared=jsFixed(z->minedSet.size()/(z->mineable?z->mineable:(double)z->total),4);m.hasCleared=true;if(m.cleared>=def["clearToEnd"].get<double>()&&m.endsIn>0){m.endsIn=0;m.clearedOut=true;m.hasClearedOut=true;}}
   if(m.endsIn<=0){const std::string id=m.active;m.active.clear();m.endsIn=0;m.nextIn=std::max(m.nextIn,MI.at("intervalSeconds").get<double>()-MI.at("durationSeconds").get<double>());const J& d=zoneDef(id);
    broadcast(&ext,m.clearedOut?val(d,"name","")+" is "+jsNum(jsRound(d["clearToEnd"].get<double>()*100))+"% mined — mission complete.":val(d,"name","")+" mission closed.");m.clearedOut=false;m.hasClearedOut=true;}}
  // One mission at a time: a long one (Canary, 3 hours) holds the next back until it closes.
  if(m.nextIn<=0&&m.active.empty()){const J& R=MI.at("rotation");startMission(R[(size_t)m.index%R.size()],&ext);}}
 // 5. Regeneration countdowns (ℵ25 rules), shown on every ship's minimap.
 const bool second=std::floor(clock)!=std::floor(clock-dt);const J& RG=data().raw.at("REGEN");
 std::vector<std::string> ids;for(auto& [zid,z]:zones)ids.push_back(zid);
 for(auto& zid:ids){ZoneRecord* z=zones.get(zid);if(!z)continue;
  if(zoneIsMission(zid)){if(second)for(auto& [r,x]:ext)if(x["zone"]==zid)r->game->setRegenTimer(NAN,NAN);continue;}
  if(std::isnan(z->regenIn)&&z->minedSet.size()>=z->total*RG.at("clearFraction").get<double>())z->regenIn=RG.at("delaySeconds").get<double>();
  if(!std::isnan(z->regenIn))z->regenIn-=dt;if(!std::isnan(z->resetIn))z->resetIn-=dt;
  if((!std::isnan(z->regenIn)&&z->regenIn<=0)||(!std::isnan(z->resetIn)&&z->resetIn<=0)){regenerate(zid,&ext);continue;}
  if(second)for(auto& [r,x]:ext)if(x["zone"]==zid)r->game->setRegenTimer(z->regenIn,z->resetIn);}}
// A zone starts over with a new seed: its record, its shared world, and every ship in it (at the entry portal).
void Bus::regenerate(const std::string& id,std::vector<std::pair<Room*,J>>* ext){ZoneRecord* old=zone(id);if(!old)return;   // TODO stage 8b: warReset
 double seed;do seed=std::floor(random()*999983);while(seed==old->seed);zones.set(id,fresh(id,seed));
 if(auto* s=sims.get(id))(*s)->zsRegenerate(seed);if(ext)for(auto& [r,x]:*ext)if(x["zone"]==id)r->game->serverRegenerate(seed);}
void Bus::startMission(std::string id,std::vector<std::pair<Room*,J>>* ext){const J& MI=data().raw.at("MISSIONS");const J& R=MI.at("rotation");
 if(!(data().zones.contains(id)&&zoneIsMission(id)))id=R[(size_t)mission.index%R.size()];MissionState& m=mission;
 int at=-1;for(size_t i=0;i<R.size();i++)if(R[i]==id){at=(int)i;break;}m.index=(int)(((at+1)%(int)R.size()+(int)R.size())%(int)R.size());m.active=id;
 const J& d=zoneDef(id);m.endsIn=d.contains("missionSeconds")&&d["missionSeconds"].is_number()&&d["missionSeconds"].get<double>()?d["missionSeconds"].get<double>():MI.at("durationSeconds").get<double>();
 m.cleared=0;m.hasCleared=true;m.elapsed=0;m.nextIn=MI.at("intervalSeconds").get<double>();regenerate(id,ext);
 broadcast(ext,"Mission started: "+val(d,"name","")+" is open for "+jsNum(jsRound(MI.at("durationSeconds").get<double>()/60))+" minutes. Take the gold portal in Sparrow I.");}
void Bus::broadcast(std::vector<std::pair<Room*,J>>* ext,const std::string& text){if(!ext)return;for(auto& [r,x]:*ext)r->game->toastAll(text);}
}
