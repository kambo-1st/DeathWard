#include "combat/Simulation.hpp"
#include "world/SourceDestructibles.hpp"
#include "world/SourceSacrificeRoom.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
using namespace dw;
void check(bool yes,const char *why){if(!yes)throw std::runtime_error(why);}
void ticks(Simulation &s,int n){for(int i=0;i<n;++i)s.step({});}
Simulation fixture(){Simulation s(69,1,{},MissionTheme::Mine,false);s.arena=Arena{};s.arena.bounds={{-30,-1,-30},{30,8,30}};s.arena.rooms.resize(1);auto &r=s.arena.rooms[0];r.bounds=s.arena.bounds;r.center=r.entry={0,.85f,0};r.kind=RoomKind::Empty;r.floors={{{-30,-.4f,-30},{30,0,30}}};s.arena.rebuildWalls();s.enemies.clear();s.projectiles.clear();s.hazards.clear();s.moneyPickups.clear();s.heartPickups.clear();s.rooms.assign(1,{});s.room=0;s.debugScenario=true;s.player.position={15,.85f,15};s.roomClear=true;s.player.hp=6;return s;}
void prop(Simulation &s,BreakableKind kind,Vector3 at,uint32_t seed=1){Breakable p;p.id=s.arena.breakables.size()+1;p.kind=kind;p.room=0;p.paid=true;p.rewardPosition=at;p.bounds={{at.x-.55f,0,at.z-.55f},{at.x+.55f,1.35f,at.z+.55f}};p.lootSeed=seed;if(kind==BreakableKind::SourceTnt)p.health=p.initialHealth=4;s.arena.breakables.push_back(p);s.arena.rebuildWalls();}
void blast(Simulation &s,Vector3 at,float radius=.6f){Event e;e.type=EventType::Explosion;e.position=e.origin=at;e.damage=320;e.radius=radius;e.demolition=Demolition::SpentDynamite;e.ordinaryRockBlast=true;check(s.queueRoot(e),"blast admitted");s.step({});}
void native(){
 const auto root=std::filesystem::path(DEATHWARD_TEST_ROOT)/"docs/reports/isaac-first-floor-parity/d14a36-sacrifice-rocks-tnt/source";
 for(const auto file:{"tnt-hits.csv","alt-drops.csv"}){std::ifstream in(root/file);check(bool(in),"native evidence available");std::string line;std::getline(in,line);int count=0;while(std::getline(in,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);
 if(std::string(file)=="tnt-hits.csv"){int state,damage,after,accepted;uint32_t draw;row>>state>>damage>>draw>>after>>accepted;check(sourceTntHitState(state,damage,draw)==after,"native four-stage TNT damage");}
 else {uint32_t seed,after;int kind,number;row>>seed>>kind>>number>>after;auto s=seed;auto drops=sourceBasementAltDrops(s);check(drops.count==number,"native pot drop count");if(number){check(drops.entries[0].type==(kind==85?85:5)&&drops.entries[0].variant==(kind==20?20:0),"native pot outcome");if(kind==20)for(int i=0;i<number;++i)propRandom(after,5,9,7);}check(s==after,"native pot RNG progression");}++count;}std::cout<<"PASS "<<file<<' '<<count<<" native comparisons\n";}
}
void chains(){
 auto s=fixture();for(float x:{0.f,2.5f,5.f})prop(s,BreakableKind::SourceTnt,{x,.85f,0});prop(s,BreakableKind::CrackedRock,{7.5f,.85f,0});
 blast(s,{0,.85f,0});check(s.arena.breakables[0].health==0&&!s.arena.breakables[0].solid()&&!s.arena.breakables[0].destroyed,"armed TNT collision opens before detonation");
 BalancePreset p;p.mechanicsFingerprint=s.content->fingerprint();auto bytes=encodeExpedition(s,p,p,p);auto restore=decodeExpedition(bytes,s.summary());
 for(int i=0;i<35;++i){s.step({});restore.run->step({});check(encodeExpedition(s,p,p,p)==encodeExpedition(*restore.run,p,p,p),"fuse/chain continuation identical after snapshot");}
 check(std::all_of(s.arena.breakables.begin(),s.arena.breakables.end(),[](const auto &p){return p.destroyed;}),"three TNT chain detonations demolish terminal rock");check(s.stats.explosions==4,"one trigger and exactly three TNT blasts");ticks(s,60);check(s.stats.explosions==4,"no repeated TNT explosions");
 auto pressure=fixture();prop(pressure,BreakableKind::SourceTnt,{0,.85f,0});blast(pressure,{0,.85f,0});pressure.limits.queuedEvents=0;ticks(pressure,15);check(!pressure.arena.breakables[0].destroyed&&pressure.arena.breakables[0].fuse==0,"due blast retained under queue pressure");pressure.limits.queuedEvents=2048;ticks(pressure,2);check(pressure.arena.breakables[0].destroyed&&pressure.stats.explosions==2,"one blast after capacity returns");
 for(int mode=0;mode<3;++mode){auto v=fixture();prop(v,BreakableKind::SourceTnt,{0,.85f,0});blast(v,{0,.85f,0});v.player.position={1.2f,.85f,0};if(mode==1)v.player.dodge=.5f;if(mode==2)v.bookProtectionRemaining=.5f;ticks(v,8);check(v.player.hp==(mode?6:4),"TNT full-heart damage respects dodge/book immunity");}
 std::cout<<"PASS chains, demolition, exact live snapshot continuation, queue pressure and immunity\n";
}
void shooting(){std::vector<int> baseline;
 for(float damage:{1.f,100.f}){auto s=fixture();s.tunePlayer(6,damage);prop(s,BreakableKind::SourceTnt,{0,.85f,0});s.player.position={0,.85f,6};Input fire;fire.fire=true;fire.aim={0,.85f,0};fire.aimDirection=Vector3{0,0,-1};std::vector<int> states;
 for(int i=0;i<240&&s.arena.breakables[0].health>0;++i){auto before=s.arena.breakables[0].health;s.step(fire);if(s.arena.breakables[0].health!=before)states.push_back(s.arena.breakables[0].health);}
 ticks(s,8);check(s.arena.breakables[0].destroyed&&states.size()>=2&&states.size()<=4,"actual impacts use hit count independent of shot damage");if(damage==1)baseline=states;else check(states==baseline,"low/high damage produce identical TNT stages");check(s.player.hp==6,"safe shooting distance");}
 for(float dt:{1.f/30,1.f/60,1.f/120}){auto s=fixture();prop(s,BreakableKind::SourceTnt,{0,.85f,0});blast(s,{0,.85f,0});const int steps=int(std::round(SourceTntDelay/dt));for(int i=1;i<steps;++i){s.step({},dt);check(!s.arena.breakables[0].destroyed,"TNT does not explode early");}s.step({},dt);check(s.arena.breakables[0].destroyed,"TNT explodes after three native updates across partitions");}
 auto s=fixture();prop(s,BreakableKind::SourceTnt,{0,.85f,0});blast(s,{0,.85f,0});s.arena.breakables[0].room=1;ticks(s,60);check(!s.arena.breakables[0].destroyed&&s.arena.breakables[0].fuse==SourceTntDelay,"inactive room fuse dormant");s.arena.breakables[0].room=0;ticks(s,8);check(s.arena.breakables[0].destroyed,"return resumes fuse");
 std::cout<<"PASS real low/high-damage impacts, three-update timing at30/60/120Hz and dormant-room fuse\n";
}

void drops(){
 for(int kind:{0,20,85}){uint32_t seed=1;for(;;++seed){auto rng=seed;auto d=sourceBasementAltDrops(rng);if((kind==0&&d.count==0)||(d.count&&d.entries[0].type==(kind==85?85:5)))break;}
 auto s=fixture();prop(s,BreakableKind::BasementAltRock,{0,.85f,0},seed);s.limits.enemies=0;blast(s,{0,.85f,0});auto &p=s.arena.breakables[0];check(p.destroyed&&!s.arena.blocked(p.rewardPosition,.48f)&&p.sourceDropsResolved,"pot demolition opens collision and resolves once");if(kind==85){check(p.sourceDelivered==0,"spider capacity preserves exact outcome");s.limits.enemies=100;}ticks(s,40);check(p.sourceDelivered==p.sourceDrops.count,"pending drops eventually delivered");if(kind==85)check(s.enemies.size()==size_t(p.sourceDrops.count),"ordinary hostile spiders admitted");if(kind==20)check(s.moneyPickups.size()==size_t(p.sourceDrops.count),"physical coins admitted");auto number=p.sourceDelivered;blast(s,{0,.85f,0});check(p.sourceDelivered==number,"duplicate demolition cannot pay again");}
 auto s=fixture();s.roomProps.rewards=false;prop(s,BreakableKind::BasementAltRock,{0,.85f,0});blast(s,{0,.85f,0});check(s.arena.breakables[0].sourceDrops.count==0,"existing live prop-rewards switch governs future pot rolls");
 std::cout<<"PASS no drop/coins/spiders, capacity, once-only payout and live rewards control\n";
}
int main(){try{std::cout<<std::unitbuf;native();chains();shooting();drops();return 0;}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
