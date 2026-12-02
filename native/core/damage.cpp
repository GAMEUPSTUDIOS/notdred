// Shields, damage to a ship, its tiles breaking off, the hull shrinking, loose cargo knocked about, boosters and score
// (dist/modules/combat.js), ported one for one.
#include "ship.h"
#include "jsmath.h"
namespace nd {
static const J& D(const char* k){return data().raw.at(k);}
static bool among(const J& list,const std::string& v){for(auto& x:list)if(x.is_string()&&x.get_ref<const std::string&>()==v)return true;return false;}
static std::string fabKindOf(const Tile& t){auto it=t.extra.find("kind");if(it!=t.extra.end()&&it->is_string()&&D("FABRICATORS").contains(it->get<std::string>()))return it->get<std::string>();return "legacy";}
void Ship::addScore(double n){if(std::isfinite(n)&&n>0)shipScore=(int)std::min(999999.0,shipScore+jsRound(n));}
Ship::Hit Ship::hitAtCell(int x,int y){Hit h;if(Block* b=blocks.get(key(x,y))){h.b=b;h.key=key(x,y);return h;}if(const Tile* t=terrainAt(x,y)){for(auto& [k,v]:terrain)if(&v==t){h.t=&v;h.key=k;break;}}return h;}
// The crew member the JavaScript room had bound (its globals: slots, player…): the last to act, else the last stepped.
Crew* Ship::boundCrew(){if(Crew* c=crew.get(boundId))return c;Crew* last=nullptr;for(auto& [id,c]:crew)last=&c;return last;}
void Ship::effectAt(double x,double y,const std::string& color,const std::string& label){Crew* c=boundCrew();if(c){actionEffect(x,y,color,label,*c);return;}
 const V2 f=vv(spare->GetPosition());effects.push_back({{"x",x},{"y",y},{"w",1},{"h",1},{"life",.5},{"color",color},{"label",label},{"from",{{"x",f.x+.3},{"y",f.y-.2}}}});}
// Loot thrown out of a ship (broken tiles, blown-out cargo, ejectors) joins the zone's world (zsAddLoot, 2 s grace).
void Ship::addWorldLoot(const std::string& type,V2 p,int count,V2 v){if(outside&&outside->fleet.has(roomId))outside->zsAddLoot(type,p.x,p.y,count,v.x,v.y,2);}
static bool isStarterTile(const std::string& type,bool starterRC,const std::string& kind){return among(D("STARTER_ITEMS"),type)||starterRC||(type=="fabricator"&&kind=="starter");}
// What a placed piece is, for its health (era.js ITEM_HP): mounts by their item, fabricators by their kind.
static std::string tileItemType(const Ship::Hit& h){if(h.m)return Ship::mountItem(*h.m);if(h.t){if(h.t->type=="fabricator"){const J& F=D("FABRICATORS");auto k=fabKindOf(*h.t);return F.contains(k)?F[k].value("item",std::string("fab_starter")):"fab_starter";}return h.t->type.empty()?"block":h.t->type;}return "block";}
void Ship::breakShipTile(Hit h,const std::string& kind){
 const V2 local=h.m?mountPoint(*h.m):h.b?V2(h.b->x,h.b->y):V2(h.t->x,h.t->y);const V2 v=shipVel;V2 out=local;if(out.len()<.01)out={0,-1};out.normalize();
 // Spawn beyond the shell so loot never starts embedded in the ship.
 const double distance=std::max({std::abs(bounds.l),std::abs(bounds.r),std::abs(bounds.t),std::abs(bounds.b)})+3;const V2 drop{out.x*distance+shipPos.x,out.y*distance+shipPos.y};
 auto emit=[&](const std::string& type,double count){if(count>0)addWorldLoot(type,drop,(int)count,{v.x+out.x*3,v.y+out.y*3});};
 if(h.m){const Mount m=*h.m;emit(mountItem(m),1);emit(m.ammoType.empty()?"ammo":m.ammoType,m.ammo);emit("fuel",m.fuelItems);emit("explosives",m.explosiveItems);mounts.erase(mounts.begin()+(h.m-mounts.data()));rebuildMounts();}
 else{const std::string k=h.key;const int tx=h.b?h.b->x:h.t->ix(),ty=h.b?h.b->y:h.t->iy();const bool body=h.t&&h.t->body;const void* self=h.b?(const void*)h.b:(const void*)h.t;
  // machines standing on it fall first
  if(!body)for(int n=0;n<8;n++){const Tile* top=machineOnTop(tx,ty);if(!top||(const void*)top==self)break;std::string tk;for(auto& [kk,v2]:terrain)if(&v2==top)tk=kk;Crew* c=boundCrew();
   if(c)dropMachine(tk,*c);else{Crew tmp;tmp.body=spare;dropMachine(tk,tmp);}}
  if(Block* bl=blocks.get(k)){if(bl->f){interior->DestroyFixture(bl->f);skinDirty=true;}blocks.erase(k);if(Tile* t2=terrain.get(k)){if(t2->f){interior->DestroyFixture(t2->f);skinDirty=true;}terrain.erase(k);}emit("block",1);wakeCargoNear(local,4);effectAt(local.x,local.y,"red","Broken");return;}
  Tile* t=terrain.get(k);if(!t)return;const Tile copy=*t;if(t->f){interior->DestroyFixture(t->f);skinDirty=true;}if(t->body)inside->destroy(t->body);blocks.erase(key(copy.ix(),copy.iy()));terrain.erase(k);
  emit(copy.type=="fabricator"?D("FABRICATORS").at(fabKindOf(copy)).at("item").get<std::string>():copy.type.empty()?"block":copy.type,1);
  if(copy.extra.contains("materials")&&copy.extra["materials"].is_object())for(auto& [type,count]:copy.extra["materials"].items())if(count.is_number())emit(type,count.get<double>());
  if(copy.extra.contains("cargo")&&copy.extra["cargo"].is_array())for(auto& i:copy.extra["cargo"])if(i.is_object())emit(val(i,"type",""),val(i,"count",0.0));
  if(copy.extra.contains("job")&&copy.extra["job"].is_object()){J need=recipeNeeds(val(copy.extra["job"],"type",""));if(need.is_object())for(auto& [type,count]:need.items())emit(type,count.get<double>());}}
 wakeCargoNear(local,4);effectAt(local.x,local.y,"red","Broken");}
// A hit on one block, machine or mount: its health (kept as a percentage of its own maximum) drops by the round's tile
// damage over that maximum; at 0 it breaks off and drops as loot with whatever it held. Starter items too.
void Ship::hitShipTile(Hit h,const std::string& kind,double amount){if(!h||!(amount>0))return;const double max=itemMaxHp(tileItemType(h)),f=D("TILE_DAMAGE_FACTOR").get<double>();
 double* hp=h.b?&h.b->hp:h.t?&h.t->hp:&h.m->hp;if(h.t&&!h.t->hpSet&&h.t->body)*hp=100;*hp=std::max(0.0,*hp-amount*f/max*100);if(h.t)h.t->hpSet=true;if(*hp<=0)breakShipTile(h,kind);}
// Remove one row/column from `side`. Tiles in the strip are broken off (ejected as loot), loose cargo and crew are
// moved inward. Refused (no shrink) at the 8×8 minimum or when the strip holds the helm or a starter item.
bool Ship::shrinkFromDamage(const std::string& side){Bounds nb=bounds;const int dir=side=="left"||side=="top"?1:-1;int& line=side=="left"?nb.l:side=="right"?nb.r:side=="top"?nb.t:nb.b;line+=dir;
 const int minSize=D("CRITICAL")["minSize"];if(nb.r-nb.l+1<minSize||nb.b-nb.t+1<minSize)return false;const bool xAxis=side=="left"||side=="right";const int ln=line;
 auto inStrip=[&](int x,int y){const int c=xAxis?x:y;return dir>0?c<=ln:c>=ln;};
 std::vector<Hit> tiles;for(auto& [k,b]:blocks)if(inStrip(b.x,b.y)){Hit h;h.b=&b;h.key=k;tiles.push_back(h);}
 for(auto& [k,t]:terrain){bool in=false;if(t.type=="fabricator"){for(auto [x,y]:terrainCells(t))if(inStrip(x,y))in=true;}else in=inStrip(t.ix(),t.iy());if(in){Hit h;h.t=&t;h.key=k;tiles.push_back(h);}}
 for(auto [x,y]:helmCells())if(inStrip(x,y))return false;for(auto& h:tiles)if(h.t&&isStarterTile(h.t->type,false,h.t->type=="fabricator"?fabKindOf(*h.t):""))return false;
 // Attachments the new corner would cut off slide inward along their side when there is room (so a starter ship's
 // corner thrusters ride along); the rest break off — unless they are starter items, which block the shrink.
 std::vector<std::pair<size_t,int>> moved;std::vector<size_t> lost;
 for(size_t i=0;i<mounts.size();i++){Mount& m=mounts[i];if(mountValid(m,&nb,&m))continue;const int at0=m.at;bool ok=false;for(int d:{1,-1,2,-2}){m.at=at0+d;if(mountValid(m,&nb,&m)){ok=true;break;}}if(ok)moved.push_back({i,at0});else{m.at=at0;lost.push_back(i);}}
 for(size_t i:lost)if(isStarterTile(mounts[i].type,mounts[i].starterRC,"")){for(auto& [i2,at0]:moved)mounts[i2].at=at0;return false;}
 // break the tiles in the strip (by key: breaking one can drop machines standing on it), then the lost attachments
 std::vector<std::pair<bool,std::string>> keys;for(auto& h:tiles)keys.push_back({h.b!=nullptr,h.key});
 for(auto& [isBlock,k]:keys){Hit h;h.key=k;if(isBlock)h.b=blocks.get(k);else h.t=terrain.get(k);if(h)breakShipTile(h,"tile");}
 std::vector<Mount> lostMounts;for(size_t i:lost)lostMounts.push_back(mounts[i]);
 for(auto& lm:lostMounts){for(size_t i=0;i<mounts.size();i++)if(mounts[i].side==lm.side&&mounts[i].at==lm.at&&mounts[i].type==lm.type){Hit h;h.m=&mounts[i];breakShipTile(h,"mount");break;}}
 bounds=nb;rebuildShell();rebuildMounts();
 auto inward=[&](b2Body* b){const V2 p=vv(b->GetPosition()),q{clamp(p.x,nb.l+.6,nb.r-.6),clamp(p.y,nb.t+.75,nb.b-.75)};if(q.x!=p.x||q.y!=p.y){setTransform(b,q,b->GetAngle());b->SetAwake(true);}};
 for(auto& i:items)inward(i->body);for(auto& b:boxes)inward(b->body);if(crew.size()){for(auto& [id,c]:crew)inward(c.body);}else if(spare)inward(spare);
 updateShipMass();if(docked.on)snapDock(nullptr,docked.side);effectAt((nb.l+nb.r)/2.0,(nb.t+nb.b)/2.0,"red","Hull shrunk");
 toastAll("The hull was shot down to "+std::to_string(nb.r-nb.l+1)+"×"+std::to_string(nb.b-nb.t+1)+".");return true;}
// Loose cargo inside a critical ship: shots that land near it knock it around, and stacks right at the hit are blown
// out through the hull as world loot (never deleted; starter items stay).
void Ship::critCargoHit(V2 point){const J& C=D("CRITICAL");const double R=C["cargoKickRadius"],E=C["cargoEjectRadius"],K=C["cargoKick"];std::vector<Item*> ejected;
 auto kick=[&](b2Body* body,V2 p){V2 d{p.x-point.x,p.y-point.y};const double len=d.len();if(len<.05)d={0,-1};else{d.x*=1/len;d.y*=1/len;}const double k=body->GetMass()*K*(1-len/R);
  if(body->GetType()==b2_dynamicBody)body->SetAwake(true);const double inv=1/(double)body->GetMass();const V2 v=vv(body->GetLinearVelocity());setVelocity(body,{v.x+inv*d.x*k,v.y+inv*d.y*k});};
 for(auto& it:items){const V2 p=vv(it->body->GetPosition());const double len=V2(p.x-point.x,p.y-point.y).len();if(len>R)continue;
  if(len<E&&!among(D("STARTER_ITEMS"),it->type)){ejected.push_back(it.get());continue;}kick(it->body,p);}
 for(auto& b:boxes){const V2 p=vv(b->body->GetPosition());if(V2(p.x-point.x,p.y-point.y).len()>R)continue;kick(b->body,p);}
 for(Item* it:ejected){V2 out=point;if(out.len()<.01)out={0,-1};out.normalize();const double far=std::max({std::abs(bounds.l),std::abs(bounds.r),std::abs(bounds.t),std::abs(bounds.b)})+3;const V2 v=shipVel;
  addWorldLoot(it->type,{out.x*far+shipPos.x,out.y*far+shipPos.y},it->count,{v.x+out.x*3,v.y+out.y*3});for(size_t i=0;i<items.size();i++)if(items[i].get()==it){destroyItem(i);break;}}
 if(!ejected.empty())toastAll(ejected.size()==1?"A loose stack was blown out of the hull!":std::to_string(ejected.size())+" loose stacks were blown out of the hull!");}
static bool onHullOf(const Bounds& b,int x,int y){return x==b.l||x==b.r||y==b.t||y==b.b;}
static bool outsideHull(const Bounds& b,V2 p){return p.x<b.l-.5||p.x>b.r+.5||p.y<b.t-.5||p.y>b.b+.5;}
// A hit on this ship. With shields up the shot stops at the hull and drains shields. Once critical, shots phase
// through the hull and strike the first tile on their path; a shot that meets no tile flies out the other side.
// With `dir` (ship-local) for real shots; without it (dev damage, rammers) the tile nearest `point` is hit.
// Returns true with *exit (ship-local) when the shot passed straight through.
bool Ship::damageShip(double amount,V2 point,const V2* dir,V2* exit){
 if(!std::isfinite(amount)||amount<=0)return false;
 lastShieldHit=clock;if(shipHP>0){shipHP=std::max(0.0,shipHP-amount);if(shipHP==0)toastAll("CRITICAL! Shields down — shots now go through the hull.");return false;}
 // The hull itself never breaks, but a hit on it may shrink that side, never below 8×8.
 const int ex=(int)clamp(jsRound(point.x),bounds.l,bounds.r),ey=(int)clamp(jsRound(point.y),bounds.t,bounds.b);
 if(onHullOf(bounds,ex,ey)&&random()<D("CRITICAL")["shrinkChance"].get<double>())shrinkFromDamage(ex==bounds.l?"left":ex==bounds.r?"right":ey==bounds.t?"top":"bottom");
 Hit target;std::string kind="tile";
 if(dir&&std::isfinite(dir->x)&&std::isfinite(dir->y)&&(dir->x||dir->y)){V2 d=*dir;d.normalize();
  // An attachment sitting where the shot lands takes it first.
  if(const Mount* m=mountHit(point)){target.m=&mounts[m-mounts.data()];kind="mount";}
  // Otherwise walk the shot through the ship until it meets a tile or leaves the hull.
  const ShipExt e=shipExtents();const double span=(e.r-e.l)+(e.b-e.t)+4;std::string last;
  for(double s=0;!target&&s<=span;s+=.1){const V2 p{point.x+d.x*s,point.y+d.y*s};const int cx=(int)jsRound(p.x),cy=(int)jsRound(p.y);
   if(p.x<e.l-.6||p.x>e.r+.6||p.y<e.t-.6||p.y>e.b+.6){if(s>1){critCargoHit({point.x+d.x*s/2,point.y+d.y*s/2});if(exit)*exit=p;return true;}continue;}
   if(outsideHull(bounds,p))if(const Mount* m=mountHit(p)){target.m=&mounts[m-mounts.data()];kind="mount";break;}
   if(p.x<bounds.l-.6||p.x>bounds.r+.6||p.y<bounds.t-.6||p.y>bounds.b+.6)continue;
   const std::string k=key(cx,cy);if(k==last)continue;last=k;if(onHullOf(bounds,cx,cy))continue;target=hitAtCell(cx,cy);}}
 else{struct C{Hit h;std::string kind;V2 p;};std::vector<C> cands;for(auto& [k,b]:blocks){Hit h;h.b=&b;h.key=k;cands.push_back({h,"tile",{(double)b.x,(double)b.y}});}
  for(auto& [k,t]:terrain){Hit h;h.t=&t;h.key=k;cands.push_back({h,"tile",{t.x,t.y}});}for(auto& m:mounts){Hit h;h.m=&m;cands.push_back({h,"mount",mountPoint(m)});}
  std::stable_sort(cands.begin(),cands.end(),[&](const C& a,const C& b){return (a.p-point).len()-(b.p-point).len()<0;});if(!cands.empty()){target=cands[0].h;kind=cands[0].kind;}}
 critCargoHit(dir&&target?(kind=="mount"?mountPoint(*target.m):target.b?V2(target.b->x,target.b->y):V2(target.t->x,target.t->y)):point);
 if(!target)return false;
 // critCargoHit can't touch tiles or mounts, so the target found above is still there
 hitShipTile(target,kind,amount);return false;}
// A round flying through a critical ship: this step's path (ship-local a→b) is walked and the first tile on it is
// struck. {hit:{x,y}} where it stopped, {exit:true} once it has left the hull on the far side, null while crossing.
J Ship::pierceShip(double amount,V2 a,V2 b){if(!std::isfinite(amount)||amount<=0)return {{"exit",true}};
 const ShipExt e=shipExtents();const double dx=b.x-a.x,dy=b.y-a.y,len=jsmath::hypot(dx,dy);const int n=(int)std::max(1.0,std::ceil(len/.1));std::string last;
 for(int i=0;i<=n;i++){const V2 p{a.x+dx*i/n,a.y+dy*i/n};if(p.x<e.l-.6||p.x>e.r+.6||p.y<e.t-.6||p.y>e.b+.6){critCargoHit({(a.x+p.x)/2,(a.y+p.y)/2});return {{"exit",true}};}
  if(outsideHull(bounds,p))if(const Mount* m=mountHit(p)){Hit h;h.m=&mounts[m-mounts.data()];hitShipTile(h,"mount",amount);return {{"hit",{{"x",p.x},{"y",p.y}}}};}
  if(p.x<bounds.l-.6||p.x>bounds.r+.6||p.y<bounds.t-.6||p.y>bounds.b+.6)continue;
  const int cx=(int)jsRound(p.x),cy=(int)jsRound(p.y);const std::string k=key(cx,cy);if(k==last||onHullOf(bounds,cx,cy))continue;last=k;Hit target=hitAtCell(cx,cy);if(!target)continue;
  critCargoHit(p);target=hitAtCell(cx,cy);hitShipTile(target,"tile",amount);return {{"hit",{{"x",p.x},{"y",p.y}}}};}
 return nullptr;}
// Where a round enters a critical hull: the hull may lose that side's outer row, never below 8×8.
void Ship::hullEntryHit(V2 point){lastShieldHit=clock;const int ex=(int)clamp(jsRound(point.x),bounds.l,bounds.r),ey=(int)clamp(jsRound(point.y),bounds.t,bounds.b);
 if(onHullOf(bounds,ex,ey)&&random()<D("CRITICAL")["shrinkChance"].get<double>())shrinkFromDamage(ex==bounds.l?"left":ex==bounds.r?"right":ey==bounds.t?"top":"bottom");}
// ---- Shields ---------------------------------------------------------------------------------------------------------
void Ship::useBooster(Crew& c){if(c.piloting||!carried(c,"booster"))return;if(c.buildJob.is_object()){toast("Already using an item.");return;}
 if(boosterLeft>0){toast("A shield booster is already charging ("+jsNum(std::ceil(boosterLeft))+" s).");return;}if(shipHP>=maxHP()){toast("Shields are full.");return;}
 const V2 p=vv(c.body->GetPosition());c.buildJob={{"c",{{"x",jsRound(p.x)},{"y",jsRound(p.y)}}},{"type","booster"},{"rotation",c.buildRotation},{"elapsed",0},{"duration",D("SHIELDS")["boosterUseSeconds"]},{"label","Boosting shields"}};}
void Ship::applyBooster(Crew& c){if(!carried(c,"booster"))return;const int max=maxHP();if(shipHP>=max){toast("Shields are full.");return;}if(boosterLeft>0){toast("A shield booster is already charging.");return;}
 takeItem(c,"booster",1);boosterLeft=boosterTotal=D("SHIELDS")["boosterChargeSeconds"].get<double>();const V2 p=vv(c.body->GetPosition());actionEffect(p.x,p.y,"blue","Shield booster charging",c);}
// A charging booster heals the ship when its charge completes.
void Ship::tickBooster(double dt){if(!(boosterLeft>0))return;boosterLeft=std::max(0.0,boosterLeft-dt);if(boosterLeft>0)return;const double before=shipHP;shipHP=std::min((double)maxHP(),shipHP+D("SHIELDS")["boosterAmount"].get<double>());
 toastAll("Shield booster: shields +"+jsNum(jsRound(shipHP-before))+".");}
// Passive shield regeneration, paused briefly after each hit and much faster in safe zones.
void Ship::tickShields(double dt){tickBooster(dt);const double max=maxHP();if(shipHP>max)shipHP=max;if(shipHP>=max)return;const J& S=D("SHIELDS");const bool safe=val(zoneDefHere(),"kind","")=="safe";
 if(!safe&&clock-lastShieldHit<S["regenDelay"].get<double>())return;shipHP=std::min(max,shipHP+S["regenPerSecond"].get<double>()*(safe?S["safeZoneMultiplier"].get<double>():1)*dt);}
}
namespace nd {
// A zone round meets this hull. Shields up: they take it. Critical: the round goes in ({pierce:true}) and the zone moves
// it on through the ship, asking zonePierce each step what it runs into.
J Ship::zoneDamage(double amount,V2 lp,const V2* dir){if(shipHP<=0&&dir&&amount>0){hullEntryHit(lp);return {{"pierce",true}};}V2 ex;if(damageShip(amount,lp,dir,&ex))return {{"x",ex.x},{"y",ex.y}};return nullptr;}
// Another ship's round (or our own): knocks (punch and yank), damage, and a notice now and then.
J Ship::pvpHit(double amount,V2 lp,V2 dir,const std::string& ammo,const std::string& shooter){if(!combatHere()||!(amount>0))return nullptr;if(docked.on)releaseDock();const J& A=data().ammo;
 const double imp=A.contains(ammo)?val(A[ammo],"impulse",0.0):0;if(imp){const double m=shipStatic?0:shipMass;shipImpulses.push_back({dir.x*m*5*imp,dir.y*m*5*imp,0,0});noteKick(dir.x*5*imp,dir.y*5*imp);}
 const bool okDir=std::isfinite(dir.x)&&std::isfinite(dir.y);J out=J::object();const double before=shipHP;
 if(shipHP<=0&&okDir){hullEntryHit(lp);out["pierce"]=true;}else damageShip(amount,lp,okDir?&dir:nullptr,nullptr);
 out["dealt"]=before>0?std::min(before,amount):amount;out["critical"]=before>0&&shipHP<=0;
 if(clock-lastHitNotice>4){lastHitNotice=clock;toastAll(!shooter.empty()?"Under fire from "+shooter+"!":"Hit by your own shot!");}return out;}
}
