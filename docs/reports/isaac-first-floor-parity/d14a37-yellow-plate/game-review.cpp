#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/SourceSacrificeRoom.hpp"
#include "rlgl.h"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
using Phase=YellowPlateState::Phase;
const auto Report=std::filesystem::path("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate");
void check(bool yes,const std::string &why){if(!yes)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void frame(Game &g,Renderer &r,const char *shot){g.update(0,[&](const auto&s,const auto&c,Ray ray){return r.pickScenery(s,c,ray);});check(g.error.empty(),g.error);BeginDrawing();r.draw(g);rlDrawRenderBatchActive();auto im=LoadImageFromScreen();ExportImage(im,(Report/shot).string().c_str());UnloadImage(im);EndDrawing();}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Yellow plate integration");SetTargetFPS(0);
 auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a36-sacrifice-rocks-tnt/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.reviewSacrifice=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);auto &s=*g.run;check(s.room==s.arena.sacrificeRoom&&s.player.hp==6&&!s.godMode&&!s.debugScenario,"normal-health ordinary sacrifice review");check(s.arena.rooms[size_t(s.room)].yellowPlate.phase==Phase::Idle,"naturally supported plate");check(g.balancePreset.json()==preset.json(),"all78 accepted settings unchanged");};
 if(argc==3&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"new save required");Game g(argv[2]);fresh(g);check(g.run->stats.duration==0,"no gameplay ticks before handoff");g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"pristine paused handoff");CloseWindow();std::cout<<"PASS pristine normal-health saved review\n";return 0;}
 if(argc==3&&std::string(argv[1])=="--resume"){Game g(argv[2]);check(g.run&&g.paused&&g.hasPendingMapChanges(),"fresh-process paused resume retains pending map edit");auto &s=*g.run;auto &p=s.arena.rooms[size_t(s.arena.sacrificeRoom)].yellowPlate;check(p.phase==Phase::Spent&&p.delivered==p.outcome.count,"spent plate survives fresh process");Renderer r;g.updateCamera(10);frame(g,r,"resumed.png");g.close();r.unload();CloseWindow();std::cout<<"PASS fresh-process plate state, staged map and accepted settings\n";return 0;}
 auto root=std::filesystem::path("/tmp/deathward-yellow-plate")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(root/"campaign.save");fresh(g);Renderer r;g.updateCamera(10);frame(g,r,"initial.png");g.balanceFile=(Report/"baseline-export.json").string();g.exportBalancePreset();
 auto &s=*g.run;const int room=s.room;auto &site=s.arena.rooms[size_t(room)];const auto center=site.center;const auto at=secretCell(site,0,0);auto &p=site.yellowPlate;
 std::cout<<"NATURAL seed2 room"<<room+1<<" seed"<<p.seed<<" outcome"<<p.outcome.entries[0].type<<'.'<<p.outcome.entries[0].variant<<" count"<<p.outcome.count<<'\n';
 // Reach the corner by opening its pot obstruction with real inventory dynamite.
 for(int attempt=0;attempt<3&&s.arena.path(center,at,.48f).empty();++attempt){
  std::optional<Vector3> near;float best=1000;
  for(float x=-4;x<=4;x+=.25f)for(float z=-4;z<=4;z+=.25f){auto q=add(at,{x,0,z});if(s.arena.roomAt(q)!=room||s.arena.blocked(q,.5f)||s.arena.path(center,q,.48f).empty())continue;float d=planarDistance(q,at);if(d<best){best=d;near=q;}}
  check(near.has_value()&&best<4,"reachable bombing approach");s.player.position=*near;check(s.placeDynamite(),"real inventory charge");s.player.position=add(center,{0,0,3});for(int i=0;i<160;++i)s.step({});check(!s.dead,"normal-health bombing");
 }
 check(!s.arena.path(s.player.position,at,.48f).empty(),"plate physically reachable");frame(g,r,"access-open.png");
 Input move;move.moveTarget=at;s.step(move);for(int i=0;i<3000&&p.phase==Phase::Idle;++i)s.step({});check(p.phase==Phase::Pressing,"walk starts plate press");g.close();auto mid=state(g);Game restored(root/"campaign.save");check(restored.run&&restored.paused&&state(restored)==mid,"midpress exact live save");
 for(int i=0;i<20;++i)s.step({});check(p.delivered==p.outcome.count,"complete natural event delivered");check(s.coinDonationMachines.size()>=1&&s.arena.blocked(s.coinDonationMachines.back().position,.48f),"new donation machine has physical collision");frame(g,r,"triggered.png");
 if(p.outcome.combat){check(!s.roomClear,"plate combat sealed");for(auto &e:s.enemies)if(e.alive)e.hp=0;for(auto &e:s.enemies)e.alive=false;for(int i=0;i<10;++i)s.step({});check(s.roomClear&&p.phase==Phase::Spent,"wave completion restores access");}
 s.player.position=s.arena.rooms[0].center;s.enterRoom(0);s.player.position=at;s.enterRoom(room);for(int i=0;i<10;++i)s.step({});check(p.phase==Phase::Spent&&p.delivered==p.outcome.count,"no revisit reroll");
 g.setRoomSize(1.01f);g.close();std::filesystem::copy_file(root/"campaign.save",root/"spent.save");std::ofstream(Report/"review-save-path.txt")<<(root/"spent.save").string()<<'\n';
 g.perform(Action::OpenBalance);g.perform(Action::BalanceRewardsTab);g.perform(Action::BalanceRoomHeartsTab);g.perform(Action::BalanceSacrificeTab);frame(g,r,"tuning.png");g.setRoomSize(1.f);g.perform(Action::ToggleSacrificeRooms);check(g.hasPendingMapChanges()&&g.run->sourceSacrificeRooms,"toggle staged");g.balanceFile=(Report/"staged-off.json").string();g.exportBalancePreset();g.rememberBalancePreset();g.loadBalancePreset(g.balanceFile);check(g.hasPendingMapChanges()&&g.run->sourceSacrificeRooms,"export/load map boundary");auto hp=g.run->player.hp;g.applyMapChanges();check(g.run->arena.sacrificeRoom<0&&g.run->player.hp==hp,"Apply removes site preserving health");g.perform(Action::ToggleSacrificeRooms);g.applyMapChanges();check(g.run->arena.sacrificeRoom>=0&&g.run->player.hp==hp,"Apply restores site");check(g.run->arena.rooms[size_t(g.run->arena.sacrificeRoom)].yellowPlate.phase==Phase::Idle,"Apply resets fresh plate");
 g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run&&g.run->room==g.run->arena.sacrificeRoom&&g.run->player.hp==6&&g.run->arena.rooms[size_t(g.run->room)].yellowPlate.phase==Phase::Idle,"retry restores direct normal-health fresh plate");
 r.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer,78 unchanged settings,real inventory bombing/walking,midpress save,revisit,export/load/remember,Apply/retry\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
