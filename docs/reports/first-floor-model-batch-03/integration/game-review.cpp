#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "items/Items.hpp"
#include "items/CricketHead.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/PedestalGeometry.hpp"
#include <chrono>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-03/integration";
const ItemKey Purse{"isaac",ItemKind::Collectible,195},Skull{"isaac",ItemKind::Collectible,4};
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
void near(float a,float b,const char *why){check(std::abs(a-b)<.0001f,why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const char *name){g.updateCamera(10);const auto before=state(g);BeginDrawing();r.draw(g);shot(name);EndDrawing();check(state(g)==before,"render leaves entire gameplay/preset state unchanged");}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Selected collectible models in the main game");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.reviewCollectibleModels=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);auto &s=*g.run;
  check(s.room==0&&s.machineCollectibles.size()==2&&s.trinketPickups.size()==1&&s.items.empty()&&!s.heldTrinket,"complete three-pickup fixture without granted effects");
  check(s.player.hp==6&&!s.godMode&&!s.debugScenario&&s.stats.duration==0&&g.balancePreset.json()==preset.json(),"normal-health unchanged preset handoff");};
 if(argc==3&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"fresh save required");Game g(argv[2]);fresh(g);g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"exact paused snapshot");CloseWindow();std::cout<<"PASS prepared paused collectible review\n";return 0;}
 const auto dir=std::filesystem::path("/tmp/deathward-collectible-integration")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);Renderer renderer;CollectibleModels models;auto &s=*g.run;const auto original=s;
 const std::array<ItemKey,3> keys{{Purse,WhipWormKey,Skull}};MissionLighting light;Camera3D camera{{3,2.7f,6},{0,.8f,0},{0,1,0},2,CAMERA_ORTHOGRAPHIC};
 for(size_t i=0;i<keys.size();++i){check(models.prepare(keys[i]),"model load");auto b=*models.bounds(keys[i],{0,.8f,0});check(b.min.y>0&&b.max.y<1.4f&&b.max.x-b.min.x<=1.1f&&b.max.z-b.min.z<=1.1f,"bounded collectible at ordinary anchor");
  light.prepare(camera,[](Shader,Shader sh){BeginShaderMode(sh);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader sh,Shader){models.draw(keys[i],{0,.8f,0},1,sh);});
  BeginDrawing();ClearBackground({35,36,39,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();models.draw(keys[i],{0,.8f,0},1,light.actorShader(),light.texture());EndMode3D();shot(("detail-"+std::to_string(i)+".png").c_str());EndDrawing();
 }light.unload();check(!models.prepare({"dw",ItemKind::Collectible,4})&&!models.prepare(CancerKey),"unselected identities remain unmapped");frame(g,renderer,"entry.png");
 auto undrawn=s;for(int i=0;i<240;++i){s.step({});undrawn.step({});if(i%60==0)frame(g,renderer,("idle-"+std::to_string(i)+".png").c_str());}
 check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"240-step exact state and RNG equality");
 const auto walkUntil=[&](Vector3 p,auto done){Input in;in.moveTarget=p;s.step(in);for(int i=0;i<2400&&!done();++i)s.step({});check(done(),"ordinary click/contact collection");Input stop;stop.standStill=true;s.step(stop);};
 s=original;const auto attrs=s.effectivePlayerStats();walkUntil(s.trinketPickups[0].position,[&]{return s.heldTrinket==WhipWormKey;});near(s.effectivePlayerStats().shotSpeed,attrs.shotSpeed+.5f,"rope gives original independent Shot Speed");near(s.effectivePlayerStats().rangeTiles,attrs.rangeTiles,"rope retains range");near(s.effectivePlayerStats().tearsPerSecond,attrs.tearsPerSecond,"rope retains cadence");frame(g,renderer,"rope-collected.png");
 for(int i=0;i<45;++i)s.step({});check(s.dropTrinket()&&!s.heldTrinket,"ordinary drop");near(s.effectivePlayerStats().shotSpeed,attrs.shotSpeed,"drop removes effect");frame(g,renderer,"rope-drop.png");
 const auto dropped=s.trinketPickups.back().position;walkUntil(original.player.position,[&]{return planarDistance(s.player.position,original.player.position)<.6f;});for(int i=0;i<60;++i)s.step({});frame(g,renderer,"rope-ready.png");walkUntil(dropped,[&]{return s.heldTrinket==WhipWormKey;});near(s.effectivePlayerStats().shotSpeed,attrs.shotSpeed+.5f,"recollect does not stack");
 s=original;walkUntil(s.machineCollectibles[0].position,[&]{return s.itemStacks(Purse)==1;});for(int i=0;i<2;++i)s.step({});check(s.pendingPursePills.empty()&&s.pillPickups.size()==4,"case spawns four original pills");frame(g,renderer,"case-pills.png");
 s=original;const float before=primaryPlayerAttack(s,s.player.shotDamage,false).damage;walkUntil(s.machineCollectibles[1].position,[&]{return s.itemStacks(Skull)==1;});near(primaryPlayerAttack(s,s.player.shotDamage,false).damage,cricketHeadDamage(before/CombatHealthUnitsPerSource,1,s.cricketHeadStrength)*CombatHealthUnitsPerSource,"skull applies original damage curve");check(s.itemStacks(Skull)==1&&s.player.hp==6,"once-only skull and normal health");frame(g,renderer,"skull-collected.png");
 g.close();Game restored(dir/"campaign.save");check(restored.run&&restored.paused&&state(restored)==state(g),"exact item/preset resume");
 // Explicit existing pool controls expose producer branches without claiming
 // native selection frequency. These are separate from the user's handoff.
 s=original;s.treasureCollectiblePool=2;int treasure=-1;for(int i=0;i<s.arena.roomCount();++i)if(s.hasSourceTreasure(i)&&s.arena.rooms[size_t(i)].kind==RoomKind::Power){treasure=i;break;}check(treasure>=0,"treasure producer present");s.jumpDebug(treasure);check(s.treasureUpgradeItem(treasure)==4,"supplied Cricket-only pool");frame(g,renderer,"skull-pedestal.png");s.player.position=pedestalGeometry::approach(s.rewardPosition(treasure),{1,0,0},.85f);check(s.collectTreasureUpgrade()&&!s.collectTreasureUpgrade()&&s.itemStacks(Skull)==1,"real pedestal pays once");
 const auto shopCase=[&](int level){Game shopGame(dir/("shop-"+std::to_string(level)+".save"));shopGame.seedText="2";auto supplied=preset;supplied.shopCollectiblePool=3;supplied.shopLevelOverride=level;shopGame.nextBalancePreset=supplied;shopGame.launch(true);check(shopGame.run&&shopGame.error.empty(),"supplied shop generation");return *shopGame.run;};
 s=shopCase(0);s.jumpDebug(s.arena.shopRoom);check(s.shopUpgradeItem==195&&s.shopVariationActive(),"supplied purse shop pool");s.moneyCollected=20;frame(g,renderer,"case-shop.png");const int price=s.shopPrice(s.shopUpgradePrice,s.shopUpgradeSlot);s.player.position=s.shopUpgradePosition();check(s.collectShopUpgrade()&&s.money()==uint64_t(20-price)&&!s.collectShopUpgrade(),"real shop price once");s.step({});check(s.pillPickups.size()==4&&s.itemStacks(Purse)==1,"shop case retains four pills");
 s=shopCase(4);s.jumpDebug(s.arena.shopRoom);s.moneyCollected=99;auto offer=std::find_if(s.upgradedShop.begin(),s.upgradedShop.end(),[](const auto &o){return o.category==8;});check(offer!=s.upgradedShop.end()&&offer->item==195,"upgraded shop collectible producer");frame(g,renderer,"case-upgraded-shop.png");const auto money=s.money();const int upgradedPrice=s.upgradedShopPrice(offer->slot);s.player.position=offer->position;s.collectUpgradedShopItems();check(s.itemStacks(Purse)==1&&s.money()==money-uint64_t(upgradedPrice),"upgraded shop effect and price");
 s.dead=true;s.player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&g.run->items.empty()&&!g.run->heldTrinket&&g.run->machineCollectibles.size()==2&&g.balancePreset.json()==preset.json(),"Retry restores normal-health fixture");
 g.run->grant(Skull);g.setRoomSize(1.01f);check(g.hasPendingMapChanges()&&g.run->machineCollectibles.size()==2,"map edit stays staged");g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->machineCollectibles.empty()&&g.run->trinketPickups.empty()&&g.run->itemStacks(Skull)==1&&g.run->player.hp==6,"Apply resets fixture and retains owned build");
 models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer: all models/producers, contact effects, drop/recollect, prices, exact state/save/retry/Apply and preset\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
