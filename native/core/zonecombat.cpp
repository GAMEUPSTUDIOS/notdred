// The zone's side of combat (dist/modules/combat.js as server/zone-runtime.js runs it): bots spawning, hunting,
// firing and ramming; seekers trapping a ship in its tunnel; rounds flying, mining rock, shoving boulders, hitting
// bots and ships (critical hulls let them in); bot rounds. Ported one for one. "The ship" a bot thinks about is the
// fleet hull nearest to it (zone-runtime bindTarget).
#include "zone.h"
#include "jsmath.h"
#include "ship.h"
namespace nd {
static const J& D(const char* k){return data().raw.at(k);}
static const double BOT_PUNCH=30,BOULDER_KICK=9,BOT_FAR=160;
static double plDist(V2 a,V2 b){return (a-b).len();}
// planck's applyLinearImpulse: the velocity (and spin, off-centre) changes at once; the solver gets it next step.
static void impulseAt(b2Body* b,V2 imp,V2 point){if(b->GetType()!=b2_dynamicBody)return;b->SetAwake(true);const double m=b->GetMass();if(m<=0)return;const V2 v=vv(b->GetLinearVelocity());setVelocity(b,{v.x+imp.x/m,v.y+imp.y/m});
 if(!b->IsFixedRotation()){const V2 c=vv(b->GetWorldCenter());const b2Vec2 lc=b->GetLocalCenter();const double I=b->GetInertia()-m*(lc.x*(double)lc.x+lc.y*(double)lc.y);if(I>0)b->SetAngularVelocity((float)(b->GetAngularVelocity()+((point.x-c.x)*imp.y-(point.y-c.y)*imp.x)/I));}}
static void impulse(b2Body* b,V2 imp){impulseAt(b,imp,vv(b->GetWorldCenter()));}
static void forceToCenter(b2Body* b,V2 f){if(!b->IsAwake())b->SetAwake(true);b->ApplyForceToCenter(bv(f),true);}
std::vector<Bot*> Zone::allBots(){std::vector<Bot*> out;for(auto& b:bots)out.push_back(b.get());return out;}
Bot* Zone::findBot(const std::string& sp,int index){for(auto& b:bots)if(b->species==sp&&b->index==index)return b.get();return nullptr;}
void Zone::addScore(double n){if(!scoreOwner.empty()&&std::isfinite(n)&&n>0&&host.score)host.score(scoreOwner,n);}
void Zone::toastAll(const std::string& m){if(host.toast)host.toast(m);}
bool Zone::nearAnyShip(V2 q,double r){for(auto& [id,f]:fleet)if(plDist(q,vv(f.body->GetPosition()))<r)return true;return false;}
bool Zone::nearPortal(V2 p,double r,Portal* out){for(auto& q:zonePortals())if(jsmath::hypot(q.x-p.x,q.y-p.y)<r){if(out)*out=q;return true;}return false;}
// ---- Bots ----------------------------------------------------------------------------------------------------------
// A bot appears at a random open cell clear of ships, portals, rock and anything solid (or where it was saved).
Bot* Zone::spawnBot(const std::string& species,const J* saved,int index){const J& T=data().bots;if(!T.contains(species)||!hasGrid)return nullptr;const J& def=T[species];const ZoneGrid& g=grid;const double radius=def["radius"];
 const double keep=D("BOT_RULES")["portalKeepout"].get<double>();
 auto clear=[&](V2 q){if(nearAnyShip(q,25)||nearPortal(q,keep+radius+6))return false;
  // Rock is checked cell by cell (a rock chunk's bounding box can cover open space around it); anything else by box.
  for(double cx=std::floor((q.x-radius-2-g.minX)/4);cx<=std::ceil((q.x+radius+2-g.minX)/4);cx++)for(double cy=std::floor((q.y-radius-2-g.minY)/4);cy<=std::ceil((q.y+radius+2-g.minY)/4);cy++){
   const double x=g.minX+cx*4,y=g.minY+cy*4;if(rocks.has(jsNum(x)+","+jsNum(y))&&std::fabs(x-q.x)<radius+2.3&&std::fabs(y-q.y)<radius+2.3)return false;}
  bool ok=true;world->queryAABB({q.x-radius-.3,q.y-radius-.3},{q.x+radius+.3,q.y+radius+.3},[&](b2Fixture* f){if(!f->IsSensor()&&tagOf(f->GetBody()).kind!=BodyTag::chunk)ok=false;return ok;});return ok;};
 V2 p;bool have=false;if(saved&&saved->is_object()){const V2 s{val(*saved,"x",0.0),val(*saved,"y",0.0)};if(clear(s)){p=s;have=true;}}
 if(!have){std::vector<int> order;for(size_t i=0;i<g.centers.size();i++)if(g.centers[i])order.push_back((int)i);
  for(size_t n=0;n<order.size()&&!have;n++){const size_t j=n+(size_t)std::floor(random()*(order.size()-n));const int i=order[j];order[j]=order[n];const V2 q{g.minX+(double)(i%g.width)*4,g.minY+std::floor((double)i/g.width)*4};if(clear(q)){p=q;have=true;}}}
 if(!have)return nullptr;
 b2BodyDef d;d.type=b2_dynamicBody;d.position=bv(p);d.gravityScale=0;d.linearDamping=2;d.fixedRotation=true;b2Body* body=world->w.CreateBody(&d);
 b2CircleShape s;s.m_radius=(float)radius;b2FixtureDef fd;fd.shape=&s;fd.density=(float)(val(def,"density",0.0)?val(def,"density",0.0):2);fd.friction=.3f;body->CreateFixture(&fd);
 if(Bot* old=findBot(species,index)){world->destroy(old->body);tags.erase(old->body);for(size_t k=0;k<bots.size();k++)if(bots[k].get()==old){bots.erase(bots.begin()+k);break;}}
 auto bot=std::make_unique<Bot>();bot->species=species;bot->index=index;bot->body=body;bot->hp=saved&&val(*saved,"hp",0.0)?val(*saved,"hp",0.0):def["hp"].get<double>();bot->maxhp=def["hp"];bot->home=p;
 bot->fire=D("BOT_RULES")["arrivalGrace"].get<double>()+random()*3;bot->pathTimer=random()*2;tags[body]={BodyTag::bot,species,index};bots.push_back(std::move(bot));return bots.back().get();}
// Every combat zone keeps its bots' state per species (zoneData.bots): a list as long as the zone's count.
void Zone::setupDungeonActors(){bots.clear();enemyShots.clear();if(!combat())return;const J counts=def->contains("bots")&&(*def)["bots"].is_object()?(*def)["bots"]:J::object();
 if(!st.contains("bots")||!st["bots"].is_object())st["bots"]=J::object();J& B=st["bots"];{std::vector<std::string> gone;for(auto& [sp,v]:B.items())if(!counts.contains(sp)||!counts[sp].get<double>())gone.push_back(sp);for(auto& sp:gone)B.erase(sp);}
 for(auto& [sp,nv]:counts.items()){const int n=(int)nv.get<double>();J list=J::array();for(int i=0;i<n;i++){const J* old=B.contains(sp)&&B[sp].is_array()&&i<(int)B[sp].size()&&B[sp][i].is_object()?&B[sp][i]:nullptr;list.push_back(old?*old:J({{"dead",false}}));}B[sp]=list;
  for(int i=0;i<n;i++){J& r=B[sp][i];if(!val(r,"dead",false)){const J bot=r.contains("bot")?r["bot"]:J();if(!spawnBot(sp,bot.is_object()?&bot:nullptr,i))B[sp][i]={{"dead",true},{"respawn",1}};}}}}
void Zone::damageBot(double amount,const std::string& species,int index){Bot* bot=findBot(species,index);if(!bot)return;bot->hp-=std::max(0.0,amount);if(bot->hp>0)return;
 const V2 p=vv(bot->body->GetPosition());world->destroy(bot->body);tags.erase(bot->body);for(size_t k=0;k<bots.size();k++)if(bots[k].get()==bot){bots.erase(bots.begin()+k);break;}
 const J& T=data().bots;if(!val(T[species],"dormant",false)){if(!st.contains("bots")||!st["bots"].is_object())st["bots"]=J::object();J& list=st["bots"][species];if(!list.is_array())list=J::array();while((int)list.size()<=index)list.push_back(nullptr);list[index]={{"dead",true},{"respawn",D("BOT_RESPAWN_SECONDS")}};}
 // now and then a green bot drops just a golden shredder
 J drops=species=="green"&&random()<D("GOLDEN_SHREDDER_CHANCE").get<double>()?J::array({J::array({"shredder_gold",1})}):D("BOT_DROPS").contains(species)?D("BOT_DROPS")[species]:J::array();
 for(size_t k=0;k<drops.size();k++)addWorldLoot(drops[k][0],{p.x+(k-(drops.size()-1)/2.0)*4.2,p.y},drops[k][1],{0,0});
 const J& S=D("SCORE")["bot"];addScore(S.contains(species)?S[species].get<double>():0);toastAll(T[species]["label"].get<std::string>()+" destroyed. Respawns in "+jsNum(D("BOT_RESPAWN_SECONDS").get<double>())+"s.");}
// Canary seeker tiles: a shot turns the tile into a live seeker bot at that spot (the tile counts as mined).
void Zone::wakeSeeker(const std::string& id){Rock* r=rocks.get(id);if(!r)return;const V2 at{r->x,r->y};removeRock(id);mined.insert(id);if(host.mined)host.mined(id,seed);
 int n=0;for(auto& b:bots)if(b->species=="seeker")n++;const int index=1000+n+(int)std::floor(random()*1e5);spawnBotAt("seeker",at,index)->fire=0;toastAll("A seeker woke up!");}
Bot* Zone::spawnBotAt(const std::string& species,V2 p,int index){const J& def=data().bots[species];b2BodyDef d;d.type=b2_dynamicBody;d.position=bv(p);d.gravityScale=0;d.linearDamping=2;d.fixedRotation=true;b2Body* body=world->w.CreateBody(&d);
 const double r=def["radius"];b2FixtureDef fd;fd.density=(float)(val(def,"density",0.0)?val(def,"density",0.0):2);fd.friction=.3f;b2PolygonShape box;b2CircleShape c;
 if(val(def,"square",false)){box.SetAsBox((float)(r*.9),(float)(r*.9));fd.shape=&box;}else{c.m_radius=(float)r;fd.shape=&c;}body->CreateFixture(&fd);
 auto bot=std::make_unique<Bot>();bot->species=species;bot->index=index;bot->body=body;bot->hp=bot->maxhp=def["hp"];bot->home=p;bot->fire=1;tags[body]={BodyTag::bot,species,index};bots.push_back(std::move(bot));return bots.back().get();}
void Zone::tickBotRespawn(double dt){if(!st.contains("bots")||!st["bots"].is_object()||!combat())return;
 std::vector<std::string> species;for(auto& [sp,v]:st["bots"].items())species.push_back(sp);
 for(auto& sp:species){J& list=st["bots"][sp];if(!list.is_array())continue;for(size_t i=0;i<list.size();i++){J& r=list[i];if(!r.is_object()||!val(r,"dead",false))continue;
   const double left=std::max(0.0,val(r,"respawn",D("BOT_RESPAWN_SECONDS").get<double>())-dt);r["respawn"]=left;if(left==0){if(spawnBot(sp,nullptr,(int)i))st["bots"][sp][i]={{"dead",false}};else st["bots"][sp][i]["respawn"]=1;}}}}
// Contact test against the ship's axis-aligned hull box (ships never rotate).
bool Zone::botTouchingShip(Bot& bot){if(!target)return false;const ShipExt& e=target->ext;const V2 sp=vv(target->body->GetPosition()),p=vv(bot.body->GetPosition());const double lx=p.x-sp.x,ly=p.y-sp.y,dx=std::max({e.l-lx,0.0,lx-e.r}),dy=std::max({e.t-ly,0.0,ly-e.b});
 return jsmath::hypot(dx,dy)<=data().bots[bot.species]["radius"].get<double>()+.35;}
std::vector<V2> Zone::botPath(V2 from,V2 to){const ZoneGrid& g=grid;const int W=g.width,H=g.height;auto ix=[&](V2 p){return (int)clamp(jsRound((p.x-g.minX)/4),1,W-2);};auto iy=[&](V2 p){return (int)clamp(jsRound((p.y-g.minY)/4),1,H-2);};
 const int start=iy(from)*W+ix(from),goal=iy(to)*W+ix(to),tx=ix(to),ty=iy(to);std::vector<int> parents((size_t)W*H,-2),q{start};parents[start]=-1;int nearest=start;double best=INFINITY;const double keep=D("BOT_RULES")["portalKeepout"].get<double>();
 for(size_t h=0;h<q.size();h++){const int i=q[h],x=i%W,y=i/W,d=std::abs(x-tx)+std::abs(y-ty);if(d<best){best=d;nearest=i;}if(i==goal)break;
  for(int j:{i+1,i-1,i+W,i-W}){const int xx=((j%W)+W)%W,yy=(int)std::floor((double)j/W);if(xx<2||xx>=W-2||yy<2||yy>=H-2||parents[j]!=-2)continue;bool blocked=false;
   for(int dy=-1;dy<=1&&!blocked;dy++)for(int dx=-1;dx<=1;dx++)if(rocks.has(jsNum(g.minX+(xx+dx)*4.0)+","+jsNum(g.minY+(yy+dy)*4.0))){blocked=true;break;}
   if(!blocked&&nearPortal({g.minX+xx*4.0,g.minY+yy*4.0},keep))blocked=true;if(!blocked){parents[j]=i;q.push_back(j);}}}
 std::vector<V2> path;for(int i=nearest;i!=start&&i>=0;i=parents[i])path.push_back({g.minX+(double)(i%W)*4,g.minY+std::floor((double)i/W)*4});std::reverse(path.begin(),path.end());return path;}
bool Zone::cellPath(V2 from,const V2* to,const std::function<bool(int)>& stopAt,std::vector<V2>& out){const ZoneGrid& g=grid;const int W=g.width,H=g.height;auto ix=[&](V2 p){return (int)clamp(jsRound((p.x-g.minX)/g.cell),1,W-2);};auto iy=[&](V2 p){return (int)clamp(jsRound((p.y-g.minY)/g.cell),1,H-2);};
 const int start=iy(from)*W+ix(from),goal=to?iy(*to)*W+ix(*to):-1;std::vector<int> parents((size_t)W*H,-2),q{start};parents[start]=-1;int end=-1;
 for(size_t h=0;h<q.size()&&h<6000;h++){const int i=q[h];if(i==goal||(stopAt&&h>0&&stopAt(i))){end=i;break;}
  for(int j:{i+1,i-1,i+W,i-W}){const int xx=((j%W)+W)%W,yy=(j-xx)/W;if(xx<2||xx>=W-2||yy<2||yy>=H-2||parents[j]!=-2)continue;if(rocks.has(jsNum(g.minX+(double)xx*g.cell)+","+jsNum(g.minY+(double)yy*g.cell)))continue;parents[j]=i;q.push_back(j);}}
 if(end<0)return false;out.clear();for(int i=end;i>=0&&i!=start;i=parents[i])out.push_back({g.minX+(double)(i%W)*g.cell,g.minY+std::floor((double)i/W)*g.cell});std::reverse(out.begin(),out.end());return true;}
// The ship's way out: from the ship to the nearest cell that is open by nature (not a tunnel someone dug).
bool Zone::escapeRoute(V2 t,std::vector<V2>& out){if(!grid.extra.contains("block"))return false;if(!cellPath(t,nullptr,[&](int i){return !grid.solid[(size_t)i];},out))return false;return out.size()>2;}
bool Zone::botSees(V2 p,V2 t){bool visible=true;world->rayCast(p,t,[&](b2Fixture* f,b2Vec2,b2Vec2,float){if(tagOf(f->GetBody()).kind==BodyTag::chunk){visible=false;return 0.f;}return 1.f;});return visible;}
// One bot's thinking for one tick, aimed at its target ship.
void Zone::botThink(Bot& bot,double dt,bool shipSafe){const J& def=data().bots[bot.species];const V2 p=vv(bot.body->GetPosition()),t=vv(target->body->GetPosition());const double dist=shipSafe?INFINITY:plDist(p,t);
 if(val(def,"smart",false)&&!shipSafe){seekerThink(bot,def,dt,p,t,dist);return;}
 const double mass=bot.body->GetMass(),thrust=def["thrust"];
 // Portal keep-out: a bot inside it is driven straight back out, and does nothing else.
 Portal q;if(nearPortal(p,D("BOT_RULES")["portalKeepout"].get<double>()+def["radius"].get<double>(),&q)){V2 away{p.x-q.x,p.y-q.y};if(away.len()<.01)away={1,0};away.normalize();forceToCenter(bot.body,{away.x*mass*thrust*2.5,away.y*mass*thrust*2.5});bot.hasBest=false;bot.path.clear();return;}
 bot.thinkIn-=1;if(bot.thinkIn>0&&bot.hasBest){forceToCenter(bot.body,{bot.best.x*mass*thrust,bot.best.y*mass*thrust});botAct(bot,def,p,t,dist,!shipSafe&&(val(def,"ranged",false)&&bot.fire-dt<=0?botSees(p,t):bot.visible),dt);return;}
 bot.thinkIn=3;const bool visible=!shipSafe&&botSees(p,t);bot.visible=visible;
 V2 desired{bot.home.x+jsmath::cos(clock*.3+bot.index)*8-p.x,bot.home.y+jsmath::sin(clock*.3+bot.index)*8-p.y};
 bot.pathTimer-=dt;if(dist<95&&!visible){if(bot.pathTimer<=0){bot.path=botPath(p,t);bot.pathTimer=2+random();}while(!bot.path.empty()&&plDist(p,bot.path[0])<3)bot.path.erase(bot.path.begin());if(!bot.path.empty())desired={bot.path[0].x-p.x,bot.path[0].y-p.y};}
 // Shooters hold range and strafe; rammers drive straight in.
 if(dist<75&&visible){desired={t.x-p.x,t.y-p.y};if(val(def,"ranged",false)){if(dist<24)desired={-desired.x,-desired.y};else if(dist<38){const double s=bot.index%2?-1:1;desired={-desired.y*s,desired.x*s};}}}if(desired.len()>.01)desired.normalize();
 // Local avoidance and separation keep groups from collecting in one pile.
 for(Bot* other:allBots())if(other!=&bot){const V2 o=vv(other->body->GetPosition());V2 d{p.x-o.x,p.y-o.y};const double len=d.len();if(len<9&&len>.1){const double k=(9-len)/len*.18;desired.x+=d.x*k;desired.y+=d.y*k;}}if(desired.len()>.01)desired.normalize();
 V2 best=desired;double score=-INFINITY;for(int j=-3;j<=3;j++){const double a=j*M_PI/6,ca=jsmath::cos(a),sa=jsmath::sin(a);const V2 d{desired.x*ca-desired.y*sa,desired.x*sa+desired.y*ca};double fr=1;
  world->rayCast(p,{p.x+d.x*10,p.y+d.y*10},[&](b2Fixture* f,b2Vec2,b2Vec2,float frac){if(f->GetBody()!=bot.body&&f->GetBody()!=target->body)fr=std::min(fr,(double)frac);return 1.f;});const double rating=fr*3+d.dot(desired);if(rating>score){score=rating;best=d;}}
 bot.best=best;bot.hasBest=true;forceToCenter(bot.body,{best.x*mass*thrust,best.y*mass*thrust});botAct(bot,def,p,t,dist,visible,dt);}
// Seekers hunt as a pack and try to trap the ship in its tunnel (see combat.js).
void Zone::seekerThink(Bot& bot,const J& def,double dt,V2 p,V2 t,double dist){const double m=bot.body->GetMass();bot.plan-=dt;
 if(bot.plan<=0){bot.plan=.8+random()*.4;std::vector<Bot*> pack;for(Bot* b:allBots())if(val(data().bots[b->species],"smart",false)&&plDist(vv(b->body->GetPosition()),t)<140)pack.push_back(b);
  std::stable_sort(pack.begin(),pack.end(),[&](Bot* a,Bot* b){return plDist(vv(a->body->GetPosition()),t)-plDist(vv(b->body->GetPosition()),t)<0;});int rank=-1;for(size_t i=0;i<pack.size();i++)if(pack[i]==&bot){rank=(int)i;break;}
  const ShipExt& e=target->ext;const double reach=std::max(e.r-e.l,e.b-e.t)/2+def["radius"].get<double>()+1;std::vector<V2> route;const bool hasRoute=rank>0&&escapeRoute(t,route);
  if(rank<=0){bot.role="ram";bot.goal=t;bot.hasGoal=true;}
  else if(hasRoute){bot.role="trap";int fi=-1;for(size_t i=0;i<route.size();i++)if(plDist(route[i],t)>reach){fi=(int)i;break;}const int k=std::min((int)route.size()-1,std::max(0,fi)+(rank-1)*1);bot.goal=route[k];bot.hasGoal=true;
   const int pk=std::max(0,k-1);if(pk<(int)route.size()){bot.toward=route[pk];}else bot.toward=t;bot.hasToward=true;}
  else{bot.role="flank";const double a=rank*2.4+bot.index*.37;bot.goal={t.x+jsmath::cos(a)*(reach+2),t.y+jsmath::sin(a)*(reach+2)};bot.hasGoal=true;}
  bot.path.clear();if(plDist(p,bot.goal)>5){std::vector<V2> path;if(cellPath(p,&bot.goal,nullptr,path))bot.path=path;}}
 const V2 goal=bot.hasGoal?bot.goal:t;while(!bot.path.empty()&&plDist(p,bot.path[0])<2.2)bot.path.erase(bot.path.begin());
 const V2 aim=!bot.path.empty()?bot.path[0]:goal;V2 desired{aim.x-p.x,aim.y-p.y};
 // Parked in the escape route: lean on the ship (or the seeker in front) to keep the plug tight.
 if(bot.role=="trap"&&plDist(p,goal)<2.5){const V2 tw=bot.hasToward?bot.toward:t;desired={tw.x-p.x,tw.y-p.y};bot.body->SetLinearDamping(6);}else bot.body->SetLinearDamping(2);
 if(desired.len()>.01)desired.normalize();const double thrust=def["thrust"];forceToCenter(bot.body,{desired.x*m*thrust,desired.y*m*thrust});botAct(bot,def,p,t,dist,true,dt);}
void Zone::botAct(Bot& bot,const J& def,V2 p,V2 t,double dist,bool visible,double dt){
 if(val(def,"ranged",false)){bot.fire-=dt;if(bot.fire<=0&&dist<70&&dist>7&&visible){const double speed=36,time=dist/speed;const V2 v=vv(target->body->GetLinearVelocity());const double angle=jsmath::atan2(t.y+v.y*time-p.y-5*time*time,t.x+v.x*time-p.x);const int count=def["shots"];
   bot.volley.clear();for(int n=0;n<count;n++)bot.volley.push_back({n*D("BOT_RULES")["volleyGap"].get<double>(),angle+(n-(count-1)/2.0)*val(def,"spread",.075)+(random()-.5)*.012});bot.volleyClock=0;bot.fire=def["interval"].get<double>()+random()*1.5;}
  // Volley shots leave one by one.
  if(!bot.volley.empty()){bot.volleyClock+=dt;while(!bot.volley.empty()&&bot.volley[0].at<=bot.volleyClock){const double a=bot.volley[0].a;bot.volley.erase(bot.volley.begin());const std::string st=def["shotType"];const J& A=data().ammo;const J* am=A.contains(st)?&A[st]:nullptr;
    // scattershot bots fire the ammo's pellet spread; each pellet carries a share of the shot
    const int n=am&&val(*am,"pellets",0)?val(*am,"pellets",0):1;for(int k=0;k<n;k++){const double ak=a+(n>1?((double)k/(n-1)-.5)*(am&&val(*am,"spread",0.0)?val(*am,"spread",0.0):.2):0);const V2 d{jsmath::cos(ak),jsmath::sin(ak)};
     EnemyShot s;s.p=p;s.drawFrom=def["radius"];s.v={d.x*36,d.y*36};s.life=n>1?(am&&val(*am,"life",0.0)?val(*am,"life",0.0):.75)*2.5:4;s.type=st;s.damage=n>1?jsRound(def["damage"].get<double>()*1.6/n):def["damage"].get<double>();s.owner=bot.body;enemyShots.push_back(s);}}}}
 else{bot.contactCd=std::max(0.0,bot.contactCd-dt);if(bot.contactCd==0&&dist!=INFINITY&&botTouchingShip(bot)){const V2 sp=vv(target->body->GetPosition());if(host.damage){const V2 lp{p.x-sp.x,p.y-sp.y};host.damage(target->id,def["contact"].get<double>(),lp,nullptr,"");}
   bot.contactCd=def["contactInterval"];V2 away{p.x-t.x,p.y-t.y};if(away.len()>.01){away.normalize();const double km=bot.body->GetMass()*def["knockback"].get<double>();impulse(bot.body,{away.x*km,away.y*km});
    // rammers shove the ship back too
    if(val(def,"shipKnock",0.0)&&target&&!target->docked&&target->body->GetType()==b2_dynamicBody){const double sk=target->mass*def["shipKnock"].get<double>();const V2 v=vv(target->body->GetLinearVelocity());target->body->SetAwake(true);setVelocity(target->body,{v.x-away.x*sk/target->mass,v.y-away.y*sk/target->mass});}}}}}
// ---- Rounds --------------------------------------------------------------------------------------------------------
// What a mined rock gives: plain rock sometimes iron; diamond ore an RC turret; Canary seams iron or flux; Pits
// treasure blocks one roll of TREASURE_LOOT. Each also adds leaderboard score.
void Zone::mineRock(const std::string& id,double roll){Rock* rp=rocks.get(id);if(!rp)return;const Rock r=*rp;removeRock(id);mined.insert(id);if(host.mined)host.mined(id,seed);
 const std::string kind=!r.kind.empty()?r.kind:r.ore?"ore":"rock";const J& S=D("SCORE");const bool canary=val(*def,"tiles","")=="canary";
 if(kind=="rock"){if(roll<.25&&!canary)addWorldLoot("iron",{r.x,r.y},16,{0,0});addScore(S["rock"]);}
 else if(kind=="ore"){addWorldLoot(D("TURRET_ORE_DROPS")[(size_t)((long)std::floor(roll*3)%3)],{r.x+.8,r.y},1,{0,0});addScore(S["ore"]);}
 else if(kind=="iron"){addWorldLoot("iron",{r.x,r.y},canary?D("CANARY_IRON_DROP").get<int>():16,{0,0});addScore(S["ore"]);}
 else if(kind=="flux"){addWorldLoot("flux",{r.x,r.y},4,{0,0});addScore(S["ore"]);}
 else if(kind=="treasure"){const J& L=D("TREASURE_LOOT");const J& e=L[(size_t)((long)std::floor(roll*L.size())%(long)L.size())];const std::string type=e[0];const int count=e[1];addWorldLoot(type,{r.x,r.y},count,{0,0});addScore(S["treasure"]);
  toastAll("Treasure block cracked: "+std::to_string(count)+" "+D("NAMES")[type].get<std::string>()+"!");}}
// Damage a shot deals now: trash decays over its flight; flak fragments carry their own number.
double Zone::shotDamage(const Shot& s)const{const J& A=data().ammo;const J& def=A.contains(s.type)?A[s.type]:A["ammo"];if(!std::isnan(s.damage))return s.damage;
 if(def.contains("decay")){const double f=1-std::max(0.0,s.life)/(s.maxLife?s.maxLife:def["life"].get<double>());return def["damage"].get<double>()*(1-(1-def["decay"].get<double>())*f);}return def["damage"];}
void Zone::shotImpulse(const Shot& s,b2Body* body,double mass,double scale){const J& A=data().ammo;if(!A.contains(s.type))return;const double imp=val(A[s.type],"impulse",0.0);if(!imp||!std::isnan(s.damage))return;V2 d=s.v;d.normalize();const double k=imp*mass*scale;impulse(body,{d.x*k,d.y*k});}
static double rockDamage(const J& def,double dmg){return (val(def,"mine",0.0)?dmg*def["mine"].get<double>()/def["damage"].get<double>():dmg)*D("WORLD_DAMAGE_SCALE").get<double>();}
// A round can hit its own ship once it has cleared the hull (a sniper ricochet, a slug the ship runs into).
bool Zone::shotLeftOwner(const Shot& s){FleetShip* f=fleet.get(s.owner);if(!f)return true;const V2 o=vv(f->body->GetPosition()),q{s.p.x-o.x,s.p.y-o.y};const ShipExt& e=f->ext;return q.x<e.l-1||q.x>e.r+1||q.y<e.t-1||q.y>e.b+1;}
// A round inside a critical ship: this step's path in that ship's frame. "hit" (it struck a tile and stops there),
// "exit" (it left the hull and flies on), or "" (still crossing open space inside).
std::string Zone::shotInside(Shot& s,V2 next,double amount){FleetShip* f=fleet.get(s.inside);if(!f){s.inside.clear();return "exit";}const V2 o=vv(f->body->GetPosition());
 const J r=host.pierce?host.pierce(f->id,amount,{s.p.x-o.x,s.p.y-o.y},{next.x-o.x,next.y-o.y}):J({{"exit",true}});
 if(r.is_object()&&r.contains("hit")){s.p={val(r["hit"],"x",0.0)+o.x,val(r["hit"],"y",0.0)+o.y};return "hit";}if(r.is_object()&&val(r,"exit",false)){s.inside.clear();return "exit";}return "";}
void Zone::tickShots(double dt){std::vector<Shot> add;const double gravity=val(*def,"shotGravity",0.0);const J& A=data().ammo;
 for(auto& s:shots){s.v.y+=gravity*dt;const J& def=A.contains(s.type)?A[s.type]:A["ammo"];
  // Flak: one shell that bursts into fragments part-way through its flight.
  if(def.contains("burst")&&std::isnan(s.damage)&&s.maxLife-s.life>=def["burst"]["after"].get<double>()){const J& b=def["burst"];const double base=jsmath::atan2(s.v.y,s.v.x);const int count=b["count"];
   for(int k=0;k<count;k++){const double a=base+((double)k/(count-1)-.5)*b["spread"].get<double>();Shot f;f.type=s.type;f.p=s.p;f.v={jsmath::cos(a)*b["speed"].get<double>(),jsmath::sin(a)*b["speed"].get<double>()};f.life=f.maxLife=b["life"];f.damage=b["damage"];f.frag=true;f.owner=s.owner;f.selfArmed=s.selfArmed;add.push_back(f);}s.life=0;continue;}
  scoreOwner=s.owner;if(!s.owner.empty()&&!s.selfArmed&&shotLeftOwner(s))s.selfArmed=true;const V2 next{s.p.x+s.v.x*dt,s.p.y+s.v.y*dt};
  // inside a critical ship: it flies on through, striking the first tile in its way
  if(!s.inside.empty()){const std::string r=shotInside(s,next,s.pierceDamage);if(r=="hit"){s.life=0;continue;}if(r!="exit"){s.p=next;s.life-=dt;continue;}}
  std::string hit;double closest=1;V2 at,normal;bool hasNormal=false;const V2 dir=[&]{const double d=std::max(1e-6,plDist(s.p,next));return V2((next.x-s.p.x)*(1/d),(next.y-s.p.y)*(1/d));}();
  world->rayCast(s.p,next,[&](b2Fixture* f,b2Vec2 pt,b2Vec2 n,float fraction){const BodyTag tg=tagOf(f->GetBody());if(!s.owner.empty()&&tg.kind==BodyTag::ghost&&tg.id==s.owner&&!s.selfArmed)return -1.f;if(!s.passed.empty()&&tg.kind==BodyTag::ghost&&tg.id==s.passed)return -1.f;
   if(tg.kind==BodyTag::boulder&&fraction<closest){closest=fraction;hit="boulder:"+tg.id;at=vv(pt);normal=vv(n);hasNormal=true;return 1.f;}
   std::string id=tg.kind==BodyTag::chunk?rockAtHit(vv(pt),dir):"";if(id.empty())id=tg.kind==BodyTag::bot?"bot:"+tg.id+":"+std::to_string(tg.index):tg.kind==BodyTag::ghost?"ghost:"+tg.id:"";
   if(!id.empty()&&fraction<closest){closest=fraction;hit=id;at=vv(pt);normal=vv(n);hasNormal=true;}return 1.f;});
  if(!hit.empty()){const double dmg=shotDamage(s);
   if(hit.rfind("boulder:",0)==0){Boulder* b=nullptr;for(auto& x:boulders)if("boulder:"+x.id==hit)b=&x;V2 d=s.v;d.normalize();
    // Boulders barely notice ordinary rounds; punch shoves them hard and yank drags them back toward the shooter.
    if(b){const double imp=A.contains(s.type)?val(A[s.type],"impulse",0.0):0,k=b->body->GetMass()*(imp?imp*BOULDER_KICK:.25);impulseAt(b->body,{d.x*k,d.y*k},at);b->body->SetAwake(true);}s.life=0;}
   else if(hit.rfind("ghost:",0)==0){const std::string tid=hit.substr(6);const bool self=!s.owner.empty()&&tid==s.owner;FleetShip* own=fleet.get(s.owner);
    const double amount=dmg*(self?1:pvpMultiplierFor(own?own->size:0,id));V2 d=s.v;d.normalize();J res;
    if(FleetShip* t=fleet.get(tid)){const V2 o=vv(t->body->GetPosition());if(host.pvpHit)res=host.pvpHit(tid,amount,{at.x-o.x,at.y-o.y},d,s.frag?"flak":s.type.empty()?"ammo":s.type,scoreOwner);}
    if(amount>0&&!self)addScore(amount/100*D("SCORE")["pvpPer100"].get<double>());
    // a critical hull lets it in
    if(res.is_object()&&val(res,"pierce",false)){s.inside=s.passed=tid;s.pierceDamage=amount;s.p=at;s.life-=dt;continue;}s.life=0;}
   else if(hit.rfind("bot:",0)==0){const size_t c1=hit.find(':',4);const std::string species=hit.substr(4,c1-4);const int index=std::stoi(hit.substr(c1+1));if(Bot* bot=findBot(species,index))shotImpulse(s,bot->body,bot->body->GetMass(),BOT_PUNCH);damageBot(dmg,species,index);s.life=0;}
   else{Rock* r=rocks.get(hit);if(r->kind=="hazard"){s.life=0;continue;}if(r->kind=="seeker"){wakeSeeker(hit);s.life=0;continue;}
    if(val(def,"rockBreaker",false)&&std::isnan(s.damage))r->hp=0;else r->hp-=rockDamage(def,dmg);if(!hurtRocks.has(r->id))hurtRocks.set(r->id,true);if(r->hp<=0)mineRock(hit,random());
    // Sniper rounds ricochet off rock.
    if(s.bounces>0&&hasNormal){s.bounces--;const double vn=s.v.x*normal.x+s.v.y*normal.y;s.v={s.v.x-2*vn*normal.x,s.v.y-2*vn*normal.y};s.p={at.x+normal.x*.05,at.y+normal.y*.05};s.life-=dt;continue;}s.life=0;}}
  s.p=next;s.life-=dt;}
 {std::vector<Shot> keep;for(auto& s:shots)if(s.life>0)keep.push_back(s);shots=keep;}for(auto& s:add)shots.push_back(s);}
// Bot bullets against every hull in the zone (critical hulls let them through to the tiles behind).
void Zone::zsEnemyShots(double dt){const J& A=data().ammo;for(auto& s:enemyShots){s.v.y+=10*dt;const V2 next{s.p.x+s.v.x*dt,s.p.y+s.v.y*dt};b2Body* hit=nullptr;V2 point;double fraction=1;
  const double dmg=s.damage?s.damage:(A.contains(s.type)?A[s.type]:A["ammo"])["damage"].get<double>();
  if(s.hasInside){Shot tmp;tmp.p=s.p;tmp.inside=s.inside;const std::string r=shotInside(tmp,next,dmg);s.p=tmp.p;if(tmp.inside.empty())s.hasInside=false;if(r=="hit"){s.life=0;continue;}if(r!="exit"){s.p=next;s.life-=dt;continue;}}
  world->rayCast(s.p,next,[&](b2Fixture* f,b2Vec2 p,b2Vec2,float t){b2Body* b=f->GetBody();const BodyTag tg=tagOf(b);if(b==s.owner||(s.hasThrough&&tg.kind==BodyTag::ghost&&tg.id==s.through))return -1.f;if(t<fraction){hit=b;point=vv(p);fraction=t;}return t;});
  if(hit){const BodyTag tg=tagOf(hit);FleetShip* f=tg.kind==BodyTag::ghost?fleet.get(tg.id):nullptr;
   if(f){V2 d=s.v;d.normalize();const double imp=A.contains(s.type)?val(A[s.type],"impulse",0.0):0;if(imp&&!f->docked){const double k=f->mass*5*imp;const V2 v=vv(f->body->GetLinearVelocity());f->body->SetAwake(true);setVelocity(f->body,{v.x+d.x*k/f->mass,v.y+d.y*k/f->mass});f->kx+=d.x*5*imp;f->ky+=d.y*5*imp;}
    const V2 o=vv(f->body->GetPosition());J through=host.damage?host.damage(f->id,dmg,{point.x-o.x,point.y-o.y},&d,s.type):J();
    if(through.is_object()&&val(through,"pierce",false)){s.through=f->id;s.hasThrough=true;s.inside=f->id;s.hasInside=true;s.p=point;s.life-=dt;continue;}
    if(through.is_object()&&through.contains("x")){s.through=f->id;s.hasThrough=true;s.p={val(through,"x",0.0)+o.x,val(through,"y",0.0)+o.y};s.life-=dt;continue;}}
   s.life=0;}
  s.p=next;s.life-=dt;}
 std::vector<EnemyShot> keep;for(auto& s:enemyShots)if(s.life>0)keep.push_back(s);enemyShots=keep;}
}
