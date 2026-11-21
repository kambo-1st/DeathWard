#include "combat/Simulation.hpp"
#include "world/SourceSacrificeRoom.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace dw;
using Phase=YellowPlateState::Phase;
void check(bool b,const char *why){if(!b)throw std::runtime_error(why);}
const auto Root=std::filesystem::path(DEATHWARD_TEST_ROOT);
void native(){std::ifstream in(Root/"docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/source/outcomes.csv");check(bool(in),"source evidence exists");std::string line;std::getline(in,line);int rows=0;while(std::getline(in,line)){
 std::replace(line.begin(),line.end(),',',' ');std::istringstream r(line);uint32_t seed,child;int eligible,i,count,grid,t,v,sub;r>>seed>>eligible>>i>>count>>grid>>t>>v>>sub>>child;
 const auto out=sourceYellowPlate(seed,eligible);const auto q=out.entries[size_t(i)];check(out.count==count&&q.grid==bool(grid)&&q.type==t&&q.variant==v&&q.subtype==sub&&q.seed==child,"native exact outcome/count/child-seed order");++rows;
 }check(rows==8902,"all captured choices checked");
 std::ifstream pickups(Root/"docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/source/sacrifice-pickups.csv");check(bool(pickups),"native sacrifice pickup evidence");std::getline(pickups,line);int count=0;while(std::getline(pickups,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);uint32_t seed;int variant,result,subtype;row>>seed>>variant>>result>>subtype;auto q=sourceOrdinaryPickup(seed,variant);check(q.variant==result&&q.subtype==subtype,"native sacrifice pickup context");++count;}check(count==384,"all sacrifice pickup cases");std::cout<<"PASS8902 native spawn requests /4096 choices\n";}
Simulation fixture(uint32_t seed){Simulation s(69,1,{},MissionTheme::Mine,false);s.arena=Arena{};s.arena.bounds={{-40,-1,-40},{40,8,40}};s.arena.rooms.resize(1);auto &r=s.arena.rooms[0];r.bounds=s.arena.bounds;r.center={0,.85f,0};r.sacrifice=true;r.kind=RoomKind::Empty;r.sourcePropCellOverride=2;r.floors={{{-40,-.4f,-40},{40,0,40}}};s.arena.rebuildWalls();s.enemies.clear();s.projectiles.clear();s.hazards.clear();s.moneyPickups.clear();s.heartPickups.clear();s.rooms.assign(1,{});s.room=0;s.debugScenario=true;s.player.hp=6;s.player.position=secretCell(r,0,0);s.roomClear=true;s.arena.sacrificeRoom=0;r.yellowPlate.seed=seed;r.yellowPlate.outcome=sourceYellowPlate(seed);r.yellowPlate.phase=supportedYellowPlate(r.yellowPlate.outcome)?Phase::Idle:Phase::Absent;return s;}
uint32_t find(int t,int v=-1,bool grid=false){for(uint32_t seed=1;seed<100000;++seed){auto out=sourceYellowPlate(seed);auto q=out.entries[0];if(q.grid==grid&&q.type==t&&(v<0||q.variant==v))return seed;}throw std::runtime_error("no seed");}
void run(Simulation &s){s.updateYellowPlate(1.f/60);for(int i=0;i<12;++i)s.updateYellowPlate(1.f/60);}
void events(){
 for(const auto [type,variant,grid]:std::vector<std::tuple<int,int,bool>>{{18,0,false},{222,0,false},{12,0,false},{23,0,false},{85,0,false},{5,10,false},{5,20,false},{5,40,false},{5,50,false},{5,60,false},{6,8,false},{4,3,false},{14,0,true}}){
  auto s=fixture(find(type,variant,grid));auto &plate=s.arena.rooms[0].yellowPlate;run(s);
  std::cout<<"EVENT "<<type<<'.'<<variant<<" delivered"<<plate.delivered<<"/"<<plate.outcome.count<<" phase"<<int(plate.phase)<<" origin"<<s.player.position.x<<','<<s.player.position.z<<" cell"<<secretCellSize(s.arena.rooms[0])<<"\n";check(plate.delivered==plate.outcome.count,"supported complete event delivered");check(plate.phase==(plate.outcome.combat?Phase::Combat:Phase::Spent),"event phase");
  if(plate.outcome.combat){check(!s.roomClear&&s.enemies.size()==size_t(plate.outcome.count),"2-4 original enemies and room closed");for(const auto&e:s.enemies)check(e.monster==monsterId(type)&&e.keeperSpawn,"exact resident identity");}
  else if(type==5&&variant==10)check(s.heartPickups.size()==size_t(plate.outcome.count),"physical hearts");
  else if(type==5&&variant==20)check(s.moneyPickups.size()==size_t(plate.outcome.count),"physical coins");
  else if(type==5&&variant==40)check(s.bombPickups.size()+s.enemyBombs.size()+s.pendingEnemyBombs.size()==size_t(plate.outcome.count),"physical resolved bomb outcomes");
  else if(type==5)check(s.chests.size()==1&&s.chests[0].golden==(variant==60),"correct chest type");
  else if(type==6)check(s.coinDonationMachines.size()==1,"donation consumer");
  else if(type==4)check(s.enemyBombs.size()+s.pendingEnemyBombs.size()==1,"Troll consumer");
  else check(s.arena.breakables.size()==1&&s.arena.breakables[0].kind==BreakableKind::Dung,"ordinary poop consumer");
  const auto total=plate.delivered;for(int i=0;i<60;++i)s.updateYellowPlate(1.f/60);check(plate.delivered==total,"cannot emit twice");
 }
 for(const auto [type,variant,grid]:std::vector<std::tuple<int,int,bool>>{{256,0,false},{17,0,true},{14,3,true},{5,100,false},{5,51,false},{5,360,false},{6,1,false},{6,3,false}}){auto s=fixture(find(type,variant,grid));run(s);check(s.arena.rooms[0].yellowPlate.phase==Phase::Absent&&s.arena.rooms[0].yellowPlate.delivered==0,"unsupported source choice retained without plate/substitution");}
 std::cout<<"PASS13 supported event families;8 unsupported branches preserved\n";
}
void lifecycle(){
 const auto seed=find(18);
 for(float dt:{1.f/30,1.f/60,1.f/120}){auto s=fixture(seed);auto &p=s.arena.rooms[0].yellowPlate;s.updateYellowPlate(dt);check(p.phase==Phase::Pressing&&p.elapsed==0,"contact starts frame0");s.player.position={10,.85f,10};const int n=int(std::round((5.f/30)/dt));for(int i=1;i<n;++i){s.updateYellowPlate(dt);check(p.phase==Phase::Pressing,"no early event");}s.updateYellowPlate(dt);check(p.phase==Phase::Combat,"five-frame completion after leaving contact");}
 auto s=fixture(seed);auto &p=s.arena.rooms[0].yellowPlate;s.player.position.x+=1.5f;s.updateYellowPlate(1.f/60);check(p.phase==Phase::Idle,"strict source contact radius");s.player.position.x-=.01f;s.updateYellowPlate(1.f/60);check(p.phase==Phase::Pressing,"inside native radius starts press");s.limits.enemies=0;for(int i=0;i<12;++i)s.updateYellowPlate(1.f/60);check(p.phase==Phase::Pending&&p.delivered==0&&!s.roomClear,"capacity retains wave and closed room");
 BalancePreset settings;settings.mechanicsFingerprint=s.content->fingerprint();auto data=encodeExpedition(s,settings,settings,settings);auto restored=decodeExpedition(data,s.summary());check(encodeExpedition(*restored.run,settings,settings,settings)==data,"pending exact snapshot");
 s.limits.enemies=100;restored.run->limits.enemies=100;s.updateYellowPlate(1.f/60);restored.run->updateYellowPlate(1.f/60);check(encodeExpedition(s,settings,settings,settings)==encodeExpedition(*restored.run,settings,settings,settings),"pending resumes identically");
 const auto count=s.enemies.size();s.enterRoom(0);check(!s.roomClear&&s.enemies.size()==count,"resident wave retained without re-emission");
 for(auto &e:s.enemies)e.alive=false;s.debugScenario=false;s.step({});check(p.phase==Phase::Spent&&s.roomClear,"ordinary completion reopens without second special-room reward");check(!s.rooms[0].redHeartAward,"plate clear does not reroll ordinary awards");
 auto dormant=fixture(seed);dormant.updateYellowPlate(1.f/60);dormant.arena.sacrificeRoom=-1;for(int i=0;i<30;++i)dormant.updateYellowPlate(1.f/60);check(dormant.arena.rooms[0].yellowPlate.elapsed==0,"inactive plate clock dormant");
 std::cout<<"PASS contact/timing partitions/capacity/exact-save/reentry/completion\n";
}
Simulation generated(uint64_t seed,float size=1){return Simulation(seed,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,0,ExpeditionPacing::Compact,defaultMechanics(),size,7,9,.26f,true,1,true,true,true,true,true,true,1,1,MonstroTuning{},DukeTuning{},false,255,RoomPropsTuning{},true,true,true,true);}
void geometry(){
 for(float size:{.75f,1.f,1.5f}){auto s=generated(2,size);const int room=s.arena.sacrificeRoom;check(room>=0,"generated sacrifice room");auto &site=s.arena.rooms[size_t(room)];check(site.sacrificeSurroundings,"whole surrounding geometry");auto &p=site.yellowPlate;auto seed=site.sourceRoomSpawnSeed;sourceRoomSpawnRandom(seed);check(p.seed==seed,"original plate ordinal seed");std::cout<<"WITNESS seed2 size"<<size<<" room"<<room+1<<" plateSeed"<<seed<<" type"<<p.outcome.entries[0].type<<" variant"<<p.outcome.entries[0].variant<<" enabled"<<(p.phase!=Phase::Absent)<<'\n';
  if(p.phase==Phase::Absent)continue;
  s.jumpDebug(room);const auto at=secretCell(site,0,0);Event e;e.type=EventType::Explosion;e.position=e.origin=at;e.radius=secretCellSize(site)*2;e.damage=320;e.demolition=Demolition::SpentDynamite;s.player.position=add(site.center,{0,0,3});check(s.queueRoot(e),"open plate access");for(int i=0;i<15;++i)s.step({});
  check(!s.arena.path(s.player.position,at,.48f).empty(),"post-demolition physical path to plate");Input in;in.moveTarget=at;s.step(in);for(int i=0;i<3000&&p.phase==Phase::Idle;++i)s.step({});check(p.phase!=Phase::Idle,"actual movement contact");
  for(int i=0;i<30;++i)s.step({});check(p.delivered==p.outcome.count,"generated event fully admitted");
 }
 uint64_t witness=0;
 for(uint64_t seed=1;seed<100&&!witness;++seed){auto s=generated(seed);if(s.arena.sacrificeRoom<0)continue;const auto &p=s.arena.rooms[size_t(s.arena.sacrificeRoom)].yellowPlate;if(p.phase!=Phase::Idle||!p.outcome.combat)continue;bool fits=true;for(float size:{.75f,1.5f}){auto other=generated(seed,size);if(other.arena.sacrificeRoom<0){fits=false;break;}const auto &q=other.arena.rooms[size_t(other.arena.sacrificeRoom)].yellowPlate;if(q.phase!=Phase::Idle||!q.outcome.combat)fits=false;}if(fits)witness=seed;}
 check(witness!=0,"natural supported wave witness");
 for(float size:{.75f,1.f,1.5f}){auto s=generated(witness,size);const int room=s.arena.sacrificeRoom;check(room>=0,"wave site exists");s.jumpDebug(room);auto &site=s.arena.rooms[size_t(room)];auto &p=site.yellowPlate;check(p.phase==Phase::Idle&&p.outcome.combat,"same natural wave at three sizes");
  // Geometry fixture opens the two pots; real inventory demolition is covered by the Game harness.
  for(auto &prop:s.arena.breakables)if(prop.room==room)prop.destroyed=true;s.arena.rebuildWalls();s.player.position=secretCell(site,0,0);s.godMode=true;run(s);
  check(p.phase==Phase::Combat&&p.delivered==p.outcome.count&&!s.roomClear,"complete natural wave admitted into sealed canyon");
  for(int link:site.passages){const auto &gate=s.arena.passages[size_t(link)];check(gate.sealed[size_t(gate.rooms[0]==room?0:1)],"real doorway seal");}
  for(auto &e:s.enemies)e.alive=false;s.step({});check(p.phase==Phase::Spent&&s.roomClear,"generated combat completion");
  for(int link:site.passages){const auto &gate=s.arena.passages[size_t(link)];check(!gate.sealed[size_t(gate.rooms[0]==room?0:1)],"all passages reopen");}
  std::cout<<"WAVE seed"<<witness<<" size"<<size<<" type"<<p.outcome.entries[0].type<<" count"<<p.outcome.count<<'\n';
 }
 std::cout<<"PASS75/100/150percent generated placement/access/actual movement\n";
}
int main(){try{std::cout<<std::unitbuf;native();events();lifecycle();geometry();return 0;}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
