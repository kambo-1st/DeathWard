#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/SourceSecretRoom.hpp"
#include <chrono>
#include <iostream>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/first-floor-model-batch-02/integration");
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const char *name){g.updateCamera(10);auto before=state(g);BeginDrawing();r.draw(g);shot(name);EndDrawing();check(state(g)==before,"rendering changes no gameplay or preset state");}
int changed(Image a,Image b){int n=0;for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x){auto p=GetImageColor(a,x,y),q=GetImageColor(b,x,y);n+=std::abs(p.r-q.r)+std::abs(p.g-q.g)+std::abs(p.b-q.b)>5;}return n;}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Selected support models in the main game");SetTargetFPS(0);
 auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 auto fresh=[&](Game &g){g.seedText="4";g.reviewSupportModels=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);auto &s=*g.run;
  check(s.room==s.arena.secretRoom&&s.arena.rooms[size_t(s.room)].sourceSecretTemplate==8&&s.bloodMachines.size()==1&&s.brotherBobbies.size()==1,"complete generated keeper/test pump/eagle fixture");
  check(s.player.hp==6&&!s.godMode&&!s.debugScenario&&g.balancePreset.json()==preset.json(),"normal-health handoff with unchanged accepted preset");};
 if(argc==3&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"fresh save required");Game g(argv[2]);fresh(g);g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"paused exact handoff");CloseWindow();std::cout<<"PASS prepared main-game review\n";return 0;}
 const auto dir=std::filesystem::path("/tmp/deathward-support-integration")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);Renderer renderer;
 CoffinKeeperModel coffin;BloodPumpModel pump;EagleFamiliarModel eagle;check(coffin.prepare()&&pump.prepare()&&eagle.prepare(),"all selected assets load");
 auto &s=*g.run;const auto original=s;const int room=s.room;auto &site=s.arena.rooms[size_t(room)];const auto keeper=secretCell(site,6,1);
 check(s.arena.blocked(keeper,.48f)&&s.arena.blocked(s.bloodMachines[0].position,.48f),"retained physical bodies");
 auto c=coffin.bounds({0,.85f,0},false);check(c.min.x>=-.48f&&c.max.x<=.48f&&c.min.z>=-.48f&&c.max.z<=.48f&&c.min.y>=0&&c.max.y<=1.55f,"coffin fits original body");
 BloodMachine m=s.bloodMachines[0];m.position={0,.85f,0};auto p=pump.bounds(m);check(p.min.x>-.56f&&p.max.x<.56f&&p.min.z>-.56f&&p.max.z<.56f&&p.min.y>=-.01f&&p.max.y<2.1f,"pump fits original body");
 frame(g,renderer,"entry.png");Camera3D detail{{3,2.8f,6},{0,.8f,0},{0,1,0},3,CAMERA_ORTHOGRAPHIC};MissionLighting light;
 for(int view=0;view<7;++view){auto f=s.brotherBobbies[0];f.position={0,.85f,0};f.cooldown=view==6?.4f:0;f.shots=view==6?1:0;f.nativeVelocity=view==5?Vector3{2,0,0}:Vector3{};
  m.phase=view==3?BloodMachine::Phase::Initiate:view==4?BloodMachine::Phase::Broken:BloodMachine::Phase::Idle;m.elapsed=12;m.blastDestroyed=view==4;
  auto draw=[&](Shader shader,Texture2D shadow){if(view<2)coffin.draw({0,.85f,0},view==1,shader,shadow);else if(view<5)pump.draw(m,shader,shadow);else eagle.draw(f,{0,0,1},.3,shader,shadow);};
  light.prepare(detail,[](Shader,Shader sh){BeginShaderMode(sh);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader sh,Shader){draw(sh,{});});
  BeginDrawing();ClearBackground({35,36,39,255});BeginMode3D(detail);light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();draw(light.actorShader(),light.texture());EndMode3D();shot(("detail-"+std::to_string(view)+".png").c_str());EndDrawing();
 }light.unload();
 for(int angle=0;angle<8;++angle)for(float cooldown:{0.f,.05f,.2f,1.06f}){auto f=s.brotherBobbies[0];f.position={0,.85f,0};f.cooldown=cooldown;f.shots=3;auto b=*eagle.bounds(f,rotateY({0,0,1},angle*Pi/4),.7);check(b.min.y>.25f&&b.max.y<2&&distance(b.min,b.max)<3,"eight-way flight/shot pose bounded");auto again=*eagle.bounds(f,rotateY({0,0,1},angle*Pi/4),.7);check(distance(b.min,again.min)<1e-5f&&distance(b.max,again.max)<1e-5f,"paused/repeated pose stable");}
 std::cout<<"POSES 32 eagle aim/cooldown states and seven detailed views\n";
 PostProcess post;Camera3D front{{0,2,10},{0,1,0},{0,1,0},3.5f,CAMERA_ORTHOGRAPHIC};
 for(int kind=0;kind<3;++kind){m.phase=BloodMachine::Phase::Idle;auto f=s.brotherBobbies[0];f.position={0,.85f,0};
  auto draw=[&](Shader sh){if(kind==0)coffin.draw({0,.85f,0},false,sh);else if(kind==1)pump.draw(m,sh);else eagle.draw(f,{0,0,1},.3,sh);};
  auto capture=[&](bool outline){BeginDrawing();post.begin({40,45,50,255});BeginMode3D(front);DrawCube({0,3,4},12,12,.2f,GRAY);draw({});EndMode3D();post.end();if(outline)post.outlineOccluded(front,[]{},draw);rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
  auto a=capture(false),b=capture(true);check(changed(a,b)>80,"all three occluded silhouettes visible");UnloadImage(a);UnloadImage(b);
 }post.unload();
 auto undrawn=s;bool familiarShot=false;
 for(int i=0;i<600;++i){Input in;in.fire=true;in.aim=add(s.player.position,{4,0,0});s.step(in);undrawn.step(in);
  for(const auto &q:s.projectiles)if(q.context.familiarAttack){familiarShot=true;check(q.context.sourceEntity==s.brotherBobbies[0].id,"eagle uses original familiar projectile identity");}
  if(i==8||i==120||i==420)frame(g,renderer,("flight-"+std::to_string(i)+".png").c_str());
 }
 check(familiarShot&&s.brotherBobbies[0].shots>0&&state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"600-tick exact rendered/undrawn follow/shoot state");
 s=original;const auto initialHp=s.player.hp;Input click;click.moveTarget=s.bloodMachines[0].position;s.step(click);
 for(int n=0;n<1800&&s.bloodMachines[0].phase==BloodMachine::Phase::Idle;++n)s.step({});
 check(s.bloodMachines[0].phase==BloodMachine::Phase::Initiate&&s.player.hp==initialHp-s.bloodMachineTuning.healthCost,"ordinary click/contact pays exact health cost");frame(g,renderer,"donation.png");
 Input stop;stop.standStill=true;s.step(stop);s.player.position=original.player.position;g.close();Game restored(dir/"campaign.save");check(restored.run&&restored.paused&&state(restored)==state(g),"exact donation and eagle resume");
 for(int i=0;i<90;++i)s.step({});check(s.bloodMachines[0].phase==BloodMachine::Phase::Idle||s.bloodMachines[0].phase==BloodMachine::Phase::Broken,"natural donation outcome resolves");frame(g,renderer,"payout.png");
 const auto detonate=[&](Vector3 target){std::optional<Vector3> spot;for(int i=0;i<32&&!spot;++i){const auto p=add(target,rotateY({0,0,1.25f},i*Pi/16));if(s.arena.roomAt(p)==room&&!s.arena.blocked(p,.48f)&&s.arena.sight(p,target))spot=p;}check(spot.has_value(),"safe bomb approach");s.player.position=*spot;check(s.placeDynamite(),"real inventory dynamite");s.player.position=original.player.position;s.godMode=true;for(int i=0;i<180;++i)s.step({});};
 s=original;detonate(keeper);check(s.arena.rooms[size_t(room)].keeper.destroyed&&!s.arena.blocked(keeper,.3f),"real bomb destroys coffin and releases original body");frame(g,renderer,"coffin-destroyed.png");
 const auto keeperDrops=s.arena.rooms[size_t(room)].keeper.delivered;
 const int link=s.arena.rooms[size_t(room)].passages.front();
 check(s.arena.passages[size_t(link)].discovered,"review mine is open");
 const auto walkMine=[&](){const int from=s.room,side=s.arena.passages[size_t(link)].rooms[0]==from?0:1,next=s.arena.passages[size_t(link)].rooms[size_t(1-side)];
  Input walk;walk.moveTarget=s.arena.doorApproach(link,side);s.step(walk);for(int n=0;n<4000&&s.moveDestination()&&s.room==from;++n)s.step({});
  Input stop;stop.standStill=true;s.step(stop);Input forward;forward.movement=mul(s.arena.passages[size_t(link)].mineFacing[size_t(side)],-1);
  for(int n=0;n<240&&s.room==from;++n)s.step(forward);check(s.room==next,"automatic mine travel without E");};
 walkMine();walkMine();check(s.room==room&&s.arena.rooms[size_t(room)].keeper.destroyed&&s.arena.rooms[size_t(room)].keeper.delivered==keeperDrops,"actual mine revisit retains once-only drops");
 check(s.brotherBobbies.size()==1&&s.brotherBobbies[0].room==room&&s.bloodMachines.size()==1,"mine return retains familiar and single pump");
 s=original;detonate(s.bloodMachines[0].position);check(s.bloodMachines[0].phase==BloodMachine::Phase::Broken&&s.bloodMachines[0].blastDestroyed&&!s.arena.blocked(s.bloodMachines[0].position,.3f),"real bomb breaks pump and releases body");frame(g,renderer,"pump-destroyed.png");
 g.close();Game brokenResume(dir/"campaign.save");check(brokenResume.run&&state(brokenResume)==state(g),"broken pump exact resume");
 s.dead=true;s.player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&!g.run->godMode&&g.run->brotherBobbies.size()==1&&g.run->bloodMachines.size()==1&&g.balancePreset.json()==preset.json(),"normal-health retry restores complete review");
 g.setRoomSize(1.01f);check(g.hasPendingMapChanges()&&g.run->bloodMachines.size()==1,"map edits remain staged");g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->player.hp==6&&g.run->bloodMachines.empty()&&g.run->itemStacks({"isaac",ItemKind::Collectible,8})==1,"Apply resets review props and retains owned build");
 coffin.unload();pump.unload();eagle.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer, exact follow/shots/donation/destruction/save/retry/Apply and unchanged preset\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
