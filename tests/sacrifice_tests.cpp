#include "combat/Simulation.hpp"
#include "core/BalancePreset.hpp"
#include "world/SourceSacrificeRoom.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace dw;
const auto Root=std::filesystem::path(DEATHWARD_TEST_ROOT);
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
void ticks(Simulation &s,int n){for(int i=0;i<n;++i)s.step({});}
void walk(Simulation &s,Vector3 p){Input in;in.moveTarget=p;s.step(in);for(int i=0;i<3000&&s.moveDestination();++i)s.step({});Input stop;stop.standStill=true;s.step(stop);}
Simulation generated(uint64_t seed,float scale=1,bool enabled=true){return Simulation(seed,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,0,ExpeditionPacing::Compact,defaultMechanics(),scale,7,9,.26f,true,1,true,true,true,true,true,true,1,1,MonstroTuning{},DukeTuning{},false,255,RoomPropsTuning{},true,true,enabled);}
Simulation fixture(){Simulation s(69,1,{},MissionTheme::Mine,false);s.arena=Arena{};s.arena.bounds={{-50,-1,-50},{50,8,50}};s.arena.rooms.resize(1);auto &r=s.arena.rooms[0];r.bounds=s.arena.bounds;r.center={0,.85f,0};r.sacrifice=true;r.kind=RoomKind::Empty;r.floors={{{-50,-.4f,-50},{50,0,50}}};s.arena.rebuildWalls();s.enemies.clear();s.projectiles.clear();s.hazards.clear();s.moneyPickups.clear();s.heartPickups.clear();s.rooms.assign(1,{});s.room=0;s.debugScenario=true;s.godMode=false;s.player.position=r.center;s.roomClear=true;s.arena.sacrificeRoom=0;s.sacrificeState.rng=42;return s;}
void native(){std::ifstream in(Root/"docs/reports/isaac-first-floor-parity/d14a32-sacrifice-spikes/source/native-early-rewards.csv");check(bool(in),"native evidence exists");std::string l;std::getline(in,l);int count=0;while(std::getline(in,l)){std::replace(l.begin(),l.end(),',',' ');std::istringstream r(l);uint32_t seed,after,pickup,local;int before,counter,penny;r>>seed>>before>>counter>>after>>penny>>pickup>>local;check(sourceEarlySacrifice(seed)==pickup&&seed==after&&counter==before+1&&bool(pickup)==bool(penny),"native early reward identity and grid RNG");++count;}check(count==4108,"4108 native cases");std::cout<<"PASS 4108 native early reward comparisons\n";}
void admission(){
 for(int gate=0;gate<7;++gate){auto s=fixture();if(gate==0)s.player.dodge=1;else if(gate==1)s.player.hurt=1;else if(gate==2)s.bookProtectionRemaining=1;else if(gate==3)s.godMode=true;else if(gate==4)s.sacrificeTuning.enabled=false;else if(gate==5)s.player.position.x=2;else s.player.hp=0;s.updateSacrifice();check(s.sacrificeState.offerings==0&&s.sacrificeState.rng==42,"rejected contact never advances counter or RNG");}
 auto s=fixture();auto rng=s.sacrificeState.rng;const auto one=sourceEarlySacrifice(rng);s.updateSacrifice();check(s.player.hp==4&&s.sacrificeState.offerings==1&&s.sacrificeState.rng==rng&&s.sacrificeState.pendingPenny==one,"one full red heart; exact native penny");s.updateSacrifice();check(s.player.hp==4&&s.sacrificeState.offerings==1,"hurt immunity prevents repeat");s.player.hurt=0;s.updateSacrifice();check(s.player.hp==2&&s.sacrificeState.offerings==2,"second offering");s.player.hurt=0;const auto after=s.sacrificeState.rng;s.updateSacrifice();check(s.player.hp==2&&s.sacrificeState.rng==after,"unfinished third offering cannot charge health");
 auto soul=fixture();auto health=soul.player.sourceHealth();health.addSoul(2);soul.player.setSourceHealth(health);soul.updateSacrifice();check(soul.player.hp==6&&soul.player.sourceHealth().soul==0,"ordinary soul-first damage order");
 auto cost=fixture();cost.sacrificeTuning.healthCost=1;cost.updateSacrifice();check(cost.player.hp==5,"live half-heart override");cost.player.hurt=0;cost.sacrificeTuning.healthCost=0;cost.updateSacrifice();check(cost.player.hp==5&&cost.player.hurt>0&&cost.sacrificeState.offerings==2,"explicit zero-cost test retains cadence/counter");
 auto capacity=fixture();capacity.sacrificeState.pendingPenny=12345;capacity.pendingBloodRewards.resize(1024);capacity.updateSacrifice();check(capacity.sacrificeState.pendingPenny==12345&&capacity.player.hp==6,"pending reward blocks payment under queue pressure");capacity.pendingBloodRewards.clear();capacity.player.position.x=3;capacity.updateSacrifice();check(!capacity.sacrificeState.pendingPenny&&capacity.pendingBloodRewards.size()==1&&capacity.pendingBloodRewards[0].seed==12345,"exact pending identity admitted later");
 std::cout<<"PASS damage/immunity/cost/queue/two-offering boundary\n";
}
void geometry(uint64_t seed){
 for(float scale:{.75f,1.f,1.5f}){
  auto s=generated(seed,scale);check(s.arena.sacrificeRoom>=0,"compatible sacrifice allocation at three sizes");const int at=s.arena.sacrificeRoom;const auto site=s.arena.rooms[size_t(at)];check(!site.secret&&site.kind==RoomKind::Empty&&site.story==StoryRoom::None&&site.sourceHeartTemplate<0,"dedicated peaceful nonsecret room");
  s.jumpDebug(at);s.player.position=add(site.center,{0,0,3});s.player.hurt=0;walk(s,site.center);check(s.sacrificeState.offerings>=1&&s.player.hp<=4,"actual walking contact pays");walk(s,add(site.center,{0,0,3}));ticks(s,140);check(s.player.hp>=2,"bounded review cannot consume third heart");const auto paid=s.sacrificeState.offerings;const auto rng=s.sacrificeState.rng;const auto hp=s.player.hp;s.player.position=s.arena.rooms[0].center;s.enterRoom(0);ticks(s,10);s.player.position=add(site.center,{0,0,3});s.enterRoom(at);s.player.position=add(site.center,{0,0,3});ticks(s,10);check(s.sacrificeState.offerings==paid&&s.sacrificeState.rng==rng&&s.player.hp==hp,"revisit preserves payment/counter");
  s.sacrificeTuning={false,1};s.resizeRooms(scale==1.5f?1.49f:scale+.01f,7,9,.26f);check(s.sacrificeState.offerings==0&&s.sacrificeTuning==SacrificeTuning{false,1}&&s.player.hp==hp,"Apply testing reset preserves health/config");
 }
 auto off=generated(seed,1,false);check(off.arena.sacrificeRoom<0,"allocation off");
 auto s=generated(seed);s.sacrificeTuning={false,3};s.jumpDebug(s.finalRoom());s.clearRoomDebug();s.step({});s.floorExitRequested=true;check(s.advanceFloor(),"floor advance admitted");check(s.floor==1&&s.arena.sacrificeRoom<0&&s.sacrificeTuning==SacrificeTuning{false,3},"next floor retains controls without opening-floor room");
 std::cout<<"PASS generated sizes, walking, revisit, Apply, next floor\n";
}
void surroundings(){
 {
  std::ifstream in(Root/"docs/reports/isaac-first-floor-parity/d14a33-sacrifice-surroundings/source/native-slots.csv");check(bool(in),"native sacrifice slot evidence exists");
  std::string line;std::getline(in,line);uint32_t rng=0;int count=0;
  while(std::getline(in,line)) {std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);uint32_t seed,after;int ordinal,x,y,type,variant,subtype;row>>seed>>ordinal>>after>>x>>y>>type>>variant>>subtype;
   if(ordinal==0)rng=seed;sourceRoomSpawnRandom(rng);const auto &slot=SacrificeSlots.at(size_t(ordinal));
   check(rng==after&&slot.ordinal==ordinal&&slot.x==x&&slot.y==y&&slot.type==type&&slot.variant==variant&&slot.subtype==subtype,"all original singleton steps/slots match native");++count;
  }check(count==1161,"1161 native singleton steps");
 }
 for(float scale:{.75f,1.f,1.5f}) {
  auto s=generated(2,scale);s.inventoryBombTuning=InventoryBombTuning{};const int room=s.arena.sacrificeRoom;check(room>=0,"site remains allocated");auto &site=s.arena.rooms[size_t(room)];
  std::cout<<"SURROUNDINGS scale="<<scale<<" room="<<room+1<<" fit="<<site.sacrificeSurroundings<<" cell="<<site.sourcePropCellOverride<<'\n';
  check(site.sacrificeSurroundings,"ordinary rock/web fit as one uniform arrangement");
  std::vector<size_t> props;for(size_t i=0;i<s.arena.breakables.size();++i)if(s.arena.breakables[i].room==room)props.push_back(i);
  check(props.size()==6,"one ordinary rock, four alternate rocks and TNT; plate is nonsolid");auto &rock=*std::find_if(s.arena.breakables.begin(),s.arena.breakables.end(),[&](const auto &p){return p.room==room&&p.kind==BreakableKind::CrackedRock;});
  const auto rockAt=secretCell(site,11,1),web=secretCell(site,1,5),safe=add(site.center,{0,0,3});
  check(rock.kind==BreakableKind::CrackedRock&&rock.sourceGridIndex==42&&planarDistance(rockAt,rock.rewardPosition)<.001f&&s.arena.blocked(rockAt,.48f),"original rock cell and real collision");
  auto rng=site.sourceRoomSpawnSeed;for(int i=0;i<=3;++i)sourceRoomSpawnRandom(rng);check(rock.lootSeed==rng,"rock seed retains all prior singleton steps");
  s.jumpDebug(room);s.player.position=safe;s.player.hurt=0;
  walk(s,web);ticks(s,10);check(s.player.webSlowTime>0,"physical path reaches native web contact");
  Input move;move.movement={1,0,0};auto start=s.player.position;s.step(move);const float slow=planarDistance(start,s.player.position);
  s.player.position=safe;s.player.webSlowTime=0;start=s.player.position;s.step(move);const float normal=planarDistance(start,s.player.position);
  check(std::abs(slow/normal-sourceWebWalkingRatio())<.001f,"source web ratio against accepted walking");
  s.player.position=web;s.player.webSlowTime=.13f;s.player.dodge=s.player.dodgeCooldown=0;start=s.player.position;move.dodge=true;s.step(move);
  check(planarDistance(start,s.player.position)>normal*2,"universal dodge retains its absolute speed");
  s.player.dodge=s.player.dodgeCooldown=0;s.player.position=safe;ticks(s,20);check(s.player.webSlowTime==0,"slow expires after leaving web");
  // Actual inventory dynamite and ordinary projectile interactions; destruction
  // must open collision, preserve room state, and never add the legacy coin roll.
  s.player.position=add(rockAt,{0,0,secretCellSize(site)*.5f+1});s.player.aim=rockAt;
  Input fire;fire.fire=true;fire.aim=rockAt;for(int i=0;i<150;++i)s.step(fire);
  check(!rock.destroyed,"ordinary shots cannot destroy the rock");s.projectiles.clear();
  const auto money=s.money();check(s.placeDynamite(),"real rock demolition charge");s.player.position=safe;ticks(s,100);
  std::cout<<"DEMOLITION destroyed="<<rock.destroyed<<" blocked="<<s.arena.blocked(rockAt,.48f)<<" money="<<s.money()<<" before="<<money<<" pickups="<<s.moneyPickups.size()<<" hp="<<s.player.hp<<"\n";
  check(rock.destroyed&&!s.arena.blocked(rockAt,.48f)&&s.money()==money&&std::none_of(s.moneyPickups.begin(),s.moneyPickups.end(),[&](const auto &p){return p.room==room;}),"demolition opens collision without custom coin reward");
  s.player.position=web;check(s.placeDynamite(),"real web demolition charge");s.player.position=safe;ticks(s,100);
  check(site.sacrificeWebDestroyed,"blast removes web");s.player.position=web;ticks(s,12);check(s.player.webSlowTime==0,"destroyed web no longer slows");
  s.player.position=s.arena.rooms[0].center;s.enterRoom(0);s.player.position=safe;s.enterRoom(room);ticks(s,10);
  check(site.sacrificeWebDestroyed&&rock.destroyed,"both destroyed states survive room revisit");
  const auto hp=s.player.hp;s.resizeRooms(scale==1.5f?1.49f:scale+.01f,7,9,.26f);check(s.player.hp==hp&&!s.arena.blocked(s.player.position,.48f),"resize retains current health and safe placement even when site is omitted");
  s.resizeRooms(scale,7,9,.26f);check(s.arena.sacrificeRoom>=0&&s.player.hp==hp,"restoring compatible dimensions retains current health");
  const auto &reset=s.arena.rooms[size_t(s.arena.sacrificeRoom)];check(reset.sacrificeSurroundings&&!reset.sacrificeWebDestroyed,"Apply resets the current floor web");
 }
 // Explicit all-or-none omission must leave accepted offerings and unrestricted
 // map testing available even if the full reserved placement cannot fit.
 Arena a;a.rooms.resize(1);a.sacrificeRoom=0;auto &r=a.rooms[0];r.sacrifice=true;r.center={0,.85f,0};r.bounds={{-2,-1,-2},{2,4,2}};r.floors={{{-2,-.4f,-2},{2,0,2}}};a.rebuildWalls();a.prepareSacrificeContents();
 check(r.sacrifice&&!r.sacrificeSurroundings&&a.breakables.empty()&&r.sourcePropCellOverride==0,"incompatible surroundings omitted without losing spike site");
 std::cout<<"PASS source rock/web placement, shots, demolition, slow/dodge, revisit, Apply and omission\n";
}
int main(int argc,char **argv){try{std::cout<<std::unitbuf;if(argc>1&&std::string(argv[1])=="--find"){for(uint64_t seed=1;seed<500;++seed){auto s=generated(seed);if(s.arena.sacrificeRoom>=0){auto r=s.sacrificeState.rng;const auto one=sourceEarlySacrifice(r),two=sourceEarlySacrifice(r);if(!one&&!two)continue;bool fit=true;for(float scale:{.75f,1.5f})if(generated(seed,scale).arena.sacrificeRoom<0)fit=false;if(fit){std::cout<<"WITNESS "<<seed<<" room "<<s.arena.sacrificeRoom+1<<"\n";return 0;}}}throw std::runtime_error("no witness");}native();admission();surroundings();geometry(argc>1?std::stoull(argv[1]):2);return 0;}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
