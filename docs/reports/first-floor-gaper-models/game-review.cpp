#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <iostream>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/first-floor-gaper-models");
void check(bool yes,const std::string &why){if(!yes)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void screenshot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();ExportImage(im,(Report/name).string().c_str());UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name){
 g.update(0,[&](const auto&s,const auto&c,Ray ray){return r.pickScenery(s,c,ray);});
 check(g.error.empty(),g.error);const auto before=state(g);
 BeginDrawing();r.draw(g);screenshot(name);EndDrawing();
 check(state(g)==before,"all serialized gameplay/preset state unchanged by rendering");
}
bool same(Box a,Box b){return distance(a.min,b.min)<1e-6f&&distance(a.max,b.max)<1e-6f;}
int changed(const Image &a,const Image &b){int n=0;for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x){auto p=GetImageColor(a,x,y),q=GetImageColor(b,x,y);n+=std::abs(p.r-q.r)+std::abs(p.g-q.g)+std::abs(p.b-q.b)>5;}return n;}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Western Gaper model integration");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g,int source){g.seedText="2";g.reviewSourceRoomTemplate=source;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);check(g.run->player.hp==6&&!g.run->godMode&&!g.run->debugScenario,"ordinary health and generation");check(g.balancePreset.json()==preset.json(),"all78 accepted settings retained");check(g.run->arena.rooms[size_t(g.run->room)].sourceCombatTemplate==source,"naturally selected complete source room");};
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"new save required");Game g(argv[2]);fresh(g,51);check(g.run->stats.duration==0,"pristine handoff");g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"pristine paused normal-health handoff");CloseWindow();std::cout<<"PASS pristine saved review\n";return 0;
 }
 const auto root=std::filesystem::path("/tmp/deathward-gaper-models")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Renderer renderer;EnemyModels models;std::array<Enemy,2> actors;
 for(int source:{47,51}){
  Game g(root/std::to_string(source)/"campaign.save");fresh(g,source);g.updateCamera(10);frame(g,renderer,"room-"+std::to_string(source)+".png");
  check(renderer.missionShadowsReady()&&g.run->enemies.size()==2,"real scene shadows and complete pair");
  for(const auto &e:g.run->enemies){check(e.monster==monsterId(10,source==47?1:0)&&models.prepare(e),"each natural Gaper uses selected Western mesh");check(std::string(EnemyModels::selection(e)->asset)==(source==47?"thug":"thug_02"),"selected original thug / candidate A mapping");check(e.hp==32&&e.radius==.6f,"unchanged source health and physical body");}
  actors[source==47?0:1]=g.run->enemies.front();
  for(int n=0;n<90;++n){g.run->step({});}
  frame(g,renderer,"moving-"+std::to_string(source)+".png");
  for(const auto&e:g.run->enemies)if(e.gaper)std::cout<<"LIVE "<<e.monster.variant<<" walk="<<e.gaper->walkPhase<<" head="<<e.gaper->headFrame<<" open="<<e.gaper->eyeOpenness<<'\n';
  g.close();Game restored(root/std::to_string(source)/"campaign.save");check(restored.run&&restored.paused&&state(restored)==state(g),"same-build resume exact");
  g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&g.balancePreset.json()==preset.json()&&g.run->arena.rooms[size_t(g.run->room)].sourceCombatTemplate==source,"retry retains direct review and preset");
 }
 for(size_t i=0;i<actors.size();++i){auto &e=actors[i];e.position={0,.85f,0};e.facing={0,0,1};e.age=.2f;e.velocity={};
  auto idle=*models.bounds(e);e.velocity={0,0,3};e.gaper->walkPhase=.25f;auto walk=*models.bounds(e);check(!same(idle,walk),"locomotion follows actual Gaper walk cycle");
  check(walk.min.y>-.1f&&walk.min.y<.15f&&walk.max.y<2.3f,"ground contact and player-relative scale");
  std::cout<<"BOUNDS "<<e.monster.variant<<" y="<<walk.min.y<<','<<walk.max.y<<" span="<<walk.max.x-walk.min.x<<','<<walk.max.z-walk.min.z<<'\n';
  auto frozen=e;frozen.statuses.emplace();frozen.statuses->freeze=30;frozen.statuses->frozenPoseTime=e.animationTime();frozen.statuses->frozenSpeed=e.animationSpeed();auto held=*models.bounds(frozen);frozen.age+=10;check(same(held,*models.bounds(frozen)),"Freeze holds animated mesh exactly");
  auto shrink=e;shrink.statuses.emplace();shrink.statuses->visualScale=.5f;auto small=*models.bounds(shrink);check(std::abs((small.max.y-small.min.y)/(walk.max.y-walk.min.y)-.5f)<1e-5f&&e.radius==.6f,"visual shrink leaves hitbox untouched");
  auto hidden=e;hidden.state=EnemyState::Buried;check(!models.bounds(hidden),"hidden mesh omitted");hidden.state=EnemyState::Ready;hidden.alive=false;check(!models.bounds(hidden),"dead mesh omitted");
 }
 // A readable activation pose sampled directly from existing Head progress.
 auto dormant=actors[1];dormant.velocity={};dormant.gaper->eyeOpenness=0;auto awake=dormant;awake.gaper->eyeOpenness=1;
 check(!same(*models.bounds(dormant),*models.bounds(awake)),"activation changes only rendered posture");
 std::array<Enemy,4> gallery{actors[0],dormant,dormant,awake};gallery[2].gaper->eyeOpenness=.5f;
 for(size_t i=0;i<gallery.size();++i){gallery[i].position.x=float(i)*2.4f-3.6f;gallery[i].facing=unit(Vector3{.4f,0,1});}
 Camera3D camera{{6,6,13},{0,1,0},{0,1,0},38,CAMERA_PERSPECTIVE};MissionLighting lighting;
 lighting.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,12,WHITE);EndShaderMode();},[&](Shader m,Shader){for(const auto&e:gallery)models.draw(e,m);});
 BeginDrawing();ClearBackground({43,36,43,255});BeginMode3D(camera);lighting.beginPrimitives();DrawPlane({}, {18,12},{190,135,83,255});lighting.endPrimitives();
 for(const auto&e:gallery){models.draw(e,lighting.actorShader(),lighting.texture());DrawCircle3D({e.position.x,.02f,e.position.z},e.radius,{1,0,0},90,RED);}
 EndMode3D();DrawText("WESTERN PACK - unchanged collision circles / existing activation progress",20,20,22,WHITE);
 const char *labels[]{"Gaper", "Frowning 0%", "Frowning 50%", "Frowning 100%"};for(size_t i=0;i<gallery.size();++i){auto p=GetWorldToScreen(add(gallery[i].position,{-.5f,-.4f,1}),camera);DrawText(labels[i],int(p.x),int(p.y),18,WHITE);}screenshot("models-and-activation.png");EndDrawing();
 auto render=[&](const Enemy&e){BeginDrawing();ClearBackground(BLACK);BeginMode3D(camera);models.draw(e);EndMode3D();rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
 auto base=render(awake);auto flash=awake;flash.flash=1;auto bright=render(flash);auto restored=render(awake);check(changed(base,bright)>50&&changed(base,restored)==0,"damage flash visible without material leakage");UnloadImage(base);UnloadImage(bright);UnloadImage(restored);
 // Sample every preserved source clip plus skinning/facing at multiple actor phases.
 for(const char *name:{"thug","thug_02"}){SkinnedModel asset;check(asset.load(std::filesystem::path("assets/enemies/western")/(std::string(name)+".glb")),"self-contained asset");check(asset.clipNames().size()==2,"only intended clips exported");for(const char *clip:{"Idle","Walk"})for(int n=0;n<20;++n){asset.poseSequence(n*asset.clipDuration(clip)/20,{clip});const auto b=asset.bounds({}, {0,0,1},1);check(std::isfinite(b.min.x)&&b.min.y>-.15f&&b.max.y<2.5f&&b.max.x-b.min.x<2,"finite bounded retargeted animation");}asset.unload();}
 lighting.unload();models.unload();renderer.unload();CloseWindow();
 std::cout<<"PASS two recorded source pairs, unchanged state/preset/body, actor-driven walk/activation, freeze/shrink/visibility, texture/flash,80 clip samples,save/resume/retry\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
