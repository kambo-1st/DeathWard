#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "rlgl.h"
#include <chrono>
#include <iostream>
using namespace dw;
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Super-secret verification");SetTargetFPS(0);
 const auto root=std::filesystem::path("/tmp")/("dw-super-secret-game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));const auto report=std::filesystem::path(argc>2?argv[2]:"docs/reports/isaac-first-floor-parity/d14a29-hidden-mines");std::filesystem::create_directories(report);
 auto preset=BalancePreset::load("/home/kambo/.local/share/deathward/reviews/first-floor-d14a28/campaign.save.balance/export.json",defaultMechanics()->fingerprint());preset.save(report/"review-preset.json");
 Game game(root/"campaign.save");game.themeChoice=ThemeChoice::Canyon;game.seedText=argc>1?argv[1]:"159";game.reviewSuperSecretRoom=true;game.nextBalancePreset=preset;game.launch(true);check(game.run&&game.error.empty(),("launch: "+game.error).c_str());Renderer renderer;game.updateCamera(10);
 auto frame=[&]{game.update(Tick,[&](const Simulation &r,const Camera3D &c,Ray ray){return renderer.pickScenery(r,c,ray);});BeginDrawing();auto action=renderer.draw(game);EndDrawing();game.perform(action);};
 auto click=[&](int x,int y){PlayAutomationEvent({0,7,{x,y,0,0}});frame();PlayAutomationEvent({0,6,{MOUSE_BUTTON_LEFT,0,0,0}});frame();PlayAutomationEvent({0,5,{MOUSE_BUTTON_LEFT,0,0,0}});frame();};
 auto capture=[&](const char *name){game.updateCamera(10);BeginDrawing();renderer.draw(game);rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(report/name).string().c_str()),"capture");UnloadImage(im);EndDrawing();};
 auto ticks=[&](int n){for(int i=0;i<n;++i)game.run->step({});};
 auto walk=[&](Vector3 at){Input in;in.moveTarget=at;game.run->step(in);for(int i=0;i<3000&&game.run->moveDestination();++i)game.run->step({});Input stop;stop.standStill=true;game.run->step(stop);};
 auto keyboardMine=[&](int link,int side){
  auto &run=*game.run;const int from=run.room,to=run.arena.passages[size_t(link)].rooms[size_t(1-side)];
  walk(run.arena.doorApproach(link,side));game.updateCamera(10);
  const auto desired=mul(run.arena.passages[size_t(link)].mineFacing[size_t(side)],-1);
  const auto forward=unit(horizontal(sub(game.camera.target,game.camera.position)));const Vector3 right{-forward.z,0,forward.x};
  int fw=0,rt=0;float best=-2;
  for(int f=-1;f<=1;++f)for(int r=-1;r<=1;++r)if(f||r){const float score=dot(unit(add(mul(forward,float(f)),mul(right,float(r)))),desired);if(score>best){best=score;fw=f;rt=r;}}
  std::vector<int> keys;if(fw)keys.push_back(fw>0?KEY_W:KEY_S);if(rt)keys.push_back(rt>0?KEY_D:KEY_A);
  for(int i=0;i<100&&run.room==from;++i){for(int key:keys)PlayAutomationEvent({0,2,{key,0,0,0}});frame();}
  for(int key:keys)PlayAutomationEvent({0,1,{key,0,0,0}});frame();
  check(run.room==to,"actual WASD walks into mine without E or a mouse door command");
  const auto landing=run.player.position;ticks(120);check(run.room==to&&distance(run.player.position,landing)<.001f,"idle arrival does not bounce back");
 };
 frame();auto &s=*game.run;const int secret=s.arena.superSecretRoom,parent=s.room,ordinary=s.arena.secretRoom,link=s.arena.rooms[size_t(secret)].passages.front();const int side=s.arena.passages[size_t(link)].rooms[0]==parent?0:1;const auto outside=s.player.position;
 check(s.sourceSuperSecretRooms&&s.sourceSecretRooms&&ordinary>=0&&!s.arena.roomRevealed(secret)&&s.player.hp==6&&!s.godMode&&game.balancePreset.defaultZoomPercent==165,"independent hidden rooms, normal health and retained zoom");capture("before.png");check(!renderer.minePortalModelReady()&&s.demolitionHint().find("MINE")==std::string::npos,"no mine model or entrance hint before discovery");
 game.perform(Action::Dynamite);for(int i=0;i<5;++i)frame();check(!s.hazards.empty(),"actual Game place action");walk(add(outside,mul(unit(sub(outside,s.arena.doorPosition(link,side))),5)));ticks(110);check(s.arena.passages[size_t(link)].discovered&&s.arena.roomRevealed(secret)&&s.player.hp==6,"physical bomb discovery and retreat");
 auto inside=s.arena.doorApproach(link,1-side);inside.y=.85f;
 check(!s.arena.roomShownOnMap(secret)&&!s.arena.roomShownOnMap(ordinary),"secret locations remain off the map without an artifact");
 capture("revealed.png");check(renderer.minePortalModelReady(),"owned Frontier mine model loaded only after discovery");
 keyboardMine(link,side);check(s.room==secret&&s.bloodMachines.size()==1,"automatic entry admits source machine");
 game.updateCamera(Tick);const auto snapped=game.camera.target;game.updateCamera(10);check(distance(snapped,game.camera.target)<.001f,"camera snaps to hidden pocket with retained framing");capture("inside.png");
 const auto at=s.bloodMachines.front().position;walk(add(at,{0,0,1.06f}));check(s.player.hp==5,"actual contact pays half a heart");walk(inside);ticks(90);check(!s.moneyPickups.empty()||!s.machineCollectibles.empty()||s.money()>0,"payout retained in hidden pocket");capture("donated.png");
 const auto rng=s.bloodMachines.front().rng;keyboardMine(link,1-side);check(s.room==parent,"WASD returns through mine without E");
 Input again;again.doorTarget=std::pair{link,side};s.step(again);for(int i=0;i<2400&&s.room!=secret;++i)s.step({});check(s.room==secret&&s.bloodMachines.size()==1&&s.bloodMachines.front().rng==rng,"return/re-entry does not reroll or duplicate");
 game.perform(Action::OpenBalance);game.perform(Action::BalanceRewardsTab);game.perform(Action::BalanceRoomHeartsTab);frame();click(850,318);check(!game.balanceDraft.sourceSuperSecretRooms&&s.sourceSuperSecretRooms&&game.hasPendingMapChanges()&&game.balanceDraft.sourceSecretRooms,"actual mouse toggle stages independently");capture("tuning.png");game.balanceFile=(root/"off.json").string();game.perform(Action::ExportBalance);game.perform(Action::RememberBalance);auto off=BalancePreset::load(game.balanceFile,preset.mechanicsFingerprint);check(!off.sourceSuperSecretRooms&&off.sourceSecretRooms,"export independent OFF");off.save(report/"test-off-preset.json");
 game.perform(Action::ApplyMapChanges);check(!game.run->sourceSuperSecretRooms&&game.run->arena.superSecretRoom<0&&game.run->arena.secretRoom==ordinary&&game.run->player.hp==5,"Apply OFF retains ordinary secret and injury");preset.save(root/"on.json");game.loadBalancePreset(root/"on.json");check(!game.run->sourceSuperSecretRooms&&game.balanceDraft.sourceSuperSecretRooms&&game.hasPendingMapChanges(),"load ON stays staged");game.perform(Action::ApplyMapChanges);check(game.run->sourceSuperSecretRooms&&!game.run->arena.roomRevealed(game.run->arena.superSecretRoom)&&game.run->room!=game.run->arena.superSecretRoom&&game.run->bloodMachines.empty(),"Apply ON resets current floor safely");game.perform(Action::RememberBalance);game.perform(Action::CloseBalance);game.paused=false;
 game.run->dead=true;game.run->player.hp=0;game.perform(Action::RetryExpedition);check(game.run&&!game.run->dead&&game.run->player.hp==6&&game.run->sourceSuperSecretRooms&&!game.run->arena.roomRevealed(game.run->arena.superSecretRoom)&&game.run->room==parent&&game.error.empty(),"retry outside hidden room");frame();game.close();renderer.unload();Game fresh(root/"campaign.save");check(fresh.nextBalancePreset&&fresh.nextBalancePreset->sourceSuperSecretRooms&&fresh.nextBalancePreset->defaultZoomPercent==165,"fresh startup remembers");fresh.close();CloseWindow();
 std::cout<<"PASS actual Game/Renderer concealment / bomb reveal / actual WASD automatic entry and return / camera snap / donation / return / revisit / staged settings / Apply / retry / startup\n";
}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
