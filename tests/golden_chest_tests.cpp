#include "combat/Simulation.hpp"
#include "combat/ChestGeometry.hpp"
#include "core/BalancePreset.hpp"
#include "world/SourceRoomHeartsData.hpp"
#include "world/SourceRoomSelection.hpp"
#include <fstream>
#include <chrono>
#include <iostream>
#include <sstream>
using namespace dw;
namespace {
const auto Root=std::filesystem::path(DEATHWARD_TEST_ROOT);
void check(bool value,const char *why){if(!value)throw std::runtime_error(why);}
Simulation canyon(uint64_t seed=940,float scale=1,int lo=7,int hi=9){return Simulation(seed,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,0,ExpeditionPacing::Compact,defaultMechanics(),scale,lo,hi,.26f,true,1,true,true,true,true,true,true,1,1,MonstroTuning{},DukeTuning{true},false,255,RoomPropsTuning{1});}
void ticks(Simulation &s,int n,float dt=Tick){for(int i=0;i<n;++i)s.step({},dt);}
Vector3 addChest(Simulation &s,uint32_t seed,bool golden=true){for(auto [x,z]:s.arena.floorCells){Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};if(s.arena.roomAt(p)!=s.room||s.arena.blocked(p,1.7f)||planarDistance(p,s.player.position)<4)continue;if(s.spawnChest(p,seed,golden)){s.chests.back().age=.8f;return p;}}throw std::runtime_error("test chest placement");}
void touch(Simulation &s,Vector3 p){s.player.position=add(p,{chestGeometry::StopX,0,0});s.step({});}
void numeric(){std::ifstream f(Root/"docs/reports/isaac-first-floor-parity/d14a20-golden-chests/source/native-contents.csv");check(bool(f),"native contents file");std::string line;std::getline(f,line);int cases=0;while(std::getline(f,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream in(line);uint32_t seed,pool,after;int category,count;in>>seed>>category>>pool>>after>>count;uint32_t a,p;int c;auto drops=goldenChestContents(seed,&a,&c,&p);check(a==after&&p==pool&&c==category&&int(drops.size())==count,"native category/count/RNG/pool request");for(int i=0;i<count;++i){int v,s;uint32_t seed;in>>v>>s>>seed;check(drops[i].variant==v&&drops[i].subtype==s&&drops[i].seed==seed,"native ordered spawn request");}++cases;}check(cases==544,"544 native contents cases");std::cout<<"PASS544 native contents / ordered seeds / categories / pool request\n";}
void opening(){std::ifstream f(Root/"docs/reports/isaac-first-floor-parity/d14a20-golden-chests/source/native-opening.csv");std::string line;std::getline(f,line);int cases=0;while(std::getline(f,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream in(line);int keys,gold,subtype,ok,after;in>>keys>>gold>>subtype>>ok>>after;auto s=canyon();auto p=addChest(s,1);s.keys=keys;s.goldenKey=gold;s.chests.back().opened=!subtype;touch(s,p);check(s.keys==after&&s.chests.back().opened==bool(!subtype||ok)&&s.goldenKey==bool(gold),"actual native lock admission and stock");touch(s,p);check(s.keys==after,"repeat touch never spends again");++cases;}check(cases==24,"24 native opening cases");
 for(int mode=0;mode<6;++mode){auto s=canyon();auto p=addChest(s,1);s.keys=2;s.goldenKey=true;switch(mode){case 0:s.dead=true;break;case 1:s.player.hp=0;break;case 2:s.goldenChests.enabled=false;break;case 3:s.goldenChests.keyCost=6;break;case 4:s.chests.back().age=0;break;case 5:s.arena.obstacles.push_back({add(p,{.6f,-1,-1}),add(p,{.7f,3,1})});s.arena.rebuildWalls();break;}touch(s,p);check(!s.chests.back().opened&&s.keys==2,"denied opening cannot spend");}
 for(int cost:{0,2,5}){auto s=canyon();auto p=addChest(s,1);s.goldenChests.keyCost=cost;s.keys=cost;touch(s,p);check(s.chests.back().opened&&s.keys==0,"live custom cost");}
 auto s=canyon();auto p=addChest(s,1);s.keys=1;s.goldenChests.enabled=false;touch(s,p);check(!s.chests.back().opened,"disable opening");s.goldenChests.enabled=true;touch(s,p);check(s.chests.back().opened&&s.keys==0,"reenable same chest opens");
 std::cout<<"PASS24 native opening comparisons /6 guards / live cost and toggle\n";}
void loot(){
 for(uint32_t seed:{1u,2u,4u,9u,11u}){auto s=canyon();s.wireCoatHanger.available=false;s.latchKey.available=false;s.squeezy.available=false;auto p=addChest(s,seed);s.keys=1;touch(s,p);s.player.position=s.arena.rooms[size_t(s.room)].entry;ticks(s,35);check(std::all_of(s.chests.back().contents.begin(),s.chests.back().contents.end(),[](auto &d){return d.delivered;}),"all supported category requests delivered");check(s.keys==0,"one spend");const auto counts=std::tuple{s.moneyPickups.size(),s.heartPickups.size(),s.keyPickups.size(),s.bombPickups.size(),s.trinketPickups.size(),s.pillPickups.size(),s.machineCollectibles.size()};ticks(s,10);check(counts==std::tuple{s.moneyPickups.size(),s.heartPickups.size(),s.keyPickups.size(),s.bombPickups.size(),s.trinketPickups.size(),s.pillPickups.size(),s.machineCollectibles.size()},"opened loot never duplicates");
  if(seed==9){const auto before=s.effectivePlayerStats();s.player.position=s.machineCollectibles[0].position;ticks(s,100);const auto after=s.effectivePlayerStats();check(s.machineCollectibles.empty()&&after.tearsPerSecond>before.tearsPerSecond&&after.shotSpeed>before.shotSpeed,"Screw physical pickup grants actual stats");}
 }
 for(int variant:{50,60}){uint32_t seed=1;for(;seed<10000;++seed){const auto d=goldenChestContents(seed);if(d.size()==1&&d[0].variant==variant)break;}check(seed<10000,"nested witness");auto s=canyon();auto p=addChest(s,seed);s.keys=2;touch(s,p);s.player.position=s.arena.rooms[size_t(s.room)].entry;ticks(s,40);check(s.chests.size()==2&&s.chests[0].contents[0].delivered&&s.chests[1].golden==(variant==60),"nested chest admitted once after parent iteration");ticks(s,20);check(s.chests.size()==2,"no duplicate nested birth");}
 auto s=canyon();auto p=addChest(s,11);s.keys=1;touch(s,p);s.player.position=s.arena.rooms[size_t(s.room)].entry;s.keyPickups.resize(1024);ticks(s,40);check(!s.chests[0].contents[0].delivered&&s.keys==0,"capacity keeps original unpaid-again request");const auto seed=s.chests[0].contents[0].seed;s.keyPickups.clear();ticks(s,1);check(s.chests[0].contents[0].delivered&&s.keyPickups[0].seed==seed,"deferred request keeps seed");
 std::cout<<"PASS physical loot categories / actual Screw / nesting / once-only / deferred admission\n";
}
void persistence(){
 const auto source=Root/"docs/reports/isaac-first-floor-parity/d14a19-golden-keys/review-preset.json";
 auto p=BalancePreset::load(source,defaultMechanics()->fingerprint());check(p.goldenChests==GoldenChestTuning{}&&p.defaultZoomPercent==165,"schema63 migration");
 p.goldenChests={false,3};const auto file=std::filesystem::temp_directory_path()/("dw-gold-chest-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".json");p.save(file);auto q=BalancePreset::load(file,p.mechanicsFingerprint);check(q.goldenChests==p.goldenChests&&q.revision()==p.revision(),"schema64 roundtrip");
 std::ifstream in(file);std::string bytes((std::istreambuf_iterator<char>(in)),{});in.close();
 for(int mode=0;mode<3;++mode){auto bad=bytes;size_t at=bad.find(mode==0?"\"reference\"":mode==1?"\"resolved\"":"\"overrides\"");at=bad.find("\"key_cost\": ",at);check(at!=std::string::npos,"golden cost field");at+=12;bad.replace(at,1,mode==1?"1.5":"4");std::ofstream(file)<<bad;bool rejected=false;try{BalancePreset::load(file,p.mechanicsFingerprint);}catch(...){rejected=true;}check(rejected,"strict reference/fractional/inconsistent override rejection");}
 std::filesystem::remove(file);std::cout<<"PASS schema63 migration /64 roundtrip / strict invalid controls\n";
}
void rareAndCollision(){
 for(int variant:{30,40}){uint32_t seed=1;for(;seed<10000;++seed){bool found=false;for(auto d:goldenChestContents(seed))if(d.variant==variant){const auto sub=sourceOrdinaryPickup(d.seed,variant).subtype;found|=variant==30?sub==2:(sub==3||sub==5);}if(found)break;}
  check(seed<10000,"rare contents witness");auto s=canyon();auto p=addChest(s,seed);s.keys=1;s.grabBagTuning.goldenKeys=false;touch(s,p);s.player.position=s.arena.rooms[0].entry;ticks(s,30);
  if(variant==30)check(std::any_of(s.keyPickups.begin(),s.keyPickups.end(),[](auto &k){return k.sourceSubtype==2;}),"chest gold keys independent of bag toggle");
  else check(std::any_of(s.enemyBombs.begin(),s.enemyBombs.end(),[](auto &b){return b.bagBomb.has_value();}),"rare bomb becomes lit hazard");
 }
 for(bool open:{false,true})for(bool dodge:{false,true}){auto s=canyon();const auto p=addChest(s,1);s.chests[0].opened=open;s.keys=0;s.player.position=add(p,{0,0,3});Input input;input.movement={0,0,-1};input.dodge=dodge;for(int i=0;i<60;++i){s.step(input);input.dodge=false;check(!sphereBox(s.player.position,.48f,chestGeometry::body(p)),"gold chest blocks walking/dodge in both states");}}
 std::cout<<"PASS rare gold/bomb delivery / unchanged solid walk and dodge footprint\n";
}
void natural(uint64_t seed,float scale,int lo,int hi){auto s=canyon(seed,scale,lo,hi);check(s.enterSourceRoomReview(87),"natural complete source87");check(s.chests.size()==1&&s.chests[0].golden&&s.enemies.empty(),"complete gold chest/no enemies");const auto room=s.room;const auto p=s.chests[0].position;s.keys=0;touch(s,p);check(!s.chests[0].opened,"natural no-key refusal");s.goldenKey=true;touch(s,p);check(s.chests[0].opened&&s.keys==0,"natural gold-key opening");s.player.position=s.arena.rooms[size_t(room)].entry;ticks(s,40);auto drops=s.chests[0].contents;s.enterRoom(0);s.player.position=s.arena.rooms[0].entry;ticks(s,30);s.enterRoom(room);s.player.position=s.arena.rooms[size_t(room)].entry;ticks(s,1);check(s.chests.size()==1&&s.chests[0].opened&&s.goldenKey,"revisit holds opened chest/gold");for(size_t i=0;i<drops.size();++i)check(s.chests[0].contents[i].seed==drops[i].seed&&s.chests[0].contents[i].delivered==drops[i].delivered,"revisit fixed contents");s.goldenChests={false,3};s.resizeRooms(scale,lo,hi,.27f);check(s.goldenChests==GoldenChestTuning{false,3}&&s.goldenKey,"Apply retains player and tuning");s.jumpDebug(s.finalRoom());s.clearRoomDebug();s.step({});s.floorExitRequested=true;check(s.advanceFloor()&&s.goldenChests==GoldenChestTuning{false,3}&&!s.goldenKey,"descent retains config and expires gold");std::cout<<"PASS natural seed="<<seed<<" scale="<<scale<<" displayed room="<<room+1<<" revisit/Apply/descent\n";}
}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;
 if(argc>1&&std::string(argv[1])=="--find-large") {
  std::vector<float> weights;for(const auto &row:BasementHeartLayouts)weights.push_back(row.weight);
  for(uint64_t seed=1;seed<10000;++seed) {
   bool candidate=false;const auto floorSeed=ExpeditionPlan(seed,false,WitnessAccount::None,ExpeditionPacing::Compact).floorSeed(0);
   // Cheap candidate filter only; actual generated selection below is authoritative.
   for(int index=1;index<14&&!candidate;++index) {
    Random rng(floorSeed^0x524f4f4d48454152ULL^(uint64_t(index+1)*0x9e3779b97f4a7c15ULL));
    auto state=uint32_t(rng.next());if(!state)state=1;
    for(int doors=1;doors<16;++doors) {
     auto selected=sourceRoomSelect(BasementHeartLayouts,weights,sourceBasementFirstFloorQuery(doors),state,false);
     if(selected>=0&&BasementHeartLayouts[size_t(selected)].variant==87){candidate=true;break;}
    }
   }
   if(!candidate)continue;
   auto s=canyon(seed,1.5f,10,10);
   if(s.enterSourceRoomReview(87)){std::cout<<"FOUND "<<seed<<" room="<<s.room+1<<" chest_seed="<<s.chests[0].seed<<'\n';return 0;}
  }
  return 1;
 }
 numeric();opening();loot();persistence();rareAndCollision();
 const auto seed=argc>1?std::stoull(argv[1]):741;
 natural(seed,.75f,5,5);natural(seed,1.f,7,9);
 if(argc>2)natural(std::stoull(argv[2]),1.5f,10,10);
 else {
  auto large=canyon(741,1.5f,10,10);
  check(!large.enterSourceRoomReview(87),"large witness legitimately selects another layout");
  check(std::none_of(large.chests.begin(),large.chests.end(),[](auto &c){return c.golden;}),"review never inserts missing source chest");
  large.resizeRooms(1.f,7,9,.26f);
  check(large.enterSourceRoomReview(87)&&large.chests.size()==1&&large.chests[0].golden,"unrestricted resize restores natural source87");
  std::cout<<"PASS150%/20-tile range absent-layout check and live restoration to source87\n";
 }
 std::cout<<"PASS golden chest delivery\n";
}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
