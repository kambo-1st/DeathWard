#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "items/Items.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/PedestalGeometry.hpp"
#include <chrono>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-07/integration";
ItemKey key(int id){return {"isaac",ItemKind::Collectible,uint32_t(id)};}
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
void near(float a,float b,const char *why){check(std::abs(a-b)<.00005f,why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const char *name){g.updateCamera(10);const auto before=state(g);BeginDrawing();r.draw(g);shot(name);EndDrawing();check(state(g)==before,"render leaves complete gameplay/RNG/preset state unchanged");}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Final six collectible models in the main game");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.reviewFinalModels=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);const auto &s=*g.run;
  check(s.room==0&&s.machineCollectibles.size()==5&&s.trinketPickups.size()==1&&s.items.empty()&&!s.heldTrinket&&s.player.hp==6&&s.player.maxHp==6&&s.money()==0&&s.dynamite==3&&!s.godMode&&!s.debugScenario,"six normal-health test pickups without granted effects or currency");
  check(g.balancePreset.json()==preset.json(),"complete unchanged accepted preset");};
 if(argc==3&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"fresh save required");Game g(argv[2]);fresh(g);g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"exact paused snapshot");CloseWindow();std::cout<<"PASS prepared paused final-six model review\n";return 0;}
 const auto dir=std::filesystem::path("/tmp/deathward-final-model-integration")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);Renderer renderer;CollectibleModels models;auto &s=*g.run;const auto original=s;
 const std::array<ItemKey,6> keys{{key(1),BookOfShadowsKey,key(255),key(32),key(196),CancerKey}};MissionLighting light;Camera3D camera{{3,2.7f,6},{0,.8f,0},{0,1,0},2,CAMERA_ORTHOGRAPHIC};
 for(size_t i=0;i<keys.size();++i){check(models.prepare(keys[i]),"selected model load");const auto b=*models.bounds(keys[i],{0,.8f,0});check(b.min.y>.2f&&b.max.y<1.6f&&b.max.x-b.min.x<1.15f&&b.max.z-b.min.z<1.15f,"bounded collectible at ordinary anchor");
  light.prepare(camera,[](Shader,Shader sh){BeginShaderMode(sh);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader sh,Shader){models.draw(keys[i],{0,.8f,0},1,sh);});
  BeginDrawing();ClearBackground({35,36,39,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();models.draw(keys[i],{0,.8f,0},1,light.actorShader(),light.texture());EndMode3D();shot(("detail-"+std::to_string(i)+".png").c_str());EndDrawing();
 }light.unload();check(!models.prepare({"dw",ItemKind::Collectible,1})&&!models.prepare({"isaac",ItemKind::Collectible,39})&&!models.prepare({"isaac",ItemKind::Trinket,1}),"package and collectible/trinket identities remain separate");frame(g,renderer,"entry.png");
 auto undrawn=s;for(int i=0;i<240;++i){s.step({});undrawn.step({});if(i%60==0){const auto before=state(g);BeginDrawing();renderer.draw(g);EndDrawing();check(before==state(g),"idle render state equality");}}
 check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"240-step exact rendered/undrawn state and RNG equality");
 const auto walkUntil=[&](Vector3 p,auto done){Input in;in.moveTarget=p;s.step(in);for(int i=0;i<2400&&!done();++i)s.step({});check(done(),"ordinary click/contact acquisition");Input stop;stop.standStill=true;s.step(stop);};
 // Real contact collection of each passive, compared to its pre-existing effect.
 for(int index:{0,2,3,4}){s=original;s.machineCollectibles={original.machineCollectibles[index]};s.trinketPickups.clear();auto expected=original;expected.grant(keys[index]);
  const auto base=s.effectivePlayerStats();const auto pace=s.player.walkingSpeed();
  walkUntil(original.machineCollectibles[index].position,[&]{return s.itemStacks(keys[index])==1;});
  const auto actual=s.effectivePlayerStats(),reference=expected.effectivePlayerStats();
  near(actual.tearsPerSecond,reference.tearsPerSecond,"passive Tears effect unchanged");near(actual.shotSpeed,reference.shotSpeed,"passive Shot Speed effect unchanged");
  check(actual.tearsPerSecond>base.tearsPerSecond&&actual.damage==base.damage&&actual.rangeTiles==base.rangeTiles&&s.player.walkingSpeed()==pace&&s.player.hp==6&&s.player.maxHp==6,"selected stat gifts preserve damage/range/walking/red health");
  if(index==4){check(s.heartPickups.size()+s.pendingSqueezyHearts.size()==2&&s.player.sourceHealth().soul==0,"rabbit queues two physical soul hearts without direct healing");
   for(int n=0;n<180;++n)s.step({});frame(g,renderer,"squeezy-hearts.png");const auto hearts=s.heartPickups;check(hearts.size()==2,"both soul hearts admitted");
   for(const auto &h:hearts)walkUntil(h.position,[&]{return planarDistance(s.player.position,h.position)<.5f;});
   check(s.player.sourceHealth().soul==4&&s.player.hp==6,"two ordinary heart pickups heal four soul half-units");
  }
  check(s.itemStacks(keys[index])==1,"once-only passive acquisition");
 }
 s=original;s.machineCollectibles={original.machineCollectibles[1]};s.trinketPickups.clear();
 walkUntil(original.machineCollectibles[1].position,[&]{return s.activeItem&&s.activeItem->item==BookOfShadowsKey;});check(s.activeItem->charge==3,"ward arrives with existing full Book charge");
 Input use;use.useActive=true;s.step(use);check(s.activeItem->charge==0&&s.bookProtectionRemaining>9.9f&&!s.takeHeartDamage(1),"real ward activation consumes charge and protects");
 for(int n=0;n<60;++n)s.step(use);check(s.activeItem->charge==0&&s.bookProtectionRemaining<10&&s.player.hp==6,"held active input does not retrigger");s.step({});frame(g,renderer,"ward-active.png");
 g.close();Game activeSave(dir/"campaign.save");check(activeSave.run&&activeSave.paused&&state(activeSave)==state(g),"exact same-build active timer/charge/preset resume");
 // Existing active swap producer: drop the spent Book through ordinary contact.
 s.machineCollectibles.push_back({original.player.position,0,45,4});walkUntil(original.player.position,[&]{return s.activeItem&&s.activeItem->item==YumHeartKey;});
 check(s.machineCollectibles.size()==1&&s.machineCollectibles[0].item==58&&s.machineCollectibles[0].charge==0&&s.machineCollectibles[0].contactBlocked,"spent Book appears as ward scroll on active swap");frame(g,renderer,"ward-dropped.png");
 const auto drop=s.machineCollectibles[0].position;
 walkUntil(original.machineCollectibles[1].position,[&]{return planarDistance(s.player.position,original.machineCollectibles[1].position)<.5f;});
 walkUntil(drop,[&]{return s.activeItem&&s.activeItem->item==BookOfShadowsKey;});check(s.activeItem->charge==0,"recollected ward retains spent charge");
 s=original;s.machineCollectibles.clear();const float baseRate=s.effectivePlayerStats().tearsPerSecond;
 walkUntil(original.trinketPickups[0].position,[&]{return s.heldTrinket==CancerKey;});near(s.effectivePlayerStats().tearsPerSecond,baseRate+1,"held crab retains Cancer bonus");check(s.itemStacks(CancerKey)==0,"trinket does not become passive collectible");
 for(int n=0;n<70;++n)s.step({});Input dropInput;dropInput.dropTrinket=true;s.step(dropInput);check(!s.heldTrinket&&s.trinketPickups.size()==1&&s.trinketPickups[0].contactBlocked,"real trinket drop has contact gate");near(s.effectivePlayerStats().tearsPerSecond,baseRate,"drop removes held effect");
 for(int n=0;n<120;++n)s.step(dropInput);check(!s.heldTrinket&&s.trinketPickups.size()==1,"holding drop and standing on crab does not loop");s.step({});frame(g,renderer,"crab-dropped.png");
 const auto crab=s.trinketPickups[0].position;
 walkUntil(original.player.position,[&]{return planarDistance(s.player.position,original.player.position)<.5f;});
 walkUntil(crab,[&]{return s.heldTrinket==CancerKey;});near(s.effectivePlayerStats().tearsPerSecond,baseRate+1,"recollect exactly one Cancer bonus");
 check(s.spawnTrinket(original.player.position,WhipWormKey,0x57484950,true),"existing alternate trinket for swap");walkUntil(original.player.position,[&]{return s.heldTrinket==WhipWormKey;});
 check(std::any_of(s.trinketPickups.begin(),s.trinketPickups.end(),[](const auto &p){return p.item==CancerKey&&p.contactBlocked;}),"swapped Cancer retains original identity");frame(g,renderer,"crab-swapped.png");
 // Supported source treasure/dropped-active and boss-reward consumers.
 s=original;s.machineCollectibles.clear();s.trinketPickups.clear();s.treasureCollectiblePool=6;int treasure=-1;for(int i=0;i<s.arena.roomCount();++i)if(s.hasSourceTreasure(i)&&!s.hasSourceBoss(i)){treasure=i;break;}check(treasure>=0,"treasure site");
 s.jumpDebug(treasure);check(s.treasureUpgradeItem(treasure)==58&&s.rewardAvailable(treasure),"existing Book-only treasure choice");s.player.position=pedestalGeometry::approach(s.rewardPosition(treasure),{1,0,0},.85f);frame(g,renderer,"ward-treasure.png");
 s.grant(YumHeartKey);check(s.collectTreasureUpgrade()&&s.activeItem->item==BookOfShadowsKey&&!s.collectTreasureUpgrade(),"ordinary Book pedestal swap once");s.player.position=add(s.rewardPosition(treasure),{0,.85f,4});s.collectTreasureUpgrade();s.player.position=pedestalGeometry::approach(s.rewardPosition(treasure),{1,0,0},.85f);
 check(s.collectTreasureUpgrade()&&s.treasureUpgradeItem(treasure)==58,"Book now displayed as dropped pedestal active");frame(g,renderer,"ward-pedestal.png");
 s=original;s.machineCollectibles.clear();s.trinketPickups.clear();s.bossRewardItem=255;s.jumpDebug(s.finalRoom());s.clearRoomDebug();s.step({});check(s.rewardAvailable(s.room)&&s.treasureUpgradeItem(s.room)==255,"Screw existing boss reward");s.player.position=pedestalGeometry::approach(s.rewardPosition(s.room),{1,0,0},.85f);frame(g,renderer,"bolt-boss-reward.png");check(s.collectTreasureUpgrade()&&s.itemStacks(key(255))==1,"ordinary boss pedestal grants Screw once");
 s=original;s.dead=true;s.player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&g.run->items.empty()&&!g.run->heldTrinket&&g.run->machineCollectibles.size()==5&&g.run->trinketPickups.size()==1&&g.balancePreset.json()==preset.json(),"Retry restores six pickups, health and preset");
 for(const auto &k:keys)g.run->grant(k);g.run->activeItem->charge=0;const auto effects=g.run->items;const auto active=g.run->activeItem;const auto held=g.run->heldTrinket;
 // Deliver earned Squeezy requests before Apply so they cannot be replayed.
 for(int n=0;n<3;++n)g.run->step({});check(g.run->pendingSqueezyHearts.empty(),"earned gifts admitted before Apply");
 g.setRoomSize(1.01f);check(g.hasPendingMapChanges()&&g.run->items==effects,"resize remains staged");g.applyMapChanges();
 check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->machineCollectibles.empty()&&g.run->trinketPickups.empty()&&g.run->items==effects&&g.run->activeItem==active&&g.run->heldTrinket==held&&g.run->player.hp==6,"Apply resets floor pickups while retaining owned build/active/trinket/health");
 g.close();Game appliedSave(dir/"campaign.save");check(appliedSave.run&&state(appliedSave)==state(g),"all passives/active/held trinket and preset resume exactly");
 models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer: six models,240-step exact state equality, real stat pickups/soul hearts/ward use+swap+drop/Cancer drop+swap, treasure/boss consumers, exact save/retry/Apply/preset\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
