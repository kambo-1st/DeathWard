#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "items/Items.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/PedestalGeometry.hpp"
#include <chrono>
#include <iostream>
#include <tuple>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-06/integration";
ItemKey key(int id){return {"isaac",ItemKind::Collectible,uint32_t(id)};}
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
auto healthState(const Player &p){const auto h=p.sourceHealth();return std::make_tuple(h.maxRed,h.red,h.soul,h.eternal,h.golden,h.bone,h.broken,h.rotten,h.blackMask,h.boneMask);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const char *name){g.updateCamera(10);const auto before=state(g);BeginDrawing();r.draw(g);shot(name);EndDrawing();check(state(g)==before,"render leaves complete gameplay/RNG/preset state unchanged");}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Seven provision and medical models in the main game");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.reviewProvisionModels=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);const auto &s=*g.run;
  check(s.room==0&&s.machineCollectibles.size()==7&&s.items.empty()&&s.player.hp==6&&s.player.maxHp==6&&s.money()==0&&s.dynamite==3&&!s.godMode&&!s.debugScenario,"seven normal-health test pickups without granted effects or currency");
  check(g.balancePreset.json()==preset.json(),"complete unchanged accepted preset");};
 if(argc==3&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"fresh save required");Game g(argv[2]);fresh(g);g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"exact paused snapshot");CloseWindow();std::cout<<"PASS prepared paused provision-model review\n";return 0;}
 const auto dir=std::filesystem::path("/tmp/deathward-provision-model-integration")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);Renderer renderer;CollectibleModels models;auto &s=*g.run;const auto original=s;
 const std::array<ItemKey,7> keys{{key(22),key(23),key(24),key(26),key(119),key(135),key(45)}};MissionLighting light;Camera3D camera{{3,2.7f,6},{0,.8f,0},{0,1,0},2,CAMERA_ORTHOGRAPHIC};
 for(size_t i=0;i<keys.size();++i){check(models.prepare(keys[i]),"selected model load");const auto b=*models.bounds(keys[i],{0,.8f,0});check(b.min.y>.2f&&b.max.y<1.4f&&b.max.x-b.min.x<1.15f&&b.max.z-b.min.z<1.15f,"bounded collectible at ordinary anchor");
  light.prepare(camera,[](Shader,Shader sh){BeginShaderMode(sh);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader sh,Shader){models.draw(keys[i],{0,.8f,0},1,sh);});
  BeginDrawing();ClearBackground({35,36,39,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();models.draw(keys[i],{0,.8f,0},1,light.actorShader(),light.texture());EndMode3D();shot(("detail-"+std::to_string(i)+".png").c_str());EndDrawing();
 }light.unload();check(!models.prepare({"dw",ItemKind::Collectible,25})&&!models.prepare({"isaac",ItemKind::Collectible,58})&&!models.prepare(CancerKey),"unselected identities remain unmapped");frame(g,renderer,"entry.png");
 auto undrawn=s;for(int i=0;i<240;++i){s.step({});undrawn.step({});if(i%60==0){const auto before=state(g);BeginDrawing();renderer.draw(g);EndDrawing();check(before==state(g),"idle render state equality");}}
 check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"240-step exact rendered/undrawn state and RNG equality");

 const auto walkUntil=[&](Vector3 p,auto done){Input in;in.moveTarget=p;s.step(in);for(int i=0;i<2400&&!done();++i)s.step({});check(done(),"ordinary click/contact acquisition");Input stop;stop.standStill=true;s.step(stop);};
 // Isolate each admitted offering to measure its effect, using real walking
 // and collection. This does not change ordinary selection/pool frequency.
 for(int i=0;i<4;++i){s=original;s.machineCollectibles={original.machineCollectibles[i]};s.player.hp=3;s.grant(YumHeartKey);s.activeItem->charge=2;
  const auto active=*s.activeItem;const auto pace=s.player.walkingSpeed();const auto damage=s.effectivePlayerStats().damage;
  walkUntil(original.machineCollectibles[i].position,[&]{return s.itemStacks(keys[i])==1;});
  check(s.player.maxHp==8&&s.player.hp==7&&s.activeItem==active,"food retains max-red2/heal4 and active charge");
  check(s.player.walkingSpeed()==pace&&s.effectivePlayerStats().damage==damage,"food preserves pace and damage");
  for(int n=0;n<60;++n)s.step({});check(s.itemStacks(keys[i])==1&&s.player.hp==7,"once-only food collection");
 }
 s=original;s.machineCollectibles={original.machineCollectibles[4]};s.player.hp=1;const float speed=s.effectivePlayerStats().speed;
 walkUntil(original.machineCollectibles[4].position,[&]{return s.itemStacks(key(119))==1;});
 check(s.player.maxHp==8&&s.player.hp==8&&std::abs(s.effectivePlayerStats().speed-(speed+.3f))<1e-5,"Blood Bag retains capacity, healing and Speed");frame(g,renderer,"blood-collected.png");
 s=original;s.machineCollectibles={original.machineCollectibles[5],original.machineCollectibles[6]};
 walkUntil(original.machineCollectibles[5].position,[&]{return s.activeItem&&s.activeItem->item==IvBagKey;});check(s.activeItem->charge==0&&s.player.hp==6,"IV pickup retains zero-capacity active behavior");
 Input use;use.useActive=true;s.step(use);check(s.player.hp==5&&s.ivBagCooldown>0,"real IV activation costs existing half-heart");
 for(int n=0;n<60;++n)s.step(use);check(s.player.hp==5,"held active input never repeats");check(!s.moneyPickups.empty()||!s.pendingBloodRewards.empty()||s.money()>0,"ordinary IV coin payout");s.step({});
 walkUntil(original.machineCollectibles[6].position,[&]{return s.activeItem&&s.activeItem->item==YumHeartKey;});
 check(s.activeItem->charge==activeCapacity(YumHeartKey)&&s.itemStacks(IvBagKey)==0,"Yum swaps the IV active and arrives charged");
 auto ivDrop=std::find_if(s.machineCollectibles.begin(),s.machineCollectibles.end(),[](const auto &v){return v.item==135;});check(ivDrop!=s.machineCollectibles.end()&&ivDrop->charge==0&&ivDrop->contactBlocked,"outgoing IV retains charge/contact gate");
 const auto dropAt=ivDrop->position;s.player.hp=3;s.step(use);check(s.player.hp==5&&s.activeItem->charge==0,"Yum real use heals one heart and spends charge");
 for(int n=0;n<60;++n)s.step(use);check(s.activeItem->item==YumHeartKey&&s.player.hp==5,"standing on swapped active never loops");s.step({});frame(g,renderer,"iv-dropped.png");
 const auto spentYum=s;g.close();Game restored(dir/"campaign.save");check(restored.run&&restored.paused&&state(restored)==state(g),"exact save/resume includes spent active, dropped item, payout/RNG and preset");
 walkUntil(original.player.position,[&]{return planarDistance(s.player.position,original.player.position)<.7f;});
 walkUntil(dropAt,[&]{return s.activeItem&&s.activeItem->item==IvBagKey;});
 check(s.itemStacks(YumHeartKey)==0&&s.machineCollectibles.size()==1&&s.machineCollectibles[0].item==45&&s.machineCollectibles[0].charge==0,"recollect IV leaves spent Yum flask with its charge");frame(g,renderer,"yum-dropped.png");
 // Existing source treasure consumer and dropped-active pedestal rendering.
 s=original;s.machineCollectibles.clear();s.treasureCollectiblePool=4;int treasure=-1;for(int i=0;i<s.arena.roomCount();++i)if(s.hasSourceTreasure(i)&&!s.hasSourceBoss(i)){treasure=i;break;}check(treasure>=0,"treasure site");
 s.jumpDebug(treasure);check(s.treasureUpgradeItem(treasure)==45&&s.rewardAvailable(treasure),"existing Yum offering");
 s.player.position=pedestalGeometry::approach(s.rewardPosition(treasure),{1,0,0},.85f);frame(g,renderer,"yum-treasure.png");
 s.grant(IvBagKey);check(s.collectTreasureUpgrade()&&s.activeItem->item==YumHeartKey&&!s.collectTreasureUpgrade(),"real pedestal swap admitted once");
 check(s.rooms[treasure].droppedActive&&s.rooms[treasure].droppedActive->item==IvBagKey&&s.treasureUpgradeItem(treasure)==135,"pedestal now displays dropped infusion bottle");frame(g,renderer,"iv-pedestal.png");
 s=spentYum;
 s.dead=true;s.player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&g.run->player.maxHp==6&&g.run->items.empty()&&g.run->machineCollectibles.size()==7&&g.balancePreset.json()==preset.json(),"Retry restores seven pickups, normal health and complete preset");
 for(int n=0;n<5;++n)g.run->grant(keys[n]);g.run->grant(YumHeartKey);g.run->activeItem->charge=0;const auto effects=g.run->items;const auto active=g.run->activeItem;const auto health=healthState(g.run->player);
 g.setRoomSize(1.01f);check(g.hasPendingMapChanges()&&g.run->items==effects,"resize remains staged");g.applyMapChanges();
 check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->machineCollectibles.empty()&&g.run->items==effects&&g.run->activeItem==active&&healthState(g.run->player)==health,"Apply clears fixture pickups, preserving owned build/active/health");
 g.close();Game appliedSave(dir/"campaign.save");check(appliedSave.run&&state(appliedSave)==state(g),"all passive effects/spent active and applied preset resume exactly");
 models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer: seven models,240-step exact state equality, food/Blood effects, IV/Yum use+swap+drop, treasure/dropped-active consumers, exact save/retry/Apply/preset\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
