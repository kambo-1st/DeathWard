#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/SourceSacrificeRoom.hpp"
#include "world/SourcePropRooms.hpp"
#include <chrono>
#include <iostream>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/first-floor-secondary-models");
void check(bool yes,const std::string &why){if(!yes)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void screenshot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"image export");UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name){g.updateCamera(10);auto before=state(g);BeginDrawing();r.draw(g);screenshot(name);EndDrawing();check(state(g)==before,"render preserves complete simulation and preset");}
void openPlate(Game &g){
 auto &s=*g.run;auto &site=s.arena.rooms[size_t(s.room)];const auto at=secretCell(site,0,0),center=site.center;auto &p=site.yellowPlate;
 for(int attempt=0;attempt<3&&s.arena.path(center,at,.48f).empty();++attempt){
  std::optional<Vector3> near;float best=1000;
  for(float x=-4;x<=4;x+=.25f)for(float z=-4;z<=4;z+=.25f){auto q=add(at,{x,0,z});if(s.arena.roomAt(q)!=s.room||s.arena.blocked(q,.5f)||s.arena.path(center,q,.48f).empty())continue;float d=planarDistance(q,at);if(d<best){best=d;near=q;}}
  check(near&&best<4,"reachable bombing approach");s.player.position=*near;check(s.placeDynamite(),"real inventory charge");s.player.position=add(center,{0,0,3});for(int i=0;i<160;++i)s.step({});check(!s.dead,"normal-health demolition");
 }
 check(!s.arena.path(s.player.position,at,.48f).empty(),"plate access opened");Input move;move.moveTarget=at;s.step(move);for(int i=0;i<3000&&p.phase==YellowPlateState::Phase::Idle;++i)s.step({});
 check(p.phase==YellowPlateState::Phase::Pressing,"actual walking triggered plate");for(int i=0;i<12;++i)s.step({});
 check(p.phase==YellowPlateState::Phase::Combat&&p.delivered==p.outcome.count,"complete natural ambush");check(s.player.hp==6&&!s.godMode&&!s.debugScenario,"normal-health prepared ambush");
 // Prepared visual review: stand near the room centre so the wave is in view.
 auto view=add(center,{0,0,3});if(s.arena.roomAt(view)==s.room&&!s.arena.blocked(view,.5f)&&std::none_of(s.enemies.begin(),s.enemies.end(),[&](const auto&e){return e.alive&&planarDistance(e.position,view)<e.radius+1.f;}))s.player.position=view;
 std::cout<<"PLATE seed="<<s.expedition.seed<<" room="<<s.room+1<<" type="<<p.outcome.entries[0].type<<" count="<<p.delivered<<" hp="<<s.player.hp<<'\n';
}
void defeatDuke(Game &g){auto &s=*g.run;auto boss=std::find_if(s.enemies.begin(),s.enemies.end(),[](const auto&e){return e.duke&&e.alive;});check(boss!=s.enemies.end(),"natural Duke");auto id=boss->id;auto entry=s.player.position;s.godMode=true;
 for(int tick=0;tick<12000;++tick){auto e=s.findEnemy(id);if(!e||!e->alive)break;Input in;
  for(auto dir:std::array<Vector3,8>{{{0,0,-1},{0,0,1},{1,0,0},{-1,0,0},{.707f,0,.707f},{-.707f,0,.707f},{.707f,0,-.707f},{-.707f,0,-.707f}}}){auto p=add(e->position,mul(dir,e->radius+1.2f));p.y=.85f;if(s.arena.roomAt(p)==s.room&&!s.arena.blocked(p,.48f)&&s.arena.clear(p,e->position,.15f)){s.player.position=p;in.fire=true;in.aim=e->position;break;}}
  s.step(in);
 }
 check(!s.findEnemy(id)||!s.findEnemy(id)->alive,"real shots defeated Duke");s.godMode=false;s.player.position=entry;
 int flies=0;for(const auto&e:s.enemies)if(e.alive&&e.monster==monsterId(13))++flies;
 check(flies>0&&s.player.hp==6,"natural ordinary fly offspring at normal health");std::cout<<"DUKE seed="<<s.expedition.seed<<" room="<<s.room+1<<" ordinaryFlies="<<flies<<" realShots="<<s.stats.shots<<'\n';
}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Secondary fly models");SetTargetFPS(0);
 auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 auto fresh=[&](Game &g,int seed,bool ring){g.seedText=std::to_string(seed);g.reviewSacrifice=ring;if(!ring)g.reviewSourceRoomTemplate=RecordedDukeRoom;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);check(g.balancePreset.json()==preset.json(),"unchanged accepted preset");};
 const auto root=std::filesystem::path("/tmp/deathward-secondary-models")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 if(argc==2&&std::string(argv[1])=="--find"){for(int seed=1;seed<=200;++seed){Game g(root/(std::to_string(seed)+".save"));g.seedText=std::to_string(seed);g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);if(g.run->arena.sacrificeRoom<0)continue;auto &p=g.run->arena.rooms[size_t(g.run->arena.sacrificeRoom)].yellowPlate;if(p.phase==YellowPlateState::Phase::Idle&&p.outcome.combat&&p.outcome.entries[0].type==222){std::cout<<"RING_SEED "<<seed<<'\n';CloseWindow();return 0;}}throw std::runtime_error("no natural ring wave in search");}
 if(argc==5&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"separate fresh save required");bool ring=std::string(argv[3])=="ring";Game g(argv[2]);fresh(g,std::stoi(argv[4]),ring);if(ring)openPlate(g);else defeatDuke(g);g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(g)==state(restored),"prepared same-build save exact");CloseWindow();std::cout<<"PASS prepared normal-health paused review\n";return 0;}
 check(argc==2,"pass natural Ring Fly seed");Renderer renderer;EnemyModels models;std::vector<Enemy> gallery;
 for(bool ring:{false,true}){
  Game g(root/(ring?"ring.save":"fly.save"));fresh(g,ring?std::stoi(argv[1]):2,ring);if(ring)openPlate(g);else defeatDuke(g);int type=ring?222:13,count=0;
  for(const auto&e:g.run->enemies)if(e.alive&&e.monster==monsterId(type)){check(models.prepare(e)&&models.bounds(e),"natural child uses owned model");if(!count)gallery.push_back(e);++count;}
  check(count>0,"new visual present in actual encounter");frame(g,renderer,ring?"ring-ambush.png":"duke-offspring.png");
  auto untouched=*g.run;for(int i=0;i<120;++i){g.run->step({});untouched.step({});if(i==59)frame(g,renderer,ring?"ring-moving.png":"fly-moving.png");}
  check(encodeExpedition(untouched,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub)==state(g),"drawing preserves120 ticks including RNG and movement");
  g.close();Game resumed(root/(ring?"ring.save":"fly.save"));check(resumed.run&&resumed.paused&&state(resumed)==state(g),"active offspring exact save/resume");
  g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run->player.hp==6&&g.balancePreset.json()==preset.json()&&!g.run->godMode,"normal retry/settings");if(ring)check(g.run->room==g.run->arena.sacrificeRoom&&g.run->arena.rooms[size_t(g.run->room)].yellowPlate.phase==YellowPlateState::Phase::Idle,"retry returns to fresh natural plate");
 }
 // Compare the shared mesh with accepted Attack Fly at the same camera and pose.
 auto attack=gallery[0];attack.monster=monsterId(18);attack.radius=.45f;gallery.insert(gallery.begin()+1,attack);
 Camera3D camera{{5,6,12},{0,1.3f,0},{0,1,0},6,CAMERA_ORTHOGRAPHIC};
 BeginDrawing();ClearBackground({45,40,46,255});BeginMode3D(camera);DrawPlane({}, {20,20},{172,124,84,255});
 for(size_t i=0;i<gallery.size();++i){auto &e=gallery[i];e.position={float(i)*2.8f-2.8f,.85f,0};e.facing={0,0,1};e.age=.3f;models.draw(e);DrawCircle3D({e.position.x,.025f,0},e.radius,{1,0,0},90,{220,190,130,255});}EndMode3D();
 for(size_t i=0;i<gallery.size();++i){auto p=GetWorldToScreen(add(gallery[i].position,{0,1,0}),camera);DrawText(i==0?"ORDINARY FLY":i==1?"ATTACK FLY (accepted)":"RING FLY",int(p.x)-85,int(p.y)-100,20,WHITE);}screenshot("fly-comparison.png");EndDrawing();
 auto bounds=*models.bounds(gallery[0]);models.bounds(gallery[2]);auto again=*models.bounds(gallery[0]);check(distance(bounds.min,again.min)<1e-6f&&distance(bounds.max,again.max)<1e-6f,"shared mesh scale/pose reset");
 models.unload();renderer.unload();CloseWindow();std::cout<<"PASS natural offspring/plate, actual Game/Renderer, unchanged120-tick states, save/retry and shared-mesh comparison\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
