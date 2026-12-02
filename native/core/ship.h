#pragma once
#include "physics.h"
#include "rules.h"
#include "zone.h"
#include <functional>
#include <memory>
#include <set>
// A ship: its interior (tiles, the hull shell, the collision skin, crew bodies) and the rules that act on them.
// Ported from dist/game.js (initialize, rebuildShell, addBlock, addTerrain, syncSkin, cellLoops, unitCell, doorBox,
// playerFilter, clampToLadder, step), dist/modules/controller.js (stepController) and server/room-runtime.js
// (newCrew, crewBody, serverCrewStep, serverCrewAfterStep). Stage 2: what crew movement needs; the rest follows.
namespace nd {
// Collision categories (game.js): 1 tiles/hull, 2 crew, 4 walkways, 8 items, 16 nets, 32/64/128 crew ranks,
// 256 doors, 512 machines' cargo probes.
enum : uint16_t {CAT_TILE=1,CAT_CREW=2,CAT_WALKWAY=4,CAT_ITEM=8,CAT_NET=16,DOOR_BIT=256};
uint16_t rankBit(const std::string& rank);
struct Block{int x=0,y=0,rotation=0;b2Fixture* f=nullptr;double hp=100;};
// A placed piece. Grid pieces sit at integer x,y; physics machines (fabricators, recyclers, comms stations) have a
// fixture-less static body and an id (their key), with x,y the top-left cell centre following that body.
struct Tile{std::string type,id;double x=0,y=0;int rotation=0;b2Fixture* f=nullptr;b2Body* body=nullptr;std::string access;J extra=J::object();double hp=100;bool hpSet=false;   // hpSet: a machine's health is saved only once it has one
 V2 mpos;            // a physics machine's centre (kept in doubles, as the JavaScript did: machines never move)
 int ix()const{return (int)x;}int iy()const{return (int)y;}};
// A hull attachment (thruster, turret, starter thruster/RC, ejector, turret controller): its side and first tile.
struct Mount{std::string type,kind,side,ammoType="ammo";J burnKind;bool starterRC=false,hasThrust=false;double active=0;V2 thrustDirection;int at=0,rotation=0;double hp=100,fuelItems=0,explosiveItems=0,burnRemaining=0,ammo=0;J extra=J::object();
 // turret state while firing (combat.js): reload, a wave's delayed shot, a burst under way, recoil and aim for drawing
 double reload=0,waveIn=0,recoilUntil=0,aimAngle=0,burstLeft=0,burstTimer=0,cooldown=0,flash=0;bool waving=false,aimed=false;V2 waveAim,burstDir;
 // The JavaScript mount object's own keys, in order (what a page's snapshot record of it holds): the saved record's
 // (less rotation) or mountAt's, then each field the game has set since (noteMountKeys).
 std::vector<std::string> keys;J savedRaw=J::object();bool hasActive=false,hasReload=false,hasWave=false,hasRecoil=false,hasBurst=false;};
struct Keys{bool w=false,a=false,s=false,d=false,up=false,down=false,left=false,right=false,space=false,shift=false;
 static Keys from(const J& k);bool moveRight()const{return d||right;}bool moveLeft()const{return a||left;}bool upKey()const{return w||up;}bool downKey()const{return s||down;}};
struct Crew{std::string id,name,rank="guest";b2Body* body=nullptr;Keys keys;bool climbing=false,piloting=false,jumpWas=false,grounded=false,noclip=false,admin=false,sandbox=false;
 double ladderX=0,ladderCooldown=0,jumpTime=0,inputAge=0;int facing=1;std::string manning;
 // the five hands (game.js slots/stackCounts: an empty slot is "")
 std::string slots[5]={"wrench","","","",""};int counts[5]={1,0,0,0,0};int selected=0;std::string tool="walk";
 V2 mouse{0,0};bool mouseActive=true;   // the aim, in ship coordinates
 int buildRotation=0;J buildJob;bool pusherPull=false,pusherHeld=false;std::string activeFab;
 J pusherVisual;double shredReady=0;
 std::vector<std::string> notices;
 // what this member's page was last sent (room-runtime snapshotOwn): lists by id, tiles, machines and turrets, mined rock
 struct Sent{bool has=false;std::string scope;std::vector<std::string> ids;std::unordered_map<std::string,std::string> map;};
 Sent itemsSent,lootSent;   // Sent.ids: the Map's keys, in order
long itemsPass=0,lootPass=0;
 bool blocksHas=false;std::string blocksSent;struct ListSent{bool has=false;std::string keys;std::vector<std::string> json;};ListSent terrainSent,mountsSent;
 bool minedHas=false;std::string minedZone;double minedSeed=0;size_t minedCount=0;};
// A loose stack aboard (cargo.js spawnItem).
struct Item{std::string type;b2Body* body=nullptr;int count=1;double grace=0,stuck=0;J intakeFrom=J(J::value_t::discarded);   // discarded: never set (JavaScript undefined)
 long nid=0;bool taken=false;};
// An expando box (cargo.js spawnBox): one item type, grows a quarter tile per 64 items.
struct Box{b2Body* body=nullptr;b2Fixture* fixture=nullptr;double size=2;J materials=J::object();};
struct Ship{
 Bounds bounds;struct{int x=1,y=2,rotation=0;}helm;
 J effects=J::array();
 J hullHP=J::object();                // damaged hull tiles ("x,y" → health %), from combat
 std::unordered_map<long long,std::vector<Item*>> itemGrid;   // loose items by 2×2 cell while loaders look (tickLoaders)               // short-lived visual effects (build flashes, labels), sent to the crew
 V2* placingAim=nullptr;             // a delayed build places where it was aimed when it began
 std::unique_ptr<World> inside=std::make_unique<World>(V2(0,20));b2Body* interior=nullptr;b2Body* skinBody=nullptr;bool skinDirty=true;
 std::vector<b2Fixture*> shell;
 OMap<std::string,Block> blocks;OMap<std::string,Tile> terrain;std::vector<Mount> mounts;int machineSeq=0;
 OMap<std::string,Crew> crew;
 std::vector<std::unique_ptr<Item>> items;std::vector<std::unique_ptr<Box>> boxes;
 V2 shipPos{0,0};                       // the hull's position in its zone (the exterior arrives in a later stage)
 J savedStacks;                         // the saved hands, for the first crew member to join (game.js keeps them on the ship)
 double clock=0,safetyTimer=0;int mergePass=0;long liveSeq=0;
 Crew* actor=nullptr;                   // whose action is being applied (their notices), else everyone's
 explicit Ship(const J& saved);
 ~Ship();
 // tiles
 b2Fixture* fixture(const b2Shape& shape,float friction,uint16_t cat=CAT_TILE,uint16_t mask=0xffff,float density=0);
 void rebuildShell();
 void addBlock(int x,int y,int rotation);
 Tile* addTerrain(const std::string& type,int x,int y,int rotation);
 bool interiorCell(int x,int y)const{return x>bounds.l&&x<bounds.r&&y>bounds.t&&y<bounds.b;}
 const Tile* terrainAt(int x,int y)const;
 std::vector<const Tile*> terrainOfType(const std::string& type)const;
 void syncSkin();
 // crew
 Crew& newCrew(const std::string& id,const std::string& name);
 void spawnKit(Crew& c);
 b2Body* makeCrewBody(uint16_t cat);
 b2Body* spare=nullptr;          // the body the next first crew member takes (game.js keeps one player body always)
 void removeCrew(const std::string& id);
 void setRank(const std::string& id,const std::string& rank);
 void stepController(Crew& c,double dt);
 void clampToLadder(Crew& c);
 void tick(double dt);
 J crewState()const;
 // notices (room-runtime notify/toast)
 void toast(const std::string& text);void toastAll(const std::string& text);
 // hands (game.js carried/addCarried/selectSlot/setTool, cargo.js takeItem/giveItem/moveStack/refund)
 int carried(const Crew& c,const std::string& type)const;
 int addCarried(Crew& c,const std::string& type,int count);
 void takeItem(Crew& c,const std::string& type,int count);
 int giveItem(Crew& c,const std::string& type,int count);
 void selectSlot(Crew& c,int n);
 void moveStack(Crew& c,int from,int to,bool split);
 void refund(Crew& c,const std::string& type,const V2* p);
 // loose items (cargo.js)
 Item& spawnItem(const std::string& type,V2 p,V2 velocity,int count);
 void scatter(const std::string& type,int count,V2 p,J intakeFrom=J());
 void dropItem(Crew& c,bool split);
 void destroyItem(size_t index);
 void mergeTouchingCargo();
 void wakeCargoNear(V2 p,double radius);
 // expando boxes (cargo.js)
 Box& spawnBox(V2 p,const J& materials);
 bool boxSpace(V2 p,double size,const Box* ignore,bool growing,const Crew* standing)const;
 bool resizeBox(Box& b);
 int boxInsert(Box& b,const std::string& type,int n);
 Box* boxAt(V2 p);Box* boxNear(V2 p,double pad);
 std::vector<std::pair<int,int>> helmCells()const;
 // mounts (game.js)
 static int mountWidth(const Mount& m){return m.type=="starter"?1:3;}
 V2 mountPoint(const Mount& m,const Bounds* b=nullptr)const;
 static V2 inward(const Mount& m);
 const Mount* mountHit(V2 c)const;
 bool mountAt(V2 c,const std::string& type,Mount& out)const;
 bool mountValid(const Mount& m,const Bounds* b=nullptr,const Mount* ignore=nullptr)const;
 static std::string mountItem(const Mount& m);
 // physics machines and standing pieces (game.js)
 Tile& spawnMachine(const std::string& type,V2 p,const J& fields,const std::string& id);
 void syncMachines();
 bool machineSpace(const std::string& type,V2 p,const Crew* standing)const;
 bool fabFits(int x,int y,bool checkSupport,const std::string& type)const;
 const Tile* machineOnTop(int x,int y)const;
 bool supportsMachine(int x,int y)const;
 const Tile* spawnPointFor(const std::string& rank);
 std::vector<std::pair<int,int>> terrainCells(const Tile& t)const;
 // safeguards.js
 bool solidCell(int x,int y,bool cargo)const;
 V2 safeCell(V2 p,bool cargo)const;
 bool wedgedInSolid(b2Body* b)const;
 static uint16_t skinMaskOf(b2Fixture* f){auto p=f->GetUserData().pointer;return p?(uint16_t)(p&0xffff):f->GetFilterData().maskBits;}
 void rescueBody(b2Body* b,bool cargo);
 int mergeLooseStacks();
 void tickSafeguards(double dt);
 void tickHullLeaks();
 void tickTrashDecay(double dt);
 // building and the click (construction.js, game.js edit/interact)
 V2 localMouse(const Crew& c)const;std::pair<int,int> cursorCell(const Crew& c)const;
 void actionEffect(double x,double y,const std::string& color,const std::string& label,const Crew& c);
 bool rayBlocked(const Crew& c,V2 cell,b2Fixture* ignore,double ox,double oy);
 bool buildBlocked(const Crew& c,V2 cell,b2Fixture* ignore);
 std::vector<std::pair<int,int>> footprintCells(const std::string& t,int x,int y,int r)const;
 std::pair<int,int> buildAnchor(const std::string& t,V2 m,const Crew& who)const;
 std::pair<int,int> buildCell(const std::string& t,const Crew& c)const;
 double supportTopBelow(double x0,double x1,double yFrom)const;
 bool placementPoint(std::pair<int,int> c,const std::string& type,const Crew& who,V2& out)const;
 std::string cellTaken(int x,int y,bool ignoreHelm)const;
 std::string validity(std::pair<int,int> c,const std::string& t,Crew& who);
 bool beginBuild(Crew& c,std::pair<int,int> cell,std::string t);
 void tickBuild(Crew& c,double dt);
 void commitBuild(Crew& c,std::pair<int,int> cell,const std::string& t,int rotation);
 void resizeCut(Crew& c,std::pair<int,int> cell,bool grow);
 void load(const J& saved);
 void reloadAfterResize(const J& r);          // initialize (game.js): everything from a saved ship, in a fresh interior world
 void rebuildMounts();
 void dropContents(Tile& t,V2 p);
 void dropMachine(const std::string& key,Crew& who);
 void removeAt(Crew& c,std::pair<int,int> cell);
 bool setDoorAccess(Tile& t,const std::string& access);
 b2Fixture* makeDoorFixture(int x,int y,int r,const std::string& access);
 void rotateSelection(Crew& c);
 bool nearHelm(const Crew& c)const;void recover(Crew& c);void takeHelm(Crew& c);
 double fabDistance(const Crew& c,const Tile& f)const;bool fabInSight(Crew& c,const Tile& f);bool fabReach(Crew& c,const Tile* f);Tile* nearFab(Crew& c);void openCraft(Crew& c,Tile* fab);
 std::vector<const Mount*> controlledTurrets(const Mount& ctrl)const;bool toggleController(Crew& c);
 void ejectTurretAmmo(Crew& c,Mount& m);
 void interact(Crew& c);bool pickupAt(Crew& c,V2 p);bool useBox(Crew& c,V2 p);void edit(Crew& c);void secondaryAt(Crew& c,std::pair<int,int> cell);
 // machinery (machinery.js, hatches.js)
 struct Beam{V2 d;double length;b2Body* hit;};
 Tile* activeFabOf(Crew& c);
 void transferMaterial(Crew& c,std::string type,bool eject);void clearQueue(Crew& c);bool craft(Crew& c,const std::string& t,int count);void tickFabricators(double dt);
 void loadThruster(Crew& c,std::pair<int,int> cell,std::string type);double burn(Mount& m,double dt,double power);
 bool configureHatch(Crew& c,std::pair<int,int> cell,const J& mode,const J& list,bool pull,bool requireOutput);
 std::vector<std::string> objectInventory(b2Body* body);std::string pusherModeFor(Tile& t,b2Body* body);bool configurePusher(Crew& c,std::pair<int,int> cell,const J& o);
 bool beamPasses(b2Fixture* f,b2Vec2 pt,V2 d);Beam pusherBeam(Tile& t);void tickPushers(double dt);void pushAt(Crew& c,V2 p,double dt);
 std::vector<std::pair<int,int>> loaderInputCells(const Tile& t,std::pair<int,int> c)const;bool loaderTake(Tile& t,std::pair<int,int> c,J& got);std::vector<Item*> nearbyItems(const Tile& t,const std::vector<std::pair<int,int>>& cells);
 int loaderGive(Tile& t,std::pair<int,int> c,J& stack);bool loaderDrop(Tile& t,const J& stack,std::pair<int,int> output,std::pair<int,int> input);void tickLoaders(double dt);
 bool startRecycle(Tile& f,const std::string& type,int count);void finishRecycle(Tile& f);void dropRecycled(Tile& f,const J& st);void tickRecyclers(double dt);void recycleCarried(Crew& c,Tile& f);
 bool shredAt(Crew& c,V2 p);void repairAt(Crew& c,std::pair<int,int> cell);const Tile* nearComms(V2 p)const;bool commsCheck(const std::string& id);bool launchCargo(Mount& m,const std::string& type,int count);
 // ---- the exterior (game.js piloting and docking, room-runtime.js's zone link; stage 7)
 std::string zone;                 // the zone this ship is in
 struct Dock{bool on=false;std::string side;double at=0,lo=0,hi=0;bool range=false;};
 Dock docked;                      // berthed in a Freeport (the hull is then static)
 bool shipStatic=false;            // ship.getType()==='static'
 V2 shipVel;double shipMass=0,shipDamping=.15,undockCooldown=0;bool zonePlaced=false,shipNoclip=false;
 using Push=ShipPush;std::vector<Push> shipForces,shipImpulses;
 struct Kick{int n=0;double x=0,y=0;};Kick shipKick;int posePass=0;
 Zone* outside=nullptr;            // the zone's shared world (the bus sets it)
 std::function<std::vector<OtherShip>()> otherShips;   // occupiedByShips (the bus's other ships in this zone)
 const J& zoneDefHere()const;
 ShipExt shipExtents()const;
 double fixtureMass()const;        // planck's mass of the hull's own fixtures (shell and mounts), as resetMassData gives it
 void updateShipMass();
 void setShipType(bool dynamic);
 V2 thrusterDirection(const Mount& m,V2 requested)const;
 void pilot(Crew& c,double dt);
 static V2 dockNormal(const std::string& side);
 void snapDock(const DockRect* rect,const std::string& side);
 void releaseDock();
 void checkDock();
 bool shipClashes(V2 p)const;
 J exterior(bool keep);
 void setPose(double x,double y,double vx,double vy,double kx,double ky);
 void noteKick(double dx,double dy){shipKick.n++;shipKick.x+=dx;shipKick.y+=dy;}
 bool clearSpawnSpot();
 // ---- travel (zones.js setupZone's arrival, travelZone, usePortal; missions.js tow home; room-runtime spawnInFreeport)
 std::function<Zone*(const std::string&)> zoneProvider;   // the bus's shared world for a zone
 Zone* zoneFor(const std::string& id);std::unique_ptr<Zone> ownZone;
 double portalCooldown=0,fireCooldown=0;
 bool combatHere()const;
 bool anchored()const;
 void arrive(const std::string& arrival);
 void travelZone(Crew& c,std::string to,std::string arrival);
 void usePortal(Crew& c);
 bool returnToFreeport(const std::string& reason);bool towHome(const std::string& reason);
 void missionSendHome();
 void tickReturn(double dt);
 void tickMissions(double dt);
 void tickZone(double dt);
 J spawnInFreeport();
 const MissionState* mission=nullptr;   // the bus's schedule
 void arriveInZone();              // initialize's last part: a ship loading in a Freeport is never docked, and is moved off a pier
 // ---- shields, damage, score and the tow home (combat.js, missions.js; stage 7b)
 double shipHP=0,lastShieldHit=-99,boosterLeft=0,boosterTotal=6,criticalFor=0,renameIn=0;int shipScore=0;std::string shipName,roomId;
 std::set<std::string> brokenHull;
 std::vector<double> dice;size_t diceAt=0;   // tests may script the dice
 int maxHP()const{return shipMaxHP(bounds);}
 void addScore(double n);
 struct Hit{Block* b=nullptr;Tile* t=nullptr;Mount* m=nullptr;std::string key;explicit operator bool()const{return b||t||m;}};
 Hit hitAtCell(int x,int y);
 Crew* boundCrew();            // whoever the JavaScript had bound last (the room's player): for effects' origin
 void effectAt(double x,double y,const std::string& color,const std::string& label);
 void addWorldLoot(const std::string& type,V2 p,int count,V2 v);   // loot thrown out of the ship joins its zone
 void breakShipTile(Hit h,const std::string& kind);
 void hitShipTile(Hit h,const std::string& kind,double amount);
 bool shrinkFromDamage(const std::string& side);
 void critCargoHit(V2 point);
 bool damageShip(double amount,V2 point,const V2* dir,V2* exit);
 J pierceShip(double amount,V2 a,V2 b);
 void hullEntryHit(V2 point);
 // turrets (combat.js: RC fire in waves, controllers and manned burst/auto turrets); rounds leave for the zone
 std::vector<Shot> shots;
 // hatches draw zone loot in; ejectors throw stacks out (machinery.js)
 void ejectCarried(Crew& c,Mount& m);void tickEjectors(double dt);void tickHatches(double dt);
 struct Aim{V2 at,dir;};
 bool turretAim(const Mount& m,V2 aim,Aim& out)const;
 std::vector<std::pair<Mount*,double>> waveOrder(std::vector<Mount*> list,V2 aim);
 void fireRC(Crew& c);void fireMountRound(Mount& m,V2 dir);void fireRound(const std::string& type,V2 at,V2 dir);
 Mount* mannedTurret(const std::string& k);bool manTurret(Crew& c,Mount& m);bool canPull(const Mount& m,V2 aim)const;void pullTrigger(Mount& m,V2 aim,double delay);
 void controllerFire(Crew& c);void tickTurrets(double dt);
 // what the zone asks of this ship (room-runtime.js zoneDamage, pvpHit, zonePierce, addZoneScore, missionNotice)
 double lastHitNotice=-99;
 J zoneDamage(double amount,V2 lp,const V2* dir);
 J pvpHit(double amount,V2 lp,V2 dir,const std::string& ammo,const std::string& shooter);
 void tickBooster(double dt);void tickShields(double dt);void useBooster(Crew& c);void applyBooster(Crew& c);
 // ---- the room (room-runtime.js): durable state, snapshots for pages, the view other ships get, moving shards
 J missionState;                   // the ship's own copy of the mission schedule (saved with it; the bus runs the real one)
 J zoneData=J::object();          // per zone visited: its seed, mined rock, regeneration timers (saved with the ship)
 std::function<const ZoneRecord*(const std::string&)> authoritative;   // the bus's record of a combat zone
 std::string boundId;              // the crew member the JavaScript room had bound last (its globals: slots, player…)
 J zoneSnapshotCache;std::function<J()> zoneSnapshot;   // this ship's zone, as pages see it (zsSnapshot, once a tick)
 int botPass=0;
 Crew* bound();
 void noteMountKeys();J mountRecord(const Mount& m)const;
 // setupZone's bookkeeping of zoneData[zone]. initial: as initialize ran it, before room-runtime.js was loaded (the
 // bots table is laid out; the save's zone loot came into the room's own copy of the zone, which room-runtime.js then
 // emptied); zoneUnwrapped: as serverRegenerate runs it (without room-runtime's wrapper).
 void syncZoneData(bool initial=false);bool zoneUnwrapped=false;
 void tickBotRespawnData(double dt);   // tickBotRespawn on the room's own bots table
 J& snapshotZoneData();            // zones.js snapshotZone: this zone's record as it stands
 void changeZone(const std::string& to){snapshotZoneData();zone=to;}
 void refreshTreasureData();       // refreshTreasure's record of how much treasure the zone holds
 bool remoteMined(const std::string& rockId);void setRegenTimer(double t,double reset);
 std::function<void(const J&)> zoneEvent;   // what the room asks of the bus (regenRequest, missionStart, endmission, treasure, sunk)
 void regenerateZone();void serverRegenerate(double seed);
 // The room's own copy of the zone's boulders (a room never steps its copy of a combat zone, so they stay where the
 // zone was decorated): worked out when first needed, from what setupZone decorated with.
 J localBoulders=J::array();bool localBouldersDue=false;double lbSeed=0;J lbMined,lbSaved;std::string lbZone;
 J fullState();                    // game.js state()
 J durableState();J migrationState();void adoptState(const J& o);
 J exteriorLayout();J exteriorMachines();J exteriorLive();J exteriorCrew();
 struct Shared{std::string json;J zone,mined;double seed=0;J blocks;std::string blocksJSON;struct L{J list;bool keyed=false;std::string keys;std::vector<std::string> json;};L terrain,mounts;
  struct Recs{J recs=J::array();std::vector<std::string> json;};Recs items,loot;};
 Shared snapshotShared();J snapshotOwn(const std::string& id,const Shared& sh);J snapshot(const std::string& id);J snapshotPass(const std::vector<std::string>& ids);
 bool renameShip(const std::string& name);void setName(const std::string& name);
 // commands (room-runtime command): the parts ported so far
 void command(const std::string& id,const J& msg);
 Tile* fabFor(Crew& m,const J& msg);
 J state()const;   // the durable parts ported so far, in game.js state() form
 double random();  // the core's own dice (xorshift, seeded per ship)
 uint64_t seed=0x9e3779b97f4a7c15ull;
};
int stackLimit(const std::string& type);
std::string nameOf(const std::string& type);
std::string physicsMachineType(const std::string& t);
bool placeable(const std::string& t);
J recycleYield(const std::string& type,int count);
bool hatchAllows(const Tile& t,const std::string& type);
std::set<std::string> fabIngredients(const Tile& f);
// game.js fixItemType / fixMaterials: unknown types dropped, blank ones read as standard ammo ("" = dropped).
std::string fixItemType(const std::string& t);
J fixMaterials(const J& m);
std::vector<std::vector<std::pair<double,double>>> cellLoops(const std::vector<std::pair<int,int>>& cells);
}
