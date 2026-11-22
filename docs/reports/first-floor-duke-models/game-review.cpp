#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/SourcePropRooms.hpp"
#include <chrono>
#include <iostream>
#include <set>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/first-floor-duke-models");
void check(bool yes,const std::string &why){if(!yes)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void screenshot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"screenshot export");UnloadImage(im);}
bool same(Box a,Box b){return distance(a.min,b.min)<1e-5f&&distance(a.max,b.max)<1e-5f;}
int changed(Image a,Image b){int n=0;for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x){auto p=GetImageColor(a,x,y),q=GetImageColor(b,x,y);n+=std::abs(p.r-q.r)+std::abs(p.g-q.g)+std::abs(p.b-q.b)>5;}return n;}
void frame(Game &g,Renderer &r,const std::string &name){
 check(g.error.empty(),g.error);const auto before=state(g);
 BeginDrawing();r.draw(g);screenshot(name);EndDrawing();check(state(g)==before,"render preserves every serialized gameplay/preset field");
}
Enemy &boss(Simulation &s){for(auto &e:s.enemies)if(e.duke&&e.alive)return e;throw std::runtime_error("live Duke missing");}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Selected bumblebee Duke");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 auto fresh=[&](Game &g,int seed){g.seedText=std::to_string(seed);g.reviewSourceRoomTemplate=RecordedDukeRoom;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);check(g.run->room==g.run->finalRoom()&&g.run->player.hp==6&&!g.run->godMode&&!g.run->debugScenario,"normal-health generated Duke review");check(g.balancePreset.json()==preset.json(),"all78 accepted preset fields retained");check(boss(*g.run).hp==352,"retained full boss HP");};
 if(argc==4&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"new review save required");Game g(argv[2]);fresh(g,std::stoi(argv[3]));g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(g)==state(restored),"pristine paused normal-health handoff");CloseWindow();std::cout<<"PASS pristine prepared review\n";return 0;}
 const auto root=std::filesystem::path("/tmp/deathward-duke-models")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Game g(root/"campaign.save");fresh(g,2);g.updateCamera(10);Renderer renderer;EnemyModels models;
 auto actor=boss(*g.run);const auto choice=EnemyModels::selection(actor);
 check(choice&&std::string(choice->asset)=="bumblebee"&&choice->swarmBoss&&models.prepare(actor),"selected A enabled in actual boss kind");
 check(std::abs(actor.radius-1.61538462f)<1e-6f,"physical radius retained");
 std::cout<<"WITNESS seed=2 source="<<RecordedDukeRoom<<" room="<<g.run->room+1<<" zoom="<<g.balancePreset.defaultZoomPercent<<" hp="<<actor.hp<<" radius="<<actor.radius<<'\n';
 frame(g,renderer,"entry.png");actor.position={0,.85f,0};actor.facing={0,0,1};actor.state=EnemyState::Ready;
 float minFloor=100,maxHeight=0,maxSpan=0;
 std::vector<Enemy> gallery;
 for(int action:{4,13,14,8})for(int at=1;at<=39;++at){
  actor.duke->state=action;actor.duke->frame=at;actor.age=float(at)/30;
  auto b=models.bounds(actor);check(bool(b),"visible boss bounds");
  minFloor=std::min(minFloor,b->min.y);maxHeight=std::max(maxHeight,b->max.y);maxSpan=std::max({maxSpan,b->max.x-b->min.x,b->max.z-b->min.z});
  check(b->min.y>0&&b->max.y<6&&std::abs((b->min.x+b->max.x)*.5f)<1&&std::abs((b->min.z+b->max.z)*.5f)<1.6f,"authored root travel cannot detach the model from the collision body");
  if(at==(action==13?21:action==14?19:action==8?18:8))gallery.push_back(actor);
 }
 std::cout<<"POSE 156 state/frame positions floor="<<minFloor<<" top="<<maxHeight<<" fullSpan="<<maxSpan<<'\n';
 auto sample=gallery[1];sample.duke->paused=true;const auto held=*models.bounds(sample);sample.age+=100;sample.duke->clock+=.01f;
 check(same(held,*models.bounds(sample)),"capacity-held attack ignores actor age and fractional clock");
 auto frozen=gallery[0];const float frozenTime=frozen.animationTime();frozen.statuses.emplace();frozen.statuses->freeze=10;frozen.statuses->frozenPoseTime=frozenTime;auto fixed=*models.bounds(frozen);frozen.age+=10;
 check(same(fixed,*models.bounds(frozen)),"frozen flight pose stays fixed");
 auto tiny=gallery[1];tiny.statuses.emplace();tiny.statuses->visualScale=.5f;auto full=*models.bounds(gallery[1]),half=*models.bounds(tiny);
 check(std::abs((half.max.y-half.min.y)/(full.max.y-full.min.y)-.5f)<1e-5f&&tiny.radius==actor.radius,"visual shrink scales once; physical radius untouched by renderer");
 auto pooter=actor;pooter.duke.reset();pooter.kind=EnemyKind::Monster;pooter.monster=monsterId(14);pooter.radius=.4f;
 auto smallBefore=*models.bounds(pooter);models.bounds(gallery[1]);check(same(smallBefore,*models.bounds(pooter)),"boss and Pooter pose/scale caches are independent");
 // Ordinary Monstro was subsequently selected as a boar; its other variants remain unselected.
 auto other=actor;other.monster=monsterId(20,1);other.duke.reset();other.monstro.emplace();check(!EnemyModels::selection(other),"unselected Monstro variant retains its fallback");
 // The actual renderer must not affect controller ticks, RNG, minion births or motion.
 g.run->godMode=true;auto untouched=*g.run;std::set<int> seen;int rendered=0;
 for(int tick=0;tick<2400;++tick){g.run->step({});untouched.step({});const auto &e=boss(*g.run);int event=e.duke->state==13?21:e.duke->state==14?19:e.duke->state==8?18:-1;
  if(e.duke->frame==event&&seen.insert(e.duke->state).second){frame(g,renderer,"live-action-"+std::to_string(e.duke->state)+".png");++rendered;}
 }
 check(rendered>0,"natural attack event captured");check(encodeExpedition(untouched,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub)==state(g),"2400 actual Simulation ticks identical with/without drawing");
 std::cout<<"LIVE attack states";for(auto s:seen)std::cout<<' '<<s;std::cout<<'\n';
 const auto bytes=state(g);g.close();Game resumed(root/"campaign.save");check(resumed.run&&resumed.paused&&state(resumed)==bytes,"active boss/swarm/preset save/resume exact");
 // Real player shots exercise the unchanged body/death/minion-clear/reward path.
 auto &s=*g.run;const auto id=boss(s).id;const auto entry=s.player.position;bool sawDeathSwarm=false;
 for(int tick=0;tick<12000&&!s.roomClear;++tick){Input in;auto target=std::find_if(s.enemies.begin(),s.enemies.end(),[&](const auto &e){return e.alive&&e.id==id;});if(target==s.enemies.end())target=std::find_if(s.enemies.begin(),s.enemies.end(),[](const auto &e){return e.alive;});
  if(target!=s.enemies.end())for(auto dir:std::array<Vector3,8>{{{0,0,-1},{0,0,1},{1,0,0},{-1,0,0},{.707f,0,.707f},{-.707f,0,.707f},{.707f,0,-.707f},{-.707f,0,-.707f}}}){auto p=add(target->position,mul(dir,target->radius+1.2f));p.y=.85f;if(s.arena.roomAt(p)==s.room&&!s.arena.blocked(p,.48f)&&s.arena.clear(p,target->position,.15f)){s.player.position=p;in.fire=true;in.aim=target->position;break;}}
  s.step(in);if(const auto *e=s.findEnemy(id);(!e||!e->alive)&&!sawDeathSwarm){sawDeathSwarm=true;frame(g,renderer,"death-swarm.png");}
 }
 // The final shot can leave the fixture standing on the reward footprint.
 // Ordinary pedestal admission waits for that space to become physically free.
 s.player.position=entry;for(int i=0;i<3;++i)s.step({});
 std::cout<<"COMBAT death="<<sawDeathSwarm<<" clear="<<s.roomClear<<" shots="<<s.stats.shots<<" exit="<<s.canUseFloorExit()<<" reward="<<bool(s.arena.bossRewardPedestal)<<" threats="<<s.roomThreats()<<'\n';for(const auto&e:s.enemies)if(e.alive)std::cout<<"REMAINS "<<e.monster.type<<" hp="<<e.hp<<" pos="<<e.position.x<<','<<e.position.y<<','<<e.position.z<<'\n';
 check(sawDeathSwarm&&s.roomClear&&s.stats.shots>20&&s.canUseFloorExit()&&s.arena.bossRewardPedestal,"real-shot boss death and remaining swarm clear admit original reward/exit");
 frame(g,renderer,"clear-reward.png");const int room=s.room;s.enterRoom(0);s.enterRoom(room);check(s.roomThreats()==0,"cleared boss revisit stays empty");
 g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run->player.hp==6&&g.run->room==g.run->finalRoom()&&boss(*g.run).hp==352&&g.balancePreset.json()==preset.json(),"retry retains boss review, normal health and exact preset");
 // Existing attack clips at the three actual swarm events, plus flight.
 Camera3D camera{{10,13,19},{0,1.5f,0},{0,1,0},45,CAMERA_PERSPECTIVE};MissionLighting lighting;
 for(size_t i=0;i<gallery.size();++i)gallery[i].position={float(i%2)*6.5f-3.25f,.85f,float(i/2)*7-3.5f};
 lighting.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},30,.2f,30,WHITE);EndShaderMode();},[&](Shader m,Shader){for(const auto&e:gallery)models.draw(e,m);});
 BeginDrawing();ClearBackground({43,36,43,255});BeginMode3D(camera);lighting.beginPrimitives();DrawPlane({}, {30,30},{190,135,83,255});lighting.endPrimitives();for(const auto&e:gallery){models.draw(e,lighting.actorShader(),lighting.texture());DrawCircle3D({e.position.x,.03f,e.position.z},e.radius,{1,0,0},90,{240,204,145,255});}EndMode3D();
 DrawText("BUMBLEBEE DUKE - flight / cohort birth / stronger fly / release",20,20,22,WHITE);
 for(const auto&e:gallery){auto p=GetWorldToScreen(add(e.position,{0,-.5f,2}),camera);auto label=std::to_string(e.duke->state)+" / "+std::to_string(e.duke->frame);DrawText(label.c_str(),int(p.x),int(p.y),20,WHITE);}screenshot("phases.png");EndDrawing();lighting.unload();
 Camera3D front{{0,3,12},{0,2.5f,0},{0,1,0},8,CAMERA_ORTHOGRAPHIC};auto subject=gallery[0];subject.position={0,.85f,0};
 auto capture=[&](const Enemy &e){BeginDrawing();ClearBackground(BLACK);BeginMode3D(front);models.draw(e);EndMode3D();rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
 auto plain=capture(subject);auto flash=subject;flash.flash=1;auto bright=capture(flash);auto restored=capture(subject);
 check(changed(plain,bright)>100&&changed(plain,restored)==0,"visible boss hit flash resets per draw");
 auto chilled=subject;chilled.statuses.emplace();chilled.statuses->freeze=10;chilled.statuses->frozenPoseTime=subject.animationTime();auto ice=capture(chilled);check(changed(plain,ice)>100,"boss frozen tint visible");for(auto im:{plain,bright,restored,ice})UnloadImage(im);
 PostProcess post;auto covered=[&](bool outline){BeginDrawing();post.begin({40,45,50,255});BeginMode3D(front);DrawCube({0,3,4},12,12,.2f,GRAY);models.draw(subject);EndMode3D();post.end();if(outline)post.outlineOccluded(front,[]{},[&](Shader shader){models.draw(subject,shader);});rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
 auto occluded=covered(false),outline=covered(true);check(changed(occluded,outline)>100,"actual boss mesh occlusion silhouette visible");ExportImage(outline,(Report/"occluded.png").string().c_str());UnloadImage(occluded);UnloadImage(outline);post.unload();
 SkinnedModel raw;check(raw.load("assets/animals/bumblebee.glb"),"selected source model available");raw.poseBlend("Fly",.3f,"Fly",.3f,0);auto flying=raw.bonePose();raw.poseBlend("Fly",.3f,"Attack",.45f,1,"Root_M");int rootBone=-1,moved=0;
 for(int i=0;i<raw.model().boneCount;++i){if(std::string(raw.model().bones[i].name)=="Root_M")rootBone=i;else moved+=distance(flying[size_t(i)].translation,raw.bonePose()[size_t(i)].translation)>1e-5f;}
 check(rootBone>=0&&moved>10,"authored descendant attack joints retained");auto a=flying[size_t(rootBone)],b=raw.bonePose()[size_t(rootBone)];check(distance(a.translation,b.translation)<1e-6f&&QuaternionEquals(a.rotation,b.rotation),"flight body translation and orientation retained during authored attack");raw.unload();
 models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer, root compensation, phases/freeze/shrink/shared-asset isolation, unchanged live Simulation, save/resume/retry and real-shot clear/reward/revisit\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
