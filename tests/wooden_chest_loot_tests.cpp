#include "combat/Simulation.hpp"
#include "combat/ChestGeometry.hpp"
#include "core/BalancePreset.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace dw;
namespace {
const auto Root=std::filesystem::path(DEATHWARD_TEST_ROOT);
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
Simulation create(){return Simulation(741,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,0,ExpeditionPacing::Compact,defaultMechanics(),1,7,9,.26f,true,1);}
void ticks(Simulation &s,int n){for(int i=0;i<n;++i)s.step({});}
Vector3 addChest(Simulation &s,uint32_t seed,bool golden=false){for(auto [x,z]:s.arena.floorCells){Vector3 at{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};if(s.arena.roomAt(at)!=s.room||s.arena.blocked(at,1.7f)||planarDistance(at,s.player.position)<4)continue;if(s.spawnChest(at,seed,golden)){s.chests.back().age=.8f;return at;}}throw std::runtime_error("chest admission");}
void touch(Simulation &s,Vector3 at){s.player.position=add(at,{chestGeometry::StopX+.04f,0,0});s.step({});}
uint32_t witness(int category){for(uint32_t seed=1;seed<10000;++seed){int c;woodenChestContents(seed,nullptr,&c);if(c==category)return seed;}throw std::runtime_error("category witness");}
bool same(const std::vector<ChestDrop> &a,const std::vector<ChestDrop> &b){if(a.size()!=b.size())return false;for(size_t i=0;i<a.size();++i)if(a[i].variant!=b[i].variant||a[i].subtype!=b[i].subtype||a[i].seed!=b[i].seed)return false;return true;}
void numeric(){std::ifstream f(Root/"docs/reports/isaac-first-floor-parity/d14a21-wooden-chest-loot/source/native-contents.csv");check(bool(f),"native evidence");std::string line;std::getline(f,line);int n=0;while(std::getline(f,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream in(line);uint32_t seed,after;int category,count;in>>seed>>category>>after>>count;uint32_t a;int c;auto drops=woodenChestContents(seed,&a,&c);check(a==after&&c==category&&int(drops.size())==count,"native category/count/final RNG");for(int i=0;i<count;++i){int v,sub;uint32_t seed;in>>v>>sub>>seed;check(drops[i].variant==v&&drops[i].subtype==sub&&drops[i].seed==seed,"native ordered request");}++n;}check(n==544,"544 cases");std::cout<<"PASS544 native wooden categories / ordered requests / final RNG\n";}
void categories(){for(int kind:{0,1,2,3,4}){
 auto s=create();const auto seed=witness(kind);const auto at=addChest(s,seed);s.keys=0;touch(s,at);check(s.chests[0].opened&&s.keys==0,"free ordinary opening");s.player.position=s.arena.rooms[0].entry;ticks(s,80);
 check(std::all_of(s.chests[0].contents.begin(),s.chests[0].contents.end(),[](auto &d){return d.delivered;}),"all category requests delivered");
 if(kind==0)check(s.trinketPickups.size()==1,"trinket delivered");
 if(kind==1||kind==2)check(s.chests.size()==2&&s.chests[1].golden==(kind==2)&&s.chests[1].nativeLoot,"nested source chest once");
 if(kind==4){check(s.pillPickups.size()==1&&s.pillPickups[0].color==sourceOrdinaryPillColor(s.chests[0].contents[0].seed),"pill color fixed from request seed");const int color=s.pillPickups[0].color;s.player.position=s.pillPickups[0].position;ticks(s,4);check(s.pills.held==color,"physical pill collection");check(s.usePill()&&s.pills.held==0&&s.pills.known(color),"existing pill effect/use/identification");}
 const auto count=std::tuple{s.chests.size(),s.moneyPickups.size(),s.heartPickups.size(),s.keyPickups.size(),s.bombPickups.size(),s.trinketPickups.size()};ticks(s,20);check(count==std::tuple{s.chests.size(),s.moneyPickups.size(),s.heartPickups.size(),s.keyPickups.size(),s.bombPickups.size(),s.trinketPickups.size()},"no repeat payout");
 std::cout<<"PASS physical category="<<kind<<" seed="<<seed<<" once-only\n";
}}
void boundary(){
 const auto seed=witness(4);auto s=create();auto at=addChest(s,seed);auto contents=s.chests[0].contents;s.sourceWoodenChestLoot=false;touch(s,at);s.player.position=s.arena.rooms[0].entry;s.pillPickups.resize(1024);ticks(s,40);check(s.chests[0].nativeLoot&&same(contents,s.chests[0].contents)&&!s.chests[0].contents[0].delivered,"live edit retains original deferred pill");s.pillPickups.clear();ticks(s,1);check(s.pillPickups.size()==1&&s.chests[0].contents[0].delivered&&s.pillPickups[0].seed==contents[0].seed,"capacity release retains seed");
 addChest(s,seed);check(!s.chests.back().nativeLoot&&same(s.chests.back().contents,chestPickupBatches(seed)),"new wooden chest uses previous rule only after toggle");
 addChest(s,9,true);check(s.chests.back().nativeLoot&&s.chests.back().golden&&s.chests.back().contents[0].variant==100,"golden selector independent");
 s.sourceWoodenChestLoot=true;check(!s.chests[1].nativeLoot,"returning source cannot reroll previous chest");addChest(s,seed);check(s.chests.back().nativeLoot&&s.chests.back().contents[0].variant==70,"later births use source again");
 s.sourceWoodenChestLoot=false;s.resizeRooms(1.01f,7,9,.26f);check(!s.sourceWoodenChestLoot,"Apply retains config");s.jumpDebug(s.finalRoom());s.clearRoomDebug();s.step({});s.floorExitRequested=true;check(s.advanceFloor()&&!s.sourceWoodenChestLoot,"floor retains config");
 std::cout<<"PASS live future-birth boundary / deferred seed / golden independence / Apply / floors\n";
}
void nestedContact(){
 for(int kind:{1,2}){auto s=create();const auto at=addChest(s,witness(kind));touch(s,at);ticks(s,40);std::cout<<"NESTED contact kind="<<kind<<" count="<<s.chests.size()<<" delivered="<<s.chests[0].contents[0].delivered<<'\n';check(s.chests.size()>=2&&s.chests[0].contents[0].delivered,"nested chest finds full-body space while player stays touching parent");check(!sphereBox(s.player.position,chestGeometry::PlayerRadius,chestGeometry::body(s.chests[1].position)),"nested chest never encloses player");}
 std::cout<<"PASS nested solids try alternate positions while player stays at parent\n";
}
void rare(){
 for(auto [variant,subtype]:{std::pair{30,2},std::pair{40,3},std::pair{40,5}}) {
  uint32_t seed=1;for(;seed<100000;++seed){auto drops=woodenChestContents(seed);if(std::any_of(drops.begin(),drops.end(),[&](auto &d){return d.variant==variant&&sourceOrdinaryPickup(d.seed,variant).subtype==subtype;}))break;}
  check(seed<100000,"rare wooden outcome witness");auto s=create();s.grabBagTuning.goldenKeys=false;s.grabBagTuning.bombFuse=4;auto at=addChest(s,seed);touch(s,at);s.player.position=s.arena.rooms[0].entry;ticks(s,40);
  const auto drop=std::find_if(s.chests[0].contents.begin(),s.chests[0].contents.end(),[&](auto &d){return d.variant==variant&&d.subtype==subtype;});check(drop!=s.chests[0].contents.end()&&drop->delivered,"rare wooden request delivered");
  if(variant==30)check(std::any_of(s.keyPickups.begin(),s.keyPickups.end(),[](auto &k){return k.sourceSubtype==2;}),"wood golden key independent of bag toggle");
  else check(std::any_of(s.enemyBombs.begin(),s.enemyBombs.end(),[&](auto &b){return b.bagBomb&&b.bagBomb->seed==drop->seed;}),"rare wooden bomb becomes live hazard");
 }
 std::cout<<"PASS rare golden key / Troll / Megatroll wooden outcomes\n";
}
void persistence(){
 auto preset=BalancePreset::load(Root/"docs/reports/isaac-first-floor-parity/d14a20-golden-chests/review-preset.json",defaultMechanics()->fingerprint());check(preset.sourceWoodenChestLoot&&preset.defaultZoomPercent==165,"schema64 migration");preset.sourceWoodenChestLoot=false;auto file=std::filesystem::path("/tmp")/("deathward-wood-loot-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".json");preset.save(file);auto loaded=BalancePreset::load(file,preset.mechanicsFingerprint);check(!loaded.sourceWoodenChestLoot&&loaded.json()==preset.json(),"schema65 exact roundtrip");
 auto rejected=[&](std::string data){std::ofstream(file)<<data;bool failed=false;try{BalancePreset::load(file,preset.mechanicsFingerprint);}catch(const std::exception &){failed=true;}check(failed,"invalid preset rejected");};
 auto valid=preset.json();auto at=valid.find("\"source_wooden_chest_loot\": true");check(at!=std::string::npos,"reference marker");auto bad=valid;bad.replace(at+28,4,"false");rejected(bad);
 at=valid.find("\"source_wooden_chest_loot\": false",valid.find("\"resolved\""));check(at!=std::string::npos,"resolved marker");bad=valid;bad.replace(at+28,5,"1");rejected(bad);
 at=valid.find("\"source_wooden_chest_loot\": false",valid.find("\"overrides\""));check(at!=std::string::npos,"override marker");bad=valid;bad.replace(at+28,5,"true");rejected(bad);std::filesystem::remove(file);
 std::cout<<"PASS schema64 migration /65 roundtrip / reference/type/override rejection\n";
}
}
int main(){try{std::cout<<std::unitbuf;numeric();categories();boundary();nestedContact();rare();persistence();}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
