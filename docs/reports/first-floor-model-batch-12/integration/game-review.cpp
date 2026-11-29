#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/PedestalGeometry.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-12/integration";
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name){g.updateCamera(10);const auto before=state(g);const bool paused=g.paused;g.paused=false;BeginDrawing();r.draw(g);shot(name);EndDrawing();g.paused=paused;check(state(g)==before,"render preserves complete state");}
void tick(Simulation &s,int n){for(int i=0;i<n;++i)s.step({});}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1440,900,"Batch12 integrated pedestal and bomb review");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g,float scale=1){g.seedText="2";g.reviewSceneModels=true;g.nextBalancePreset=preset;g.nextBalancePreset->roomSizeScale=scale;g.launch(true);check(g.run&&g.error.empty(),g.error);
  const auto &s=*g.run;check(s.hasSourceTreasure(s.room)&&s.rewardAvailable(s.room),"natural uncollected treasure");check(s.suppliedBombs.size()==2,"two existing-factory supplied test actors");
  check(s.player.hp==6&&s.player.maxHp==6&&s.dynamite==3&&s.money()==0&&s.items.empty()&&!s.godMode&&!s.debugScenario,"normal health/inventory; no preowned effects or god mode");
  check(std::none_of(s.enemies.begin(),s.enemies.end(),[](auto &e){return e.monster==monsterId(809);}),"temporary test suppliers removed");
  if(scale==1)check(g.balancePreset.json()==preset.json(),"all78 preset fields retained");};
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"fresh save required");Game g(argv[2]);fresh(g);g.close();Game loaded(argv[2]);check(loaded.run&&loaded.paused&&state(loaded)==state(g),"exact paused review resume");
  CloseWindow();std::cout<<"PASS fresh natural pedestal, two labelled test bombs, normal health and exact paused resume\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused&&g.hasPendingMapChanges(),"fresh-process review exists and map remains staged");std::ifstream f(std::string(argv[2])+".expected");const std::string expected((std::istreambuf_iterator<char>(f)),{});check(state(g)==expected,"exact complete fresh-process resume");Renderer r;frame(g,r,"fresh-process-resume.png");r.unload();CloseWindow();std::cout<<"PASS fresh-process complete state including carried charge and collected pedestal\n";return 0;
 }
 const auto dir=std::filesystem::path("/tmp/deathward-scene-model-integration")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);Renderer renderer;PedestalModel pedestal;BombModels models;auto &s=*g.run;const auto original=s;const int room=s.room;const auto at=s.rewardPosition(room);frame(g,renderer,"entry.png");
 check(pedestal.prepare(),"stump loads");for(int i=0;i<BombModels::Count;++i)check(models.prepare(BombModels::Slot(i)),"bomb variant loads");
 const auto fit=[&](Simulation &run){int count=0;PedestalModel::visit(run,[&](Vector3 p){auto b=pedestal.bounds(p);check(b.min.x>=p.x-1&&b.max.x<=p.x+1&&b.min.z>=p.z-1&&b.max.z<=p.z+1&&b.min.y>=-.001f&&b.max.y<=.701f,"stump inside existing pedestal prism");++count;});check(count>0,"visible pedestal coverage");
  BombModels::visit(run,[&](auto i){check(models.ready(i.slot),"variant ready");const auto b=models.bounds(i);check(b.min.y>=-.001f&&b.max.x-b.min.x<1.3f&&b.max.z-b.min.z<1.3f,"bounded grounded bomb body");const auto fuse=BombModels::fuse(i);check(fuse.y>=b.min.y&&fuse.y<=b.max.y+.001f,"spark at model fuse");});};fit(s);
 auto undrawn=s;for(int i=0;i<120;++i){s.step({});undrawn.step({});if(i%30==0)frame(g,renderer,"idle.png");}check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"120-step rendered/undrawn equality");
 check(s.suppliedBombs.size()==2&&s.suppliedBombs[0].charge.age==0&&s.suppliedBombs[1].charge.age==0,"unlit test stock does not start fuse");s=original;
 // The normal reward still admits through actual movement/contact, and leaves
 // the same solid pedestal behind after acquisition.
 Input walk;walk.moveTarget=at;s.step(walk);for(int i=0;i<2400&&s.rewardAvailable(room);++i)s.step({});check(!s.rewardAvailable(room)&&s.rooms[size_t(room)].rewardTaken&&s.powerUpsTaken==1,"walk collects actual treasure once");
 check(!s.arena.blocked(s.player.position,.48f)&&s.arena.blocked(at,.48f),"player remains outside solid spent pedestal");frame(g,renderer,"pedestal-collected.png");const auto collected=s;
 const auto bombId=s.suppliedBombs.front().id;const auto bombAt=s.suppliedBombs.front().charge.position;
 walk.moveTarget=add(bombAt,{0,.67f,0});s.step(walk);for(int i=0;i<2400&&!s.carriedBomb();++i)s.step({});check(s.carriedBomb()&&s.carriedBomb()->id==bombId,"walking automatically takes supplied bomb");
 const float fuseAge=s.carriedBomb()->charge.age;const int ammo=s.dynamite;frame(g,renderer,"carried.png");fit(s);
 g.setRoomSize(1.01f);g.close();Game saved(dir/"campaign.save");check(saved.run&&state(saved)==state(g),"same-build carried fuse/pedestal/staged-map save");
 const auto checkpoint=dir/"carried.save";std::filesystem::copy_file(dir/"campaign.save",checkpoint);std::ofstream(checkpoint.string()+".expected")<<state(g);std::ofstream(Report/"review-save-path.txt")<<checkpoint.string()<<'\n';
 // Existing fire input throws the held charge and retains its active fuse.
 Input fire;fire.fire=true;fire.aimDirection={1,0,0};fire.aim=add(s.player.position,{7,0,0});const auto shots=s.stats.shots;s.step(fire);check(!s.carriedBomb()&&s.suppliedBombs.front().state==SuppliedBombState::Thrown&&s.suppliedBombs.front().charge.age>fuseAge&&s.dynamite==ammo&&s.stats.shots==shots,"throw preserves fuse and inventory");tick(s,8);frame(g,renderer,"thrown.png");
 s.player.position=original.player.position;const auto explosions=s.stats.explosions;tick(s,190);check(s.stats.explosions==explosions+1&&s.suppliedBombs.size()==1&&!s.dead,"supplied blast once and body disappears");frame(g,renderer,"detonated.png");
 s.jumpDebug(0);s.jumpDebug(room);check(!s.rewardAvailable(room)&&s.suppliedBombs.size()==1,"spent pedestal and unused stock persist on revisit");
 s=collected;s.player.position=add(s.suppliedBombs.front().charge.position,{0,.67f,0});tick(s,1);check(s.carriedBomb(),"second branch takes bomb");Input place;place.placeDynamite=true;s.step(place);check(!s.carriedBomb()&&s.suppliedBombs.front().state==SuppliedBombState::Thrown&&s.suppliedBombs.front().charge.settled&&s.dynamite==ammo,"ordinary place input uses held bomb");
 // Explicit test-only actors cover every physical body plus the paths that
 // must remain effects-only. No ordinary encounter is broadened.
 s=original;s.suppliedBombs.clear();std::vector<Vector3> clear;
 for(auto [x,z]:s.arena.floorCells){Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};if(s.arena.roomAt(p)!=room||s.arena.blocked(p,.6f)||planarDistance(p,at)<2.5f)continue;if(std::any_of(clear.begin(),clear.end(),[&](auto q){return planarDistance(p,q)<3;}))continue;clear.push_back(p);if(clear.size()==8)break;}
 check(clear.size()>=8,"eight safe fixture positions");s.player.position=clear.back();
 const auto owner=s.spawnMonster(monsterId(69),clear[7]);check(owner,"test bomb owner admitted");s.findEnemy(owner)->cooldown=1000;
 for(int i=0;i<4;++i){const char *profiles[]{"normal","hot","sad","brimstone"};check(s.throwEnemyBomb(profiles[i],owner,clear[size_t(i)],{},true),"actual configured bomb factory");s.enemyBombs.back().charge.position.y=.18f;s.enemyBombs.back().charge.settled=true;}
 check(s.spawnBagBomb(clear[4],5,42),"actual red Super Troll factory");
 Hazard charge;charge.kind=HazardKind::BossCharge;charge.position=charge.origin=clear[5];charge.position.y=.18f;charge.settled=true;charge.delay=3;s.hazards.push_back(charge);
 fit(s);std::array<int,BombModels::Count> slots{};BombModels::visit(s,[&](auto i){++slots[i.slot];});check(std::all_of(slots.begin(),slots.end(),[](int n){return n>0;}),"all five bomb styles and boss body visited");frame(g,renderer,"payloads.png");
 auto physical=0;BombModels::visit(s,[&](auto){++physical;});auto other=s;for(auto &b:other.enemyBombs){b.detonated=true;b.effectAge=.2f;}auto effects=0;BombModels::visit(other,[&](auto){++effects;});check(physical==6&&effects==1,"detonated enemy payloads emit no physical bodies");
 for(auto &b:other.enemyBombs){b.detonated=false;b.blastMarker=true;}effects=0;BombModels::visit(other,[&](auto){++effects;});check(effects==1,"delayed markers emit no physical bodies");
 auto noRender=s;for(int i=0;i<120;++i){s.step({});noRender.step({});if(i%30==0)frame(g,renderer,"payload-lifecycle.png");}check(state(g)==encodeExpedition(noRender,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"120-step mixed bomb rendering preserves exact physics/RNG/effects");
 // Existing webs remain unchanged in their natural room.
 s=original;s.jumpDebug(s.arena.sacrificeRoom);frame(g,renderer,"retained-web.png");
 for(float size:{.75f,1.5f}){Game sized(dir/(size<1?"small.save":"large.save"));fresh(sized,size);fit(*sized.run);frame(sized,renderer,size<1?"small.png":"large.png");}
 s.dead=true;s.player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&g.run->suppliedBombs.size()==2&&g.run->rewardAvailable(g.run->room),"retry restores review at normal health");g.setRoomSize(1.02f);check(g.hasPendingMapChanges(),"resize staged");g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->suppliedBombs.empty()&&g.run->player.hp==6,"Apply ends fixture without blocking resize");
 pedestal.unload();models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game: six models; collision, treasure pickup, supplied walk/take/throw/place/explosion, enemy payload/boss selectors,240 rendered/undrawn steps, save/revisit/retry/Apply, three sizes, retained web and complete preset\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
