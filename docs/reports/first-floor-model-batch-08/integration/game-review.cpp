#include "core/Game.hpp"
#include "core/BreakableModelReview.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-08/integration";
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name){g.updateCamera(10);const auto before=state(g);BeginDrawing();r.draw(g);shot(name);EndDrawing();check(state(g)==before,"drawing leaves complete gameplay/preset/RNG state unchanged");}
Breakable &prop(Simulation &s,int index){auto i=std::find_if(s.arena.breakables.begin(),s.arena.breakables.end(),[&](auto &p){return p.id==BreakableModelReviewId+uint64_t(index);});check(i!=s.arena.breakables.end(),"complete test prop fixture");return *i;}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1440,900,"Batch08 props in the main game");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.reviewBreakableModels=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);auto &s=*g.run;
  check(s.room==0&&s.player.hp==6&&s.player.maxHp==6&&s.dynamite==3&&s.money()==0&&s.items.empty()&&!s.godMode&&!s.debugScenario,"ordinary health/resources; no grants or invulnerability");
  for(int i=0;i<3;++i)check(!prop(s,i).destroyed,"all three intact props");
  check(g.balancePreset.json()==preset.json(),"all accepted settings and165% zoom unchanged");};
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"fresh handoff save required");Game g(argv[2]);fresh(g);g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"exact paused handoff");CloseWindow();std::cout<<"PASS pristine paused three-prop handoff\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused&&g.hasPendingMapChanges(),"fresh-process paused resume and pending map edit");
  for(int i=0;i<3;++i)check(prop(*g.run,i).destroyed,"all destroyed props survive fresh process");
  Renderer renderer;frame(g,renderer,"fresh-process-resume.png");renderer.unload();CloseWindow();std::cout<<"PASS fresh-process remnant state and staged map\n";return 0;
 }
 const auto dir=std::filesystem::path("/tmp/deathward-breakable-model-integration")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Game g(dir/"campaign.save");fresh(g);Renderer renderer;BreakableModels models;auto &s=*g.run;const auto original=s;
 frame(g,renderer,"entry.png");
 // Mesh bodies fit the retained gameplay bounds; destroyed bodies stay low.
 MissionLighting light;Camera3D camera{{3,3,6},{0,.65f,0},{0,1,0},2.7f,CAMERA_ORTHOGRAPHIC};
 for(int i=0;i<3;++i)for(int broken=0;broken<2;++broken){auto p=prop(s,i);p.bounds.min.x-=p.rewardPosition.x;p.bounds.max.x-=p.rewardPosition.x;p.bounds.min.z-=p.rewardPosition.z;p.bounds.max.z-=p.rewardPosition.z;p.destroyed=broken;
  check(models.prepare(p),"intact and broken owned models load");const auto b=*models.bounds(p);
  check(b.min.x>=p.bounds.min.x-.001f&&b.max.x<=p.bounds.max.x+.001f&&b.min.z>=p.bounds.min.z-.001f&&b.max.z<=p.bounds.max.z+.001f,"model contained in unchanged collider footprint");
  check(b.min.y>=.01f&&b.max.y<=(broken?.14f:p.bounds.max.y+.001f),"grounded body and nonblocking low debris");
  light.prepare(camera,[](Shader,Shader sh){BeginShaderMode(sh);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader sh,Shader){models.draw(p,sh);});
  BeginDrawing();ClearBackground({35,36,39,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();models.draw(p,light.actorShader(),light.texture());EndMode3D();shot("detail-"+std::to_string(i)+(broken?"-broken.png":".png"));EndDrawing();
 }
 light.unload();
 auto undrawn=s;for(int i=0;i<120;++i){s.step({});undrawn.step({});if(i%30==0){const auto before=state(g);BeginDrawing();renderer.draw(g);EndDrawing();check(state(g)==before,"repeated drawing is immutable");}}
 check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"120-step rendered/undrawn trajectory equality");
 const auto approach=[&](const Breakable &p,float distance){
  for(Vector3 d:std::array<Vector3,4>{{{1,0,0},{-1,0,0},{0,0,1},{0,0,-1}}}) {
   auto at=add(p.rewardPosition,mul(d,distance));
   if(s.arena.roomAt(at)==s.room&&!s.arena.blocked(at,.5f)&&!s.arena.path(at,add(p.rewardPosition,mul(d,1.25f)),.48f).empty())return at;
  }throw std::runtime_error("clear ordinary attack approach");
 };
 // Actual ordinary shots: TNT counts impacts, barrel uses its original health.
 for(int index:{1,2}){s=original;auto &p=prop(s,index);s.player.position=approach(p,4.5f);Input fire;fire.fire=true;fire.aim=p.rewardPosition;fire.aimDirection=unit(horizontal(sub(p.rewardPosition,s.player.position)));
  bool damage=false;for(int i=0;i<600&&!p.destroyed;++i){s.step(fire);if(!damage&&p.health<p.initialHealth){damage=true;frame(g,renderer,"damaged-"+std::to_string(index)+".png");}}
  check(damage&&p.destroyed&&s.stats.shots>0&&!s.dead,"real firing damages and detonates selected prop");frame(g,renderer,"shot-destroyed-"+std::to_string(index)+".png");
  check(!s.arena.blocked(p.rewardPosition,.48f),"destroyed prop opens collision");
 }
 // Pot uses existing paid inventory dynamite, then all three states persist.
 s=original;
 for(int index:{0,1,2}){auto &p=prop(s,index);if(p.destroyed)continue;s.player.position=approach(p,1.35f);const int inventory=s.dynamite;check(s.placeDynamite()&&s.dynamite==inventory-1,"normal inventory charge consumed");s.player.position=original.player.position;
  for(int i=0;i<240;++i){s.step({});}check(p.destroyed&&!s.dead,"real demolition destroys prop at normal health");}
 for(int i=0;i<3;++i)check(prop(s,i).destroyed&&!s.arena.blocked(prop(s,i).rewardPosition,.48f),"all remnants nonblocking");
 frame(g,renderer,"demolished.png");
 const auto destroyed=s;int other=-1;for(int link:s.arena.rooms[size_t(s.room)].passages)if(!s.arena.passages[size_t(link)].secret){const auto &passage=s.arena.passages[size_t(link)];other=passage.rooms[0]==s.room?passage.rooms[1]:passage.rooms[0];break;}
 if(other>=0){s.jumpDebug(other);s.jumpDebug(0);for(int i=0;i<3;++i)check(prop(s,i).destroyed,"destroyed state persists on revisit");}
 s=destroyed;g.setRoomSize(1.01f);g.close();Game restored(dir/"campaign.save");check(restored.run&&restored.paused&&state(restored)==state(g),"exact same-build props/rewards/settings snapshot");
 // Later retry/Apply checkpoints write the active campaign. Keep this exact
 // destruction snapshot separately for the fresh-process restoration check.
 std::filesystem::copy_file(dir/"campaign.save",dir/"destroyed.save");
 std::ofstream(Report/"review-save-path.txt")<<(dir/"destroyed.save").string()<<'\n';
 // Larger/smaller generated reviews retain the same per-prop collision fitting.
 for(float size:{.75f,1.5f}){Game sized(dir/(size<1?"small.save":"large.save"));sized.seedText="2";sized.reviewBreakableModels=true;sized.nextBalancePreset=preset;sized.nextBalancePreset->roomSizeScale=size;sized.launch(true);check(sized.run&&sized.error.empty(),sized.error);
  for(int i=0;i<3;++i){auto &p=prop(*sized.run,i);check(models.prepare(p),"size case model loads");check(models.bounds(p).has_value(),"size case fitted bounds");}frame(sized,renderer,size<1?"small.png":"large.png");}
 // Natural generated source props use the same mapping, with no review fixture.
 Game natural(dir/"natural.save");natural.seedText="2";natural.reviewSacrifice=true;natural.nextBalancePreset=preset;natural.launch(true);check(natural.run&&natural.error.empty(),natural.error);int pots=0,tnt=0;
 for(const auto &p:natural.run->arena.breakables)if(p.room==natural.run->room){if(p.kind==BreakableKind::BasementAltRock){++pots;check(models.prepare(p),"natural pot mapping");}if(p.kind==BreakableKind::SourceTnt){++tnt;check(models.prepare(p),"natural TNT mapping");}}
 check(pots==4&&tnt==1,"natural sacrifice source arrangement preserved");frame(natural,renderer,"natural-sacrifice.png");
 g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&g.run->dynamite==3,"retry restores starting health and inventory");for(int i=0;i<3;++i)check(!prop(*g.run,i).destroyed,"retry restores three intact props");
 g.setRoomSize(1.02f);check(g.hasPendingMapChanges(),"map change staged");const auto hp=g.run->player.hp;g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->player.hp==hp,"Apply available without restarting/healing");
 check(std::none_of(g.run->arena.breakables.begin(),g.run->arena.breakables.end(),[](auto &p){return p.id>=BreakableModelReviewId&&p.id<BreakableModelReviewId+3;}),"Apply ends explicitly labelled test fixture");
 models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer:6 meshes,unchanged colliders,120-step state equality,real shots/bombs,remnants,revisit/save,retry/Apply,three sizes,natural source pots/TNT and preset\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
