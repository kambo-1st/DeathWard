#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <iostream>
#include <set>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/first-floor-monstro-models");
void check(bool yes,const std::string &why){if(!yes)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void screenshot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"screenshot export");UnloadImage(im);}
bool same(Box a,Box b){return distance(a.min,b.min)<1e-5f&&distance(a.max,b.max)<1e-5f;}
int changed(Image a,Image b){int n=0;for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x){auto p=GetImageColor(a,x,y),q=GetImageColor(b,x,y);n+=std::abs(p.r-q.r)+std::abs(p.g-q.g)+std::abs(p.b-q.b)>5;}return n;}
void frame(Game &g,Renderer &r,const std::string &name){const auto before=state(g);BeginDrawing();r.draw(g);screenshot(name);EndDrawing();check(state(g)==before,"renderer preserves every serialized gameplay/preset field");}
Enemy &boss(Simulation &s){for(auto &e:s.enemies)if(e.monstro&&e.alive)return e;throw std::runtime_error("live Monstro missing");}
void samplePhase(Enemy &e,MonstroAction action,int at){
 e.monstro->action=action;e.monstro->frame=at;e.lift=0;
 if(action==MonstroAction::Walk&&at>=6&&at<22)e.lift=2*std::sin(Pi*float(at-6)/16);
 if(action==MonstroAction::JumpUp)e.lift=float(at)*.4f;
 if(action==MonstroAction::JumpDown&&at<32)e.lift=4*(1-float(at)/32);
}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Selected wild boar Monstro");SetTargetFPS(0);
 const auto accepted=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 auto preset=accepted;preset.duke.enabled=false;check(preset.monstro.enabled&&!preset.seededBosses,"dedicated fixed Monstro review");
 {auto restored=preset;restored.duke.enabled=accepted.duke.enabled;check(restored.json()==accepted.json(),"only dedicated review boss selection differs; other77 fields unchanged");}
 preset.save(Report/"review-preset.json");
 auto fresh=[&](Game &g,int seed){g.seedText=std::to_string(seed);g.reviewRoomIndex=8;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);check(g.run->room==g.run->finalRoom()&&g.run->player.hp==6&&!g.run->godMode&&!g.run->debugScenario,"normal-health generated boss review");check(g.balancePreset.json()==preset.json(),"dedicated preset retained exactly");check(boss(*g.run).hp==800,"retained full boss HP");};
 if(argc==4&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"new review save required");Game g(argv[2]);fresh(g,std::stoi(argv[3]));g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(g)==state(restored),"pristine paused normal-health handoff");CloseWindow();std::cout<<"PASS pristine prepared review\n";return 0;}
 const auto root=std::filesystem::path("/tmp/deathward-monstro-models")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Game g(root/"campaign.save");fresh(g,2);g.updateCamera(10);Renderer renderer;EnemyModels models;
 auto actor=boss(*g.run);const auto choice=EnemyModels::selection(actor);check(choice&&std::string(choice->asset)=="boar"&&choice->hoppingBoss&&models.prepare(actor),"selected A enabled for actual boss kind");
 check(std::abs(actor.radius-1.84615385f)<1e-6f,"retained physical radius");std::cout<<"WITNESS seed=2 room="<<g.run->room+1<<" hp="<<actor.hp<<" radius="<<actor.radius<<" zoom="<<g.balancePreset.defaultZoomPercent<<'\n';
 frame(g,renderer,"entry.png");actor.position={0,.85f,0};actor.facing={0,0,1};actor.state=EnemyState::Ready;
 float maxHeight=0,maxSpan=0;int samples=0;
 for(const auto &[action,frames]:std::array<std::pair<MonstroAction,int>,5>{{{MonstroAction::Select,1},{MonstroAction::Spit,66},{MonstroAction::Walk,45},{MonstroAction::JumpUp,10},{MonstroAction::JumpDown,64}}})for(int at=0;at<frames;++at){
  samplePhase(actor,action,at);actor.age=float(at)/30;const auto b=models.bounds(actor);check(bool(b),"visible boss pose");
  const float h=b->max.y-b->min.y;maxHeight=std::max(maxHeight,h);maxSpan=std::max({maxSpan,b->max.x-b->min.x,b->max.z-b->min.z});
  check(std::abs(b->min.y-(actor.lift+.025f))<1e-5f&&h<3.5f&&h>1&&std::abs(b->min.x+b->max.x)<1e-5f&&std::abs(b->min.z+b->max.z)<1e-5f,"fixed scale and single source lift; no authored root displacement from physical body");++samples;
 }
 std::cout<<"POSE samples="<<samples<<" maxBodyHeight="<<maxHeight<<" maxPlanarSpan="<<maxSpan<<'\n';
 samplePhase(actor,MonstroAction::Spit,21);auto held=*models.bounds(actor);actor.age+=100;actor.monstro->clock+=.01f;actor.monstro->pendingShots.push_back({});check(same(held,*models.bounds(actor)),"capacity-held volley pose ignores age and fractional clock");actor.monstro->pendingShots.clear();
 auto frozen=actor;frozen.statuses.emplace();frozen.statuses->freeze=10;auto fixed=*models.bounds(frozen);frozen.age+=10;check(same(fixed,*models.bounds(frozen)),"held attack and Freeze remain stable");
 samplePhase(actor,MonstroAction::Select,0);auto idle=actor;const float time=idle.animationTime();idle.statuses.emplace();idle.statuses->frozenPoseTime=time;idle.statuses->freeze=10;fixed=*models.bounds(idle);idle.age+=100;check(same(fixed,*models.bounds(idle)),"idle Freeze holds actor pose");
 samplePhase(actor,MonstroAction::JumpDown,10);auto tiny=actor;tiny.statuses.emplace();tiny.statuses->visualScale=.5f;auto full=*models.bounds(actor),half=*models.bounds(tiny);check(std::abs((half.max.y-half.min.y)/(full.max.y-full.min.y)-.5f)<1e-5f&&std::abs(half.min.y/full.min.y-.5f)<1e-5f&&tiny.radius==actor.radius,"shrink and jump lift scale once; collision unchanged");
 // Exact ordinary identity only; accepted Duke remains on its own slot.
 auto duke=actor;duke.monstro.reset();duke.duke.emplace();duke.monster=monsterId(67);auto dukeBefore=*models.bounds(duke);models.bounds(actor);check(same(dukeBefore,*models.bounds(duke)),"Duke skin pose remains independent");
 auto variant=actor;variant.monster=monsterId(20,1);check(!EnemyModels::selection(variant),"unselected boss variant keeps existing fallback");
 g.run->godMode=true;auto untouched=*g.run;std::set<int> seen;
 for(int tick=0;tick<2400;++tick){g.run->step({});untouched.step({});const auto &e=boss(*g.run);const auto &r=*e.monstro;
  const bool event=(r.action==MonstroAction::Walk&&r.frame==14)||(r.action==MonstroAction::Spit&&r.frame==21)||(r.action==MonstroAction::JumpUp&&r.frame==8)||(r.action==MonstroAction::JumpDown&&(r.frame==12||r.frame==34));
  const int key=int(r.action)*100+r.frame;if(event&&seen.insert(key).second)frame(g,renderer,"live-phase-"+std::to_string(key)+".png");
 }
 check(seen.size()==5,"natural short hop, spit, jump ascent/descent and landing volley observed");check(encodeExpedition(untouched,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub)==state(g),"2400 actual Simulation ticks identical with/without drawing");std::cout<<"LIVE phases";for(int key:seen)std::cout<<' '<<key;std::cout<<'\n';
 const auto bytes=state(g);g.close();Game resumed(root/"campaign.save");check(resumed.run&&resumed.paused&&state(resumed)==bytes,"boss/projectiles and all configuration survive exact save/resume");
 auto &s=*g.run;const auto entry=s.player.position;const auto id=boss(s).id;
 for(int tick=0;tick<18000&&!s.roomClear;++tick){Input in;const auto *target=s.findEnemy(id);
  if(target&&target->alive&&!target->monstro->intangible) {
   for(auto dir:std::array<Vector3,8>{{{0,0,-1},{0,0,1},{1,0,0},{-1,0,0},{.707f,0,.707f},{-.707f,0,.707f},{.707f,0,-.707f},{-.707f,0,-.707f}}}){auto p=add(target->position,mul(dir,target->radius+1.2f));p.y=.85f;if(s.arena.roomAt(p)==s.room&&!s.arena.blocked(p,.48f)&&s.arena.clear(p,target->position,.15f)){s.player.position=p;in.fire=true;in.aim=target->position;break;}}
  }
  s.step(in);
 }
 s.player.position=entry;for(int i=0;i<3;++i)s.step({});std::cout<<"COMBAT clear="<<s.roomClear<<" shots="<<s.stats.shots<<" exit="<<s.canUseFloorExit()<<" reward="<<bool(s.arena.bossRewardPedestal)<<'\n';
 check(s.roomClear&&s.stats.shots>=72&&s.canUseFloorExit()&&s.arena.bossRewardPedestal,"real bullets respect flight immunity then kill and admit reward/exit");frame(g,renderer,"clear-reward.png");const int room=s.room;s.enterRoom(0);s.enterRoom(room);check(s.roomThreats()==0,"cleared revisit remains empty");
 g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run->player.hp==6&&g.run->room==8&&boss(*g.run).hp==800&&g.balancePreset.json()==preset.json(),"retry restores dedicated Monstro review with normal health and settings");
 std::vector<Enemy> gallery;for(const auto &[action,at]:std::array<std::pair<MonstroAction,int>,6>{{{MonstroAction::Select,0},{MonstroAction::Spit,21},{MonstroAction::Walk,14},{MonstroAction::JumpUp,8},{MonstroAction::JumpDown,12},{MonstroAction::JumpDown,34}}}){auto e=boss(*g.run);samplePhase(e,action,at);e.facing={0,0,1};gallery.push_back(e);}
 Camera3D camera{{12,17,23},{0,2,0},{0,1,0},48,CAMERA_PERSPECTIVE};MissionLighting lighting;
 for(size_t i=0;i<gallery.size();++i)gallery[i].position={float(i%3)*6-6,.85f,float(i/3)*7-3.5f};
 lighting.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},36,.2f,36,WHITE);EndShaderMode();},[&](Shader m,Shader){for(const auto&e:gallery)models.draw(e,m);});
 BeginDrawing();ClearBackground({43,36,43,255});BeginMode3D(camera);lighting.beginPrimitives();DrawPlane({}, {36,36},{190,135,83,255});lighting.endPrimitives();for(const auto&e:gallery){models.draw(e,lighting.actorShader(),lighting.texture());DrawCircle3D({e.position.x,.03f,e.position.z},e.radius,{1,0,0},90,{240,204,145,255});}EndMode3D();
 DrawText("WILD BOAR MONSTRO - idle / spit / hop / ascent / descent / landing",20,20,22,WHITE);
 for(const auto&e:gallery){auto p=GetWorldToScreen(add(e.position,{0,-.5f,2}),camera);auto label=std::to_string(int(e.monstro->action))+" / "+std::to_string(e.monstro->frame);DrawText(label.c_str(),int(p.x),int(p.y),20,WHITE);}screenshot("phases.png");EndDrawing();lighting.unload();
 Camera3D front{{0,2,10},{0,1.5f,0},{0,1,0},6,CAMERA_ORTHOGRAPHIC};auto subject=gallery[0];subject.position={0,.85f,0};
 auto capture=[&](const Enemy &e){BeginDrawing();ClearBackground(BLACK);BeginMode3D(front);models.draw(e);EndMode3D();rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
 auto plain=capture(subject);auto flash=subject;flash.flash=1;auto bright=capture(flash);auto restored=capture(subject);check(changed(plain,bright)>100&&changed(plain,restored)==0,"visible hit flash resets per draw");
 auto ice=subject;ice.statuses.emplace();ice.statuses->frozenPoseTime=subject.animationTime();ice.statuses->freeze=10;auto chilled=capture(ice);check(changed(plain,chilled)>100,"freeze tint visible");for(auto im:{plain,bright,restored,chilled})UnloadImage(im);
 PostProcess post;auto covered=[&](bool outline){BeginDrawing();post.begin({40,45,50,255});BeginMode3D(front);DrawCube({0,3,4},12,12,.2f,GRAY);models.draw(subject);EndMode3D();post.end();if(outline)post.outlineOccluded(front,[]{},[&](Shader shader){models.draw(subject,shader);});rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
 auto occluded=covered(false),outline=covered(true);check(changed(occluded,outline)>100,"actual boar occlusion silhouette visible");ExportImage(outline,(Report/"occluded.png").string().c_str());UnloadImage(occluded);UnloadImage(outline);post.unload();
 models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer, selected boar phases/size/lift/freeze/shrink/flash/occlusion, unchanged live Simulation, exact save/resume, real-shot clear/reward/revisit and retry\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
