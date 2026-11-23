#include "core/Game.hpp"
#include "core/PickupModelReview.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-09/integration";
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name){g.updateCamera(10);const auto before=state(g);BeginDrawing();r.draw(g);shot(name);EndDrawing();check(state(g)==before,"draw leaves complete gameplay/preset/RNG state unchanged");}
void tick(Simulation &s,int count){for(int i=0;i<count;++i)s.step({});}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1440,900,"Batch09 pickups in the main game");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.reviewPickupModels=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);const auto &s=*g.run;
  check(s.room==0&&s.player.hp==3&&s.player.maxHp==6&&s.dynamite==3&&s.money()==0&&s.items.empty()&&!s.godMode&&!s.debugScenario,"labelled test injury; no grants or immunity");
  check(s.heartPickups.size()==2&&s.bombPickups.size()==2,"complete pickup fixture");
  check(g.balancePreset.json()==preset.json(),"all accepted settings and165% zoom unchanged");};
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"fresh handoff save required");Game g(argv[2]);fresh(g);g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"exact paused handoff");CloseWindow();std::cout<<"PASS pristine paused pickup handoff\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused&&g.hasPendingMapChanges(),"fresh-process paused resume and pending map edit");check(g.run->player.hp==6&&g.run->money()==16&&g.run->dynamite==6,"earned pickup amounts persist");
  check(g.run->heartPickups.empty()&&g.run->bombPickups.empty(),"consumed pickups remain absent");
  Renderer renderer;frame(g,renderer,"fresh-process-resume.png");renderer.unload();CloseWindow();std::cout<<"PASS fresh-process pickup state and staged map\n";return 0;
 }
 const auto dir=std::filesystem::path("/tmp/deathward-pickup-model-integration")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Game g(dir/"campaign.save");fresh(g);Renderer renderer;PickupModels models;auto &s=*g.run;const auto original=s;
 frame(g,renderer,"entry.png");
 // Inspect all six assets at the exact production scale, with lit depth pass.
 MissionLighting light;Camera3D camera{{1.8f,1.8f,3},{0,.5f,0},{0,1,0},1.6f,CAMERA_ORTHOGRAPHIC};
 std::array<bool,PickupModels::Count> captured{};
 PickupModels::visit(s,[&](auto instance){
  check(models.prepare(instance.slot),"selected model loads");auto b=models.bounds(instance);check(b.min.y>0&&b.max.y-b.min.y<1,"pickup model floats at retained height and bounded size");
  if(captured[instance.slot])return;captured[instance.slot]=true;
  // Translate the real instance to the close-up camera without changing its scale.
  auto center=mul(add(b.min,b.max),.5f);instance.transform=MatrixMultiply(instance.transform,MatrixTranslate(-center.x,.5f-center.y,-center.z));
  light.prepare(camera,[](Shader,Shader sh){BeginShaderMode(sh);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader sh,Shader){models.draw(instance,sh);});
  BeginDrawing();ClearBackground({35,36,39,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();models.draw(instance,light.actorShader(),light.texture());EndMode3D();shot("detail-"+std::to_string(instance.slot)+".png");EndDrawing();
 });
 check(std::all_of(captured.begin(),captured.end(),[](bool b){return b;}),"all six variants rendered");light.unload();
 auto undrawn=s;for(int i=0;i<120;++i){s.step({});undrawn.step({});if(i%30==0)frame(g,renderer,"idle.png");}
 check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"120-step rendered/undrawn trajectory equality");
 s=original;
 const auto walk=[&](Vector3 target,auto collected){Input input;input.moveTarget=target;
  for(int step=0;step<1200&&!collected();++step)s.step(input);
  check(collected(),"actual walking/contact collects reachable actor");Input stop;stop.standStill=true;s.step(stop);};
 for(int amount:{2,1}){auto p=*std::find_if(s.heartPickups.begin(),s.heartPickups.end(),[&](auto &p){return p.amount==amount;});const auto hp=s.player.hp;
  walk(p.position,[&]{return s.player.hp==hp+amount;});frame(g,renderer,"collect-heart-"+std::to_string(amount)+".png");tick(s,60);check(s.player.hp==hp+amount,"heart pays once");}
 check(s.player.hp==6&&s.heartPickups.empty(),"full and half heal exactly three half-units");
 for(int value:{1,5,10}){auto p=*std::find_if(s.moneyPickups.begin(),s.moneyPickups.end(),[&](auto &p){return p.room==0&&p.value==value;});const auto money=s.money();
  walk(p.position,[&]{return s.money()==money+value;});frame(g,renderer,"collect-coin-"+std::to_string(value)+".png");tick(s,60);check(s.money()==money+value,"coin pays once");}
 for(int amount:{1,2}){auto p=*std::find_if(s.bombPickups.begin(),s.bombPickups.end(),[&](auto &p){return p.sourceSubtype==amount;});const auto inventory=s.dynamite;
  walk(p.position,[&]{return s.dynamite==inventory+amount;});frame(g,renderer,"collect-dynamite-"+std::to_string(amount)+".png");tick(s,60);check(s.dynamite==inventory+amount,"single/double charge pays once");}
 check(s.player.hp==6&&s.money()==16&&s.dynamite==6,"exact seven-pickup yield");
 const auto collected=s;
 int other=-1;for(int link:s.arena.rooms[0].passages){const auto &p=s.arena.passages[size_t(link)];if(!p.secret){other=p.rooms[0]==0?p.rooms[1]:p.rooms[0];break;}}
 if(other>=0){s.jumpDebug(other);s.jumpDebug(0);check(s.heartPickups.empty()&&s.bombPickups.empty(),"revisit does not restore consumed test pickups");}
 s=collected;g.setRoomSize(1.01f);g.close();Game restored(dir/"campaign.save");check(restored.run&&restored.paused&&state(restored)==state(g),"exact same-build inventory/pickup/preset state");
 std::filesystem::copy_file(dir/"campaign.save",dir/"collected.save");std::ofstream(Report/"review-save-path.txt")<<(dir/"collected.save").string()<<'\n';
 // Existing placed and thrown dynamite paths, including fuse progression.
 s=original;s.player.position=original.heartPickups[0].position;const auto blast=s.player.position;
 check(s.placeDynamite()&&s.dynamite==2,"ordinary B placement spends one charge");s.player.position=original.player.position;
 frame(g,renderer,"placed-dynamite.png");tick(s,40);frame(g,renderer,"fuse-dynamite.png");tick(s,130);check(s.stats.explosions==1&&!s.dead,"existing fuse detonates once");
 s=original;check(s.throwDynamite(blast)&&s.dynamite==2,"existing throw spends one charge");tick(s,12);frame(g,renderer,"thrown-dynamite.png");tick(s,160);check(s.stats.explosions==1&&!s.dead,"existing thrown charge detonates once");
 // Existing producers and typed palettes all share these same actor mappings.
 s=original;s.player.position=original.player.position;
 for(auto &h:s.heartPickups)h.timing.appear(1);
 for(auto &c:s.moneyPickups)if(c.room==0){c.dropped=true;c.age=0;c.timing.appear(1);}
 for(auto &b:s.bombPickups)b.timing.appear(1);
 frame(g,renderer,"appear.png");tick(s,35);frame(g,renderer,"drop.png");tick(s,40);
 check(s.player.hp==3&&s.money()==0&&s.dynamite==3,"birth rendering grants no inventory");
 for(auto kind:{HeartKind::Soul,HeartKind::Black,HeartKind::Eternal,HeartKind::Golden,HeartKind::Bone,HeartKind::Rotten}){s=original;s.heartPickups[0].kind=kind;frame(g,renderer,"typed-heart-"+std::to_string(int(kind))+".png");}
 s=original;s.chestSupplies.push_back({original.bombPickups[0].position,0,true,{}});frame(g,renderer,"legacy-chest-bomb.png");
 for(float size:{.75f,1.5f}){Game sized(dir/(size<1?"small.save":"large.save"));sized.seedText="2";sized.reviewPickupModels=true;sized.nextBalancePreset=preset;sized.nextBalancePreset->roomSizeScale=size;sized.launch(true);check(sized.run&&sized.error.empty(),sized.error);check(sized.run->heartPickups.size()==2&&sized.run->bombPickups.size()==2,"complete size fixture");frame(sized,renderer,size<1?"small.png":"large.png");}
 Game ordinary(dir/"ordinary.save");ordinary.seedText="2";ordinary.nextBalancePreset=preset;ordinary.launch(true);check(ordinary.run&&ordinary.run->player.hp==6,"normal expeditions retain six starting units");ordinary.run->jumpDebug(ordinary.run->arena.shopRoom);tick(*ordinary.run,2);frame(ordinary,renderer,"natural-shop.png");
 s=original;s.dead=true;s.player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==3&&g.run->dynamite==3&&g.run->heartPickups.size()==2,"retry restores labelled test fixture");
 g.setRoomSize(1.02f);check(g.hasPendingMapChanges(),"map change staged");const auto hp=g.run->player.hp;g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->player.hp==hp,"Apply available without restarting/healing");
 models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer: six meshes,120-step state equality,real walking/collection,exact amounts,placed/thrown charges,birth/type/legacy/shop mapping,revisit/save,retry/Apply,three sizes,unchanged preset/normal starting health\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
