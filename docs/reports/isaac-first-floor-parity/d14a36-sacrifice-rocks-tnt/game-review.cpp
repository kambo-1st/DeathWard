#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/SourceSacrificeRoom.hpp"
#include "rlgl.h"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/isaac-first-floor-parity/d14a36-sacrifice-rocks-tnt");
void check(bool yes,const std::string &why){if(!yes)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void frame(Game &g,Renderer &r,const char *shot){g.update(0,[&](const auto&s,const auto&c,Ray ray){return r.pickScenery(s,c,ray);});check(g.error.empty(),g.error);BeginDrawing();r.draw(g);rlDrawRenderBatchActive();auto im=LoadImageFromScreen();ExportImage(im,(Report/shot).string().c_str());UnloadImage(im);EndDrawing();}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Sacrifice rock/TNT integration");SetTargetFPS(0);
 auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a35-whole-fly-rooms/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.reviewSacrifice=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);auto &s=*g.run;check(s.room==s.arena.sacrificeRoom&&s.player.hp==6&&!s.godMode&&!s.debugScenario,"normal-health ordinary sacrifice review");check(std::count_if(s.arena.breakables.begin(),s.arena.breakables.end(),[&](auto&p){return p.room==s.room;})==6,"all six solid source props admitted");check(g.balancePreset.json()==preset.json(),"all78 accepted settings unchanged");};
 if(argc==3&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"new save required");Game g(argv[2]);fresh(g);check(g.run->stats.duration==0,"no gameplay ticks before handoff");g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"pristine paused handoff");CloseWindow();std::cout<<"PASS pristine seed2 normal-health saved review\n";return 0;}
 if(argc==3&&std::string(argv[1])=="--resume"){Game g(argv[2]);check(g.run&&g.paused&&g.hasPendingMapChanges(),"fresh-process paused resume retains pending map edit");auto &s=*g.run;check(std::any_of(s.arena.breakables.begin(),s.arena.breakables.end(),[](auto&p){return p.kind==BreakableKind::SourceTnt&&p.destroyed;}),"TNT destruction survives fresh process");Renderer r;g.updateCamera(10);frame(g,r,"resumed.png");g.close();r.unload();CloseWindow();std::cout<<"PASS fresh-process TNT destruction, staged map and accepted settings\n";return 0;}
 auto root=std::filesystem::path("/tmp/deathward-sacrifice-destructibles")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(root/"campaign.save");fresh(g);Renderer r;g.updateCamera(10);frame(g,r,"initial.png");g.balanceFile=(Report/"baseline-export.json").string();g.exportBalancePreset();
 auto &s=*g.run;const int room=s.room;const auto center=s.arena.rooms[size_t(room)].center;
 auto tnt=std::find_if(s.arena.breakables.begin(),s.arena.breakables.end(),[&](auto&p){return p.room==room&&p.kind==BreakableKind::SourceTnt;});check(tnt!=s.arena.breakables.end(),"source TNT present");
 for(int attempt=0;attempt<3&&!tnt->destroyed;++attempt){
  std::optional<Vector3> at;float best=1000;
  for(float x=-3;x<=3;x+=.2f)for(float z=-3;z<=3;z+=.2f){auto p=add(tnt->rewardPosition,{x,0,z});if(s.arena.roomAt(p)!=room||s.arena.blocked(p,.5f)||s.arena.path(center,p,.48f).empty())continue;float d=planarDistance(p,tnt->rewardPosition);if(d<best){best=d;at=p;}}
  check(at.has_value()&&best<3,"reachable bombing approach to TNT cluster");s.player.position=*at;check(s.placeDynamite(),"actual inventory dynamite");s.player.position=add(center,{0,0,3});for(int i=0;i<160;++i)s.step({});check(!s.dead,"main-game demolition preserves normal-health player");
 }
 check(tnt->destroyed,"actual dynamite opens pots and detonates TNT");frame(g,r,"demolished.png");auto before=state(g);g.close();Game restored(root/"campaign.save");check(restored.run&&restored.paused&&state(restored)==before,"all props/outcomes serialize exactly");
 g.perform(Action::OpenBalance);g.perform(Action::BalanceRewardsTab);g.perform(Action::BalanceRoomHeartsTab);g.perform(Action::BalanceSacrificeTab);frame(g,r,"tuning.png");g.perform(Action::ToggleSacrificeRooms);check(g.hasPendingMapChanges()&&g.run->sourceSacrificeRooms,"allocation toggle remains staged");g.balanceFile=(Report/"staged-off.json").string();g.exportBalancePreset();g.rememberBalancePreset();g.loadBalancePreset(g.balanceFile);check(g.hasPendingMapChanges()&&g.run->sourceSacrificeRooms,"export/load retains map boundary");auto hp=g.run->player.hp;g.applyMapChanges();check(g.run->arena.sacrificeRoom<0&&g.run->player.hp==hp,"Apply removes site without healing");g.perform(Action::ToggleSacrificeRooms);g.applyMapChanges();check(g.run->arena.sacrificeRoom>=0&&g.run->player.hp==hp,"Apply restores fresh arrangement");
 g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run&&g.run->room==g.run->arena.sacrificeRoom&&g.run->player.hp==6,"retry restores direct normal-health review");
 // Fresh-process checkpoint uses a deliberate blast fixture after real bombing
 // was separately exercised above; no state is injected into the human handoff.
 auto &retry=*g.run;auto target=std::find_if(retry.arena.breakables.begin(),retry.arena.breakables.end(),[](auto&p){return p.kind==BreakableKind::SourceTnt;});Event blast;blast.type=EventType::Explosion;blast.position=target->rewardPosition;blast.radius=.2f;blast.damage=320;blast.demolition=Demolition::SpentDynamite;check(retry.queueRoot(blast),"test blast");for(int i=0;i<12;++i)retry.step({});g.setRoomSize(1.01f);g.close();std::ofstream(Report/"review-save-path.txt")<<(root/"campaign.save").string()<<'\n';
 r.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer,6 source props,78 unchanged settings,real inventory bombing,save,staged export/load/remember,Apply and retry\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
