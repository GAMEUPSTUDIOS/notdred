// The room (server/room-runtime.js with game.js state() and zones.js snapshotZone): the ship's durable state, the
// snapshots its crew's pages get (the shared part once a pass, each member's own part with what changed for them),
// what other ships see of it, moving it between shards, and its record of each zone it has been in. Ported one for
// one; JSON text is written as JSON.stringify writes it (jsJSON), JavaScript's undefined as a discarded value.
#include "ship.h"
#include "jsmath.h"
#include "zonegen.h"
namespace nd {
static const char* OWN_FIELDS[]={"stacks","slots","inventory","blocks","terrain","mounts","zoneData"};
static double r2(double v){return jsRound(v*100)/100;}
static J undef(){return J(J::value_t::discarded);}
static J xy(V2 p){return {{"x",p.x},{"y",p.y}};}
Crew* Ship::bound(){return boundCrew();}
static bool truthyKey(const J& o,const char* k){if(!o.is_object()||!o.contains(k))return false;const J& v=o[k];
 if(v.is_null()||v.is_discarded())return false;if(v.is_boolean())return v.get<bool>();if(v.is_number())return v.get<double>()!=0&&!std::isnan(v.get<double>());if(v.is_string())return !v.get_ref<const std::string&>().empty();return true;}
static double numOr0(const J& o,const char* k){return o.is_object()&&o.contains(k)&&o[k].is_number()?o[k].get<double>():0;}   // (o.k||0) for numbers
static bool absent(const J& o,const std::string& k){return !o.contains(k)||o[k].is_null()||o[k].is_discarded();}
// ---- The ship's record of its zones (zones.js) -------------------------------------------------------------------------
// setupZone's bookkeeping: a record per zone visited; a combat zone's seed and mined rock come from the bus (a new seed
// drops the old loot and bots); the room's own copy of the zone gets decorated (its boulders), and the treasure count
// starts over. (Attached to a zone, a ship never keeps loot of its own: the zone holds it.)
void Ship::syncZoneData(bool initial){if(!zoneData.is_object())zoneData=J::object();const bool wrapped=!initial&&!zoneUnwrapped;zoneUnwrapped=false;
 if(wrapped&&zoneData.contains(zone)&&zoneData[zone].is_object())zoneData[zone]["loot"]=J::array();
 if(absent(zoneData,zone)||!zoneData[zone].is_object())zoneData[zone]={{"mined",J::array()},{"loot",J::array()}};
 J& st=zoneData[zone];const J& def=zoneDefHere();const std::string kind=val(def,"kind","");
 if(authoritative&&kind=="combat")if(const ZoneRecord* a=authoritative(zone)){if(numOr0(st,"seed")!=a->seed){st["seed"]=a->seed;st["loot"]=J::array();st.erase("bots");}
  J m=J::array();for(auto& id:a->mined)m.push_back(id);st["mined"]=m;st["regenIn"]=std::isnan(a->regenIn)?undef():J(a->regenIn);st["resetIn"]=std::isnan(a->resetIn)?undef():J(a->resetIn);}
 localBoulders=J::array();localBouldersDue=false;
 if(kind!="safe"){const J& gen=def.contains("gen")?def["gen"]:J();
  if(val(gen,"layout","")=="pit"||truthyKey(gen,"pockets")){localBouldersDue=true;lbZone=zone;lbSeed=numOr0(st,"seed");lbMined=st.contains("mined")&&st["mined"].is_array()?st["mined"]:J::array();lbSaved=st.contains("boulders")&&st["boulders"].is_array()?st["boulders"]:J();}
  st.erase("treasure");refreshTreasureData();}
 // setupDungeonActors as initialize ran it: the bots table (saved entries kept, the rest alive)
 if(initial&&kind=="combat"){for(const char* k:{"redStates","bot","botDead","botRespawnIn"})st.erase(k);if(absent(st,"bots"))st["bots"]=J::object();
  const J counts=def.contains("bots")&&def["bots"].is_object()?def["bots"]:J::object();J& B=st["bots"];
  if(B.is_object()){std::vector<std::string> drop;for(auto& [sp,v]:B.items())if(!counts.contains(sp)||!truthyKey(counts,sp.c_str()))drop.push_back(sp);for(auto& d:drop)B.erase(d);
   for(auto& [sp,nv]:counts.items()){const int n=nv.is_number()?(int)nv.get<double>():0;J list=J::array();for(int k=0;k<n;k++){const J* old=B.contains(sp)&&B[sp].is_array()&&k<(int)B[sp].size()?&B[sp][k]:nullptr;
     const bool truthy=old&&!old->is_null()&&!(old->is_boolean()&&!old->get<bool>())&&!(old->is_number()&&old->get<double>()==0)&&!(old->is_string()&&old->get<std::string>().empty());list.push_back(truthy?*old:J({{"dead",false}}));}B[sp]=list;}}}}
// tickBotRespawn, as the room ran it on its own bots table (entries of an old save left dead come back alive). The
// JavaScript room also put a copy of such a bot in its own copy of the zone, at a random spot, and recorded where it
// was ({dead:false,bot:{…}}); the core records only that it lives (PORTING.md, known differences).
void Ship::tickBotRespawnData(double dt){if(!combatHere()||!zoneData.contains(zone)||!zoneData[zone].is_object())return;J& st=zoneData[zone];if(!truthyKey(st,"bots")||!st["bots"].is_object())return;
 const double every=data().raw.at("BOT_RESPAWN_SECONDS").get<double>();
 for(auto& [sp,list]:st["bots"].items()){if(!list.is_array())continue;for(auto& r:list){if(!truthyKey(r,"dead"))continue;const double left=r.contains("respawn")&&!r["respawn"].is_null()&&r["respawn"].is_number()?r["respawn"].get<double>():every;
   r["respawn"]=std::max(0.0,left-dt);if(r["respawn"].get<double>()==0)r={{"dead",false}};}}}
// refreshTreasure: the first gen.treasure ranks, plus one every treasureEverySeconds of a mission here.
void Ship::refreshTreasureData(){if(!combatHere())return;const J& def=zoneDefHere();if(!def.contains("gen")||!truthyKey(def["gen"],"treasure"))return;
 const double t=def["gen"]["treasure"].get<double>(),every=data().raw.at("MISSIONS").at("treasureEverySeconds").get<double>();double want=t;
 if(mission){if(mission->active==zone)want+=std::floor(mission->elapsed/every);}
 else if(missionState.is_object()&&missionState.contains("active")&&missionState["active"]==zone)want+=std::floor(numOr0(missionState,"elapsed")/every);
 if(!zoneData.contains(zone)||!zoneData[zone].is_object())return;J& st=zoneData[zone];if(numOr0(st,"treasure")==want)return;st["treasure"]=want;}
// snapshotZone: this zone's record as it stands (a combat zone keeps a bots table; the room's copy of the boulders).
J& Ship::snapshotZoneData(){if(!zoneData.is_object())zoneData=J::object();
 if(absent(zoneData,zone)||!zoneData[zone].is_object())zoneData[zone]={{"mined",J::array()},{"loot",J::array()}};J& st=zoneData[zone];
 if(combatHere()&&absent(st,"bots"))st["bots"]=J::object();
 if(localBouldersDue){localBouldersDue=false;J saved=J::object();if(lbSaved.is_array())saved["boulders"]=lbSaved;Zone copy(lbZone,lbSeed,lbMined,saved,nullptr,false);localBoulders=copy.boulderState(true);}
 st["boulders"]=localBoulders;st["loot"]=J::array();return zoneData;}
// A rock the zone mined (remoteMined): gone from the room's copy of the zone, and on its mined list — if the room's copy
// had it (a rock of the zone the ship is in now, not mined before).
static bool gridHasRock(const ZoneGrid& g,const std::string& rid){const double maxX=g.minX+(g.width-1)*g.cell,maxY=g.minY+(g.height-1)*g.cell;
 for(double x=g.minX;x<=maxX;x+=g.cell)for(double y=g.minY;y<=maxY;y+=g.cell){const double ix=jsRound((x-g.minX)/g.cell),iy=jsRound((y-g.minY)/g.cell);
  const bool solid=ix<0||iy<0||ix>=g.width||iy>=g.height||g.solid[(size_t)(iy*g.width+ix)];if(solid&&jsNum(x)+","+jsNum(y)==rid)return true;}return false;}
bool Ship::remoteMined(const std::string& rid){if(!combatHere()||!zoneData.contains(zone)||!zoneData[zone].is_object())return false;J& st=zoneData[zone];
 if(!st.contains("mined")||!st["mined"].is_array())return false;for(auto& m:st["mined"])if(m==rid)return false;const double seed=numOr0(st,"seed");
 bool has;if(outside&&outside->id==zone&&outside->seed==seed&&outside->hasGrid){const ZoneGrid& g=outside->grid;const size_t c=rid.find(',');if(c==std::string::npos)return false;
   const double x=std::strtod(rid.c_str(),nullptr),y=std::strtod(rid.c_str()+c+1,nullptr),ix=jsRound((x-g.minX)/g.cell),iy=jsRound((y-g.minY)/g.cell);
   has=ix>=0&&iy>=0&&ix<g.width&&iy<g.height&&g.solid[(size_t)(iy*g.width+ix)];}   // the zone just mined it: one of its rock cells
 else{const J& def=zoneDefHere();if(!def.contains("gen"))return false;has=gridHasRock(generateZone(seed,def["gen"]),rid);}
 if(!has)return false;st["mined"].push_back(rid);return true;}
// regenerateZone (a developer's op): a combat zone asks the bus; anywhere else the ship's own record starts over.
void Ship::regenerateZone(){if(zoneEvent&&combatHere()){zoneEvent({{"type","regenRequest"},{"zone",zone}});return;}
 snapshotZoneData();const J old=zoneData[zone];double s;const double prev=old.contains("seed")&&old["seed"].is_number()?old["seed"].get<double>():NAN;do s=std::floor(random()*999983);while(s==prev);
 zoneData[zone]={{"seed",s},{"mined",J::array()},{"loot",old.contains("loot")&&!old["loot"].is_null()?old["loot"]:J::array()}};arrive("entry");updateShipMass();
 toastAll(val(zoneDefHere(),"name","")+" regenerated with a new layout. Your ship and loose cargo were kept; the ship is at the entry portal.");}
// The bus regenerated this ship's zone: a new record, and the ship at the entry portal.
void Ship::serverRegenerate(double seed){zonePlaced=true;snapshotZoneData();const J old=zoneData[zone];
 zoneData[zone]={{"seed",seed},{"mined",J::array()},{"loot",old.contains("loot")&&!old["loot"].is_null()?old["loot"]:J::array()}};zoneUnwrapped=true;arrive("entry");updateShipMass();
 toastAll(val(zoneDefHere(),"name","")+" regenerated with a new layout. Your ship is at the entry portal.");}
void Ship::setRegenTimer(double t,double reset){if(!zoneData.contains(zone)||!zoneData[zone].is_object())return;J& st=zoneData[zone];st["regenIn"]=std::isnan(t)?undef():J(t);st["resetIn"]=std::isnan(reset)?undef():J(reset);}
// ---- Hull attachments as the JavaScript objects were --------------------------------------------------------------------
// Fields the game set since a mount was loaded or built join its keys (in the order the game first sets them).
void Ship::noteMountKeys(){for(auto& m:mounts){auto add=[&](const char* k){for(auto& x:m.keys)if(x==k)return;m.keys.push_back(k);};
  if(m.hasActive)add("active");if(m.hasThrust)add("thrustDirection");if(m.hasReload)add("reload");if(m.hasWave){add("waveIn");add("waveAim");}if(m.hasRecoil)add("recoilUntil");if(m.aimed)add("aim");
  if(m.hasBurst){add("burstLeft");add("burstTimer");add("burstDir");}if(m.hp!=100)add("hp");if(m.fuelItems)add("fuelItems");if(m.explosiveItems)add("explosiveItems");
  if(!m.burnKind.is_null())add("burnKind");if(m.burnRemaining)add("burnRemaining");if(m.ammo)add("ammo");if(m.type=="turret")add("ammoType");if(!m.kind.empty())add("kind");if(m.starterRC)add("starterRC");}}
J Ship::mountRecord(const Mount& m)const{J o=J::object();for(auto& k:m.keys){
  if(k=="type")o[k]=m.type;else if(k=="side")o[k]=m.side;else if(k=="at")o[k]=m.at;else if(k=="kind")o[k]=m.kind.empty()?(m.savedRaw.contains("kind")?m.savedRaw["kind"]:J()):J(m.kind);
  else if(k=="starterRC")o[k]=m.starterRC;else if(k=="hp")o[k]=m.hp;else if(k=="fuelItems")o[k]=m.fuelItems;else if(k=="explosiveItems")o[k]=m.explosiveItems;else if(k=="burnRemaining")o[k]=m.burnRemaining;
  else if(k=="burnKind")o[k]=m.burnKind;else if(k=="ammo")o[k]=m.ammo;else if(k=="ammoType")o[k]=m.ammoType;else if(k=="active")o[k]=m.active?J(m.active):J(false);
  else if(k=="thrustDirection")o[k]=xy(m.thrustDirection);else if(k=="reload")o[k]=m.reload;else if(k=="waveIn")o[k]=m.waving?J(m.waveIn):J();else if(k=="waveAim")o[k]=m.waving?xy(m.waveAim):J();
  else if(k=="recoilUntil")o[k]=m.recoilUntil;else if(k=="aim")o[k]=m.aimAngle;else if(k=="burstLeft")o[k]=m.burstLeft;else if(k=="burstTimer")o[k]=m.burstTimer;else if(k=="burstDir")o[k]=xy(m.burstDir);
  else if(m.savedRaw.contains(k))o[k]=m.savedRaw[k];}
 return o;}
// ---- game.js state(): the whole ship as it is saved (and, less the members' own parts, as pages see it) ----------------
J Ship::fullState(){Crew* b=bound();J s=J::object();s["schema"]=27;s["name"]=shipName;s["score"]=shipScore;s["renameIn"]=std::max(0.0,std::ceil(renameIn));s["mission"]=missionState;
 s["hullHP"]=hullHP;{J bh=J::array();for(auto& k:brokenHull)bh.push_back(k);s["brokenHull"]=bh;}s["shipHP"]=shipHP;s["boosterLeft"]=boosterLeft;s["boosterTotal"]=boosterTotal;s["zone"]=zone;
 s["zoneData"]=snapshotZoneData();
 {J bx=J::array();for(auto& x:boxes){const V2 p=vv(x->body->GetPosition()),v=vv(x->body->GetLinearVelocity());bx.push_back({{"x",p.x},{"y",p.y},{"angle",(double)x->body->GetAngle()},{"materials",fixMaterials(x->materials)},{"size",x->size},{"vx",jsFixed(v.x,3)},{"vy",jsFixed(v.y,3)},{"w",jsFixed(x->body->GetAngularVelocity(),3)}});}s["boxes"]=bx;}
 // the bound member's hands (the room's globals); with nobody aboard, what the ship was saved with
 std::string slot[5];int count[5]={0,0,0,0,0};if(b){for(int i=0;i<5;i++){slot[i]=b->slots[i];count[i]=b->counts[i];}}
 else if(savedStacks.is_array()){for(int i=0;i<5;i++){const J& a=i<(int)savedStacks.size()?savedStacks[i]:J();if(a.is_object()&&a.contains("type")&&a["type"].is_string()){slot[i]=a["type"];count[i]=a.contains("count")&&a["count"].is_number()?a["count"].get<int>():0;}}}
 {J st=J::array();for(int i=0;i<5;i++)st.push_back(slot[i].empty()?J():J({{"type",slot[i]},{"count",count[i]}}));s["stacks"]=st;}
 if(docked.on){J d={{"side",docked.side},{"at",docked.at}};if(docked.range){d["lo"]=docked.lo;d["hi"]=docked.hi;}s["docked"]=d;}else s["docked"]=nullptr;
 s["bounds"]={{"l",bounds.l},{"r",bounds.r},{"t",bounds.t},{"b",bounds.b}};
 {J inv=J::object();for(auto& t:data().types){int n=0;for(int i=0;i<5;i++)if(slot[i]==t)n+=count[i];inv[t]=n;}s["inventory"]=inv;}
 {J sl=J::array();for(int i=0;i<5;i++)sl.push_back(slot[i].empty()?J():J(slot[i]));s["slots"]=sl;}
 s["helm"]={{"x",helm.x},{"y",helm.y},{"rotation",0}};s["position"]=xy(shipPos);s["angle"]=0;
 const J st=state();s["blocks"]=st["blocks"];s["machines"]=st["machines"];s["terrain"]=st["terrain"];s["mounts"]=st["mounts"];
 {J it=J::array();for(auto& i:items){const V2 p=vv(i->body->GetPosition());it.push_back({{"type",i->type},{"count",i->count},{"intakeFrom",i->intakeFrom},{"x",p.x},{"y",p.y}});}s["items"]=it;}
 return s;}
// What the server saves: hands go back aboard as loose stacks where each member stands (a wrench stays with its owner).
J Ship::durableState(){J s=jsPlain(fullState());s["stacks"]=J::array({nullptr,nullptr,nullptr,nullptr,nullptr});s["inventory"]=J::object();s["slots"]=J::array({nullptr,nullptr,nullptr,nullptr,nullptr});
 for(auto& [id,c]:crew)for(int i=0;i<5;i++)if(!c.slots[i].empty()&&c.slots[i]!="wrench"){const V2 p=vv(c.body->GetPosition());s["items"].push_back({{"type",c.slots[i]},{"count",c.counts[i]},{"x",p.x},{"y",p.y}});}return s;}
// Moving to another shard: the ship and every member as they are (where they stand, what they hold, rank, toggles).
J Ship::migrationState(){J s=jsPlain(fullState());s["stacks"]=J::array({nullptr,nullptr,nullptr,nullptr,nullptr});s["slots"]=J::array({nullptr,nullptr,nullptr,nullptr,nullptr});s["inventory"]=J::object();J out=J::array();
 for(auto& [id,c]:crew){const V2 p=vv(c.body->GetPosition()),v=vv(c.body->GetLinearVelocity());J sl=J::array(),sc=J::array();for(int i=0;i<5;i++){sl.push_back(c.slots[i].empty()?J():J(c.slots[i]));sc.push_back(c.counts[i]);}
  J n=J::array();for(auto& t:c.notices)n.push_back(t);
  out.push_back({{"id",c.id},{"name",c.name},{"admin",c.admin},{"rank",c.rank.empty()?"guest":c.rank},{"noclip",c.noclip},{"sandbox",c.sandbox},{"slots",sl},{"stackCounts",sc},{"selected",c.selected},{"tool",c.tool},{"piloting",c.piloting},{"climbing",c.climbing},
   {"ladderX",c.ladderX},{"facing",c.facing?c.facing:1},{"buildRotation",c.buildRotation},{"pusherPull",c.pusherPull},{"manning",c.manning.empty()?J():J(c.manning)},{"active",c.body->IsEnabled()},{"gs",(double)c.body->GetGravityScale()},{"x",p.x},{"y",p.y},{"vx",v.x},{"vy",v.y},{"notices",n}});}
 return {{"ship",s},{"crew",out},{"shipNoclip",shipNoclip},{"criticalFor",criticalFor}};}
// A ship arriving from another shard: its crew as they were (adoptCrew), and the ship's toggles.
void Ship::adoptState(const J& o){if(!o.is_object())return;if(o.contains("shipNoclip")&&o["shipNoclip"].is_boolean())shipNoclip=o["shipNoclip"];
 if(o.contains("criticalFor")&&o["criticalFor"].is_number()&&std::isfinite(o["criticalFor"].get<double>()))criticalFor=o["criticalFor"];
 if(!o.contains("crew")||!o["crew"].is_array())return;std::string last;
 for(auto& c:o["crew"]){if(!c.is_object())continue;const std::string id=c.contains("id")&&c["id"].is_string()?c["id"].get<std::string>():c.contains("id")?jsJSON(c["id"]):"undefined";
  if(!crew.has(id))newCrew(id,c.contains("name")&&c["name"].is_string()?c["name"].get<std::string>():"");Crew& k=*crew.get(id);
  k.admin=truthyKey(c,"admin");setRank(id,truthyKey(c,"rank")&&c["rank"].is_string()?c["rank"].get<std::string>():"guest");k.noclip=truthyKey(c,"noclip");k.sandbox=truthyKey(c,"sandbox");
  k.notices.clear();if(c.contains("notices")&&c["notices"].is_array())for(auto& n:c["notices"])if(n.is_string())k.notices.push_back(n);
  for(int i=0;i<5;i++){const J& s=c.contains("slots")&&c["slots"].is_array()&&i<(int)c["slots"].size()?c["slots"][i]:J();k.slots[i]=s.is_string()?s.get<std::string>():"";
   const J& n=c.contains("stackCounts")&&c["stackCounts"].is_array()&&i<(int)c["stackCounts"].size()?c["stackCounts"][i]:J();k.counts[i]=n.is_number()?n.get<int>():0;}
  k.selected=(int)numOr0(c,"selected");k.tool=c.contains("tool")&&c["tool"].is_string()?c["tool"].get<std::string>():"walk";k.piloting=truthyKey(c,"piloting");k.climbing=truthyKey(c,"climbing");k.ladderX=numOr0(c,"ladderX");
  k.facing=numOr0(c,"facing")?(int)numOr0(c,"facing"):1;k.buildRotation=(int)numOr0(c,"buildRotation");k.pusherPull=truthyKey(c,"pusherPull");k.manning=c.contains("manning")&&c["manning"].is_string()?c["manning"].get<std::string>():"";
  k.body->SetTransform(b2Vec2((float)numOr0(c,"x"),(float)numOr0(c,"y")),0);k.body->SetLinearVelocity(b2Vec2((float)numOr0(c,"vx"),(float)numOr0(c,"vy")));k.body->SetEnabled(!c.contains("active")||truthyKey(c,"active"));
  k.body->SetGravityScale(c.contains("gs")&&c["gs"].is_number()?(float)c["gs"].get<double>():1.f);last=id;}
 if(!last.empty())boundId=last;}
// ---- What other ships see of this one ---------------------------------------------------------------------------------
J Ship::exteriorLayout(){J bl=J::array();for(auto& [k,b]:blocks)bl.push_back({b.x,b.y,b.rotation});J te=J::array();
 for(auto& [k,t]:terrain){if(t.body)continue;if(t.type=="sign")te.push_back({t.type,t.ix(),t.iy(),0,{{"text",truthyKey(t.extra,"text")?t.extra["text"]:J("")}}});
  else if(t.type=="paint"){J o=J::object();o["color"]=t.extra.contains("color")?t.extra["color"]:undef();te.push_back({t.type,t.ix(),t.iy(),0,o});}else te.push_back({t.type,t.ix(),t.iy(),t.rotation});}
 J mo=J::array();for(auto& m:mounts){J o={{"type",m.type},{"side",m.side},{"at",m.at},{"rotation",0},{"starterRC",m.starterRC},{"ammo",m.ammo}};if(!m.kind.empty())o["kind"]=m.kind;mo.push_back(o);}
 J bh=J::array();for(auto& k:brokenHull)bh.push_back(k);return {{"bounds",{{"l",bounds.l},{"r",bounds.r},{"t",bounds.t},{"b",bounds.b}}},{"helm",{{"x",helm.x},{"y",helm.y}}},{"brokenHull",bh},{"blocks",bl},{"terrain",te},{"mounts",mo}};}
// Physics machines move, so they go to other ships with every snapshot, not in the layout.
static J extraOr(const Tile& t,const char* k){return t.extra.contains(k)&&!t.extra[k].is_null()?t.extra[k]:J(J::value_t::discarded);}
J Ship::exteriorMachines(){auto left=[&](double v){return v>clock?jsFixed(v-clock,2):0.0;};J out=J::array();
 for(auto& [k,t]:terrain){if(!t.body)continue;J o=J::object();
  if(t.type=="fabricator"){o["kind"]=extraOr(t,"kind");o["materials"]=extraOr(t,"materials");if(truthyKey(t.extra,"job")){const J& j=t.extra["job"];o["job"]={{"type",j.is_object()&&j.contains("type")?j["type"]:undef()},{"progress",r2(numOr0(j,"progress"))}};}}
  if(t.type=="recycler"){o["busy"]=left(numOr0(t.extra,"busy"));if(o["busy"].get<double>())o["lastOut"]=extraOr(t,"lastOut");}if(t.type=="comms")o["sent"]=left(numOr0(t.extra,"sent"));
  if(t.hpSet&&t.hp<100)o["hp"]=jsRound(t.hp);out.push_back({t.type,r2(t.x),r2(t.y),o});}return out;}
// What other ships need to draw this one as it is right now: turret aim and recoil, flames, ammo, machine states,
// battle damage, loose items and expando boxes. Clock-based timers go out as time remaining.
J Ship::exteriorLive(){auto left=[&](double v){return v>clock?jsFixed(v-clock,2):0.0;};
 static const std::set<std::string> LIVE{"door","fabricator","loader","pusher_block","recycler","comms","spawn","ejector","shredder","hatch","starter_hatch"};
 J il=J::array();for(auto& i:items){if(!i->nid)i->nid=++liveSeq;const V2 p=vv(i->body->GetPosition()),v=vv(i->body->GetLinearVelocity());il.push_back({i->nid,i->type,i->count,r2(p.x),r2(p.y),r2(i->body->GetAngle()),r2(v.x),r2(v.y)});}
 J m=J::array();for(auto& x:mounts)m.push_back({x.aimed?J(r2(x.aimAngle)):J(),left(x.recoilUntil),x.active?1:0,x.ammo,x.hasThrust?J::array({r2(x.thrustDirection.x),r2(x.thrustDirection.y)}):J(0),!x.ammoType.empty()&&x.ammoType!="ammo"?J(x.ammoType):J(0)});
 J t=J::array();for(auto& [k,x]:terrain){if(x.body||!LIVE.count(x.type))continue;J o=J::object();if(!x.access.empty())o["access"]=x.access;
  if(truthyKey(x.extra,"filterMode")&&x.extra["filterMode"]!="all")o["filterMode"]=x.extra["filterMode"];
  if(x.type=="loader"){o["phase"]=r2(x.extra.contains("phase")&&x.extra["phase"].is_number()?x.extra["phase"].get<double>():1);if(x.extra.contains("cargo")&&x.extra["cargo"].is_array()&&!x.extra["cargo"].empty()){const J& c0=x.extra["cargo"][0];J c=J::object();c["type"]=c0.is_object()&&c0.contains("type")?c0["type"]:undef();o["cargo"]=J::array({c});}}
  if(x.type=="pusher_block"){o["beam"]=r2(numOr0(x.extra,"beam"));const bool pull=truthyKey(x.extra,"pull");if(pull)o["pull"]=true;o["beamMode"]=truthyKey(x.extra,"beamMode")?x.extra["beamMode"]:J(pull?"pull":"push");}
  if(x.type=="recycler"){o["busy"]=left(numOr0(x.extra,"busy"));if(o["busy"].get<double>())o["lastOut"]=extraOr(x,"lastOut");}if(x.type=="comms")o["sent"]=left(numOr0(x.extra,"sent"));
  if(truthyKey(x.extra,"flash"))o["flash"]=left(numOr0(x.extra,"flash"));if(truthyKey(x.extra,"chewing"))o["chewing"]=left(numOr0(x.extra,"chewing"));t.push_back({x.ix(),x.iy(),o});}
 J d=J::array();for(auto& [k,b]:blocks)if(b.hp<100)d.push_back({b.x,b.y,jsRound(b.hp)});for(auto& [k,x]:terrain)if(!x.body&&x.hp<100)d.push_back({x.ix(),x.iy(),jsRound(x.hp)});
 bool hurt=false;for(auto& x:mounts)if(x.hp<100)hurt=true;J md=0;if(hurt){md=J::array();for(auto& x:mounts)md.push_back(jsRound(x.hp));}
 J bx=J::array();for(auto& x:boxes){const V2 p=vv(x->body->GetPosition()),v=vv(x->body->GetLinearVelocity());bx.push_back({r2(p.x),r2(p.y),r2(x->body->GetAngle()),x->size,fixMaterials(x->materials),r2(v.x),r2(v.y)});}
 return {{"m",m},{"t",t},{"d",d},{"md",md},{"i",il},{"b",bx}};}
// A crew member's handheld pusher beam while it's firing (ship-local from/to, and whether it pulls).
static J handBeam(const J& v,double clock){if(!v.is_object()||numOr0(v,"until")<clock)return nullptr;
 return {r2(v["from"]["x"].get<double>()),r2(v["from"]["y"].get<double>()),r2(v["to"]["x"].get<double>()),r2(v["to"]["y"].get<double>()),truthyKey(v,"pull")?1:0};}
J Ship::exteriorCrew(){J out=J::array();for(auto& [id,c]:crew){const V2 p=vv(c.body->GetPosition()),v=vv(c.body->GetLinearVelocity());
  out.push_back({{"b",handBeam(c.pusherVisual,clock)},{"n",c.name},{"x",jsFixed(p.x,2)},{"y",jsFixed(p.y,2)},{"f",c.facing},{"p",c.piloting},{"c",c.climbing},{"t",c.tool},{"h",c.slots[c.selected].empty()?J():J(c.slots[c.selected])},{"r",c.rank.empty()?"guest":c.rank},{"vx",jsFixed(v.x,1)},{"vy",jsFixed(v.y,1)}});}return out;}
// ---- Snapshots for pages ----------------------------------------------------------------------------------------------
Ship::Shared Ship::snapshotShared(){Shared sh;noteMountKeys();J st=fullState();J data=st;for(const char* k:OWN_FIELDS)data.erase(k);data.erase("items");data["clock"]=clock;
 {J cr=J::array();for(auto& [id,c]:crew){const V2 p=vv(c.body->GetPosition()),v=vv(c.body->GetLinearVelocity());
   cr.push_back({{"id",c.id},{"name",c.name},{"rank",c.rank.empty()?"guest":c.rank},{"p",xy(p)},{"v",xy(v)},{"facing",c.facing},{"piloting",c.piloting},{"tool",c.tool},{"climbing",c.climbing},{"selected",c.selected},{"held",c.slots[c.selected].empty()?J():J(c.slots[c.selected])},{"beam",handBeam(c.pusherVisual,clock)}});}
  data["crew"]=cr;}
 data["velocity"]=xy(shipVel);data["mission"]=mission?mission->toJSON():missionState;data["criticalFor"]=jsFixed(criticalFor,2);data["effects"]=effects;
 J zl=J::array(),zb=J::array();const bool attached=(bool)zoneSnapshot;
 if(attached){const J z=zoneSnapshot();auto part=[&](const char* k){return z.is_object()&&z.contains(k)&&z[k].is_array()?z[k]:J::array();};data["bots"]=part("bots");data["rockHp"]=part("rockHp");data["projectiles"]=part("projectiles");zl=part("loot");zb=part("boulders");}
 else{data["bots"]=J::array();data["projectiles"]=J::array();}
 // Loose items and zone loot go to each member as changes: [id, type, count, x, y, angle, vx, vy] per stack to 0.01
 // (velocity 0 when still), so a resting pile costs nothing after the first snapshot.
 auto rv=[](double v){return std::fabs(v)<.01?0.0:r2(v);};
 for(auto& i:items){if(!i->nid)i->nid=++liveSeq;const V2 p=vv(i->body->GetPosition()),v=vv(i->body->GetLinearVelocity());J r={i->nid,i->type,i->count,r2(p.x),r2(p.y),r2(i->body->GetAngle()),rv(v.x),rv(v.y)};sh.items.json.push_back(jsJSON(r));sh.items.recs.push_back(r);}
 // The zone record (without its mined list, which each member catches up on separately).
 const J zone0=snapshotZoneData()[zone];J zd=zone0;zd.erase("mined");
 {const J src=attached?zl:(zd.contains("loot")&&zd["loot"].is_array()?zd["loot"]:J::array());size_t k=0;
  for(auto& l:src){k++;J r={l.contains("id")&&!l["id"].is_null()?l["id"]:J(k),l.contains("type")?l["type"]:J(),l.contains("count")?l["count"]:J(),r2(numOr0(l,"x")),r2(numOr0(l,"y")),rv(numOr0(l,"vx")),rv(numOr0(l,"vy"))};sh.loot.json.push_back(jsJSON(r));sh.loot.recs.push_back(r);}}
 zd.erase("loot");if(attached)zd["boulders"]=zb;
 // Bots go out compact — [species, index, hp, x, y, vx, vy] to 0.01. Bots within 250 m of this ship every snapshot;
 // farther ones every 4th (botsAll marks a full list).
 botPass=(botPass+1)%4;{const bool all=botPass==0||botPass<0;data["botsAll"]=all;J packed=J::array();
  for(auto& b:data["bots"]){const double x=b["p"]["x"],y=b["p"]["y"];if(!all&&!(std::fabs(x-shipPos.x)<250&&std::fabs(y-shipPos.y)<250))continue;
   packed.push_back({b["color"],b["index"],jsRound(b["hp"].get<double>()),jsRound(x*100)/100,jsRound(y*100)/100,jsRound(b["v"]["x"].get<double>()*100)/100,jsRound(b["v"]["y"].get<double>()*100)/100});}data["bots"]=packed;}
 sh.json=jsJSON(data,true);
 // Tiles, machines and turrets: encoded once here; each member gets the whole list or only what changed for them.
 auto round=[](const J& v){return J::parse(jsJSON(v,true));};sh.blocks=round(st["blocks"]);sh.blocksJSON=jsJSON(sh.blocks);
 J ml=J::array();for(auto& m:mounts)ml.push_back(mountRecord(m));
 for(int f=0;f<2;f++){Shared::L& L=f?sh.mounts:sh.terrain;L.list=round(f?ml:st["terrain"]);if(L.list.empty()){L.keyed=false;continue;}L.keyed=true;std::string keys;bool first=true;
  for(auto& t:L.list){auto s=[&](const char* k){return t.contains(k)?(t[k].is_string()?t[k].get<std::string>():jsNum(t[k].get<double>())):std::string("undefined");};
   const std::string k=f?s("type")+":"+s("side")+":"+s("at"):s("type")+":"+s("x")+","+s("y")+":"+(t.contains("rotation")&&t["rotation"].is_number()&&t["rotation"].get<double>()?jsNum(t["rotation"].get<double>()):std::string("0"));
   if(!first)keys+="|";first=false;keys+=k;L.json.push_back(jsJSON(t));}L.keys=keys;}
 sh.zone=zd;sh.mined=zone0.contains("mined")&&zone0["mined"].is_array()?zone0["mined"]:J::array();sh.seed=numOr0(zone0,"seed");return sh;}
// A list by id, as changes for one member: the whole list the first time (and every RESYNC passes), otherwise the
// records that changed or appeared and the ids that went away.
static void listDelta(Crew::Sent& sent,long& pass,const std::string& field,const Ship::Shared::Recs& L,J& own,const std::string& scope){const int RESYNC=40;const long n=++pass;
 std::vector<std::string> ids;std::unordered_map<std::string,std::string> now;for(size_t k=0;k<L.recs.size();k++){const std::string id=jsJSON(L.recs[k][0]);if(!now.count(id))ids.push_back(id);now[id]=L.json[k];}
 if(!sent.has||sent.scope!=scope||n%RESYNC==0)own[field+"Full"]=L.recs;
 else{J up=J::array(),gone=J::array();for(size_t k=0;k<L.recs.size();k++){auto it=sent.map.find(jsJSON(L.recs[k][0]));if(it==sent.map.end()||it->second!=L.json[k])up.push_back(L.recs[k]);}
  for(auto& id:sent.ids)if(!now.count(id))gone.push_back(J::parse(id));if(!up.empty())own[field+"Up"]=up;if(!gone.empty())own[field+"Gone"]=gone;}
 sent.has=true;sent.scope=scope;sent.ids=std::move(ids);sent.map=std::move(now);}
J Ship::snapshotOwn(const std::string& id,const Shared& sh){Crew* m=crew.get(id);if(!m)return nullptr;boundId=id;J own=J::object();own["zone"]=zone;
 {J st=J::array(),sl=J::array();for(int i=0;i<5;i++){st.push_back(m->slots[i].empty()?J():J({{"type",m->slots[i]},{"count",m->counts[i]}}));sl.push_back(m->slots[i].empty()?J():J(m->slots[i]));}own["stacks"]=st;own["slots"]=sl;}
 own["inventory"]=J::object();
 own["self"]={{"id",id},{"selected",m->selected},{"tool",m->tool},{"piloting",m->piloting},{"facing",m->facing},{"climbing",m->climbing},{"rotation",m->buildRotation},{"pusherPull",m->pusherPull},{"buildJob",m->buildJob},{"manning",m->manning.empty()?J():J(m->manning)},
  {"rank",m->rank.empty()?"guest":m->rank},{"noclip",m->noclip},{"sandbox",m->sandbox},{"shipNoclip",shipNoclip}};
 {J n=J::array();for(auto& t:m->notices)n.push_back(t);m->notices.clear();own["notices"]=n;}own["kick"]={{"n",shipKick.n},{"x",shipKick.x},{"y",shipKick.y}};
 J zd=sh.zone;if(m->minedHas&&m->minedZone==zone&&m->minedSeed==sh.seed&&m->minedCount<=sh.mined.size()){J add=J::array();for(size_t k=m->minedCount;k<sh.mined.size();k++)add.push_back(sh.mined[k]);own["minedAdd"]=add;}
 else{own["minedReset"]=true;zd["mined"]=sh.mined;}m->minedHas=true;m->minedZone=zone;m->minedSeed=sh.seed;m->minedCount=sh.mined.size();own["zoneData"]={{zone,zd}};
 // The ship's tiles go to each member only when they change; null = "same as before".
 if(m->blocksHas&&m->blocksSent==sh.blocksJSON)own["blocks"]=nullptr;else{m->blocksHas=true;m->blocksSent=sh.blocksJSON;own["blocks"]=sh.blocks;}
 listDelta(m->itemsSent,m->itemsPass,"items",sh.items,own,"");listDelta(m->lootSent,m->lootPass,"loot",sh.loot,own,zone+":"+jsNum(sh.seed));
 for(int f=0;f<2;f++){const Shared::L& L=f?sh.mounts:sh.terrain;const std::string field=f?"mounts":"terrain";Crew::ListSent& sent=f?m->mountsSent:m->terrainSent;own[field]=L.list;if(!L.keyed){sent.has=false;continue;}
  if(sent.has&&sent.keys==L.keys){J d=J::array();for(size_t i=0;i<L.json.size();i++)if(sent.json[i]!=L.json[i])d.push_back({i,L.list[i]});own[field]=nullptr;own[field+"Delta"]=d;}sent.has=true;sent.keys=L.keys;sent.json=L.json;}
 return J::parse(jsJSON(own,true));}
// One member's whole snapshot (tests, tools): every bot, and the plain item and loot lists.
J Ship::snapshot(const std::string& id){if(!crew.has(id))return nullptr;botPass=-1;const Shared sh=snapshotShared();J own=snapshotOwn(id,sh);J out=J::parse(sh.json);for(auto& [k,v]:own.items())out[k]=v;
 J bots=J::array();for(auto& a:out["bots"])bots.push_back(a.is_array()?J({{"color",a[0]},{"index",a[1]},{"hp",a[2]},{"p",{{"x",a[3]},{"y",a[4]}}},{"v",{{"x",a[5]},{"y",a[6]}}}}):a);out["bots"]=bots;
 J it=J::array();for(auto& r:sh.items.recs){J o={{"nid",r[0]},{"type",r[1]},{"count",r[2]},{"x",r[3]},{"y",r[4]},{"angle",r[5]}};if(r[6].get<double>()||r[7].get<double>())o["v"]={{"x",r[6]},{"y",r[7]}};it.push_back(o);}out["items"]=it;
 if(out.contains("zoneData")&&out["zoneData"].is_object()&&out["zoneData"].contains(zone)&&!out["zoneData"][zone].is_null()){J l=J::array();for(auto& r:sh.loot.recs)l.push_back({{"id",r[0]},{"type",r[1]},{"count",r[2]},{"x",r[3]},{"y",r[4]},{"vx",r[5]},{"vy",r[6]}});out["zoneData"][zone]["loot"]=l;}return out;}
// Every listed member's snapshot for one pass: the shared part as encoded text, plus each member's own part.
J Ship::snapshotPass(const std::vector<std::string>& ids){const Shared sh=snapshotShared();J own=J::array();for(auto& id:ids)own.push_back(snapshotOwn(id,sh));return {{"shared",sh.json},{"own",own}};}
// ---- Names -----------------------------------------------------------------------------------------------------------
static std::string missionClock(double t){const long s=(long)std::max(0.0,std::ceil(t)),h=s/3600,mm=s%3600/60,ss=s%60;char b[40];
 if(h)std::snprintf(b,sizeof b,"%ld:%02ld:%02ld",h,mm,ss);else std::snprintf(b,sizeof b,"%ld:%02ld",mm,ss);return b;}
bool Ship::renameShip(const std::string& name){const std::string clean=cleanShipName(name);if(clean.empty()){toast("Enter a ship name.");return false;}if(clean==shipName)return false;
 if(renameIn>0){toast("Ships can be renamed once per hour. Next rename in "+missionClock(renameIn)+".");return false;}shipName=clean;renameIn=data().raw.at("RENAME_COOLDOWN_SECONDS").get<double>();toastAll("Ship renamed to "+clean+".");return true;}
void Ship::setName(const std::string& name){const std::string c=cleanShipName(name);if(!c.empty())shipName=c;}
}
