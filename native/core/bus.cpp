// The zone bus (server/zone-bus.cjs), ported one for one: see bus.h.
#include "bus.h"
namespace nd {
static ShipInfo infoOf(const J& x,const std::string& name){ShipInfo s;s.x=val(x,"x",0.0);s.y=val(x,"y",0.0);s.vx=val(x,"vx",0.0);s.vy=val(x,"vy",0.0);
 const J& e=x["ext"];s.ext={val(e,"l",0.0),val(e,"r",0.0),val(e,"t",0.0),val(e,"b",0.0)};s.size=val(x,"size",0.0);s.mass=val(x,"mass",0.0);s.damping=val(x,"damping",NAN);
 s.docked=val(x,"docked",false);s.noclip=val(x,"noclip",false);s.name=name;return s;}
Bus::Bus(){mission.nextIn=data().raw.at("MISSIONS").at("intervalSeconds").get<double>();}
ZoneRecord Bus::fresh(const std::string& id,double seed){ZoneRecord z;z.id=id;z.seed=seed;const J& def=zoneDef(id);
 auto it=def.find("mission");const bool mission=it!=def.end()&&!it->is_null()&&!(it->is_boolean()&&!it->get<bool>());
 if(!mission){const double r=val(data().raw,"ZONE_RESET_SECONDS",0.0);z.resetIn=r?r:NAN;}
 const ZoneGrid g=generateZone(seed,def["gen"]);for(auto v:g.solid)z.total+=v;return z;}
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
 s.host.mined=[this,id](const std::string& rid,double seed){ZoneRecord* z=zone(id);if(!z||z->seed!=seed||z->minedSet.count(rid))return;z->minedSet.insert(rid);z->mined.push_back(rid);};}
Zone* Bus::simOf(const std::string& roomId){for(auto& [k,s]:sims)if(s->fleet.has(roomId))return s.get();return nullptr;}
// occupiedByShips: the other simulating ships in that zone, as they are right now (two ships arriving in the same tick
// still see each other).
std::vector<OtherShip> Bus::occupiedByShips(const Room& self,const std::string& zid){std::vector<OtherShip> out;
 for(auto& r:lastRooms){if(r.id==self.id||!r.game)continue;const J x=r.game->exterior(true);if(x["zone"]==zid){const J& e=x["ext"];out.push_back({x["x"],x["y"],{e["l"],e["r"],e["t"],e["b"]}});}}return out;}
void Bus::hook(Room& r){Room self=r;r.game->otherShips=[this,self](){return occupiedByShips(self,self.game->zone);};r.game->roomId=r.id;r.game->mission=&mission;
 r.game->zoneProvider=[this](const std::string& id)->Zone*{return &sim(id);};}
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
 // 4. Step every shared world that has ships, then hand each ship back its position.
 for(auto& [zid,s]:sims){if(!s->fleet.size())continue;s->zsStep(dt);}
 for(auto& [r,x]:ext){Zone* s=simOf(r->id);ShipInfo p;double kx=0,ky=0;if(s&&s->zsShip(r->id,p,kx,ky)&&!val(x,"docked",false))r->game->setPose(p.x,p.y,p.vx,p.vy,kx,ky);}}
}
