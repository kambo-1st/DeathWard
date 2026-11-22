#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "items/Items.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/PedestalGeometry.hpp"
#include <chrono>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-05/integration";
const ItemKey Bogo{"isaac",ItemKind::Collectible,250},Breakfast{"isaac",ItemKind::Collectible,25},Sale{"isaac",ItemKind::Collectible,64};
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const char *name){g.updateCamera(10);const auto before=state(g);BeginDrawing();r.draw(g);shot(name);EndDrawing();check(state(g)==before,"render leaves complete gameplay/RNG/preset state unchanged");}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"TNT, tonic and register models in the main game");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.reviewSupplyModels=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);const auto &s=*g.run;
  check(s.room==0&&s.machineCollectibles.size()==3&&s.items.empty()&&s.player.hp==6&&s.player.maxHp==6&&s.money()==0&&s.dynamite==3&&!s.godMode&&!s.debugScenario,"three normal-health test pickups without granted effects or currency");
  check(g.balancePreset.json()==preset.json(),"complete unchanged accepted preset");};
 if(argc==3&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"fresh save required");Game g(argv[2]);fresh(g);g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"exact paused snapshot");CloseWindow();std::cout<<"PASS prepared paused supply-model review\n";return 0;}
 const auto dir=std::filesystem::path("/tmp/deathward-supply-model-integration")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);Renderer renderer;CollectibleModels models;auto &s=*g.run;const auto original=s;
 const std::array<ItemKey,3> keys{{Bogo,Breakfast,Sale}};MissionLighting light;Camera3D camera{{3,2.7f,6},{0,.8f,0},{0,1,0},2,CAMERA_ORTHOGRAPHIC};
 for(size_t i=0;i<keys.size();++i){check(models.prepare(keys[i]),"selected model load");const auto b=*models.bounds(keys[i],{0,.8f,0});check(b.min.y>.2f&&b.max.y<1.4f&&b.max.x-b.min.x<1.15f&&b.max.z-b.min.z<1.15f,"bounded collectible at ordinary anchor");
  light.prepare(camera,[](Shader,Shader sh){BeginShaderMode(sh);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader sh,Shader){models.draw(keys[i],{0,.8f,0},1,sh);});
  BeginDrawing();ClearBackground({35,36,39,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();models.draw(keys[i],{0,.8f,0},1,light.actorShader(),light.texture());EndMode3D();shot(("detail-"+std::to_string(i)+".png").c_str());EndDrawing();
 }light.unload();check(!models.prepare({"dw",ItemKind::Collectible,25})&&!models.prepare({"isaac",ItemKind::Collectible,26})&&!models.prepare(CancerKey),"unselected identities remain unmapped");frame(g,renderer,"entry.png");
 auto undrawn=s;for(int i=0;i<240;++i){s.step({});undrawn.step({});if(i%60==0){const auto before=state(g);BeginDrawing();renderer.draw(g);EndDrawing();check(before==state(g),"idle render state equality");}}
 check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"240-step exact rendered/undrawn state and RNG equality");
 const auto walkUntil=[&](Vector3 p,auto done){Input in;in.moveTarget=p;s.step(in);for(int i=0;i<2400&&!done();++i)s.step({});check(done(),"ordinary click/contact acquisition");Input stop;stop.standStill=true;s.step(stop);};
 s=original;s.player.hp=3;s.grant({"isaac",ItemKind::Collectible,45});const auto active=*s.activeItem;const auto pace=s.player.walkingSpeed();const auto damage=s.effectivePlayerStats().damage;
 walkUntil(original.machineCollectibles[1].position,[&]{return s.itemStacks(Breakfast)==1;});check(s.player.maxHp==8&&s.player.hp==7&&s.activeItem->item==active.item&&s.activeItem->charge==active.charge,"tonic retains max-red2/heal4 and active slot");check(s.player.walkingSpeed()==pace&&s.effectivePlayerStats().damage==damage,"tonic retains movement and damage");frame(g,renderer,"tonic-collected.png");
 s=original;check(s.spawnOrdinaryBomb(original.machineCollectibles[1].position,1,0x42504d31,true),"existing single bomb admitted");const auto beforeIndex=s.bombPickups.size()-1;
 walkUntil(original.machineCollectibles[0].position,[&]{return s.itemStacks(Bogo)==1;});check(s.bombPickups[beforeIndex].sourceSubtype==1&&s.shopPrice(15,-1)==15,"BOGO preserves existing birth and prices");
 check(s.spawnOrdinaryBomb(original.player.position,1,0x42504d32,true)&&s.bombPickups.back().sourceSubtype==2,"new ordinary birth becomes double");const int dynamite=s.dynamite;frame(g,renderer,"new-double.png");walkUntil(original.player.position,[&]{return s.dynamite==dynamite+2;});for(int i=0;i<60;++i)s.step({});check(s.dynamite==dynamite+2&&s.itemStacks(Bogo)==1,"new double pays exactly twice once");
 s=original;walkUntil(original.machineCollectibles[2].position,[&]{return s.itemStacks(Sale)==1;});check(s.shopPrice(15,-1)==7&&s.shopPrice(5,-1)==3&&s.player.hp==6&&s.player.maxHp==6,"register gives ordinary price reductions without health change");frame(g,renderer,"sale-collected.png");
 walkUntil(original.machineCollectibles[0].position,[&]{return s.itemStacks(Bogo)==1;});walkUntil(original.machineCollectibles[1].position,[&]{return s.itemStacks(Breakfast)==1;});check(s.machineCollectibles.empty()&&s.player.hp==8&&s.player.maxHp==8,"all three acquire once");const auto owned=s;
 g.close();Game restored(dir/"campaign.save");check(restored.run&&restored.paused&&state(restored)==state(g),"exact same-build items/health/RNG/preset resume");
 // Existing fixed offering/level controls expose both supported shop consumers.
 // These supplied branches are not native random-selection acceptance.
 for(int pool:{0,2})for(int level:{0,4}){Game shopGame(dir/("shop-"+std::to_string(pool)+'-'+std::to_string(level)+".save"));shopGame.seedText="2";auto supplied=preset;supplied.shopCollectiblePool=pool;supplied.shopLevelOverride=level;shopGame.nextBalancePreset=supplied;shopGame.launch(true);check(shopGame.run&&shopGame.error.empty(),"supplied shop generation");s=*shopGame.run;s.jumpDebug(s.arena.shopRoom);s.moneyCollected=99;const int item=pool?250:64;int price=0;Vector3 at{};
  if(level==0){check(s.shopUpgradeItem==item&&s.shopVariationActive(),"ordinary selected shop offering");price=s.shopPrice(s.shopUpgradePrice,s.shopUpgradeSlot);at=s.shopUpgradePosition();}
  else{const auto offer=std::find_if(s.upgradedShop.begin(),s.upgradedShop.end(),[](const auto &o){return o.category==8;});check(offer!=s.upgradedShop.end()&&offer->item==item,"upgraded selected offering");price=s.upgradedShopPrice(offer->slot);at=offer->position;}
  const std::string name=(pool?"bogo":"sale")+std::string(level?"-upgraded-shop.png":"-shop.png");for(int n=0;n<16;++n){auto view=add(at,rotateY({3,0,0},n*Pi/8));view.y=.85f;if(s.arena.roomAt(view)==s.room&&!s.arena.blocked(view,.48f)){s.player.position=view;break;}}frame(g,renderer,name.c_str());s.player.position=at;const auto money=s.money();
  if(level==0)check(s.collectShopUpgrade()&&!s.collectShopUpgrade(),"ordinary exact once-only purchase");else s.collectUpgradedShopItems();
  check(s.itemStacks(pool?Bogo:Sale)==1&&s.money()==money-uint64_t(price),"real item purchase charges original price once");
 }
 // Supply Breakfast through the existing boss reward setting; assert the
 // combat/pedestal gate before using the harness clear to expose the reward.
 s=original;s.bossRewardItem=25;s.jumpDebug(s.finalRoom());check(s.hasSourceBoss(s.room)&&!s.arena.bossRewardPedestal&&!s.rewardAvailable(s.room)&&!s.collectTreasureUpgrade(),"boss combat gate retained");const auto bossEntry=s.player.position;s.player.position=pedestalGeometry::approach(s.rewardPosition(s.room),{1,0,0},.85f);frame(g,renderer,"boss-before-reward.png");s.player.position=bossEntry;s.clearRoomDebug();s.step({});check(s.arena.bossRewardPedestal&&s.rewardAvailable(s.room)&&s.treasureUpgradeItem(s.room)==25,"existing boss reward admission");s.player.position=pedestalGeometry::approach(s.rewardPosition(s.room),{1,0,0},.85f);frame(g,renderer,"tonic-boss-pedestal.png");check(s.collectTreasureUpgrade()&&!s.collectTreasureUpgrade()&&s.itemStacks(Breakfast)==1&&s.player.maxHp==8,"once-only real boss pedestal collection");
 s=owned;s.dead=true;s.player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&g.run->player.maxHp==6&&g.run->items.empty()&&g.run->machineCollectibles.size()==3&&g.balancePreset.json()==preset.json(),"Retry restores normal-health review and preset");
 g.run->grant(Breakfast);g.run->grant(Bogo);g.run->grant(Sale);g.setRoomSize(1.01f);check(g.hasPendingMapChanges()&&g.run->machineCollectibles.size()==3,"map change stays staged");g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->machineCollectibles.empty()&&g.run->player.maxHp==8&&g.run->itemStacks(Bogo)==1&&g.run->itemStacks(Sale)==1,"Apply clears fixture pickups and retains owned build");
 models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer: models,240-step state equality, real pickups/health/birth doubling/discounts, four shop paths, boss reward gate/pedestal, exact save/retry/Apply/preset\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
