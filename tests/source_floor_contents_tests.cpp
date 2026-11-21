#include "combat/Simulation.hpp"
#include "core/BalancePreset.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/SourceFloorPool.hpp"
#include "world/SourceHeartRockRoom.hpp"
#include "world/SourceRoomSelection.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <set>
using namespace dw;
void check(bool ok,const std::string &why){if(!ok)throw std::runtime_error(why);}
Simulation generated(uint64_t seed,float scale=1,int lo=7,int hi=9,bool enabled=true,int floor=0,MissionTheme theme=MissionTheme::Canyon,bool tutorial=false,bool sacrifice=true) {
 return Simulation(seed,1,{},theme,true,tutorial,WitnessAccount::None,floor,ExpeditionPacing::Compact,defaultMechanics(),scale,lo,hi,.26f,true,1,true,true,true,true,true,true,1,1,{}, {},false,255,{},true,true,sacrifice,enabled);
}
std::set<int> seen;int reserved=0,omitted=0,slots=0;
void inspect(Simulation &s) {
 for(int i=0;i<s.arena.roomCount();++i) {
  const auto &r=s.arena.rooms[size_t(i)];if(!r.wholeSourceContents)continue;++reserved;
  check(!r.secret&&!r.sacrifice&&r.story==StoryRoom::None&&i!=0&&i!=s.finalRoom(),"protected roles excluded");
  s.player.position=r.entry;s.enterRoom(i);
  if(r.sourceCombatTemplate<0){++omitted;check(r.kind==RoomKind::Empty&&s.enemies.empty(),"omission cannot substitute a generic encounter");continue;}
  const auto found=std::find_if(SourceFloorPool.begin(),SourceFloorPool.end(),[&](auto &row){return row.variant==r.sourceCombatTemplate;});
  check(found!=SourceFloorPool.end(),"selected record belongs to supported pool");seen.insert(found->variant);
  check(r.sourceCombatTemplate==r.sourceObstacleTemplate&&r.sourceHeartTemplate==r.sourceCombatTemplate,"one record owns all layers");
  check(r.sourceRoomSpawnSeed==sourceRoomDescriptorSeeds(r.sourceRoomSelectionSeed).spawn,"descriptor seed relationship");
  int actors=0,grids=0,hearts=0,coins=0,keys=0,bombs=0,chests=0;uint32_t state=r.sourceRoomSpawnSeed;
  for(const auto &slot:sourceFloorSlots(*found)) {
   ++slots;sourceRoomSpawnRandom(state);const auto at=sourceHeartCell(r,slot.x,slot.y);
   if(slot.type==1000||slot.type==1500) {
    ++grids;check(std::count_if(s.arena.breakables.begin(),s.arena.breakables.end(),[&](auto &b){return b.room==i&&b.kind==(slot.type==1500?BreakableKind::Dung:BreakableKind::CrackedRock)&&planarDistance(at,b.rewardPosition)<.001f;})==1,"every original grid at its cell");
   } else if(slot.type!=5) {
    ++actors;const auto id=monsterId(slot.type==1400?33:slot.type,slot.variant,slot.subtype);
    check(std::count_if(s.enemies.begin(),s.enemies.end(),[&](auto &e){return e.monster==id&&planarDistance(e.position,at)<.001f;})==1,"every original enemy/fire at its cell");
   } else {
    const auto has=[&](const auto &list){return std::count_if(list.begin(),list.end(),[&](auto &p){return p.pickupSeed==state&&p.x==slot.x&&p.y==slot.y&&planarDistance(p.preferred,at)<.001f;})==1;};
    if(slot.variant==10){++hearts;check(has(r.heartSpawns),"heart original cell/slot seed");}
    if(slot.variant==20){++coins;check(has(r.coinSpawns),"coin original cell/slot seed");}
    if(slot.variant==30){++keys;check(has(r.keySpawns),"key original cell/slot seed");}
    if(slot.variant==40){++bombs;check(has(r.bombSpawns),"bomb original cell/slot seed");}
    if(slot.variant==50||slot.variant==60){++chests;check(has(r.chestSpawns),"chest original cell/slot seed");}
   }
  }
  check(int(s.enemies.size())==actors,"no truncated roster or unrelated actor");
  check(std::count_if(s.arena.breakables.begin(),s.arena.breakables.end(),[&](auto &b){return b.room==i;})==grids,"no unrelated breakable");
  check(int(r.heartSpawns.size())==hearts&&int(r.coinSpawns.size())==coins&&int(r.keySpawns.size())==keys&&int(r.bombSpawns.size())==bombs&&int(r.chestSpawns.size())==chests,"no independent pickup layer");
  for(const auto &spawn:r.chestSpawns)check(std::any_of(s.chests.begin(),s.chests.end(),[&](auto &p){return p.room==i&&p.seed==spawn.pickupSeed&&p.placedInLayout&&planarDistance(p.position,spawn.preferred)<.001f;}),"actual chest admitted at its source cell");
  for(const auto &spawn:r.heartSpawns)if(spawn.subtype==1||spawn.subtype==2)check(std::any_of(s.heartPickups.begin(),s.heartPickups.end(),[&](auto&p){return p.room==i&&p.sourceSubtype==spawn.subtype&&p.placedInLayout&&planarDistance(p.position,spawn.preferred)<.001f;}),"actual supported heart admitted at its source cell");
  for(const auto &spawn:r.coinSpawns)if(sourceOrdinaryCoinValue(spawn.subtype)>0)check(std::any_of(s.moneyPickups.begin(),s.moneyPickups.end(),[&](auto&p){return p.room==i&&p.sourceSubtype==spawn.subtype&&p.placedInLayout&&planarDistance(p.position,spawn.preferred)<.001f;}),"actual coin admitted at its source cell");
  check(std::none_of(s.moneyPickups.begin(),s.moneyPickups.end(),[&](auto &p){return p.room==i&&!p.placedInLayout;}),"no custom scattered money in source room");
  // Inspect physical corridors without the intentional in-combat door seals.
  s.arena.sealRoom(-1);
  for(int link:r.passages){const int side=s.arena.passages[size_t(link)].rooms[0]==i?0:1;check(!s.arena.path(r.entry,s.arena.doorApproach(link,side),.48f).empty(),"source grids preserve doorway access");}
  for(auto &key:s.arena.keys)if(key.room==i)check(!s.arena.blocked(key.position,.48f)&&!s.arena.path(r.entry,key.position,.48f).empty(),"mandatory DW key remains reachable");
  std::cout<<"seed="<<s.expedition.seed<<" room="<<i+1<<" source="<<found->variant<<" actors="<<actors<<" grids="<<grids<<" cell="<<r.sourcePropCellOverride<<'\n';
 }
}
int main(){try{
 std::cout<<std::unitbuf;
 for(int size=0;size<3;++size)for(uint64_t seed:{2,4,11,56,69,159,445,456}) {
  auto s=generated(seed,size==0?.75f:size==1?1.f:1.5f,size==0?5:size==1?7:10,size==0?5:size==1?9:10);inspect(s);
 }
 // Disabling the independent sacrifice allocation leaves ordinary quiet roles available.
 for(uint64_t seed:{14,17,20,34,51,69,102}){auto quiet=generated(seed,1,7,9,true,0,MissionTheme::Canyon,false,false);inspect(quiet);}
 auto legacy=generated(2,1,7,9,false);check(std::none_of(legacy.arena.rooms.begin(),legacy.arena.rooms.end(),[](auto&r){return r.wholeSourceContents;}),"off retains old generation");check(legacy.enterSourceRoomReview(47),"off preserves historical seed2 Gaper room");
 for(auto s:{generated(2,1,7,9,true,1),generated(2,1,7,9,true,0,MissionTheme::Mine),generated(2,1,7,9,true,0,MissionTheme::Canyon,true)})check(std::none_of(s.arena.rooms.begin(),s.arena.rooms.end(),[](auto&r){return r.wholeSourceContents;}),"later floor/Mine/tutorial excluded");
 auto s=generated(2);auto p=BalancePreset::load(std::filesystem::path(DEATHWARD_TEST_ROOT)/"docs/reports/isaac-first-floor-parity/complete-floor-walkthrough/user-preset.json",defaultMechanics()->fingerprint());
 check(p.sourceFloorContents&&p.defaultZoomPercent==165&&p.playerSpeed==1.1f,"schema74 migration retains chosen settings");
 int target=-1;for(int i=1;i<s.finalRoom();++i)if(s.arena.rooms[i].wholeSourceContents&&s.arena.rooms[i].kind==RoomKind::Combat){target=i;break;}
 check(target>=0,"combat witness");s.player.position=s.arena.rooms[target].entry;s.enterRoom(target);s.player.hp=4;
 Input in;in.fire=true;in.aim=s.arena.rooms[target].center;for(int i=0;i<12;++i)s.step(in);
 auto draft=p;draft.sourceFloorContents=false;const auto snapshot=encodeExpedition(s,p,draft,p);auto restored=decodeExpedition(snapshot,s.summary());
 check(restored.run->sourceFloorContents&&!restored.draft.sourceFloorContents&&encodeExpedition(*restored.run,restored.applied,restored.draft,restored.next)==snapshot,"new room ownership and staged toggle snapshot round trip");
 for(int tick=0;tick<90;++tick){s.step(in);restored.run->step(in);check(encodeExpedition(s,p,draft,p)==encodeExpedition(*restored.run,p,draft,p),"continued source encounter identical after restore");}
 const auto hp=s.player.hp;const auto id=s.expedition.seed;s.resizeRooms(.75f,5,5,.26f);check(s.sourceFloorContents&&s.player.hp==hp&&s.expedition.seed==id,"unrestricted regeneration retains player and identity");
 const auto dir=std::filesystem::temp_directory_path()/("dw-whole-room-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));std::filesystem::create_directories(dir);
 p.sourceFloorContents=false;p.save(dir/"preset.json");check(BalancePreset::load(dir/"preset.json",p.mechanicsFingerprint).json()==p.json(),"schema75 off export/load round trip");std::filesystem::remove_all(dir);
 check(seen.size()==SourceFloorPool.size(),"all 18 supported records have natural runtime witnesses");
 std::cout<<"PASS complete room contents: 31 generated floors, "<<reserved<<" reserved rooms, "<<omitted<<" omissions, "<<seen.size()<<" distinct records, "<<slots<<" admitted source slots; legacy/scope, snapshot continuation, resize and presets\n";
 return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
