#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "rlgl.h"
#include "world/SourceSecretRoom.hpp"
#include <chrono>
#include <iostream>
using namespace dw;
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Secret access verification");SetTargetFPS(0);
 const auto root=std::filesystem::path("/tmp")/("dw-secret-game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));const auto report=std::filesystem::path("docs/reports/isaac-first-floor-parity/d14a27-secret-contents");
 auto preset=BalancePreset::load("/home/kambo/.local/share/deathward/reviews/first-floor-d14a26/campaign.save.balance/export.json",defaultMechanics()->fingerprint());preset.save(report/"review-preset.json");
 Game game(root/"campaign.save");game.themeChoice=ThemeChoice::Canyon;game.seedText=argc>1?argv[1]:"1";game.reviewSecretRoom=true;game.nextBalancePreset=preset;game.launch(true);check(game.run&&game.error.empty(),("launch: "+game.error).c_str());Renderer renderer;game.updateCamera(10);
 auto frame=[&]{game.update(Tick);BeginDrawing();auto action=renderer.draw(game);EndDrawing();game.perform(action);};
 auto click=[&](int x,int y){PlayAutomationEvent({0,7,{x,y,0,0}});frame();PlayAutomationEvent({0,6,{MOUSE_BUTTON_LEFT,0,0,0}});frame();PlayAutomationEvent({0,5,{MOUSE_BUTTON_LEFT,0,0,0}});frame();};
 auto capture=[&](const char *name){if(std::string(name)!="inside.png"&&std::string(name)!="keeper-destroyed.png"&&std::string(name)!="tuning.png")return;game.updateCamera(10);BeginDrawing();renderer.draw(game);rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(report/name).string().c_str()),"capture");UnloadImage(im);EndDrawing();};
 auto ticks=[&](int n){for(int i=0;i<n;++i)game.run->step({});};
 auto walk=[&](Vector3 at){Input in;in.moveTarget=at;game.run->step(in);for(int i=0;i<3000&&game.run->moveDestination();++i)game.run->step({});Input stop;stop.standStill=true;game.run->step(stop);};
 frame();auto &s=*game.run;const int secret=s.arena.secretRoom,parent=s.room,link=s.arena.rooms[size_t(secret)].passages.front();const int side=s.arena.passages[size_t(link)].rooms[0]==parent?0:1;const auto outside=s.player.position;
 check(s.sourceSecretRooms&&!s.arena.roomRevealed(secret)&&s.player.hp==6&&!s.godMode&&game.balancePreset.defaultZoomPercent==165,"hidden room, normal health and retained zoom");capture("before.png");
 // Actual queued Game action uses the normal place-dynamite input path.
 game.perform(Action::Dynamite);for(int i=0;i<5;++i)frame();check(!s.hazards.empty(),"real Game place action");
 walk(add(outside,mul(unit(sub(outside,s.arena.doorPosition(link,side))),5)));ticks(110);check(s.arena.passages[size_t(link)].discovered&&s.arena.roomRevealed(secret)&&s.player.hp==6,"physical bomb discovery with safe retreat");capture("opened.png");
 auto inside=s.arena.doorApproach(link,1-side);inside.y=.85f;walk(inside);check(s.room==secret,"enter by physical route");check(s.arena.rooms[size_t(secret)].sourceSecretTemplate==8&&s.arena.secretPits.size()==4,"complete secret contents in actual Game");
 walk(s.arena.rooms[size_t(secret)].center);capture("inside.png");
 const auto &site=s.arena.rooms[size_t(secret)];
 const auto initialMoney=s.money();int value=0;
 for(const auto &coin:site.coinSpawns){value+=sourceOrdinaryCoinValue(coin.subtype);walk(coin.preferred);ticks(20);}
 check(s.money()==initialMoney+value,"actual Game collects three native resolved coins");capture("collected.png");
 walk(outside);check(s.room==parent,"leave");walk(inside);check(s.room==secret,"revisit");
 walk(secretCell(site,6,2));game.perform(Action::Dynamite);for(int i=0;i<5;++i)frame();walk(site.center);ticks(110);
 check(site.keeper.destroyed&&std::any_of(site.secretWebDestroyed.begin(),site.secretWebDestroyed.end(),[](bool v){return v;}),"actual Game dynamite destroys keeper and nearby webs");capture("keeper-destroyed.png");
 game.perform(Action::OpenBalance);game.perform(Action::BalanceRewardsTab);game.perform(Action::BalanceRoomHeartsTab);frame();capture("tuning-before.png");click(400,318);std::cout<<"TOGGLE draft="<<game.balanceDraft.sourceSecretRooms<<" applied="<<s.sourceSecretRooms<<" pending="<<game.hasPendingMapChanges()<<" roomPage="<<game.balanceRoomHeartsOpen<<" error="<<game.error<<'\n';check(!game.balanceDraft.sourceSecretRooms&&s.sourceSecretRooms&&game.hasPendingMapChanges(),"mouse toggle stages only");capture("tuning.png");game.balanceFile=(root/"off.json").string();game.perform(Action::ExportBalance);game.perform(Action::RememberBalance);auto off=BalancePreset::load(game.balanceFile,preset.mechanicsFingerprint);check(!off.sourceSecretRooms,"export OFF");off.save(report/"test-off-preset.json");
 game.perform(Action::ApplyMapChanges);check(!game.run->sourceSecretRooms&&game.run->arena.secretRoom<0,"Apply OFF regenerates");preset.save(root/"on.json");game.loadBalancePreset(root/"on.json");check(!game.run->sourceSecretRooms&&game.balanceDraft.sourceSecretRooms&&game.hasPendingMapChanges(),"load ON remains staged");game.perform(Action::ApplyMapChanges);check(game.run->arena.rooms[size_t(game.run->arena.secretRoom)].sourceSecretTemplate==8&&game.run->sourceSecretRooms&&!game.run->arena.roomRevealed(game.run->arena.secretRoom)&&game.run->room!=game.run->arena.secretRoom,"Apply ON resets and returns outside");game.perform(Action::RememberBalance);game.perform(Action::CloseBalance);game.paused=false;
 game.run->dead=true;game.run->player.hp=0;game.perform(Action::RetryExpedition);check(game.run&&!game.run->dead&&game.run->player.hp==6&&game.run->sourceSecretRooms&&!game.run->arena.roomRevealed(game.run->arena.secretRoom)&&game.run->room==parent&&game.error.empty(),"retry restores review outside hidden gate");frame();capture("retry.png");game.close();renderer.unload();Game fresh(root/"campaign.save");check(fresh.nextBalancePreset&&fresh.nextBalancePreset->sourceSecretRooms&&fresh.nextBalancePreset->defaultZoomPercent==165,"fresh startup remembers");fresh.close();CloseWindow();
 std::cout<<"PASS actual Game/Renderer complete secret contents / placed dynamite / retreat / entry / revisit / mouse toggle / export-load / Apply / retry / fresh startup\n";
}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
