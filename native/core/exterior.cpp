// The outside of a ship: its outline, mass, thrusters, Freeport docking, and the link to its zone's shared world
// (dist/game.js shipExtents/updateShipMass/snapDock/releaseDock/checkDock, dist/modules/controller.js's piloting,
// server/room-runtime.js exterior/setPose/takeForces/clearSpawnSpot). Ported one for one.
#include "ship.h"
#include "jsmath.h"
namespace nd {
const J& Ship::zoneDefHere()const{return zoneDef(zone);}
ShipExt Ship::shipExtents()const{ShipExt e{bounds.l-.5,bounds.r+.5,bounds.t-.5,bounds.b+.5};
 for(auto& m:mounts){if(m.type=="turret_controller")continue;const V2 p=mountPoint(m);if(m.side=="bottom")e.b=std::max(e.b,p.y+1.25);if(m.side=="top")e.t=std::min(e.t,p.y-1.25);if(m.side=="left")e.l=std::min(e.l,p.x-1.25);if(m.side=="right")e.r=std::max(e.r,p.x+1.25);}return e;}
// planck's resetMassData for the hull body: every shell cell (1×1, density 1) and every mount piece (rebuildMounts:
// turrets density 2, the rest 1; turret controllers are density-0 sensors).
double Ship::fixtureMass()const{double mass=0;const int cells=2*(bounds.r-bounds.l+1)+2*std::max(0,bounds.b-bounds.t-1);mass+=cells*1.0;
 for(auto& m:mounts){if(m.type=="turret_controller")continue;const bool h=m.side=="top"||m.side=="bottom";const double w=h?mountWidth(m)/2.0:.6,hh=h?.6:mountWidth(m)/2.0;mass+=4*w*hh*(m.type=="turret"?2:1);}return mass;}
void Ship::updateShipMass(){if(shipStatic)return;const double area=(bounds.r-bounds.l-1)*(bounds.b-bounds.t-1);double mass=35+area*.8+blocks.size()*.8+terrain.size()*.3;
 for(auto& m:mounts)mass+=m.type=="turret"?8:4;shipMass=mass>0?mass:1;shipDamping=.55;}
// ship.setType: static holds still with no mass; dynamic gets back the mass of its own fixtures (resetMassData).
void Ship::setShipType(bool dynamic){if(dynamic==!shipStatic)return;shipStatic=!dynamic;if(shipStatic){shipVel={0,0};shipMass=0;}else shipMass=fixtureMass();}
// Starter corner gimbals swing around the hull pivot. Reverse thrust is shared diagonally by the pair, so neither
// exhaust points into the cabin.
V2 Ship::thrusterDirection(const Mount& m,V2 requested)const{V2 n=requested;if(n.len()<.0001)return inward(m);{const double k=1/n.len();n.x*=k;n.y*=k;}
 if(m.type=="starter"&&m.side=="bottom"&&n.y>0){const bool left=m.at==bounds.l,right=m.at==bounds.r;const double r=std::sqrt(0.5);
  if(left&&n.x<n.y)return {r,r};if(right&&-n.x<n.y)return {-r,r};}return n;}
V2 Ship::dockNormal(const std::string& side){return side=="floor"?V2(0,-1):side=="ceiling"?V2(0,1):side=="left"?V2(1,0):V2(-1,0);}
// The pilot's keys: every thruster that points the way asked fires (burning its tank); Space brakes against the drift.
void Ship::pilot(Crew& c,double dt){const Keys& k=c.keys;V2 desired{(double)(k.moveRight()?1:0)-(k.moveLeft()?1:0),(double)(k.downKey()?1:0)-(k.upKey()?1:0)};
 if(desired.len()>1){const double s=1/desired.len();desired.x*=s;desired.y*=s;}const V2 localVel=shipVel;
 struct Cmd{Mount* m;V2 n;double power;};std::vector<Cmd> commands;
 for(auto& m:mounts){if(m.type!="thruster"&&m.type!="starter")continue;const V2 base=inward(m);const double a=m.rotation*M_PI/2;
  const V2 axis{base.x*jsmath::cos(a)-base.y*jsmath::sin(a),base.x*jsmath::sin(a)+base.y*jsmath::cos(a)};V2 n=desired;double power=desired.len();
  if(m.type!="starter"&&axis.dot(n)<-.01)power=0;
  if(k.space){if(localVel.len()>.01){n={-localVel.x,-localVel.y};const double s=1/n.len();n.x*=s;n.y*=s;power=clamp(localVel.len()*.35,0,1);}
   else if(m.type=="thruster")power=std::max(power,clamp(-n.dot(localVel)*.35,0,1));}
  const V2 requested=n;n=thrusterDirection(m,n);power*=std::max(0.0,n.dot(requested));
  const bool available=m.type=="starter"||m.burnRemaining>0||m.fuelItems>0||m.explosiveItems>0;if(power>0&&available)commands.push_back({&m,n,power});}
 if(docked.on){const V2 dn=dockNormal(docked.side);bool away=false;for(auto& cm:commands)if(cm.n.dot(dn)>.1)away=true;if(desired.dot(dn)>.1&&away)releaseDock();}
 if(!docked.on)for(auto& cm:commands){const double thrust=burn(*cm.m,dt,cm.power);if(thrust>0){cm.m->active=cm.power;cm.m->thrustDirection=cm.n;cm.m->hasThrust=true;
   // ship.applyForce at the mount, recorded in ship coordinates (getLocalPoint of getWorldPoint) for the zone's hull
   const V2 mp=mountPoint(*cm.m),wp{mp.x+shipPos.x,mp.y+shipPos.y};shipForces.push_back({cm.n.x*thrust*cm.power,cm.n.y*thrust*cm.power,wp.x-shipPos.x,wp.y-shipPos.y});}}
 setTransform(c.body,{(double)helm.x,helm.y-.15});}
// A Freeport dock piece (a rectangle): berth against the face the hull touched — the axis on which the hull and the
// piece are furthest apart is the one they meet on (floor: on top of it, ceiling: under it, right/left: beside it).
void Ship::snapDock(const DockRect* r,const std::string& sideIn){Dock d;
 if(r){const ShipExt e0=shipExtents();const V2 q=shipPos;const bool above=q.y<(r->y0+r->y1)/2,leftOf=q.x<(r->x0+r->x1)/2;
  const double gy=above?r->y0-(q.y+e0.b):(q.y+e0.t)-r->y1,gx=leftOf?r->x0-(q.x+e0.r):(q.x+e0.l)-r->x1;
  if(gy>=gx){d.side=above?"floor":"ceiling";d.at=above?r->y0:r->y1;}else{d.side=leftOf?"right":"left";d.at=leftOf?r->x0:r->x1;}}
 else{const J& C=data().raw.at("CENTRAL_DOCK");const std::string key=C.contains(sideIn)?sideIn:"floor";const J& c=C[key];d.side=c["side"];d.at=c["at"];if(c.contains("lo")){d.lo=c["lo"];d.hi=c["hi"];d.range=true;}
  // the central dock pieces are 2 thick: a ship touching their far face docks to that face
  const V2 p=shipPos;if(key=="right"&&p.x>d.at){d.side="left";d.at+=2;}else if(key=="left"&&p.x<d.at){d.side="right";d.at-=2;}else if(key=="floor"&&p.y>d.at){d.side="ceiling";d.at+=2;}}
 const ShipExt e=shipExtents();V2 p=shipPos;
 if(d.side=="floor"||d.side=="ceiling"){p.y=d.side=="floor"?d.at-e.b-.01:d.at-e.t+.01;if(d.range)p.x=clamp(jsRound(p.x),d.lo-e.l+.01,d.hi-e.r-.01);}
 else if(d.side=="left")p.x=d.at-e.l+.01;else p.x=d.at-e.r-.01;
 shipVel={0,0};shipPos=p;setShipType(false);d.on=true;docked=d;}
void Ship::releaseDock(){const V2 n=dockNormal(docked.side);setShipType(true);shipPos={shipPos.x+n.x*.05,shipPos.y+n.y*.05};docked=Dock();undockCooldown=.8;toast("Undocked.");}
// The hull touching a dock piece berths there. Touching is Box2D's polygon contact (within twice the polygon skin,
// 0.02) between any piece of the hull's outside (shell cells and mounts, at the pose the zone handed back) and a
// dock piece.
void Ship::checkDock(){if(docked.on||undockCooldown>0)return;std::unique_ptr<Zone> own;Zone* z=outside;if(!z||z->id!=zone){own=std::make_unique<Zone>(zone,0,J::array(),J::object(),nullptr);z=own.get();}
 const FreeportLayout L=z->freeportLayout();std::vector<DockRect> pieces=L.docks;pieces.insert(pieces.end(),L.walls.begin(),L.walls.end());
 struct R{double x0,y0,x1,y1;};std::vector<R> hull;const double ox=shipPos.x,oy=shipPos.y;
 auto cell=[&](int x,int y){hull.push_back({ox+x-.5,oy+y-.5,ox+x+.5,oy+y+.5});};
 for(int x=bounds.l;x<=bounds.r;x++)for(int y:{bounds.t,bounds.b})cell(x,y);for(int y=bounds.t+1;y<bounds.b;y++)for(int x:{bounds.l,bounds.r})cell(x,y);
 for(auto& m:mounts){if(m.type=="turret_controller")continue;const V2 p=mountPoint(m),n=inward(m);const bool h=m.side=="top"||m.side=="bottom";const double hx=h?mountWidth(m)/2.0:.6,hy=h?.6:mountWidth(m)/2.0,cx=p.x-n.x*.65+ox,cy=p.y-n.y*.65+oy;hull.push_back({cx-hx,cy-hy,cx+hx,cy+hy});}
 for(auto& d:pieces)for(auto& h:hull){const double sx=std::max(d.x0-h.x1,h.x0-d.x1),sy=std::max(d.y0-h.y1,h.y0-d.y1);if(sx<=.02&&sy<=.02){snapDock(&d,"");toast("Docked. Thrust away from the dock to release.");return;}}}
bool Ship::shipClashes(V2 p)const{if(!otherShips)return false;Zone* z=outside;const std::vector<OtherShip> o=otherShips();const ShipExt e=shipExtents();
 for(auto& s:o)if(p.x+e.l-2<s.x+s.ext.r&&p.x+e.r+2>s.x+s.ext.l&&p.y+e.t-2<s.y+s.ext.b&&p.y+e.b+2>s.y+s.ext.t)return true;(void)z;return false;}
J Ship::exterior(bool keep){const bool placed=zonePlaced;if(!keep)zonePlaced=false;const ShipExt e=shipExtents();
 return {{"zone",zone},{"x",shipPos.x},{"y",shipPos.y},{"vx",shipVel.x},{"vy",shipVel.y},{"ext",{{"l",e.l},{"r",e.r},{"t",e.t},{"b",e.b}}},{"size",shipSize(bounds)},{"docked",docked.on},{"mass",shipStatic?0.0:shipMass},{"damping",shipDamping},{"placed",placed},{"noclip",shipNoclip}};}
// The zone hands this hull its pose every tick (a docked hull stays where the room put it).
void Ship::setPose(double x,double y,double vx,double vy,double kx,double ky){if(kx||ky)noteKick(kx,ky);if(docked.on)return;posePass=(posePass+1)%6;shipPos={x,y};shipVel={vx,vy};}
// A ship arriving in a world never appears inside another ship: it moves to a free spot nearby (a Freeport: the
// berth search).
bool Ship::clearSpawnSpot(){const V2 p0=shipPos;if(!shipClashes(p0))return false;std::unique_ptr<Zone> own;Zone* z=outside;if(!z||z->id!=zone){own=std::make_unique<Zone>(zone,0,J::array(),J::object(),nullptr);z=own.get();}
 bool found=false;V2 p;const ShipExt e=shipExtents();
 if(val(zoneDefHere(),"kind","")=="safe"){p=z->safeArrival(e,otherShips?otherShips():std::vector<OtherShip>());found=true;}
 else for(int k=1;k<40&&!found;k++){const double a=k*2.4,d=10+k*3;const V2 q{p0.x+jsmath::cos(a)*d,p0.y+jsmath::sin(a)*d};if(shipClashes(q))continue;
  bool solid=false;if(z->hasGrid){const double c[5][2]={{e.l,e.t},{e.r,e.t},{e.l,e.b},{e.r,e.b},{0,0}};for(auto& o:c)if(z->zoneSolid(q.x+o[0],q.y+o[1]))solid=true;}if(!solid){p=q;found=true;}}
 if(!found||shipClashes(p))return false;docked=Dock();setShipType(true);shipPos=p;shipVel={0,0};zonePlaced=true;return true;}
// The end of initialize: mass and drag follow the ship's size from the moment it loads; ships never load docked, and
// one outside the harbour or inside a pier (the layout may have changed since it was saved) moves to a free spot.
void Ship::arriveInZone(){updateShipMass();if(val(zoneDefHere(),"kind","")=="safe"){docked=Dock();setShipType(true);std::unique_ptr<Zone> own;Zone* z=outside;
  if(!z||z->id!=zone){own=std::make_unique<Zone>(zone,0,J::array(),J::object(),nullptr);z=own.get();}
  if(!z->freeportBerthOK(shipPos,shipExtents())){shipPos=z->safeArrival(shipExtents(),otherShips?otherShips():std::vector<OtherShip>());shipVel={0,0};}}}
}
namespace nd {
// ---- Travel ------------------------------------------------------------------------------------------------------------
Zone* Ship::zoneFor(const std::string& id){if(zoneProvider)if(Zone* z=zoneProvider(id))return z;if(outside&&outside->id==id)return outside;
 if(!ownZone||ownZone->id!=id)ownZone=std::make_unique<Zone>(id,0,J::array(),J::object(),mission);return ownZone.get();}
bool Ship::combatHere()const{return val(zoneDefHere(),"kind","")=="combat";}
bool Ship::anchored()const{if(val(zoneDefHere(),"kind","")!="safe")return false;for(auto& [k,t]:terrain)if(t.type=="anchor")return true;return false;}
// setupZone(true, arrival), the ship's side: never docked; the entry (or a random spot, or a berth), moved off any other
// ship; in a combat zone never inside rock.
void Ship::arrive(const std::string& arrival){zonePlaced=true;syncZoneData();Zone* z=zoneFor(zone);const J& def=zoneDefHere();const std::string kind=val(def,"kind","");
 z->rngOverride=[this]{return random();};const ShipExt e=shipExtents();const std::vector<OtherShip> others=otherShips?otherShips():std::vector<OtherShip>();
 docked=Dock();setShipType(true);const J* entry=kind=="combat"&&z->hasGrid&&z->grid.extra.contains("entry")?&z->grid.extra["entry"]:nullptr;
 V2 p;bool have=false;if(arrival=="random"){if(kind=="combat")have=z->randomArrival(e,others,p);else if(kind=="safe"){p=z->randomBerth(e,others);have=true;}}
 if(!have)p=entry?V2(val(*entry,"x",0.0),val(*entry,"y",0.0)):V2(0,kind=="combat"?0:-4);
 if(z->shipClashes(p,e,others)){V2 q;bool got=false;if(kind=="combat")got=z->randomArrival(e,others,q);else{q=z->safeArrival(e,others);got=true;}if(got)p=q;}
 shipPos=p;shipVel={0,0};
 if(kind=="combat"&&z->shipOverlapsRock(shipPos,e)){shipPos=entry?V2(val(*entry,"x",0.0),val(*entry,"y",0.0)):V2(0,0);shipVel={0,0};}
 z->rngOverride=nullptr;}
void Ship::travelZone(Crew& c,std::string to,std::string arrival){if(arrival.empty()&&data().zones.contains(to))arrival=val(zoneDef(to),"arrival","");
 if(!c.piloting){toast("Take the helm before travelling.");return;}
 if(!data().zones.contains(to)){const auto ps=zoneFor(zone)->zonePortals();if(ps.empty())return;to=ps[0].to;if(!data().zones.contains(to))return;}
 const J& tdef=zoneDef(to);if(val(tdef,"mission",false)||(tdef.contains("mission")&&tdef["mission"].is_object())){if(!(mission&&mission->active==to)){toast(val(tdef,"name",to)+" is a mission zone and is closed right now.");return;}}
 changeZone(to);arrive(!arrival.empty()?arrival:(combatHere()?data().raw.at("PORTAL_ARRIVAL").get<std::string>():"entry"));updateShipMass();
 const J& def=zoneDefHere();if(val(def,"mission",false)||(def.contains("mission")&&def["mission"].is_object()))addScore(data().raw.at("SCORE").at("missionEnter").get<double>());
 toast(val(def,"kind","")=="combat"?val(def,"name","")+" — "+val(def,"blurb","")+". Loaded RC turrets mine rock. Fly onto a cyan portal and press Q to leave.":"Arrived at "+val(def,"name","")+". "+val(def,"blurb",""));}
void Ship::usePortal(Crew& c){if(!c.piloting)return;if(anchored()){toast("A Freeport anchor is aboard: dismantle it to leave the Freeport.");return;}Portal q;double d=0;
 if(!zoneFor(zone)->nearestPortal(shipPos,q,d)||d>data().raw.at("PORTAL_RANGE").get<double>()){toast("Fly onto a cyan portal (see the minimap), then press Q.");return;}travelZone(c,q.to,"");portalCooldown=1;}
static std::string homeFreeport(const std::string& id){const J& H=data().raw.at("HOME_FREEPORT");return H.contains(id)?H[id].get<std::string>():data().startZone;}
// Sent home: a ship that stays critical for RETURN_SECONDS (or an empty one, which the server sends).
// War record (room-runtime): a ship towed home after staying critical in a combat zone was sunk there.
bool Ship::returnToFreeport(const std::string& reason){const std::string from=zone;const bool moved=towHome(reason);if(moved&&reason=="critical"&&zoneEvent)zoneEvent({{"type","sunk"},{"zone",from}});return moved;}
bool Ship::towHome(const std::string& reason){criticalFor=0;const std::string home=homeFreeport(zone);if(zone==home||val(zoneDefHere(),"kind","")=="safe")return false;const std::string was=val(zoneDefHere(),"name","");
 changeZone(home);arrive("random");updateShipMass();
 toastAll(reason=="critical"?"Your ship stayed critical for "+jsNum(data().raw.at("RETURN_SECONDS").get<double>())+" seconds and was towed back to "+val(zoneDefHere(),"name","")+".":"Your ship was returned from "+was+" to "+val(zoneDefHere(),"name","")+".");return true;}
void Ship::missionSendHome(){const std::string was=val(zoneDefHere(),"name","");changeZone(data().startZone);arrive("entry");updateShipMass();toastAll("The "+was+" mission closed. Your ship was returned to "+val(zoneDefHere(),"name","")+".");}
// The clock starts the moment the ship goes critical and keeps running (shields coming back do not stop it); only
// leaving the combat zone clears it.
void Ship::tickReturn(double dt){if(!combatHere()){criticalFor=0;return;}if(shipHP<=0||criticalFor>0){criticalFor+=dt;if(criticalFor>=data().raw.at("RETURN_SECONDS").get<double>())returnToFreeport("critical");}}
// combat.js tickZone, as a room on the server runs it (bots, zone loot and rounds live in the zone).
void Ship::tickZone(double dt){tickBotRespawnData(dt);portalCooldown=std::max(0.0,portalCooldown-dt);fireCooldown=std::max(0.0,fireCooldown-dt);tickTurrets(dt);
 // rounds leave for the zone the tick they are fired
 if(!shots.empty()){if(outside&&outside->fleet.has(roomId))outside->zsFire(roomId,shots);shots.clear();}
 tickHatches(dt);tickMissions(dt);}
void Ship::tickMissions(double dt){renameIn=std::max(0.0,renameIn-dt);tickReturn(dt);const J& def=zoneDefHere();
 const bool missionZone=val(def,"mission",false)||(def.contains("mission")&&def["mission"].is_object());if(mission&&missionZone&&mission->active!=zone)missionSendHome();refreshTreasureData();}
// A ship spawning on the server: in a Freeport at a random free spot (never docked), or towed to its home Freeport.
J Ship::spawnInFreeport(){criticalFor=0;if(val(zoneDefHere(),"kind","")!="safe"){changeZone(homeFreeport(zone));arrive("random");}
 else{docked=Dock();setShipType(true);Zone* z=zoneFor(zone);z->rngOverride=[this]{return random();};shipPos=z->randomBerth(shipExtents(),otherShips?otherShips():std::vector<OtherShip>());z->rngOverride=nullptr;shipVel={0,0};zonePlaced=true;}
 updateShipMass();return {{"zone",zone},{"x",shipPos.x},{"y",shipPos.y}};}
}
