#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "rlgl.h"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/isaac-first-floor-parity/d14a35-whole-fly-rooms");
void check(bool ok,const std::string &why){if(!ok)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void frame(Game &g,Renderer &r,const std::string &shot){g.update(0,[&](const auto&s,const auto&c,Ray ray){return r.pickScenery(s,c,ray);});check(g.error.empty(),g.error);BeginDrawing();r.draw(g);rlDrawRenderBatchActive();auto im=LoadImageFromScreen();ExportImage(im,(Report/shot).string().c_str());UnloadImage(im);EndDrawing();}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Whole flying room integration");SetTargetFPS(0);
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"handoff must use a fresh save");Game g(argv[2]);g.seedText="207";g.reviewSourceRoomTemplate=414;
  g.nextBalancePreset=BalancePreset::load("docs/reports/isaac-first-floor-parity/complete-floor-walkthrough/user-preset.json",defaultMechanics()->fingerprint());g.launch(true);
  check(g.run&&g.run->enemies.size()==20&&g.run->player.hp==6&&!g.run->godMode&&!g.run->debugScenario&&g.run->stats.duration==0,"pristine normal-health mixed encounter");g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"pristine handoff resumes paused");
  CloseWindow();std::cout<<"PASS fresh seed207/source414 checkpoint; zero gameplay ticks, ordinary health, paused resume\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused&&g.run->sourceFloorContents&&g.hasPendingMapChanges(),"fresh process resumes complete mixed room and pending resize");
  check(g.run->arena.rooms[size_t(g.run->room)].sourceCombatTemplate==414&&g.run->enemies.size()==20&&g.run->attackFlyMovementMultiplier==.95f,"mixed roster and live tuning survive process restart");
  const auto before=state(g);g.launch(true);check(state(g)==before,"expedition launch guard retains saved state");Renderer r;frame(g,r,"resumed.png");g.perform(Action::Resume);g.applyMapChanges();check(g.run->roomSizeScale==.75f&&g.run->player.hp==4,"resumed Apply keeps injury");
  g.setRoomSize(1);g.setRoomSizeRange(7,9);g.applyMapChanges();check(g.run->arena.rooms[size_t(g.run->room)].sourceCombatTemplate==414&&g.run->enemies.size()==20,"restoring map settings restores complete record");g.close();r.unload();CloseWindow();std::cout<<"PASS separate-process mixed-room resume, pending Apply and complete restoration\n";return 0;
 }
 Renderer renderer;const auto root=std::filesystem::path("/tmp/deathward-whole-flies")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 const auto presetPath=std::filesystem::path("docs/reports/isaac-first-floor-parity/complete-floor-walkthrough/user-preset.json");
 for(const auto [seed,variant]:{std::pair{2,704},std::pair{207,414}}){
  const int expected=variant==414?20:2;const auto name=std::to_string(variant);Game g(root/name/"campaign.save");g.seedText=std::to_string(seed);g.reviewSourceRoomTemplate=variant;
  g.nextBalancePreset=BalancePreset::load(presetPath,defaultMechanics()->fingerprint());g.launch(true);check(g.run&&g.error.empty(),g.error);
  check(g.run->sourceFloorContents&&g.run->enemies.size()==size_t(expected)&&g.run->player.hp==6&&!g.run->debugScenario&&!g.run->godMode,"natural main-game review starts with complete roster and ordinary health");
  check(g.balancePreset.json()==BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a34-source-floor/export-on.json",defaultMechanics()->fingerprint()).json(),"all78 existing resolved settings and schema75 preserved");
  g.balanceFile=(Report/"baseline-export.json").string();g.exportBalancePreset();g.updateCamera(10);frame(g,renderer,"room-"+name+".png");
  const auto position=g.run->enemies.front().position;const auto hp=g.run->enemies.front().hp;
  g.perform(Action::OpenBalance);g.perform(Action::BalanceEnemiesTab);
  if(variant==704){g.perform(Action::BalanceFullFlyTab);g.perform(Action::FullFlyMovementDown);g.perform(Action::FullFlyShotUp);check(g.run->fullFlyTuning==FullFlyTuning{.95f,1.05f},"existing independent Full Fly controls apply");}
  else{g.perform(Action::BalanceAttackFlyTab);g.perform(Action::AttackFlyMovementDown);g.perform(Action::BalancePooterTab);g.perform(Action::PooterShotUp);check(g.run->attackFlyMovementMultiplier==.95f&&g.run->pooterTuning->shotSpeed==1.05f,"existing fly/Pooter controls remain independent");}
  check(planarDistance(position,g.run->enemies.front().position)<.00001f&&g.run->enemies.front().hp==hp,"tuning does not reset actors");frame(g,renderer,"tuning-"+name+".png");
  g.balanceFile=(Report/("tuned-"+name+".json")).string();g.exportBalancePreset();const auto tuned=g.balancePreset;g.loadBalancePreset(g.balanceFile);check(g.balancePreset.json()==tuned.json(),"existing schema75 tuned round trip");g.rememberBalancePreset();g.run->player.hp=4;
  g.setRoomSize(.75f);g.setRoomSizeRange(5,5);check(g.hasPendingMapChanges()&&g.run->roomSizeScale==1,"size changes remain pending");g.applyMapChanges();check(g.run->player.hp==4&&g.run->sourceFloorContents,"small Apply keeps player and policy");
  check(std::none_of(g.run->arena.rooms.begin(),g.run->arena.rooms.end(),[](auto&r){return r.sourceCombatTemplate==414;}),"small room omits complete dense record");
  g.setRoomSize(1);g.setRoomSizeRange(7,9);g.applyMapChanges();check(g.run->arena.rooms[size_t(g.run->room)].sourceCombatTemplate==variant&&g.run->enemies.size()==size_t(expected),"Apply back restores complete record");
  g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run&&!g.run->dead&&g.run->player.hp==6&&g.run->arena.rooms[size_t(g.run->room)].sourceCombatTemplate==variant&&g.balancePreset.json()==tuned.json(),"retry retains tuning and natural target");
  if(variant==704){g.finish(EndReason::Retreat);Game next(root/name/"campaign.save");next.seedText=std::to_string(seed);next.reviewSourceRoomTemplate=variant;next.launch(true);check(next.run&&next.run->fullFlyTuning==tuned.fullFly&&next.run->enemies.size()==2,"remembered Full Fly settings load on next expedition");next.close();}
  else{g.run->player.hp=4;g.setRoomSize(.75f);g.setRoomSizeRange(5,5);g.close();Game restored(root/name/"campaign.save");check(restored.run&&state(restored)==state(g),"exact same-process mixed save");std::ofstream(Report/"review-save-path.txt")<<(root/name/"campaign.save").string()<<'\n';}
  std::cout<<"PASS Game/Renderer seed="<<seed<<" source="<<variant<<": complete roster, unchanged preset, existing live tuning/export/load/remember, staged Apply and retry\n";
 }
 renderer.unload();CloseWindow();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
