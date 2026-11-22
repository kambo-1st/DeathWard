#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <iostream>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/first-floor-round-worm-models");
void check(bool yes,const std::string &why){if(!yes)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void screenshot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();ExportImage(im,(Report/name).string().c_str());UnloadImage(im);}
bool same(Box a,Box b){return distance(a.min,b.min)<1e-6f&&distance(a.max,b.max)<1e-6f;}
void frame(Game &g,Renderer &r,const std::string &name){
 check(g.error.empty(),g.error);const auto before=state(g);
 BeginDrawing();r.draw(g);screenshot(name);EndDrawing();check(state(g)==before,"render preserves every serialized gameplay/preset field");
}
int changed(Image a,Image b){int count=0;for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x){auto p=GetImageColor(a,x,y),q=GetImageColor(b,x,y);count+=std::abs(p.r-q.r)+std::abs(p.g-q.g)+std::abs(p.b-q.b)>5;}return count;}
void clipChecks(){
 SkinnedModel mesh;check(mesh.load("assets/animals/meerkat.glb"),"actual meerkat mesh");mesh.poseBlend("IdleStanding",.3f,"IdleStanding",.3f,0);
 MissionLighting light;Shader depth;Camera3D camera{{0,.4f,4},{0,.4f,0},{0,1,0},2.8f,CAMERA_ORTHOGRAPHIC};
 light.prepare(camera,[](Shader,Shader){},[&](Shader m,Shader){depth=m;});check(light.ready(),"actual color and depth shaders");
 for(auto shader:{light.actorShader(),depth}){
  auto capture=[&](std::optional<float> floor){BeginDrawing();ClearBackground(BLACK);BeginMode3D(camera);mesh.draw({0,-.5f,0},{0,0,1},2.4f,shader,light.texture(),0,WHITE,false,floor);EndMode3D();rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
  auto full=capture({}),cut=capture(0),again=capture({});int underFull=0,underCut=0;const int ground=int(GetWorldToScreen({},camera).y)+3;
  for(int y=ground;y<full.height;++y)for(int x=0;x<full.width;++x){auto a=GetImageColor(full,x,y),b=GetImageColor(cut,x,y);underFull+=a.r+a.g+a.b>20;underCut+=b.r+b.g+b.b>20;}
  check(underFull>100&&underCut==0,"buried geometry absent from color/depth below exact world floor");check(changed(full,again)==0,"floor clipping does not leak into later draws");
  UnloadImage(full);UnloadImage(cut);UnloadImage(again);
 }
 // Real occlusion path: its mesh shader must honor the same floor plane.
 PostProcess post;
 auto outline=[&](bool enabled,bool erase){BeginDrawing();post.begin({40,45,50,255});BeginMode3D(camera);DrawCube({0,.3f,1},4,4,.2f,GRAY);EndMode3D();post.end();if(enabled)post.outlineOccluded(camera,[]{},[&](Shader s){mesh.draw({}, {0,0,1},2.4f,s,{},0,WHITE,false,erase?std::optional<float>{10}:std::nullopt);});rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
 auto blank=outline(false,false),visible=outline(true,false),hidden=outline(true,true),restored=outline(true,false);
 check(changed(blank,visible)>100&&changed(blank,hidden)==0&&changed(visible,restored)==0,"outline honors clipping and resets for the next actor");
 for(auto im:{blank,visible,hidden,restored}) { UnloadImage(im); }
 post.unload();light.unload();mesh.unload();std::cout<<"PASS color/depth/silhouette floor clipping and per-draw reset\n";
}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Meerkat Round Worm integration");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 auto fresh=[&](Game &g,int seed){g.seedText=std::to_string(seed);g.reviewSourceRoomTemplate=505;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);check(g.run->enemies.size()==2&&g.run->player.hp==6&&!g.run->godMode&&!g.run->debugScenario,"ordinary two-worm room and normal health");check(g.balancePreset.json()==preset.json(),"all78 accepted preset fields retained");};
 if(argc==4&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"new review save required");Game g(argv[2]);fresh(g,std::stoi(argv[3]));g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(g)==state(restored),"pristine paused normal-health handoff");CloseWindow();std::cout<<"PASS pristine prepared review\n";return 0;}
 const auto root=std::filesystem::path("/tmp/deathward-meerkat-models")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 int seed=0;for(int candidate=41;candidate<=1200;++candidate){Game g(root/"scan"/std::to_string(candidate)/"campaign.save");g.seedText=std::to_string(candidate);g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);if(g.run->enterSourceRoomReview(505)){seed=candidate;break;}}
 check(seed>0,"bounded natural source505 witness");Game g(root/"review"/"campaign.save");fresh(g,seed);g.updateCamera(10);Renderer renderer;EnemyModels models;
 std::cout<<"WITNESS seed="<<seed<<" source=505 room="<<g.run->room+1<<" zoom="<<g.balancePreset.defaultZoomPercent<<'\n';
 for(const auto&e:g.run->enemies){check(e.monster==monsterId(244)&&e.hp==32&&e.radius==.39f&&models.prepare(e),"original stats and selected mesh");check(std::string(EnemyModels::selection(e)->asset)=="meerkat","selected B mapping");}
 frame(g,renderer,"entry.png");auto actor=g.run->enemies.front();actor.position={0,.85f,0};actor.state=EnemyState::Ready;actor.facing={0,0,1};actor.roundWorm->phase=RoundWormPhase::DigOut;
 std::vector<Enemy> gallery;
 for(float at:{0.f,6.f,12.f,29.f,34.f,38.f,45.f,54.f}){actor.roundWorm->frame=at;auto b=models.bounds(actor);check(b&&b->min.y>=0&&b->max.y<1.4f,"visible emergence stays above floor and within standing scale");if(at==12)check(b->max.y>1.05f,"candidate standing size retained");gallery.push_back(actor);}
 actor.roundWorm->phase=RoundWormPhase::DigIn;for(float at:{0.f,8.f,16.f}){actor.roundWorm->frame=at;check(models.bounds(actor).has_value(),"partial burial remains visible");gallery.push_back(actor);}
 actor.roundWorm->phase=RoundWormPhase::Hidden;check(!models.bounds(actor),"hidden phase omitted even before state synchronization");actor.state=EnemyState::Buried;check(!models.bounds(actor),"buried state omitted");
 auto sample=gallery[5];auto frozen=sample;frozen.statuses.emplace();frozen.statuses->freeze=10;frozen.statuses->frozenPoseTime=sample.animationTime();auto before=*models.bounds(frozen);frozen.age+=12;frozen.roundWorm->clock+=.01;check(same(before,*models.bounds(frozen)),"held phase ignores renderer/age/fractional wall clocks");
 auto tiny=sample;tiny.statuses.emplace();tiny.statuses->visualScale=.5f;auto full=*models.bounds(sample),half=*models.bounds(tiny);check(std::abs((half.max.y-half.min.y)/(full.max.y-full.min.y)-.5f)<.0001f&&tiny.radius==.39f,"visual shrink scales once without collision edits");
 // Actual scheduling and rendering stay identical to a Simulation that is never drawn.
 g.run->godMode=true;auto untouched=*g.run;int captured=0;bool sawShot=false,sawHide=false;
 for(int tick=0;tick<480;++tick){g.run->step({});untouched.step({});for(const auto&e:g.run->enemies){const auto&r=*e.roundWorm;sawShot|=r.shots>0;sawHide|=r.phase==RoundWormPhase::Hidden;if(captured<3&&r.phase==RoundWormPhase::DigOut&&r.frame==(captured==0?12:captured==1?36:40)){frame(g,renderer,"live-phase-"+std::to_string(int(r.frame))+".png");++captured;break;}}}
 check(sawShot&&sawHide&&captured==3,"actual emergence, shot and burrow observed");check(encodeExpedition(untouched,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub)==state(g),"renderer cannot change AI/RNG/attack state");
 const auto bytes=state(g);g.close();Game resumed(root/"review"/"campaign.save");check(resumed.run&&resumed.paused&&state(resumed)==bytes,"active phase and full state survive save/resume exactly");
 auto &s=*g.run;for(int tick=0;tick<6000&&!s.roomClear;++tick){Input in;for(const auto&e:s.enemies)if(e.alive&&e.roundWorm&&e.roundWorm->phase!=RoundWormPhase::Hidden){for(auto dir:std::array<Vector3,4>{{{0,0,-1},{0,0,1},{1,0,0},{-1,0,0}}}){auto p=add(e.position,mul(dir,2));if(s.arena.roomAt(p)==s.room&&!s.arena.blocked(p,.48f)&&s.arena.clear(p,e.position,.15f)){s.player.position=p;in.fire=true;in.aim=e.position;break;}}if(in.fire)break;}s.step(in);}
 check(s.roomClear&&s.stats.kills==2&&s.stats.shots>=6,"real bullets kill both selected actors through existing hidden/visible gates");const int room=s.room;s.enterRoom(0);s.enterRoom(room);check(s.roomThreats()==0,"cleared revisit remains empty");g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run->player.hp==6&&g.balancePreset.json()==preset.json()&&g.run->arena.rooms[size_t(g.run->room)].sourceCombatTemplate==505,"retry preserves review, health and accepted settings");
 // Inspect every adaptation phase with actual lit/shadowed meshes.
 Camera3D camera{{7,8,12},{0,.5f,0},{0,1,0},40,CAMERA_PERSPECTIVE};MissionLighting lighting;
 for(size_t i=0;i<gallery.size();++i)gallery[i].position={float(i%4)*1.7f-2.55f,.85f,float(i/4)*2.5f-2.5f};
 lighting.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,16,WHITE);EndShaderMode();},[&](Shader m,Shader){for(const auto&e:gallery)models.draw(e,m);});
 BeginDrawing();ClearBackground({43,36,43,255});BeginMode3D(camera);lighting.beginPrimitives();DrawPlane({}, {18,16},{190,135,83,255});lighting.endPrimitives();for(const auto&e:gallery)models.draw(e,lighting.actorShader(),lighting.texture());EndMode3D();
 DrawText("MEERKAT - existing Round Worm phase clock / unchanged attack at frame 38",20,20,22,WHITE);
 for(const auto&e:gallery){auto p=GetWorldToScreen(add(e.position,{-.25f,-.5f,.6f}),camera);auto label=std::string(e.roundWorm->phase==RoundWormPhase::DigIn?"IN ":"OUT ")+std::to_string(int(e.roundWorm->frame));DrawText(label.c_str(),int(p.x),int(p.y),17,WHITE);}screenshot("phases.png");EndDrawing();lighting.unload();
 SkinnedModel raw;check(raw.load("assets/animals/meerkat.glb"),"selected asset available");raw.poseBlend("IdleStandingIn",0,"IdleStandingIn",0,0);auto start=raw.bounds({}, {0,0,1},1);raw.poseBlend("IdleStandingIn",1,"IdleStandingIn",1,0);auto end=raw.bounds({}, {0,0,1},1);check(!same(start,end),"clamped standing transition endpoint does not wrap to frame zero");raw.unload();
 clipChecks();models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer, phase/size/freeze/shrink, unchanged live Simulation, save/resume/retry, real-shot clear and clipping in all three passes\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
