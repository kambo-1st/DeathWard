#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "render/MainFont.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/SourceSacrificeRoom.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
using Phase=YellowPlateState::Phase;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-11/integration";
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name){g.updateCamera(10);const auto before=state(g);BeginDrawing();r.draw(g);shot(name);EndDrawing();check(state(g)==before,"rendering preserves all gameplay/settings/RNG state");}
void tick(Simulation &s,int n){for(int i=0;i<n;++i)s.step({});}
Breakable &rock(Simulation &s){auto i=std::find_if(s.arena.breakables.begin(),s.arena.breakables.end(),[&](auto &p){return p.room==s.arena.sacrificeRoom&&p.kind==BreakableKind::CrackedRock;});check(i!=s.arena.breakables.end(),"natural source rock");return *i;}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1440,900,"Batch11 main-game rock and hazard review");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.reviewSacrifice=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);const auto &s=*g.run;
  check(s.room==s.arena.sacrificeRoom&&s.player.hp==6&&s.player.maxHp==6&&s.dynamite==3&&s.money()==0&&s.items.empty()&&!s.godMode&&!s.debugScenario,"normal starting state; natural room and no supplied actors");
  check(s.arena.rooms[size_t(s.room)].yellowPlate.phase==Phase::Idle,"naturally supported idle plate");check(g.balancePreset.json()==preset.json(),"complete accepted165% preset unchanged");};
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"fresh save required");Game g(argv[2]);fresh(g);g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"exact paused pristine handoff");CloseWindow();std::cout<<"PASS pristine natural-room handoff\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused&&g.hasPendingMapChanges(),"fresh-process paused pending-map resume");auto &s=*g.run;check(rock(s).destroyed&&s.sacrificeState.offerings==2&&s.player.hp==2&&s.arena.rooms[size_t(s.arena.sacrificeRoom)].yellowPlate.phase==Phase::Spent,"all three used states persisted");
  std::ifstream f(std::string(argv[2])+".expected");const std::string expected((std::istreambuf_iterator<char>(f)),{});check(state(g)==expected,"exact fresh-process state");Renderer r;frame(g,r,"fresh-process-resume.png");r.unload();CloseWindow();std::cout<<"PASS fresh-process rock debris,spent spikes/plate,health,rewards and staged map\n";return 0;
 }
 auto dir=std::filesystem::path("/tmp/deathward-hazard-model-integration")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);Renderer renderer;BreakableModels models;FloorHazardModels hazards;auto &s=*g.run;const auto original=s;const int room=s.room;const auto center=s.arena.rooms[size_t(room)].center;frame(g,renderer,"entry.png");
 const auto fit=[&](Simulation &run){int rocks=0;for(auto p:run.arena.breakables)if(p.kind==BreakableKind::CrackedRock||p.kind==BreakableKind::OreSeam){++rocks;for(int broken=0;broken<2;++broken){p.destroyed=broken;check(models.prepare(p),"rock asset loads");auto b=*models.bounds(p);check(b.min.x>=p.bounds.min.x-.001f&&b.max.x<=p.bounds.max.x+.001f&&b.min.z>=p.bounds.min.z-.001f&&b.max.z<=p.bounds.max.z+.001f,"rock fits unchanged collision footprint");check(b.min.y>=.01f&&b.max.y<=(broken?.094f:p.bounds.max.y+.001f),"rock grounded and remnant low");}}
  check(rocks>0,"generated source rock coverage");FloorHazardModels::visit(run,[&](auto i){check(hazards.prepare(i.slot),"hazard model loads");auto b=hazards.bounds(i);const float side=i.slot<=1?2.3f:secretCellSize(run.arena.rooms[size_t(i.room)])*.92f;check(std::abs((b.max.x-b.min.x)-side)<.002f&&std::abs((b.max.z-b.min.z)-side)<.002f,"hazard keeps existing footprint");check(b.min.y>=-.001f&&b.max.y<=(i.slot==0?.801f:i.slot==1?.281f:i.slot==2?.259f:.151f),"hazard raised/spent height");});};
 fit(s);auto spent=s;spent.sacrificeState.offerings=2;spent.arena.rooms[size_t(room)].yellowPlate.phase=Phase::Spent;fit(spent);
 // Seven lit runtime meshes, including the separate gold cue on the shared rock.
 const std::array<const char *,7> files{{"rock-angular","rock-ore","rock-angular-broken","spikes-iron","spikes-iron-spent","plate-iron","plate-iron-spent"}};
 std::array<RenderTexture2D,7> cards;MainFont font;
 for(size_t i=0;i<files.size();++i){StaticPropModel m;check(m.prepare(std::string("props/hazard-models/")+files[i]+".glb"),"runtime file load");auto b=m.bounds();auto matrix=MatrixTranslate(-(b.min.x+b.max.x)/2,-b.min.y,-(b.min.z+b.max.z)/2);MissionLighting light;Camera3D camera{{3.5f,4.5f,6},{0,i<2?.5f:.15f,0},{0,1,0},i>4?2.15f:3.15f,CAMERA_ORTHOGRAPHIC};
  light.prepare(camera,[](Shader,Shader sh){BeginShaderMode(sh);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader sh,Shader){m.draw(matrix,sh);});cards[i]=LoadRenderTexture(340,300);BeginTextureMode(cards[i]);ClearBackground({30,34,36,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();m.draw(matrix,light.actorShader(),light.texture());EndMode3D();EndTextureMode();light.unload();}
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("BATCH11 / SEVEN PRODUCTION MESHES",{20,20},28,{242,226,198,255});for(size_t i=0;i<files.size();++i){float x=15+355*(i%4),y=100+380*(i/4);font.draw(files[i],{x,y},19,{244,210,150,255});DrawTextureRec(cards[i].texture,{0,0,340,-300},{x,y+32},WHITE);}shot("models.png");EndDrawing();for(auto &c:cards)UnloadRenderTexture(c);font.unload();
 auto undrawn=s;for(int i=0;i<120;++i){s.step({});undrawn.step({});if(i%30==0)frame(g,renderer,"idle.png");}check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"120-step rendered/undrawn complete state equality");s=original;
 // Source rock remains projectile-blocking and bomb-only. Real inventory charge.
 auto &p=rock(s);check(s.arena.blocked(p.rewardPosition,.48f),"intact rock blocks movement");
 std::optional<Vector3> approach;for(float a=0;a<2*Pi;a+=Pi/8){auto q=add(p.rewardPosition,{std::cos(a)*1.65f,0,std::sin(a)*1.65f});if(!s.arena.blocked(q,.5f)&&s.arena.roomAt(q)==room&&planarDistance(q,center)>2.5f){approach=q;break;}}
 check(approach.has_value(),"rock bombing approach");s.player.position=*approach;const auto hp=p.health;Input fire;fire.fire=true;fire.aim=p.rewardPosition;fire.aimDirection=unit(horizontal(sub(p.rewardPosition,*approach)));for(int i=0;i<40;++i)s.step(fire);check(p.health==hp&&!p.destroyed&&s.stats.shots>0,"ordinary shots do not destroy source rock");
 check(s.placeDynamite()&&s.dynamite==2,"real starting dynamite paid");s.player.position=original.player.position;tick(s,240);check(p.destroyed&&!s.dead&&!s.arena.blocked(p.rewardPosition,.48f),"real blast opens rock collision");frame(g,renderer,"rock-demolished.png");
 // Existing corner pots still control access; use the ordinary inventory path.
 const auto at=secretCell(s.arena.rooms[size_t(room)],0,0);
 for(int attempt=0;attempt<2&&s.arena.path(center,at,.48f).empty();++attempt){std::optional<Vector3> near;float best=1000;
  for(float x=-4;x<=4;x+=.25f)for(float z=-4;z<=4;z+=.25f){auto q=add(at,{x,0,z});if(s.arena.roomAt(q)!=room||s.arena.blocked(q,.5f)||s.arena.path(center,q,.48f).empty())continue;float d=planarDistance(q,at);if(d<best){best=d;near=q;}}
  check(near.has_value()&&best<4,"corner bombing approach");s.player.position=*near;check(s.placeDynamite(),"actual dynamite opens plate access");s.player.position=original.player.position;tick(s,240);check(!s.dead,"normal health retained while retreating");}
 check(!s.arena.path(s.player.position,at,.48f).empty(),"plate reachable after demolition");
 // Navigation avoids solids, not the intentional central damage trigger. Walk
 // around the spikes before checking the independent plate, like the human cue.
 const auto waypoint=add(center,{0,0,at.z<center.z?-3.5f:3.5f});check(!s.arena.blocked(waypoint,.48f),"safe spike-avoiding waypoint");Input move;move.moveTarget=waypoint;s.step(move);for(int i=0;i<1800&&planarDistance(s.player.position,waypoint)>.3f;++i)s.step({});check(planarDistance(s.player.position,waypoint)<.3f,"actual waypoint walking");
 auto &plate=s.arena.rooms[size_t(room)].yellowPlate;move.moveTarget=at;s.step(move);for(int i=0;i<3000&&plate.phase==Phase::Idle;++i)s.step({});check(plate.phase==Phase::Pressing,"actual walking starts plate press");check(s.sacrificeState.offerings==0&&s.player.hp==6,"plate approach avoids independent spike trigger");frame(g,renderer,"plate-pressing.png");g.close();Game mid(dir/"campaign.save");check(mid.run&&state(mid)==state(g),"exact midpress save");tick(s,40);check(plate.phase==Phase::Spent&&plate.delivered==plate.outcome.count&&s.coinDonationMachines.size()==1,"existing natural plate event once");tick(s,40);check(s.coinDonationMachines.size()==1,"no repeated plate spawn");frame(g,renderer,"plate-used.png");
 // Real walking onto central spikes: two ordinary full-heart payments.
 move.moveTarget=center;s.step(move);for(int i=0;i<3000&&s.sacrificeState.offerings<1;++i)s.step({});check(s.sacrificeState.offerings==1&&s.player.hp==4,"first actual sacrifice costs one full heart");Input stop;stop.standStill=true;s.step(stop);frame(g,renderer,"spikes-first.png");for(int i=0;i<600&&s.sacrificeState.offerings<2;++i)s.step(move);check(s.sacrificeState.offerings==2&&s.player.hp==2&&!s.dead,"second actual sacrifice costs one full heart");tick(s,160);check(s.player.hp==2&&s.sacrificeState.offerings==2,"spent spikes do not charge again");frame(g,renderer,"all-used.png");
 const auto used=s;s.jumpDebug(0);s.jumpDebug(room);check(rock(s).destroyed&&s.sacrificeState.offerings==2&&s.arena.rooms[size_t(room)].yellowPlate.phase==Phase::Spent,"revisit retains all used states");
 s=used;g.setRoomSize(1.01f);g.close();Game restored(dir/"campaign.save");check(restored.run&&restored.paused&&state(restored)==state(g),"exact same-build state and staged map resume");const auto checkpoint=dir/"used.save";std::filesystem::copy_file(dir/"campaign.save",checkpoint);std::ofstream(checkpoint.string()+".expected")<<state(g);std::ofstream(Report/"review-save-path.txt")<<checkpoint.string()<<'\n';
 for(float size:{.75f,1.5f}){Game sized(dir/(size<1?"small.save":"large.save"));sized.seedText="2";sized.reviewSacrifice=true;sized.nextBalancePreset=preset;sized.nextBalancePreset->roomSizeScale=size;sized.launch(true);check(sized.run&&sized.error.empty(),sized.error);fit(*sized.run);frame(sized,renderer,size<1?"small.png":"large.png");}
 s.dead=true;s.player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&g.run->dynamite==3&&!rock(*g.run).destroyed&&g.run->sacrificeState.offerings==0&&g.run->arena.rooms[size_t(g.run->room)].yellowPlate.phase==Phase::Idle,"retry restores normal natural room");g.setRoomSize(1.02f);check(g.hasPendingMapChanges(),"map staged");g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->player.hp==6,"unrestricted Apply preserves player");fit(*g.run);
 models.unload();hazards.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer:7 models,unchanged collision bounds,120-step state equality,real rock shots/bomb,corner access,walking plate/spike payments,midpress/save/revisit,retry/Apply,three sizes,complete preset\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
