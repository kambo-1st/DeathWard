#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/custom-boss-removal";
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
std::string state(const Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void frame(Game &g,Renderer &r,const std::string &name="") {
 const auto before=state(g);const bool paused=g.paused;g.paused=false;g.updateCamera(10);
 BeginDrawing();r.draw(g);
 if(!name.empty()){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
 EndDrawing();g.paused=paused;check(state(g)==before,"render cannot change simulation state");
}
int main(int argc,char **argv){try{
 SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1440,900,"Custom boss removal checks");SetTargetFPS(0);
 if(argc==3&&std::string(argv[1])=="--resume") {
  Game g(argv[2]);check(g.run&&g.paused,"fresh process restores paused run");
  std::ifstream f(std::string(argv[2])+".expected");std::string expected((std::istreambuf_iterator<char>(f)),{});
  check(state(g)==expected,"fresh process exact state");Renderer r;frame(g,r,"resumed.png");r.unload();CloseWindow();
  std::cout<<"PASS fresh-process supported boss resume\n";return 0;
 }
 const auto dir=std::filesystem::path("/tmp/deathward-custom-boss-removal")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 const auto save=dir/"campaign.save";
 Game g(save,HubKind::Redstone);g.seedText="42";
 g.nextBalancePreset=BalancePreset::load("/home/kambo/.local/share/deathward/reviews/first-floor-d02/campaign.save.balance/export.json",defaultMechanics()->fingerprint());
 g.launch(true);check(g.run&&g.error.empty(),g.error);check(g.cameraZoomPercent()==165&&g.run->player.hp==6,"user zoom and ordinary initial health");
 Renderer r;g.run->jumpDebug(g.run->finalRoom());check(g.run->boss()&&g.run->boss()->monstro,"accepted fixed opening Monstro unchanged");frame(g,r,"opening.png");
 // Scripted integration fixture: clear encounters through their actual death/exit paths.
 // This is a lifecycle check, not a human balance playtest.
 bool laterFallback=false;
 while(g.run->floor+1<g.run->expedition.floorCount) {
  auto &s=*g.run;s.killAll();s.step({});check(s.roomClear&&s.canUseFloorExit(),"cleared source encounter opens exit");
  s.player.position=s.arena.exit;s.interact();check(s.floorExitRequested&&s.advanceFloor(),"descent through actual exit");
  s.jumpDebug(s.finalRoom());check(s.boss()&&s.boss()->bossKind==BossKind::Isaac,"later floor has supported boss");
  std::cout<<"FLOOR "<<s.floor<<" BOSS "<<monsterIdText(s.boss()->monster)<<'\n';
  if(s.boss()->monstro){laterFallback=true;break;}
 }
 check(laterFallback,"recorded seed reaches later-floor Monstro fallback");
 auto &s=*g.run;s.godMode=true;s.player.position=add(s.boss()->position,{5,0,5});s.player.position.y=.85f;
 auto twin=decodeExpedition(state(g),s.summary());
 for(int tick=0;tick<120;++tick) {
  Input input;input.fire=true;input.aim=s.boss()->position;s.step(input);twin.run->step(input);frame(g,r);
  check(state(g)==encodeExpedition(*twin.run,twin.applied,twin.draft,twin.next,twin.hub),"rendered/undrawn continued state equality");
 }
 check(s.stats.shots>0,"accepted shooting operates against replacement boss");frame(g,r,"later-floor.png");
 const auto boss=s.arena.profile.bossMonster;const int floor=s.floor;
 for(float scale:{.75f,1.5f}) {
  g.setRoomSize(scale);check(g.hasPendingMapChanges(),"resize is staged");g.applyMapChanges();check(g.error.empty(),g.error);
  g.run->jumpDebug(g.run->finalRoom());check(g.run->arena.profile.bossMonster==boss&&g.run->boss(),"Apply retains supported boss and fits arena");frame(g,r,scale<1?"small.png":"large.png");
 }
 g.paused=true;g.close();g.quit=false;
 // Retry writes the working campaign. Keep the exact pre-retry resume witness separate.
 const auto resume=dir/"resume.save";std::filesystem::copy_file(save,resume);
 std::ofstream(resume.string()+".expected")<<state(g);std::ofstream(Report/"review-save-path.txt")<<resume.string()<<'\n';
 Game loaded(save);check(loaded.run&&loaded.run->floor==floor&&state(g)==state(loaded),"same-build later-floor boss save round trip");
 g.run->dead=true;g.run->player.hp=0;g.retryExpedition();
 check(g.run&&g.run->floor==0&&g.run->player.hp==6&&g.run->expedition.seed==42,"retry restores fresh accepted opening floor");
 g.run->jumpDebug(g.run->finalRoom());check(g.run->boss()&&g.run->boss()->monstro,"retry does not restore custom boss");
 r.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer: user preset, opening/later boss, death/exit/descent, 120 rendered/undrawn steps, staged resize, save and retry\n";
 return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
