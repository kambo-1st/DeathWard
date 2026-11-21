#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <iostream>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/first-floor-asset-models");
void check(bool yes,const std::string &why){if(!yes)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void screenshot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();ExportImage(im,(Report/name).string().c_str());UnloadImage(im);}
void frame(Game &g,Renderer &r,const char *name){
 g.update(0,[&](const auto&s,const auto&c,Ray ray){return r.pickScenery(s,c,ray);});
 check(g.error.empty(),g.error);const auto before=state(g);
 BeginDrawing();r.draw(g);screenshot(name);EndDrawing();
 check(state(g)==before,"rendering must not change any serialized gameplay/configuration state");
}
int pixelsDifferent(const Image &a,const Image &b){int n=0;for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x){auto p=GetImageColor(a,x,y),q=GetImageColor(b,x,y);n+=std::abs(p.r-q.r)+std::abs(p.g-q.g)+std::abs(p.b-q.b)>5;}return n;}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Owned enemy model integration");SetTargetFPS(0);
 auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="207";g.reviewSourceRoomTemplate=414;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);check(g.run->player.hp==6&&!g.run->godMode&&!g.run->debugScenario,"ordinary health and encounter");check(g.balancePreset.json()==preset.json(),"all accepted settings retained");};
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"new save required");Game g(argv[2]);fresh(g);check(g.run->stats.duration==0,"pristine handoff");g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"pristine paused main-game resume");CloseWindow();std::cout<<"PASS pristine saved review\n";return 0;
 }
 const auto root=std::filesystem::path("/tmp/deathward-enemy-model-review")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Game g(root/"campaign.save");fresh(g);Renderer renderer;g.updateCamera(10);frame(g,renderer,"natural-mixed-room.png");
 check(renderer.missionShadowsReady(),"actual scene shadow shader");
 EnemyModels models;int mapped=0;for(const auto &e:g.run->enemies)if(models.ready(e)||models.prepare(e))++mapped;
 check(mapped==20,"all eight Pooters and twelve Attack Flies use assets");
 // Presentation fixture: spawn genuine actors, leaving the natural save untouched.
 std::array<Enemy,4> actors;const std::array<int,4> types{85,18,14,249};
 auto fixture=*g.run;fixture.enemies.clear();
 for(size_t i=0;i<actors.size();++i){const auto id=fixture.spawnMonster(monsterId(types[i]),{0,.85f,0});check(id!=0,"real actor factory");actors[i]=*fixture.findEnemy(id);actors[i].position={float(i)*3.2f-4.8f,.85f,0};actors[i].facing={0,0,1};actors[i].age=.4f;actors[i].velocity={0,0,3};check(models.prepare(actors[i]),"owned model loads");}
 Enemy unknown=actors[0];unknown.monster=monsterId(10,1);check(!models.prepare(unknown),"unmapped actor retains procedural fallback");
 for(auto &e:actors){
  const auto base=models.bounds(e);check(base.has_value(),"visible animated bounds");
  const float width=base->max.x-base->min.x,depth=base->max.z-base->min.z,height=base->max.y-base->min.y;
  std::cout<<"BOUNDS "<<e.monster.type<<" radius="<<e.radius<<" span="<<width<<','<<depth<<" height="<<height<<" y="<<base->min.y<<','<<base->max.y<<'\n';
  check(width>.3f&&width<4&&depth>.3f&&depth<4&&height>.1f&&height<3,"readable bounded scale");
  if(e.monster.type==85)check(base->min.y>-.1f&&base->min.y<.15f,"spider feet rest on floor");
  const auto radius=e.radius;auto frozen=e;frozen.statuses.emplace();frozen.statuses->freeze=3;frozen.statuses->frozenPoseTime=e.animationTime();frozen.statuses->frozenSpeed=e.animationSpeed();
  auto a=models.bounds(frozen);frozen.age+=10;auto b=models.bounds(frozen);check(distance(a->min,b->min)<1e-6f&&distance(a->max,b->max)<1e-6f,"Freeze holds exact pose");
  auto hidden=e;hidden.state=EnemyState::Buried;check(!models.bounds(hidden),"hidden actor has no mesh");hidden.state=EnemyState::Teleporting;check(!models.bounds(hidden),"teleport has no mesh");hidden.state=EnemyState::Ready;hidden.alive=false;check(!models.bounds(hidden),"dead actor has no mesh");
  auto small=e;small.statuses.emplace();small.statuses->visualScale=.5f;auto s=models.bounds(small);check(std::abs((s->max.x-s->min.x)/width-.5f)<1e-4f&&e.radius==radius,"visual shrink leaves physical source untouched");
 }
 Camera3D camera{{8,9,15},{0,.8f,0},{0,1,0},38,CAMERA_PERSPECTIVE};MissionLighting lighting;
 lighting.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},20,.2f,12,WHITE);EndShaderMode();},[&](Shader m,Shader){for(const auto&e:actors)models.draw(e,m);});
 BeginDrawing();ClearBackground({43,36,43,255});BeginMode3D(camera);lighting.beginPrimitives();DrawPlane({}, {20,12},{190,135,83,255});lighting.endPrimitives();
 for(const auto &e:actors){models.draw(e,lighting.actorShader(),lighting.texture());DrawCircle3D({e.position.x,.02f,e.position.z},e.radius,{1,0,0},90,RED);}
 EndMode3D();DrawText("ASSET REVIEW - red circles show unchanged collision radii",20,20,24,WHITE);for(const auto&e:actors){auto p=GetWorldToScreen(add(e.position,{0,-.4f,1.2f}),camera);DrawText(std::to_string(e.monster.type).c_str(),int(p.x),int(p.y),20,WHITE);}screenshot("models-and-collision.png");EndDrawing();
 // Shared mesh instances do not retain another actor's flash/material override.
 auto render=[&](const Enemy &e){BeginDrawing();ClearBackground(BLACK);BeginMode3D(camera);models.draw(e);EndMode3D();rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
 auto base=render(actors[2]);auto flash=actors[2];flash.flash=1;auto bright=render(flash);auto restored=render(actors[2]);check(pixelsDifferent(base,bright)>40,"visible damage flash");check(pixelsDifferent(base,restored)==0,"no shared material leakage");UnloadImage(base);UnloadImage(bright);UnloadImage(restored);
 // The occlusion pass must bind the mesh silhouette shader, not its albedo shader.
 PostProcess post;Camera3D front{{0,1,8},{0,1,0},{0,1,0},40,CAMERA_PERSPECTIVE};auto insect=actors[2];insect.position={0,.85f,0};
 auto covered=[&](bool outline){BeginDrawing();post.begin({40,45,50,255});BeginMode3D(front);DrawCube({0,1,2},4,4,.2f,GRAY);models.draw(insect);EndMode3D();post.end();if(outline)post.outlineOccluded(front,[]{},[&](Shader s){models.draw(insect,s);});rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
 auto plain=covered(false),outlined=covered(true);check(pixelsDifferent(plain,outlined)>50,"occluded animated mesh outline");ExportImage(outlined,(Report/"occluded.png").string().c_str());UnloadImage(plain);UnloadImage(outlined);
 for(int i=0;i<90;++i){g.run->step({});}
 frame(g,renderer,"natural-moving.png");g.close();Game restoredGame(root/"campaign.save");check(restoredGame.run&&restoredGame.paused&&state(restoredGame)==state(g),"same-build live resume retains encounter/configuration");
 post.unload();lighting.unload();models.unload();renderer.unload();CloseWindow();
 std::cout<<"PASS four asset identities, twenty natural enemies, actor-state immutability, pose/freeze/shrink/visibility, flash isolation, mesh occlusion, actual Game/Renderer and live resume\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
