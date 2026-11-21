#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "rlgl.h"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/isaac-first-floor-parity/d18-live-resume");
void check(bool ok,const std::string &why){if(!ok)throw std::runtime_error(why);}
std::string bytes(const std::filesystem::path &p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
std::string state(const Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void frame(Game &g,Renderer &r,const char *shot=nullptr){g.update(0,[&](const auto &s,const auto &c,Ray ray){return r.pickScenery(s,c,ray);});check(g.error.empty(),g.error);BeginDrawing();r.draw(g);rlDrawRenderBatchActive();if(shot){auto image=LoadImageFromScreen();ExportImage(image,(Report/shot).string().c_str());UnloadImage(image);}EndDrawing();}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Live expedition save review");SetTargetFPS(0);
 if(argc==3&&std::string(argv[1])=="--resume-process"){
   Game g(argv[2]);check(g.run&&g.paused&&g.activeHub==HubKind::Redstone&&g.campaign.data().history.empty(),"fresh process resumes paused without resolving expedition");
   const auto expected=bytes(std::string(argv[2])+".expected");check(state(g)==expected,"fresh process exact state");g.launch(true);check(state(g)==expected,"--expedition launch guard preserves existing run");
   Renderer r;frame(g,r,"resumed.png");g.perform(Action::Resume);check(!g.paused,"Resume button unpauses");
   g.setPlayerSpeed(1.2f);g.setRoomSize(1.03f);g.close();Game twice(argv[2]);check(twice.run&&twice.balancePreset.playerSpeed==1.2f&&twice.hasPendingMapChanges()&&twice.balanceDraft.roomSizeScale==1.03f,"second save includes live and staged edits");
   twice.paused=false;twice.applyMapChanges();check(twice.run->roomSizeScale==1.03f&&twice.run->player.hp==4,"Apply after resume preserves injury and regenerates");
   twice.run->dead=true;twice.run->player.hp=0;twice.retryExpedition();check(twice.run&&!twice.run->dead&&twice.run->player.hp==6&&twice.balancePreset.playerSpeed==1.2f,"retry setup survives resume");
   twice.finish(EndReason::Retreat);Game ended(argv[2]);check(!ended.run&&!ended.campaign.data().pending&&ended.campaign.data().liveExpedition.empty(),"explicit retreat ends resumable state");
   r.unload();CloseWindow();std::cout<<"PASS fresh process exact restore, launch guard, Renderer, Resume, edits, Apply, retry, retreat\n";return 0;
 }
 const auto root=std::filesystem::path("/tmp/deathward-resume")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));const auto save=root/"campaign.save";
 Game game(save,HubKind::Redstone);game.seedText="2";game.nextBalancePreset=BalancePreset::load("docs/reports/isaac-first-floor-parity/complete-floor-walkthrough/user-preset.json",defaultMechanics()->fingerprint());game.launch(true);check(game.run&&game.error.empty(),game.error);Renderer renderer;frame(game,renderer);
 game.setRoomSize(1.01f);check(game.hasPendingMapChanges()&&game.run->roomSizeScale==1,"staged map edit");
 auto &s=*game.run;s.player.hp=4;s.keys=4;s.moneyCollected=20;
 // Explicit integration fixture: populate several persistent subsystems, then
 // use their real collection/transaction/demolition APIs. Not a parity playtest.
 s.enterRoom(s.arena.shopRoom);s.player.position=s.arena.rooms[size_t(s.room)].entry;s.step({});
 if(s.shopKeyOffered()){s.player.position=s.shopKeyPosition();for(int i=0;i<45;++i)s.step({});check(s.shopKeySold,"real key purchase");}
 if(!s.shopKeySold&&s.shopHeartOffered()){s.player.position=s.shopHeartPosition();for(int i=0;i<45;++i)s.step({});check(s.shopHeartSold,"real heart purchase");}
 check(s.moneySpent>0,"purchased available stock");
 s.player.position=s.arena.rooms[0].entry;s.enterRoom(0);s.spawnHeartPickup(HeartKind::Red,add(s.player.position,{3,0,0}),1);
 s.grant(ItemKey{"isaac",ItemKind::Collectible,55});s.player.hp=4;
 for(auto &prop:s.arena.breakables)if(!prop.destroyed){prop.destroyed=true;prop.paid=true;break;}s.arena.rebuildWalls();
 int target=-1;for(int i=1;i<s.arena.roomCount();++i)if(s.arena.rooms[size_t(i)].sourceCombatTemplate==47)target=i;
 check(target>=0,"recorded enemy room exists");s.player.position=s.arena.rooms[size_t(target)].entry;s.enterRoom(target);s.player.hp=4;
 Input in;in.fire=true;in.aimDirection=Vector3{1,0,0};in.aim=add(s.player.position,{10,0,0});for(int i=0;i<12;++i)s.step(in);
 check(!s.projectiles.empty()&&!s.enemies.empty(),"save during live combat with bullets");game.updateCamera(10);frame(game,renderer,"before.png");
 const auto start=std::chrono::steady_clock::now();game.close();const auto duration=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
 check(game.campaign.data().pending&&game.campaign.data().history.empty(),"close does not retreat");
 {std::ofstream out(save.string()+".expected",std::ios::binary);out<<state(game);}
 {std::ofstream out(Report/"fresh-process-save.txt");out<<save.string();}
 const auto preserved=bytes(save);Game again(save);check(state(again)==state(game)&&bytes(save)==preserved,"constructor exact restore without rewriting campaign");
 check((again.run->shopKeySold||again.run->shopHeartSold)&&again.run->player.hp==4&&again.run->items==s.items&&again.hasPendingMapChanges(),"purchase/injury/build/pending map survive");
 // Same inputs on the original and loaded actors must produce identical futures.
 again.paused=false;for(int i=0;i<120;++i){s.step(in);again.run->step(in);check(state(again)==state(game),"continued real-Game actors diverged");}
 // Failed close cannot set quit or overwrite the last valid campaign.
 again.quit=false;auto temp=save;temp+=".tmp";std::filesystem::create_directory(temp);bool failed=false;try{again.close();}catch(...){failed=true;}
 check(failed&&!again.quit&&bytes(save)==preserved,"failed close keeps application and last save intact");std::filesystem::remove(temp);
 // Restore the authoritative earlier checkpoint for the separate-process check.
 renderer.unload();CloseWindow();std::cout<<"PASS Game live combat close/reopen, purchase/injury/build/staged map, identical continuation, failed close; bytes="<<preserved.size()<<" close_ms="<<duration<<"\nSAVE "<<save<<'\n';
}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
