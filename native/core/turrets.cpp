// Turrets (dist/modules/combat.js): RC turrets fired from the helm in a fast wave, turret controllers and manned
// burst/auto turrets, bursts finishing on their own; the rounds they fire leave for the zone (room-runtime tickShots).
#include "ship.h"
#include "jsmath.h"
namespace nd {
static const double TURRET_WAVE=.03,TURRET_WAVE_MAX=.25,MAN_REACH=4;
static V2 worldOf(const Ship& s,V2 l){return {l.x+s.shipPos.x,l.y+s.shipPos.y};}
static std::string turretKey(const Mount& m){return "T:"+m.side+":"+std::to_string(m.at);}
static std::string ctrlKey(const Mount& m){return m.side+":"+std::to_string(m.at);}
static double reloadOf(const Mount& m){return turretReload(m.starterRC,m.kind,m.ammoType);}
// A turret fires only outward through its own wall (the aim at least slightly away from the hull).
bool Ship::turretAim(const Mount& m,V2 aim,Aim& out)const{const V2 at=worldOf(*this,mountPoint(m));V2 dir{aim.x-at.x,aim.y-at.y};const V2 in=inward(m),o{-in.x,-in.y};
 if(dir.len()<.1)return false;dir.normalize();if(dir.dot(o)<.12)return false;out={at,dir};return true;}
// Several turrets don't all fire on the same frame: they go off in a very fast wave (TURRET_WAVE seconds apart, the
// whole volley within TURRET_WAVE_MAX), sweeping across the ship at right angles to the shot.
std::vector<std::pair<Mount*,double>> Ship::waveOrder(std::vector<Mount*> list,V2 aim){std::vector<std::pair<Mount*,double>> out;if(list.size()<2){for(Mount* m:list)out.push_back({m,0});return out;}
 const V2 c=shipPos;V2 d{aim.x-c.x,aim.y-c.y};if(d.len()<.1)d={1,0};d.normalize();
 std::vector<std::pair<Mount*,double>> k;for(Mount* m:list){const V2 p=worldOf(*this,mountPoint(*m));k.push_back({m,(p.x-c.x)*-d.y+(p.y-c.y)*d.x});}
 std::stable_sort(k.begin(),k.end(),[](const auto& a,const auto& b){return a.second-b.second<0;});const double gap=std::min(TURRET_WAVE,TURRET_WAVE_MAX/(list.size()-1));
 for(size_t i=0;i<k.size();i++)out.push_back({k[i].first,i*gap});return out;}
// The pilot's click: every loaded RC turret (not burst/auto) on a wall facing the aim fires, in a wave.
void Ship::fireRC(Crew& c){if(!combatHere()){toast("Weapons disabled in "+val(zoneDefHere(),"name","")+".");return;}if(fireCooldown>0)return;const V2 aim=c.mouse;int reloading=0;std::vector<Mount*> ready;
 for(auto& m:mounts){if(!(m.type=="turret"&&m.kind.empty()&&m.ammo>0))continue;if(m.reload>0||m.waving){reloading++;continue;}Aim a;if(turretAim(m,aim,a))ready.push_back(&m);}
 for(auto& [m,delay]:waveOrder(ready,aim)){m->reload=reloadOf(*m)+delay;m->hasReload=true;if(delay>0){m->waving=true;m->hasWave=true;m->waveIn=delay;m->waveAim=aim;}else{Aim a;turretAim(*m,aim,a);fireMountRound(*m,a.dir);m->recoilUntil=clock+.14;}}
 fireCooldown=.05;if(ready.empty()&&!reloading)toast("Load ammo into an RC on the side facing the target.");}
void Ship::fireMountRound(Mount& m,V2 dir){const V2 at=worldOf(*this,mountPoint(m));m.ammo--;m.recoilUntil=clock+.12;m.hasRecoil=true;m.aimAngle=jsmath::atan2(dir.y,dir.x);m.aimed=true;fireRound(m.ammoType.empty()?"ammo":m.ammoType,{at.x+dir.x*2,at.y+dir.y*2},dir);}
// One round of any ammo type (era.js AMMO): scatter fires a fan of pellets, everything else one projectile.
void Ship::fireRound(const std::string& type,V2 at,V2 dir){const J& A=data().ammo;const bool known=A.contains(type);const J& def=known?A[type]:A["ammo"];const int n=val(def,"pellets",1)?val(def,"pellets",1):1;
 const double base=jsmath::atan2(dir.y,dir.x),speed=val(def,"speed",0.0),life=val(def,"life",0.0),spread=val(def,"spread",0.0);const V2 v=shipVel;
 for(int k=0;k<n;k++){const double a=base+(n>1?((double)k/(n-1)-.5)*spread:0);const V2 d{jsmath::cos(a),jsmath::sin(a)};Shot s;s.type=known?type:"ammo";s.p=at;s.v={d.x*speed+v.x*.2,d.y*speed+v.y*.2};s.life=life;s.maxLife=life;s.bounces=val(def,"bounces",0);shots.push_back(s);}}
// Manning a burst or auto turret directly: click it (wrench or empty hand), aim with the mouse, hold to fire.
Mount* Ship::mannedTurret(const std::string& k){if(k.rfind("T:",0)!=0)return nullptr;for(auto& m:mounts)if(m.type=="turret"&&turretKey(m)==k)return &m;return nullptr;}
bool Ship::manTurret(Crew& c,Mount& m){if(!(m.kind=="burst"||m.kind=="auto"))return false;if(c.piloting)return false;if((vv(c.body->GetPosition())-mountPoint(m)).len()>MAN_REACH){toast("Move closer to man the turret.");return true;}
 c.manning=turretKey(m);toast(std::string("Manning the ")+(m.kind=="burst"?"burst":"auto")+" turret: aim with the mouse, hold to fire. Move to let go.");return true;}
bool Ship::canPull(const Mount& m,V2 aim)const{Aim a;return m.ammo>0&&!(m.reload>0)&&!(m.burstLeft>0)&&!m.waving&&turretAim(m,aim,a);}
void Ship::pullTrigger(Mount& m,V2 aim,double delay){if(!canPull(m,aim))return;Aim a;turretAim(m,aim,a);const J& def=turretDef(m.starterRC,m.kind);
 if(m.kind=="burst"){m.burstLeft=def["burst"].get<double>();m.burstTimer=delay;m.burstDir=a.dir;m.reload=reloadOf(m)+delay;m.hasBurst=m.hasReload=true;}
 else if(delay>0){m.waving=true;m.hasWave=true;m.waveIn=delay;m.waveAim=aim;m.reload=reloadOf(m)+delay;m.hasReload=true;}else{fireMountRound(m,a.dir);m.reload=reloadOf(m);m.hasReload=true;}}
void Ship::controllerFire(Crew& c){const V2 p=vv(c.body->GetPosition());if(Mount* mt=mannedTurret(c.manning)){if((p-mountPoint(*mt)).len()>MAN_REACH+1.5){c.manning.clear();return;}if(!combatHere())return;pullTrigger(*mt,c.mouse,0);return;}
 Mount* t=nullptr;if(!c.manning.empty())for(auto& m:mounts)if(m.type=="turret_controller"&&ctrlKey(m)==c.manning){t=&m;break;}
 if(!t||(p-mountPoint(*t)).len()>data().raw.at("TURRET_CONTROLLER").at("reach").get<double>()+1.5){c.manning.clear();return;}if(!combatHere())return;const V2 aim=c.mouse;
 std::vector<Mount*> list;for(const Mount* m:controlledTurrets(*t))if(canPull(*m,aim))list.push_back(&mounts[m-mounts.data()]);for(auto& [m,delay]:waveOrder(list,aim))pullTrigger(*m,aim,delay);}
// Burst turrets finish their bursts on their own; a wave's later turrets fire when their turn comes.
void Ship::tickTurrets(double dt){const double gap=data().raw.at("TURRETS").at("burst").at("gap").get<double>();
 for(auto& m:mounts){if(m.reload>0)m.reload=std::max(0.0,m.reload-dt);
  if(m.waving){m.waveIn-=dt;if(m.waveIn<=0){Aim a;const bool ok=turretAim(m,m.waveAim,a);m.waving=false;if(ok&&m.ammo>0&&combatHere()){fireMountRound(m,a.dir);if(m.kind.empty())m.recoilUntil=clock+.14;}}}
  if(m.burstLeft>0){m.burstTimer-=dt;if(m.burstTimer<=0){if(m.ammo>0&&combatHere())fireMountRound(m,m.burstDir);m.burstLeft=m.ammo>0?m.burstLeft-1:0;m.burstTimer=gap;}}}}
}
