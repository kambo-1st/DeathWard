#include "core/Game.hpp"
#include "core/MedicineModelReview.hpp"
#include "render/Renderer.hpp"
#include "render/MainFont.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-10/integration";
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name){g.updateCamera(10);const auto before=state(g);BeginDrawing();r.draw(g);shot(name);EndDrawing();check(state(g)==before,"drawing preserves complete gameplay/settings/RNG state");}
void tick(Simulation &s,int n){for(int i=0;i<n;++i)s.step({});}
PillPickup pickup(const Simulation &s,int color){auto i=std::find_if(s.pillPickups.begin(),s.pillPickups.end(),[&](const auto &p){return p.room==s.room&&p.color==color&&p.timing.collectible();});check(i!=s.pillPickups.end(),"requested live pickup exists");return *i;}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1440,900,"Batch10 medicine and Temperance");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.reviewMedicineModels=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);const auto &s=*g.run;
  check(s.room==0&&s.player.hp==6&&s.player.maxHp==6&&s.dynamite==3&&s.money()==0&&s.items.empty()&&!s.godMode&&!s.debugScenario&&!s.pills.held,"normal starting health/inventory; no grants or immunity");
  check(s.pillPickups.size()==4,"four labelled actors");for(int color:{2,5,10,TemperanceCard})(void)pickup(s,color);
  check(std::none_of(s.pills.identified.begin(),s.pills.identified.end(),[](bool b){return b;}),"pill effects start unidentified");
  check(g.balancePreset.json()==preset.json(),"complete accepted preset and165% zoom unchanged");};
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"fresh handoff save required");Game g(argv[2]);fresh(g);g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"exact paused handoff");CloseWindow();std::cout<<"PASS pristine paused medicine handoff\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused&&g.hasPendingMapChanges(),"fresh-process paused resume and staged map");check(g.run->pills.held==10&&g.run->pills.known(5)&&g.run->bloodMachines.size()==1,"held/identified pill and used card machine persist");
  std::ifstream f(std::string(argv[2])+".expected");const std::string expected((std::istreambuf_iterator<char>(f)),{});check(state(g)==expected,"fresh-process exact complete state");
  Renderer renderer;frame(g,renderer,"fresh-process-resume.png");renderer.unload();CloseWindow();std::cout<<"PASS fresh-process held/identified pill, machine, map and settings\n";return 0;
 }
 const auto dir=std::filesystem::path("/tmp/deathward-medicine-model-integration")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Game g(dir/"campaign.save");fresh(g);Renderer renderer;PillModels models;auto &s=*g.run;const auto original=s;frame(g,renderer,"entry.png");
 // All13 saved colour identities and the card load and render at actual scale.
 std::array<RenderTexture2D,14> previews;MainFont font;
 for(int color=1;color<=14;++color){s=original;s.pillPickups.clear();const int identity=color==14?TemperanceCard:color;check(s.spawnPill(original.pillPickups[0].position,identity,0x1000+color,true),"variant admission");
  PillModels::visit(s,[&](auto i){check(models.prepare(i.color),"model loads");auto b=models.bounds(i);check(b.min.y>.15f&&b.max.y<1.1f,"fitted body retains ground clearance");const auto center=mul(add(b.min,b.max),.5f);i.transform=MatrixMultiply(i.transform,MatrixTranslate(-center.x,.45f-center.y,-center.z));
   MissionLighting light;Camera3D camera{{1.8f,1.8f,3},{0,.45f,0},{0,1,0},1.12f,CAMERA_ORTHOGRAPHIC};
   light.prepare(camera,[](Shader,Shader sh){BeginShaderMode(sh);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader sh,Shader){models.draw(i,sh);});
   auto &card=previews[size_t(color-1)];card=LoadRenderTexture(272,230);BeginTextureMode(card);ClearBackground({35,36,39,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();models.draw(i,light.actorShader(),light.texture());EndMode3D();EndTextureMode();light.unload();
  });
 }
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("ALL 13 PILL COLOURS + TEMPERANCE / PRODUCTION MODELS",{20,16},27,{242,226,198,255});
 for(size_t i=0;i<previews.size();++i){float x=15+285*(i%5),y=65+275*(i/5);font.draw((i==13?std::string("XIV / TEMPERANCE"):("COLOUR "+std::to_string(i+1))).c_str(),{x+6,y},19,{244,210,150,255});DrawTextureRec(previews[i].texture,{0,0,272,-230},{x,y+28},WHITE);}
 shot("all-colours.png");EndDrawing();for(auto &p:previews)UnloadRenderTexture(p);font.unload();
 s=original;auto undrawn=s;for(int i=0;i<120;++i){s.step({});undrawn.step({});if(i%30==0)frame(g,renderer,"idle.png");}
 check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"120-step rendered/undrawn state equality");
 const auto walk=[&](Vector3 target,auto done){Input input;input.moveTarget=target;for(int n=0;n<1200&&!done();++n)s.step(input);check(done(),"actual walking reaches/picks target");Input stop;stop.standStill=true;s.step(stop);};
 // Each identity can be held without revealing/using its seeded effect, then
 // is consumed once through the real use input. Drawing does not alter outcome.
 for(int color=1;color<=13;++color){s=original;s.pillPickups.clear();const auto at=original.pillPickups[0].position;check(s.spawnPill(at,color,0x2000+color,true),"colour witness");
  const auto hp=s.player.hp;walk(at,[&]{return s.pills.held==color;});check(s.player.hp==hp&&!s.pills.known(color)&&s.heldPillName()=="UNKNOWN PILL","contact holds unknown identity without applying effect");tick(s,40);
  const int effect=s.resolvedPillEffect(color);auto control=s;Input use;use.usePill=true;s.step(use);control.step(use);
  check(!s.pills.held&&s.pills.known(color)&&s.pills.consumed[size_t(effect)]==1,"real use identifies and consumes once");
  if(color==5||color==10)frame(g,renderer,"used-colour-"+std::to_string(color)+".png");
  check(state(g)==encodeExpedition(control,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"rendered use matches undrawn actual effect");
  s.step(use);check(s.pills.consumed[size_t(effect)]==1,"held use input cannot duplicate effect");
 }
 // Actual outgoing-pill/card swap, drop blocking, rearming and single-use machine.
 s=original;auto pill=pickup(s,2);walk(pill.position,[&]{return s.pills.held==2;});tick(s,40);
 const auto card=pickup(s,TemperanceCard);walk(card.position,[&]{return s.pills.held==TemperanceCard;});tick(s,80);check(s.pills.held==TemperanceCard,"no repeated swap while touching");frame(g,renderer,"swapped-card.png");
 walk(original.player.position,[&]{return planarDistance(s.player.position,original.player.position)<.25f;});Input drop;drop.dropPill=true;s.step(drop);check(!s.pills.held,"real drop input empties held slot");tick(s,90);check(!s.pills.held,"dropped card cannot immediately recollect");frame(g,renderer,"dropped-card.png");
 const auto dropped=pickup(s,TemperanceCard);const auto away=original.pillPickups[0].position;walk(away,[&]{return planarDistance(s.player.position,away)<.25f;});walk(dropped.position,[&]{return s.pills.held==TemperanceCard;});tick(s,40);
 const auto mapping=s.pills.effects;Input use;use.usePill=true;s.step(use);check(!s.pills.held&&s.bloodMachines.size()==1&&s.pills.effects==mapping,"card creates one existing machine without changing pill mapping");s.step(use);check(s.bloodMachines.size()==1,"card cannot create twice");frame(g,renderer,"temperance-used.png");s.step({});
 auto five=pickup(s,5);walk(five.position,[&]{return s.pills.held==5;});tick(s,40);s.step(use);check(s.pills.known(5),"identify held colour through existing effect");s.step({});
 auto ten=pickup(s,10);walk(ten.position,[&]{return s.pills.held==10;});tick(s,40);const auto saved=s;
 g.setRoomSize(1.01f);g.close();Game restored(dir/"campaign.save");check(restored.run&&restored.paused&&state(restored)==state(g),"exact current-build save/resume");
 const auto checkpoint=dir/"consumables.save";std::filesystem::copy_file(dir/"campaign.save",checkpoint);std::ofstream(checkpoint.string()+".expected")<<state(g);std::ofstream(Report/"review-save-path.txt")<<checkpoint.string()<<'\n';
 // Real Purse producer: four resolved drops retain their identities and appearance.
 s=original;s.pillPickups.clear();s.grant({"isaac",ItemKind::Collectible,195});tick(s,1);check(s.pillPickups.size()==4,"ordinary Purse creates four pills");frame(g,renderer,"purse-birth.png");tick(s,35);frame(g,renderer,"purse-drop.png");
 const auto phase=s.pillPickups[0].timing.frame;int other=-1;for(int link:s.arena.rooms[0].passages){const auto &p=s.arena.passages[size_t(link)];if(!p.secret){other=p.rooms[0]==0?p.rooms[1]:p.rooms[0];break;}}
 if(other>=0){s.jumpDebug(other);tick(s,20);check(s.pillPickups[0].timing.frame==phase,"inactive pickup animation frozen");s.jumpDebug(0);tick(s,2);}
 // Actual generated shop stock; the test budget belongs only to this harness.
 Game shop(dir/"shop.save");shop.seedText="6";shop.nextBalancePreset=preset;shop.launch(true);check(shop.run&&shop.error.empty(),shop.error);auto &sh=*shop.run;sh.jumpDebug(sh.arena.shopRoom);tick(sh,2);
 check(sh.shopCardSlot>=0&&!sh.shopCardSold,"natural seed6 card stock");const auto offer=pickup(sh,TemperanceCard);check(offer.shopStock,"real shop actor");sh.moneyCollected=20;const auto price=sh.shopPrice(sh.bloodMachineTuning.cardPrice,sh.shopCardSlot);frame(shop,renderer,"shop-card.png");sh.player.position=offer.position;sh.step({});check(sh.shopCardSold&&sh.pills.held==TemperanceCard&&sh.money()==uint64_t(20-price),"real card purchase pays once");tick(sh,40);check(sh.money()==uint64_t(20-price),"shop cannot charge twice");
 for(float size:{.75f,1.5f}){Game sized(dir/(size<1?"small.save":"large.save"));sized.seedText="2";sized.reviewMedicineModels=true;sized.nextBalancePreset=preset;sized.nextBalancePreset->roomSizeScale=size;sized.launch(true);check(sized.run&&sized.error.empty()&&sized.run->pillPickups.size()==4,"complete fixture at changed size");frame(sized,renderer,size<1?"small.png":"large.png");}
 s=saved;s.dead=true;s.player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&!g.run->pills.held&&g.run->pillPickups.size()==4&&!g.run->pills.known(5),"retry restores normal-health unidentified fixture");
 g.setRoomSize(1.02f);check(g.hasPendingMapChanges(),"map edit staged");g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->player.hp==6,"unrestricted Apply preserves health");check(std::none_of(g.run->pillPickups.begin(),g.run->pillPickups.end(),[](const auto &p){return p.seed>=MedicineModelReviewSeed&&p.seed<MedicineModelReviewSeed+4;}),"Apply ends review fixture");
 models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer:14 models,13 actual colour uses,120-step state equality,swap/drop/rearm,card machine,shop purchase,Purse births,inactive clock,save/retry/Apply,three sizes,unchanged preset\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
