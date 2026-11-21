#include "items/Items.hpp"
#include "core/BalancePreset.hpp"
#include "combat/ChestGeometry.hpp"
#include "world/SourceShopStock.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
using namespace dw;
namespace {
const auto Root=std::filesystem::path(DEATHWARD_TEST_ROOT);
const ItemKey Hanger{"isaac",ItemKind::Collectible,32},Onion{"isaac",ItemKind::Collectible,1},Screw{"isaac",ItemKind::Collectible,255};
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
void near(float a,float b,const char *why){if(std::abs(a-b)>.00005f){std::cerr<<a<<" != "<<b<<'\n';throw std::runtime_error(why);}}
Simulation canyon(float scale=1){Simulation s(741,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,0,ExpeditionPacing::Compact,defaultMechanics(),scale,7,9,.26f);s.latchKey.available=false;s.squeezy.available=false;s.canonicalShooting=true;s.applyCombatBalance(3.5f,1);s.player.attributes.tearsPerSecond=1.9272734f;s.player.attributes.shotSpeed=.9f;return s;}
void ticks(Simulation &s,int n){for(int i=0;i<n;++i)s.step({});}
uint32_t witness(int item){for(uint32_t seed=1;seed<10000;++seed){uint32_t pool;const auto d=goldenChestContents(seed,nullptr,nullptr,&pool);if(d.size()==1&&d[0].variant==100&&sourceTwoCollectibleChoice(pool,32,255)==item)return seed;}throw std::runtime_error("missing golden item witness");}
Vector3 addChest(Simulation &s,uint32_t seed){for(auto [x,z]:s.arena.floorCells){Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};if(s.arena.roomAt(p)!=s.room||s.arena.blocked(p,1.7f)||planarDistance(p,s.player.position)<4)continue;if(s.spawnChest(p,seed,true)){s.chests.back().age=.8f;return p;}}throw std::runtime_error("test chest placement");}
void numeric(){
 const auto root=Root/"docs/reports/isaac-first-floor-parity/d14a22-wire-coat-hanger/source";
 std::ifstream f(root/"native-tears.csv");check(bool(f),"native tear fixture");std::string line;std::getline(f,line);int count=0;auto s=canyon();
 while(std::getline(f,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);float raw,contribution,total,delay,rate;int h,o,c;check(bool(row>>raw>>h>>o>>c>>contribution>>total>>delay>>rate),"native tear row");
  near(.7f*float(h+o)+.5f*c,contribution,"source grouped per-copy contribution");near(sourceOrdinaryTears(total),rate,"source ordinary nonlinear curve");
  s.items.clear();s.items.insert(s.items.end(),h,Hanger);s.items.insert(s.items.end(),o,Onion);s.items.insert(s.items.end(),c,Screw);s.player.attributes.tearsPerSecond=sourceOrdinaryTears(raw);near(s.effectivePlayerStats().tearsPerSecond,rate,"actual combined item consumer against original code");++count;
 }check(count==540,"540 native tears comparisons");
 f.close();f.open(root/"native-choice.csv");check(bool(f),"native pool fixture");std::getline(f,line);count=0;int first=0,second=0;
 while(std::getline(f,line)){std::replace(line.begin(),line.end(),',',' ');std::istringstream row(line);uint32_t seed,after;int item;check(bool(row>>seed>>after>>item),"native pool row");check(sourceTwoCollectibleChoice(seed,32,255)==item,"native first eligible-pool draw");first+=item==32;second+=item==255;++count;}
 check(count==524&&first&&second,"524 choices with both outcomes");std::cout<<"PASS 540 native combined Tears / 524 native restricted-pool comparisons\n";
}
void cadence(){
 int previous=0;
 for(int copies=0;copies<3;++copies){auto s=canyon();for(int i=0;i<copies;++i)s.grant(Hanger);
  const auto rate=s.effectivePlayerStats().tearsPerSecond;near(primaryCadence(s),1.f/rate,"effective Tears reaches ordinary firing interval");
  Input in;in.fire=true;in.aimDirection=Vector3{1,0,0};const auto before=s.stats.shots;const int steps=int(std::lround(10.f/Tick));
  for(int i=0;i<steps;++i)s.step(in);const int fired=int(s.stats.shots-before);
  check(std::abs(float(fired)-10.f*rate)<=1.01f&&fired>previous,"ten-second real firing count follows each owned stack");previous=fired;
  std::cout<<"PASS real 10s cadence copies="<<copies<<" shots="<<fired<<" rate="<<rate<<'\n';
 }
}
void effects(){auto s=canyon();const auto base=s.effectivePlayerStats();auto original=primaryPlayerAttack(s,s.player.shotDamage,false);s.grant({"isaac",ItemKind::Collectible,45});const auto active=s.activeItem;
 s.grant(Hanger);s.player.fireCooldown=.31f;auto next=primaryPlayerAttack(s,s.player.shotDamage,false);near(s.effectivePlayerStats().tearsPerSecond,ordinaryItemTears(base.tearsPerSecond,.7f),"one copy on accepted base");
 check(next.speed==original.speed&&next.maxDistance==original.maxDistance&&next.damage==original.damage&&s.activeItem->item==active->item&&s.player.fireCooldown==.31f,"shot speed/range/damage/active/wait unchanged");
 s.grant(Hanger);s.grant(Onion);s.grant(Screw);near(s.effectivePlayerStats().tearsPerSecond,ordinaryItemTears(base.tearsPerSecond,2.6f),"copies and existing upgrades one shared curve");
 s.heldTrinket=CancerKey;near(s.effectivePlayerStats().tearsPerSecond,ordinaryItemTears(base.tearsPerSecond,2.6f)+1,"Cancer after ordinary cap");s.heldTrinket.reset();
 s.player.fireCooldown=0;Input in;in.fire=true;in.aimDirection=Vector3{1,0,0};s.step(in);check(!s.projectiles.empty(),"real projectile");const auto birth=s.projectiles.back().attack;const auto wait=s.player.fireCooldown;
 s.wireCoatHanger={false,0};check(s.player.fireCooldown==wait&&s.projectiles.back().attack.speed==birth.speed&&s.projectiles.back().attack.maxDistance==birth.maxDistance,"live edit retains emitted attack and current wait");near(s.effectivePlayerStats().tearsPerSecond,ordinaryItemTears(base.tearsPerSecond,1.2f),"zero hanger strength independent from Onion and Screw");
 s.wireCoatHanger={false,1.25f};near(s.effectivePlayerStats().tearsPerSecond,ordinaryItemTears(base.tearsPerSecond,2.95f),"disabled availability retains owned effect");
 for(float scale:{.75f,1.1f,1.5f}){s.resizeRooms(scale,7,9,.26f);check(s.itemStacks(Hanger)==2&&s.wireCoatHanger==WireCoatHangerTuning{false,1.25f},"Apply retains copies and tuning");}
 s.jumpDebug(s.finalRoom());s.clearRoomDebug();s.step({});s.floorExitRequested=true;check(s.advanceFloor()&&s.itemStacks(Hanger)==2&&s.wireCoatHanger==WireCoatHangerTuning{false,1.25f},"floor carries copies/tuning");std::cout<<"PASS actual effects / stacking / active retention / emitted shots / Apply / descent\n";
}
void physical(){for(float scale:{.75f,1.1f,1.5f}){auto s=canyon(scale);auto p=addChest(s,witness(32));check(s.chests.back().contents[0].subtype==32,"gold source pool produces Hanger");s.wireCoatHanger.available=false;check(s.chests.back().contents[0].subtype==32,"availability cannot reroll born item");const auto saved=s.player.position;s.keys=1;s.player.position=add(p,{chestGeometry::StopX,0,0});s.step({});check(s.chests[0].opened&&s.keys==0,"ordinary key contact opening");s.player.position=saved;ticks(s,100);check(s.machineCollectibles.size()==1&&s.machineCollectibles[0].item==32,"physical Hanger emitted");auto at=s.machineCollectibles[0].position;check(!s.arena.path(saved,at,.48f).empty(),"reachable drop");s.player.position=at;ticks(s,10);check(s.itemStacks(Hanger)==1&&s.machineCollectibles.empty(),"passive pickup once");ticks(s,60);check(s.itemStacks(Hanger)==1,"no repeat collection");addChest(s,witness(32));check(s.chests.back().contents[0].subtype==255,"new chest respects availability fallback");s.wireCoatHanger.available=true;addChest(s,witness(255));check(s.chests.back().contents[0].subtype==255,"Screw remains eligible");}
 auto s=canyon();const auto p=addChest(s,witness(32));s.keys=1;s.player.position=add(p,{chestGeometry::StopX,0,0});s.step({});s.player.position=s.arena.rooms[0].entry;s.machineCollectibles.resize(256);ticks(s,70);check(!s.chests[0].contents[0].delivered,"capacity defers item");s.wireCoatHanger.available=false;s.machineCollectibles.clear();ticks(s,1);check(s.machineCollectibles.size()==1&&s.machineCollectibles[0].item==32,"capacity retry keeps original identity");std::cout<<"PASS physical gold Hanger and Screw / three sizes / birth boundary / capacity deferral\n";
}
void presets(){auto p=BalancePreset::load(Root/"docs/reports/isaac-first-floor-parity/d14a21-wooden-chest-loot/review-preset.json",defaultMechanics()->fingerprint());check(p.defaultZoomPercent==165&&!p.wireCoatHanger.custom(),"schema65 exact catalog migration");const auto file=std::filesystem::temp_directory_path()/("dw-hanger-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".json");
 for(bool available:{false,true})for(float strength:{0.f,.05f,.75f,1.f,2.f}){p.wireCoatHanger={available,strength};p.save(file);check(BalancePreset::load(file,p.mechanicsFingerprint).json()==p.json(),"schema66 roundtrip");}
 p.wireCoatHanger={false,.75f};p.save(file);const auto bytes=p.json();
 for(int kind=0;kind<6;++kind){auto bad=bytes;const char *section=kind==0?"\"reference\"":kind==1?"\"overrides\"":"\"resolved\"";auto pos=bad.find("\"tears_strength\": ",bad.find(section));check(pos!=std::string::npos,"strength field");pos+=18;auto end=bad.find('}',pos);bad.replace(pos,end-pos,kind==0?"0.5":kind==1?"0.8":kind==2?"-0.01":kind==3?"2.01":kind==4?"NaN":"true");std::ofstream(file)<<bad;bool rejected=false;try{BalancePreset::load(file,p.mechanicsFingerprint);}catch(...){rejected=true;}check(rejected,"invalid reference/override/nonfinite/out-of-range rejected");}
 p.save(file);bool rejected=false;try{BalancePreset::load(file,"different-content");}catch(...){rejected=true;}check(rejected,"arbitrary mechanics changes still rejected");std::filesystem::remove(file);std::cout<<"PASS old catalog migration / schema66 / strict invalid settings\n";
}
}
int main(){try{std::cout<<std::unitbuf;numeric();cadence();effects();physical();presets();std::cout<<"PASS Wire Coat Hanger delivery\n";}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
