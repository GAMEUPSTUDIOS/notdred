#pragma once
#include "zonegen.h"
#include "rules.h"
#include <functional>
#include <memory>
#include <unordered_set>
// A zone: what is outside the ships — rock (cell records and greedy-merged 8×8 chunk bodies), the Freeport harbour
// (docks, walls, cut corners) or a combat zone's edge, portals, boulders and loose loot, in one Box2D world per zone.
// Ported from dist/modules/zones.js (setupZone's zone side, decorateZone, portals, arrivals, the Freeport layout),
// dist/modules/missions.js (treasure ranks) and the terrain hashes of dist/game.js. The ships, bots, rounds and the
// zone's step follow in stage 7 (server/zone-runtime.js, combat.js).
namespace nd {
// game.js terrainHash / finchNoise (through V8's sin, so every cell gets the kind the JavaScript gave it).
double terrainHash(double x,double y);
double finchNoise(double x,double y);
// A ship's outline in its own frame (game.js shipExtents: the hull plus its attachments).
struct ShipExt{double l=-5.5,r=5.5,t=-4.5,b=3.5;};
// Another ship in the zone, as arrivals see it (occupiedByShips).
struct OtherShip{double x=0,y=0;ShipExt ext;};
// The bus's record of a combat zone (zone-bus.cjs zones): its seed, mined rock, regeneration timers.
struct ZoneRecord{std::string id;double seed=0;std::vector<std::string> mined;std::unordered_set<std::string> minedSet;int total=0;double regenIn=NAN,resetIn=NAN,mineable=0;};
// The server-wide mission schedule (the zone bus keeps it; missions.js reads it).
struct MissionState{std::string active;double endsIn=0,nextIn=0,elapsed=0,cleared=0;int index=0;bool clearedOut=false,hasCleared=false,hasClearedOut=false;
 J toJSON()const{J o={{"active",active.empty()?J():J(active)},{"endsIn",endsIn},{"nextIn",nextIn},{"elapsed",elapsed},{"index",index}};if(hasCleared)o["cleared"]=cleared;if(hasClearedOut)o["clearedOut"]=clearedOut;return o;}};
struct Rock{std::string id,chunk,kind;double x=0,y=0,hp=0,maxhp=0;bool ore=false;};
struct RockChunk{std::unordered_set<std::string> cells;b2Body* body=nullptr;bool dirty=false;};
struct Portal{std::string to;double x=0,y=0;bool mission=false;};
struct Boulder{std::string id;b2Body* body=nullptr;double r=0;bool sentRest=false;};
struct WorldLoot{std::string type;int count=1;b2Body* body=nullptr;double grace=0;long nid=0;};
// A round in flight (combat.js shots): fired by a ship (owner: its room id), moved and resolved by the zone.
struct Shot{std::string type;V2 p,v;double life=0,maxLife=0,damage=NAN,pierceDamage=0;int bounces=0;bool frag=false,selfArmed=false;std::string owner,inside,passed;};
// A push on a hull, in ship coordinates (room-runtime records thrust and knocks this way for the zone).
struct ShipPush{double fx=0,fy=0,px=0,py=0;};
// What a ship's room tells its zone each tick (room-runtime exterior()).
struct ShipInfo{double x=0,y=0,vx=0,vy=0;ShipExt ext;double size=0,mass=0,damping=NAN;bool docked=false,noclip=false;std::string name;};
// A ship's hull in the zone's world (server/zone-runtime.js fleet): one box over its outline.
struct FleetShip{std::string id,name;b2Body* body=nullptr;ShipExt ext;double size=0,mass=100,damping=.55,kx=0,ky=0;bool docked=false,noclip=false;std::vector<ShipPush> forces,impulses;};
// A bot (combat.js): its body, health, home, and what it is thinking and firing.
struct Bot{std::string species;int index=0;b2Body* body=nullptr;double hp=0,maxhp=0,fire=0,pathTimer=0,contactCd=0,volleyClock=0,plan=0;V2 home;std::vector<V2> path;
 bool hasBest=false,visible=false,hasGoal=false,hasToward=false;V2 best,goal,toward;int thinkIn=0;std::string role;struct Volley{double at,a;};std::vector<Volley> volley;};
// A bot's round (combat.js enemyShots): flies under gravity, hits hulls (critical hulls let it in).
struct EnemyShot{V2 p,v;double drawFrom=0,life=0,damage=0;std::string type,through,inside;bool hasThrough=false,hasInside=false;b2Body* owner=nullptr;};
// What a zone asks of the ships in it (server/zone-bus.cjs sim hooks): damage, PvP hits, rounds inside critical hulls,
// score, notices, mined rock.
struct ZoneHost{std::function<J(const std::string&,double,V2,const V2*,const std::string&)> damage;std::function<J(const std::string&,double,V2,V2,const std::string&,const std::string&)> pvpHit;
 std::function<J(const std::string&,double,V2,V2)> pierce;std::function<void(const std::string&,double)> score;std::function<void(const std::string&)> toast;std::function<void(const std::string&,double)> mined;};
// What a body in the zone's world is (the planck userData the JavaScript kept on each).
struct BodyTag{enum Kind{none,chunk,bot,ghost,boulder,loot}kind=none;std::string id;int index=0;};
struct DockRect{double x0,y0,x1,y1;std::string part;};
struct FreeportLayout{double w=0,h=0;std::vector<DockRect> docks,walls;std::vector<std::pair<V2,V2>> corners;};
struct Zone{
 std::string id;const J* def=nullptr;double seed=0;std::unordered_set<std::string> mined;
 J st=J::object();                       // zoneData[id]: saved boulders, treasure
 bool hasGrid=false;ZoneGrid grid;
 std::unique_ptr<World> world;b2Body* dockBody=nullptr;b2Body* edge=nullptr;
 OMap<std::string,Rock> rocks;OMap<std::string,RockChunk> rockChunks;
 std::vector<Boulder> boulders;std::vector<std::unique_ptr<WorldLoot>> worldLoot;
 const MissionState* mission=nullptr;   // the schedule this zone reads (null: none running)
 std::vector<double> dice;size_t diceAt=0;uint64_t rng=0x2545f4914f6cdd1dull;
 std::function<double()> rngOverride;   // a ship placing itself in this zone rolls its own dice (the room's Math.random)
 // mined: rock ids already gone; saved: {boulders:[…], loot:[…]} kept from before (zoneData)
 // withActors=false: the bots are placed later (setupDungeonActors), once the bus has wired the zone's hooks
 Zone(const std::string& id,double seed,const J& mined,const J& saved,const MissionState* mission,bool withActors=true);
 bool withActors=true;
 ~Zone();
 bool combat()const;
 const J& gen()const;
 double random();                        // the zone's dice (tests may script them: dice)
 // ---- rock
 std::string rockChunkOf(double x,double y)const;
 void buildRockChunk(const std::string& k);
 bool removeRock(const std::string& id,bool rebuild=true);
 void rebuildDirtyRockChunks();
 std::string rockAtHit(V2 point,V2 dir)const;
 bool zoneSolid(double x,double y)const;
 // ---- portals
 std::vector<Portal> zonePortals();
 bool nearestPortal(V2 p,Portal& out,double& distance);
 // ---- arrivals
 bool shipOverlapsRock(V2 p,const ShipExt& e)const;
 bool shipClashes(V2 p,const ShipExt& e,const std::vector<OtherShip>& others)const;
 bool randomArrival(const ShipExt& e,const std::vector<OtherShip>& others,V2& out);
 FreeportLayout freeportLayout()const;
 bool insideFreeport(double x,double y,double m=0)const;
 bool freeportBerthOK(V2 p,const ShipExt& e)const;
 bool freeportFits(V2 p,const ShipExt& e);
 V2 randomBerth(const ShipExt& e,const std::vector<OtherShip>& others);
 V2 safeArrival(const ShipExt& e,const std::vector<OtherShip>& others);
 // ---- contents
 WorldLoot& addWorldLoot(const std::string& type,V2 p,int count,V2 velocity);
 Boulder& addBoulder(const std::string& id,V2 p,double a,double r);
 J boulderState(bool all);
 J rockHealth();J zsSnapshot();int zsSnapN=0;long zsLootSeq=0;long snapTick=-1;J snap;   // what pages see of the zone (zone-runtime.js zsSnapshot)
 struct Exposed{Rock* r;V2 open;int dx,dy;};
 std::vector<Exposed> exposedRocks();
 // ---- the fleet (server/zone-runtime.js): every ship's hull in this zone
 OMap<std::string,FleetShip> fleet;double clock=0;
 void shipBox(FleetShip& f);
 void shipNoclipApply(FleetShip& f);
 bool zsAddShip(const std::string& id,const ShipInfo& s);
 bool zsRemoveShip(const std::string& id,ShipInfo* out=nullptr);
 void zsUpdateShip(const std::string& id,const ShipInfo& s);
 void zsPlaceShip(const std::string& id,const ShipInfo& s);
 void zsForces(const std::string& id,std::vector<ShipPush> forces,std::vector<ShipPush> impulses);
 bool zsShip(const std::string& id,ShipInfo& pose,double& kx,double& ky);
 void zsStep(double dt);
 void zsRegenerate(double seed);   // a new layout: every ship in the zone kept where it is
 void mergeTouchingLoot();int mergePass=0;
 std::vector<Shot> shots;
 void zsFire(const std::string& id,const std::vector<Shot>& list);
 J zsClaimLoot(const std::string& id,V2 hp,const std::function<bool(const std::string&)>& allow);
 void zsAddLoot(const std::string& type,double x,double y,int count,double vx,double vy,double grace=2);
 // ---- combat (combat.js, the zone's side; server/zone-runtime.js)
 ZoneHost host;std::unordered_map<b2Body*,BodyTag> tags;OMap<std::string,bool> hurtRocks;   // rock that has taken damage (snapshots show its health)
 std::vector<std::unique_ptr<Bot>> bots;std::vector<EnemyShot> enemyShots;bool botsPaused=false;std::string scoreOwner;long zsTick=0;FleetShip* target=nullptr;
 BodyTag tagOf(b2Body* b)const{auto it=tags.find(b);return it==tags.end()?BodyTag():it->second;}
 std::vector<Bot*> allBots();Bot* findBot(const std::string& sp,int index);
 void setupDungeonActors();Bot* spawnBot(const std::string& species,const J* saved,int index);Bot* spawnBotAt(const std::string& species,V2 p,int index);
 void damageBot(double amount,const std::string& species,int index);void wakeSeeker(const std::string& id);void tickBotRespawn(double dt);
 bool nearAnyShip(V2 q,double r);bool nearPortal(V2 p,double r,Portal* out=nullptr);
 bool botTouchingShip(Bot& bot);std::vector<V2> botPath(V2 from,V2 to);bool cellPath(V2 from,const V2* to,const std::function<bool(int)>& stopAt,std::vector<V2>& out);bool escapeRoute(V2 target,std::vector<V2>& out);
 void botThink(Bot& bot,double dt,bool shipSafe);void seekerThink(Bot& bot,const J& def,double dt,V2 p,V2 target,double dist);bool botSees(V2 p,V2 target);void botAct(Bot& bot,const J& def,V2 p,V2 target,double dist,bool visible,double dt);
 void addScore(double n);void toastAll(const std::string& m);
 void mineRock(const std::string& id,double roll);
 double shotDamage(const Shot& s)const;void shotImpulse(const Shot& s,b2Body* body,double mass,double scale);void tickShots(double dt);void zsEnemyShots(double dt);
 bool shotLeftOwner(const Shot& s);std::string shotInside(Shot& s,V2 next,double amount);
 // ---- treasure (missions.js)
 const std::vector<std::string>& treasureRanks();
 int treasureTarget()const;
 void refreshTreasure();
private:
 void setup();
 void decorateZone();
 bool portalsMade=false;std::vector<Portal> portalList;bool hasMissionSpot=false;V2 missionSpot;
 bool ranksMade=false;std::vector<std::string> ranks;
};
}
