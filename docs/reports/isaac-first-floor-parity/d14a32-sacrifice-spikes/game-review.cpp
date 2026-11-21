#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "rlgl.h"
#include <chrono>
#include <iostream>
using namespace dw;
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Sacrifice verification");SetTargetFPS(0);
 const auto root=std::filesystem::path("/tmp")/("dw-sacrifice-game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));const auto report=std::filesystem::path("docs/reports/isaac-first-floor-parity/d14a32-sacrifice-spikes");
 auto preset=BalancePreset::load(report/"previous-user-preset-v73.json",defaultMechanics()->fingerprint());preset.save(report/"review-preset.json");
 Game game(root/"campaign.save");game.themeChoice=ThemeChoice::Canyon;game.seedText=argc>1?argv[1]:"1";game.reviewSacrifice=true;game.nextBalancePreset=preset;game.launch(true);check(game.run&&game.error.empty(),("launch: "+game.error).c_str());Renderer renderer;game.updateCamera(10);
 auto frame=[&]{game.update(Tick,[&](const Simulation &r,const Camera3D &c,Ray ray){return renderer.pickScenery(r,c,ray);});BeginDrawing();auto action=renderer.draw(game);EndDrawing();game.perform(action);};
 auto click=[&](int x,int y){PlayAutomationEvent({0,7,{x,y,0,0}});frame();PlayAutomationEvent({0,6,{MOUSE_BUTTON_LEFT,0,0,0}});frame();PlayAutomationEvent({0,5,{MOUSE_BUTTON_LEFT,0,0,0}});frame();};
 auto capture=[&](const char *name){game.updateCamera(10);BeginDrawing();renderer.draw(game);rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(report/name).string().c_str()),"capture");UnloadImage(im);EndDrawing();};
 auto ticks=[&](int n){for(int i=0;i<n;++i)game.run->step({});};
 auto walk=[&](Vector3 at){Input in;in.moveTarget=at;game.run->step(in);for(int i=0;i<3000&&game.run->moveDestination();++i)game.run->step({});Input stop;stop.standStill=true;game.run->step(stop);};
 frame();auto &s=*game.run;const int room=s.room;const auto center=s.arena.rooms[size_t(room)].center,approach=s.player.position;
 check(room==s.arena.sacrificeRoom&&s.player.hp==6&&!s.godMode&&game.balancePreset.defaultZoomPercent==165&&s.sacrificeState.offerings==0,"main-game room / normal health / accepted zoom");capture("before.png");
 // Real movement path, then stand on the spike plate through both accepted payments.
 const auto startMoney=s.money();auto rewardSeed=s.sacrificeState.rng;const int sourcePennies=int(sourceEarlySacrifice(rewardSeed)!=0)+int(sourceEarlySacrifice(rewardSeed)!=0);std::cout<<"SOURCE_PENNIES "<<sourcePennies<<"\n";walk(center);ticks(200);check(s.sacrificeState.offerings==2&&s.player.hp==2,"two full hearts and no third charge");const auto rng=s.sacrificeState.rng;walk(approach);ticks(60);capture("after.png");
 // Resolved pennies remain ordinary collectible coins.
 auto coins=s.moneyPickups;const auto money=s.money();int expected=0;for(const auto &coin:coins)if(coin.room==room){expected+=coin.value;walk(coin.position);ticks(80);}check(sourcePennies>0&&s.money()==startMoney+uint64_t(sourcePennies),"collect physical sacrifice pennies");walk(approach);
 const int link=s.arena.rooms[size_t(room)].passages.front();const auto &door=s.arena.passages[size_t(link)];const int other=door.rooms[door.rooms[0]==room?1:0];
 s.player.position=s.arena.rooms[size_t(other)].entry;s.enterRoom(other);s.player.position=approach;s.enterRoom(room);ticks(60);check(s.sacrificeState.offerings==2&&s.sacrificeState.rng==rng&&s.player.hp==2,"ordinary entry preserves paid state");
 game.perform(Action::OpenBalance);game.perform(Action::BalanceRewardsTab);game.perform(Action::BalanceRoomHeartsTab);click(400,490);check(game.balanceSacrificeOpen,"actual mouse opens sacrifice controls");
 click(880,295);click(860,343);check(!s.sacrificeTuning.enabled&&s.sacrificeTuning.healthCost==1&&s.sacrificeState.offerings==2,"live controls preserve progress");capture("tuning.png");
 click(400,295);check(game.hasPendingMapChanges()&&s.sourceSacrificeRooms,"room toggle stages until Apply");
 game.balanceFile=(root/"custom.json").string();game.perform(Action::ExportBalance);game.perform(Action::RememberBalance);auto custom=BalancePreset::load(game.balanceFile,preset.mechanicsFingerprint);check(custom.sacrifice==SacrificeTuning{false,1}&&!custom.sourceSacrificeRooms&&custom.defaultZoomPercent==165,"export controls and staged room setting");custom.save(report/"test-custom-preset.json");
 game.perform(Action::ResetSacrifice);check(s.sacrificeTuning==SacrificeTuning{},"reset");game.loadBalancePreset(root/"custom.json");check(s.sacrificeTuning==custom.sacrifice&&game.hasPendingMapChanges()&&s.sourceSacrificeRooms,"live load and staged map load");
 game.perform(Action::ApplyMapChanges);check(game.run->arena.sacrificeRoom<0&&!game.run->sourceSacrificeRooms&&game.run->sacrificeTuning==custom.sacrifice&&game.run->player.hp==2,"Apply removes room without healing or losing settings");
 game.perform(Action::ToggleSacrificeRooms);game.perform(Action::ApplyMapChanges);check(game.run->arena.sacrificeRoom>=0&&game.run->sacrificeState.offerings==0&&game.run->player.hp==2,"Apply resets current floor interaction without healing");
 game.perform(Action::RememberBalance);game.perform(Action::CloseBalance);game.paused=false;game.run->dead=true;game.run->player.hp=0;game.perform(Action::RetryExpedition);check(game.run&&!game.run->dead&&game.run->room==game.run->arena.sacrificeRoom&&game.run->player.hp==6&&game.run->sacrificeTuning==custom.sacrifice&&game.error.empty(),"retry returns directly with fresh health and retained tuning");
 frame();game.close();renderer.unload();Game fresh(root/"campaign.save");check(fresh.nextBalancePreset&&fresh.nextBalancePreset->sacrifice==custom.sacrifice&&fresh.nextBalancePreset->sourceSacrificeRooms&&fresh.nextBalancePreset->defaultZoomPercent==165,"fresh startup remembers controls/map/view");fresh.close();CloseWindow();
 std::cout<<"PASS actual Game/Renderer walking / damage / native pennies / collection / revisit / mouse tuning / staged map / export / load / Apply / retry / remembered startup\n";
}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
