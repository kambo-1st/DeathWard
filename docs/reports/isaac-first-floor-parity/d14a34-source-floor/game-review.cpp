#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "rlgl.h"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/isaac-first-floor-parity/d14a34-source-floor");
void check(bool ok,const std::string &why){if(!ok)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void frame(Game &g,Renderer &r,const char *shot){g.update(0,[&](const auto&s,const auto&c,Ray ray){return r.pickScenery(s,c,ray);});check(g.error.empty(),g.error);BeginDrawing();r.draw(g);rlDrawRenderBatchActive();auto im=LoadImageFromScreen();ExportImage(im,(Report/shot).string().c_str());UnloadImage(im);EndDrawing();}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Complete source room review");SetTargetFPS(0);
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused&&g.run->sourceFloorContents&&!g.balanceDraft.sourceFloorContents&&g.hasPendingMapChanges(),"fresh process resumes applied whole records and pending off");
  const auto before=state(g);g.launch(true);check(state(g)==before,"CLI launch guard preserves live floor");Renderer r;frame(g,r,"resumed.png");g.perform(Action::Resume);g.applyMapChanges();check(!g.run->sourceFloorContents&&g.run->player.hp==4,"Apply resumed draft preserves health");
  g.rememberBalancePreset();g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run&&!g.run->sourceFloorContents&&g.run->player.hp==6&&g.balancePreset.defaultZoomPercent==165,"retry retains disabled policy and preset");g.finish(EndReason::Retreat);Game next(argv[2]);next.seedText="2";next.launch(true);check(next.run&&!next.run->sourceFloorContents,"remembered off survives startup/new expedition");next.close();r.unload();CloseWindow();std::cout<<"PASS fresh process restore, staged Apply, retry, remember and next expedition\n";return 0;
 }
 const auto root=std::filesystem::path("/tmp/deathward-source-floor")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Game g(root/"campaign.save");g.seedText="2";const auto presetPath=std::filesystem::path("docs/reports/isaac-first-floor-parity/complete-floor-walkthrough/user-preset.json");g.nextBalancePreset=BalancePreset::load(presetPath,defaultMechanics()->fingerprint());g.launch(true);check(g.run&&g.error.empty(),g.error);Renderer r;
 check(g.run->sourceFloorContents&&g.balancePreset.sourceFloorContents&&g.balancePreset.defaultZoomPercent==165,"main-game old preset enables complete contents and retains zoom");
 int target=-1;for(int i=1;i<g.run->finalRoom();++i)if(g.run->arena.rooms[i].wholeSourceContents&&g.run->arena.rooms[i].kind==RoomKind::Combat){target=i;break;}
 check(target>=0,"ordinary combat witness");g.run->player.position=g.run->arena.rooms[target].entry;g.run->enterRoom(target);g.updateCamera(10);frame(g,r,"encounter.png");
 g.run->player.hp=4;g.perform(Action::OpenBalance);g.perform(Action::BalanceWorldTab);const auto before=state(g);
 g.perform(Action::ToggleSourceFloorContents);check(g.hasPendingMapChanges()&&g.run->sourceFloorContents&&!g.balanceDraft.sourceFloorContents,"switch only stages generation");frame(g,r,"tuning-staged.png");
 g.balanceFile=(Report/"export-off.json").string();g.exportBalancePreset();check(!BalancePreset::load(g.balanceFile,defaultMechanics()->fingerprint()).sourceFloorContents,"off exported");
 g.applyMapChanges();check(!g.run->sourceFloorContents&&g.run->player.hp==4,"Apply off keeps injury");
 g.loadBalancePreset(presetPath);check(!g.run->sourceFloorContents&&g.balanceDraft.sourceFloorContents&&g.hasPendingMapChanges(),"schema74 load stages generation");g.applyMapChanges();check(g.run->sourceFloorContents&&g.run->player.hp==4,"Apply back to complete records");
 g.balanceFile=(Report/"export-on.json").string();g.exportBalancePreset();g.rememberBalancePreset();
 // Invalid policy data must not partially change either live or staged settings.
 auto bad=g.balanceDraft.json();const auto at=bad.find("\"source_floor_contents\": true");check(at!=std::string::npos,"reference present");bad.replace(at,std::string("\"source_floor_contents\": true").size(),"\"source_floor_contents\": 123");std::ofstream(root/"invalid.json")<<bad;
 const auto stable=state(g);bool rejected=false;try{g.loadBalancePreset(root/"invalid.json");}catch(...){rejected=true;}check(rejected&&state(g)==stable,"invalid preset rejected without partial application");
 g.perform(Action::ToggleSourceFloorContents);check(g.hasPendingMapChanges(),"pending off for resume");g.close();Game restored(root/"campaign.save");check(restored.run&&restored.paused&&state(restored)==state(g),"actual Game saves complete floor plus staged policy");
 std::ofstream(Report/"review-save-path.txt")<<(root/"campaign.save").string()<<'\n';r.unload();CloseWindow();std::cout<<"PASS Game/Renderer: generated encounter, staged toggle, Apply, schema74 migration, schema75 on/off export, transactional reject, same-process save/resume\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
