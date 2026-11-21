#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "rlgl.h"
#include <chrono>
#include <iostream>
using namespace dw;
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Coin beggar verification");SetTargetFPS(0);
 const auto root=std::filesystem::path("/tmp")/("dw-coin-beggar-game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));const auto report=std::filesystem::path(argc>2?argv[2]:"docs/reports/isaac-first-floor-parity/d14a30-coin-beggar");std::filesystem::create_directories(report);
 auto preset=BalancePreset::load("/home/kambo/.local/share/deathward/reviews/first-floor-d14a28/campaign.save.balance/export.json",defaultMechanics()->fingerprint());preset.save(report/"review-preset.json");
 Game game(root/"campaign.save");game.themeChoice=ThemeChoice::Canyon;game.seedText=argc>1?argv[1]:"159";game.reviewSuperSecretRoom=game.reviewCoinBeggar=true;game.nextBalancePreset=preset;game.launch(true);check(game.run&&game.error.empty(),("launch: "+game.error).c_str());Renderer renderer;game.updateCamera(10);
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
 check(s.money()==20&&s.coinBeggars.size()==1,"labeled review coins and both source actors");
 const auto at=s.coinBeggars.front().position;walk(at);check(s.money()<20,"actual movement reaches beggar and donates");walk(inside);ticks(150);capture("donated.png");
 const auto rng=s.coinBeggars.front().rng;const auto counter=s.coinBeggars.front().counter;keyboardMine(link,1-side);check(s.room==parent,"WASD returns through mine without E");
 Input again;again.doorTarget=std::pair{link,side};s.step(again);for(int i=0;i<2400&&s.room!=secret;++i)s.step({});check(s.room==secret&&s.coinBeggars.size()==1&&s.coinBeggars.front().rng==rng&&s.coinBeggars.front().counter==counter,"return/re-entry preserves beggar");
 game.perform(Action::OpenBalance);game.perform(Action::BalanceRewardsTab);game.perform(Action::BalanceRoomHeartsTab);game.perform(Action::BalanceBeggarTab);frame();
 click(650,344);check(game.balancePreset.coinBeggar.cost==2&&s.coinBeggarTuning.cost==2&&game.balanceDraft.coinBeggar.cost==2,"actual mouse live cost control");
 click(650,392);check(std::abs(s.coinBeggarTuning.cycleSpeed-1.05f)<.001f,"actual mouse 5% cycle control");capture("tuning.png");
 game.balanceFile=(root/"custom.json").string();game.perform(Action::ExportBalance);game.perform(Action::RememberBalance);auto custom=BalancePreset::load(game.balanceFile,preset.mechanicsFingerprint);check(custom.coinBeggar==game.balancePreset.coinBeggar&&custom.defaultZoomPercent==165,"export retains live beggar and prior view");custom.save(report/"test-custom-preset.json");
 game.perform(Action::BalanceRoomHeartsTab);game.perform(Action::ToggleSuperSecretRooms);check(game.hasPendingMapChanges()&&s.sourceSuperSecretRooms,"map changes still staged");game.loadBalancePreset(root/"custom.json");check(game.run->coinBeggarTuning==custom.coinBeggar,"load applies beggar controls");
 game.balanceDraft.routeLengthScale+=.01f;game.perform(Action::ApplyMapChanges);check(game.run->coinBeggars.empty()&&game.run->coinBeggarTuning==custom.coinBeggar&&game.run->player.hp==6,"Apply retains tuning/health and resets actors");
 game.perform(Action::RememberBalance);game.perform(Action::CloseBalance);game.paused=false;game.run->dead=true;game.run->player.hp=0;game.perform(Action::RetryExpedition);std::cout<<"RETRY dead="<<game.run->dead<<" hp="<<game.run->player.hp<<" money="<<game.run->money()<<" cost="<<game.run->coinBeggarTuning.cost<<" cycle="<<game.run->coinBeggarTuning.cycleSpeed<<" expected="<<custom.coinBeggar.cost<<","<<custom.coinBeggar.cycleSpeed<<" error="<<game.error<<"\n";check(game.run&&!game.run->dead&&game.run->player.hp==6&&game.run->coinBeggarTuning==custom.coinBeggar&&game.run->money()==20&&game.error.empty(),"retry retains tuning and labeled test coins");frame();game.close();renderer.unload();Game fresh(root/"campaign.save");check(fresh.nextBalancePreset&&fresh.nextBalancePreset->coinBeggar==custom.coinBeggar&&fresh.nextBalancePreset->defaultZoomPercent==165,"fresh startup remembers beggar and user view");fresh.close();CloseWindow();
 std::cout<<"PASS actual Game/Renderer bomb reveal / WASD automatic travel / beggar contact / revisit / actual mouse tuning / export / load / Apply / retry / remembered startup\n";
}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
