#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-13/integration";
void check(bool value,const std::string &why){if(!value)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void capture(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture "+name);UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name){g.updateCamera(10);auto before=state(g);const bool paused=g.paused;g.paused=false;BeginDrawing();r.draw(g);if(!name.empty())capture(name);EndDrawing();g.paused=paused;check(before==state(g),"draw preserves full expedition state");}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1440,900,"Batch13 endpoint support review");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.visualSettings=loadVisualSettings(std::filesystem::path(std::getenv("HOME"))/".local/share/deathward/visual.cfg");g.nextBalancePreset=preset;g.launch(true);g.paused=true;check(g.run&&g.error.empty(),g.error);check(g.balancePreset.json()==preset.json(),"all78 preset fields");check(g.visualSettings.vegetation==250,"250 percent default");check(g.run->room==0&&g.run->player.hp==6&&g.run->dynamite==3&&!g.run->godMode&&!g.run->debugScenario,"normal entrance and health");
  const auto start=g.run->player.position;bool moved=false;for(auto delta:{Vector3{3,0,0},Vector3{-3,0,0},Vector3{0,0,3},Vector3{0,0,-3}}){const auto target=add(start,delta);if(!g.run->arena.clear(start,target,.48f)||g.run->arena.roomAt(target)!=0)continue;Input walk;walk.moveTarget=target;g.run->step(walk);for(int i=0;i<600&&planarDistance(g.run->player.position,target)>.1f;++i)g.run->step({});moved=planarDistance(g.run->player.position,start)>2.5f;break;}check(moved&&g.run->player.hp==6&&g.run->room==0,"walk aside in ordinary entrance to expose support");};
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"fresh save required");Game g(argv[2]);fresh(g);g.close();Game loaded(argv[2]);check(loaded.run&&loaded.paused&&state(loaded)==state(g),"exact paused resume");CloseWindow();std::cout<<"PASS fresh paused normal entrance;250 vegetation and full165 preset\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused,"paused resume exists");std::ifstream f(std::string(argv[2])+".expected");std::string expected((std::istreambuf_iterator<char>(f)),{});check(state(g)==expected,"exact fresh-process state");Renderer r;frame(g,r,"resume.png");r.unload();CloseWindow();std::cout<<"PASS exact fresh-process state and rendered resume\n";return 0;
 }
 auto dir=std::filesystem::path("/tmp/deathward-lantern-post-integration")/("save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);Renderer r;StaticPropModel post;check(post.prepare("props/scene-models/lantern-post.glb"),"owned post loads");auto b=post.bounds();check(b.min.y>=-.001f&&std::abs(b.max.y-2.4f)<.001f&&b.min.x>=-.151f&&b.max.x<=.151f&&b.min.z>=-.151f&&b.max.z<=.151f,"grounded existing .30 by2.4 envelope");
 const auto lanterns=[&]{WesternScene scene;scene.setVegetationDensity(250);scene.prepare(g.run->arena);check(scene.loaded(),"existing western assets loaded");int count=0;for(const auto &p:scene.placements())if(p.asset==WesternAsset::Lantern){++count;const auto center=mul(add(p.bounds.min,p.bounds.max),.5f);check(planarDistance(center,g.run->arena.entrance)<.001f||planarDistance(center,g.run->arena.exit)<.001f,"lantern belongs to an existing endpoint");check(std::abs(p.bounds.min.y-1.96f)<.001f&&std::abs(p.bounds.max.y-2.61f)<.001f,"existing lantern height");}check(count==2,"exactly two canyon endpoint lanterns; no corridor lanterns");for(auto at:{g.run->arena.entrance,g.run->arena.exit}){const auto hit=scene.pick({{at.x,10,at.z},{0,-1,0}},at);check(hit.hit&&std::abs(hit.point.y-g.run->arena.canyon->height(at.x,at.z))<.01f,"endpoint aim ray still reaches original ground");}scene.unload();};lanterns();
 frame(g,r,"entrance.png");check(r.missionShadowsReady(),"main game lighting/shadows ready");const auto original=*g.run;auto plain=original;
 for(int i=0;i<120;++i){Input input;input.movement={i<60?1.f:-1.f,0,0};g.run->step(input);plain.step(input);if(i%30==0)frame(g,r,"");}
 check(state(g)==encodeExpedition(plain,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"120 actual movement steps, rendered/undrawn exact state");
 *g.run=original;
 for(auto [name,at]:{std::pair{"entrance-close.png",g.run->arena.entrance},std::pair{"exit-close.png",g.run->arena.exit}}){
  const auto before=state(g);auto view=*g.run;view.player.position=add(at,{3,0,0});view.room=view.arena.roomAt(at);auto camera=g.camera;camera.target={at.x,1.1f,at.z};camera.position=add(camera.target,{6,6,6});camera.fovy=6;camera.projection=CAMERA_ORTHOGRAPHIC;BeginDrawing();r.drawWorld(view,camera,false);capture(name);EndDrawing();check(before==state(g),"endpoint close-up preserves state");
 }
 for(float size:{.75f,1.5f}){g.setRoomSize(size);check(g.hasPendingMapChanges(),"size stages");g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges(),"Apply succeeds");lanterns();frame(g,r,size<1?"small.png":"large.png");check(g.visualSettings.vegetation==250,"Apply retains250 density");}
 g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6,"normal retry health");frame(g,r,"retry.png");g.paused=true;g.close();std::ofstream((dir/"campaign.save.expected").string())<<state(g);std::ofstream(Report/"review-save-path.txt")<<(dir/"campaign.save").string()<<'\n';Game loaded(dir/"campaign.save");check(loaded.run&&state(loaded)==state(g),"same-build exact resume");
 post.unload();r.unload();CloseWindow();std::cout<<"PASS endpoint model bounds/lighting;120 rendered/undrawn movement steps;staged Apply75/150;retry;save;normal health;165 preset;250 vegetation\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
