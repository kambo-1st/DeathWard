#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "items/Items.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/PedestalGeometry.hpp"
#include <chrono>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-04/integration";
const ItemKey Eye{"isaac",ItemKind::Collectible,55},Halo{"isaac",ItemKind::Collectible,10};
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const char *name){g.updateCamera(10);const auto before=state(g);BeginDrawing();r.draw(g);shot(name);EndDrawing();check(state(g)==before,"render leaves complete gameplay/RNG/preset state unchanged");}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Eye and friendly fly models in the main game");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.reviewFlyModels=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);auto &s=*g.run;
  check(s.room==0&&s.machineCollectibles.size()==2&&s.items.empty()&&s.blueFlies.size()==2&&s.haloFlies.empty(),"two test pickups, two test helpers, no pre-granted collectibles");
  check(s.player.hp==6&&s.player.rottenHearts==0&&!s.godMode&&!s.debugScenario&&g.balancePreset.json()==preset.json(),"normal health, complete unchanged preset");};
 if(argc==3&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"fresh save required");Game g(argv[2]);fresh(g);for(int i=0;i<90;++i)g.run->step({});g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"exact paused snapshot");CloseWindow();std::cout<<"PASS prepared paused fly-model review\n";return 0;}
 const auto dir=std::filesystem::path("/tmp/deathward-fly-model-integration")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);Renderer renderer;CollectibleModels items;FlyHelperModels flies;auto &s=*g.run;const auto original=s;
 check(items.prepare(Eye)&&!items.prepare({"dw",ItemKind::Collectible,55})&&flies.prepare(false)&&flies.prepare(true),"exact selected models load");
 const auto lamp=*items.bounds(Eye,{0,.8f,0});check(lamp.min.y>.2f&&lamp.max.y<1.4f&&lamp.max.x-lamp.min.x<.7f,"bounded centered lamp");
 for(bool attack:{false,true})for(int direction=0;direction<8;++direction)for(int phase=0;phase<12;++phase){const auto facing=rotateY({0,0,1},direction*Pi/4);const auto box=*flies.bounds(attack,{0,.85f,0},facing,4,phase*.07);check(box.min.y>.05f&&box.max.y<1.7f&&box.max.x-box.min.x<1.2f&&box.max.z-box.min.z<1.2f,"bounded flight at eight headings");}
 MissionLighting light;Camera3D camera{{3,2.7f,6},{0,.8f,0},{0,1,0},2,CAMERA_ORTHOGRAPHIC};
 for(int i=0;i<3;++i){auto draw=[&](Shader shader,Texture2D shadow){if(i==0)items.draw(Eye,{0,.8f,0},1,shader,shadow);else if(i==1)flies.pickup({0,.85f,0},.25,shader,shadow);else flies.draw(true,{0,.85f,0},{0,0,1},0,.25,shader,shadow);};
  light.prepare(camera,[](Shader,Shader sh){BeginShaderMode(sh);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader sh,Shader){draw(sh,{});});
  BeginDrawing();ClearBackground({35,36,39,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();draw(light.actorShader(),light.texture());EndMode3D();shot(("detail-"+std::to_string(i)+".png").c_str());EndDrawing();
 }light.unload();
 for(int i=0;i<90;++i)s.step({});frame(g,renderer,"entry.png");
 const auto walkUntil=[&](Vector3 p,auto done){Input in;in.moveTarget=p;s.step(in);for(int i=0;i<2400&&!done();++i)s.step({});check(done(),"ordinary click/contact acquisition");Input stop;stop.standStill=true;s.step(stop);};
 const auto eyePosition=original.machineCollectibles[0].position,haloPosition=original.machineCollectibles[1].position;
 const auto pace=s.player.walkingSpeed();const auto stats=s.effectivePlayerStats();
 walkUntil(eyePosition,[&]{return s.itemStacks(Eye)==1;});walkUntil(haloPosition,[&]{return s.itemStacks(Halo)==1;});s.step({});
 check(s.machineCollectibles.empty()&&s.haloFlies.size()==2&&s.blueFlies.size()==2&&s.itemStacks(Eye)==1&&s.itemStacks(Halo)==1,"once-only acquisitions and original helper producer");
 check(s.player.walkingSpeed()==pace&&s.effectivePlayerStats().damage==stats.damage&&s.effectivePlayerStats().tearsPerSecond==stats.tearsPerSecond&&s.player.hp==6,"base stats and health retained");frame(g,renderer,"owned-helpers.png");
 const auto owned=s;auto undrawn=s;for(int i=0;i<360;++i){s.step({});undrawn.step({});if(i%60==0)frame(g,renderer,("orbit-"+std::to_string(i)+".png").c_str());}
 check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"360-step exact rendered/undrawn state and RNG equality");
 // The actual saved ordinary chance remains active. Observe a rear volley
 // without changing Luck, the chance multiplier, aim mapping or shot timing.
 s=owned;Input fire;fire.fire=true;fire.aim=add(s.player.position,{20,0,0});bool rear=false;
 for(int i=0;i<1800&&!rear;++i){s.step(fire);rear=std::any_of(s.projectiles.begin(),s.projectiles.end(),[](const auto &p){return !p.hostile&&p.velocity.x<-.01f;});}
 check(rear&&s.itemStacks(Eye)==1,"backward shot through ordinary chance and firing path");frame(g,renderer,"backward-shot.png");
 // A supplied stationary Gaper isolates actual helper targeting/damage/contact.
 // Only the test harness adds this actor, never the interactive handoff.
 s=owned;s.blueFlies.resize(1);s.haloFlies.clear();const auto target=s.spawnMonster(monsterId(10,1),add(s.player.position,{7,0,0}));auto *enemy=s.findEnemy(target);check(enemy,"helper target admission");enemy->state=EnemyState::Stunned;enemy->stateTime=1000;const float hp=enemy->hp,damage=s.blueFlies.front().damage;
 for(int i=0;i<1800&&!s.blueFlies.empty();++i){s.step({});if(i==15)frame(g,renderer,"helper-attack.png");}
 enemy=s.findEnemy(target);check(s.blueFlies.empty()&&(!enemy||!enemy->alive||std::abs(enemy->hp-(hp-damage))<.001f),"attack helper consumes once through actual contact damage");
 // Supplied hostile shot through the next ordinary orbital position.
 s=owned;const float dt=Tick;auto delta=mul(sub(s.haloFlies[0].position,s.player.position),1/(HaloSpace*s.haloOfFlies.orbitRadius));const float angle=std::atan2(delta.z/HaloSourceRadiusZ,delta.x/HaloSourceRadiusX)-HaloSourceOffset;
 const auto offset=mul(sourceHaloOffset(angle-dt*30*HaloSourceSpeed*Pi*.5f*s.haloOfFlies.orbitSpeed),HaloSpace*s.haloOfFlies.orbitRadius);
 Projectile p;p.id=900000;p.position=add(s.player.position,mul(unit(offset),3));p.velocity=mul(unit(offset),-400);p.life=10;p.radius=.08f;p.hostile=true;p.damage=10;s.projectiles.push_back(p);s.step({},dt);
 check(s.player.hp==6&&s.haloFlies[0].blockedShots==1&&s.haloFlies.size()==2,"mint orbital blocks actual swept hostile shot and survives");frame(g,renderer,"blocked-shot.png");
 s=owned;g.close();Game restored(dir/"campaign.save");check(restored.run&&restored.paused&&state(restored)==state(g),"exact items/helper/RNG/preset resume");
 // A fixed existing offering control exposes both real pedestal presentations.
 for(int pool:{5,7}){s=original;s.treasureCollectiblePool=pool;int room=-1;for(int i=0;i<s.arena.roomCount();++i)if(s.hasSourceTreasure(i)&&s.arena.rooms[size_t(i)].kind==RoomKind::Power){room=i;break;}check(room>=0,"treasure present");s.jumpDebug(room);check(s.treasureUpgradeItem(room)==(pool==5?10:55),"supplied offering control");frame(g,renderer,pool==5?"halo-pedestal.png":"eye-pedestal.png");s.player.position=pedestalGeometry::approach(s.rewardPosition(room),{1,0,0},.85f);check(s.collectTreasureUpgrade()&&!s.collectTreasureUpgrade(),"real pedestal once-only collection");}
 s=owned;s.jumpDebug(1);s.step({});check(s.haloFlies.size()==2&&std::all_of(s.haloFlies.begin(),s.haloFlies.end(),[&](const auto &f){return f.room==s.room;}),"room transfer retains orbiters");frame(g,renderer,"room-transfer.png");
 s.dead=true;s.player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&g.run->player.rottenHearts==0&&g.run->items.empty()&&g.run->machineCollectibles.size()==2&&g.run->blueFlies.size()==2&&g.balancePreset.json()==preset.json(),"Retry restores normal-health review and complete preset");
 g.run->grant(Eye);g.run->grant(Halo);g.run->step({});g.setRoomSize(1.01f);check(g.hasPendingMapChanges()&&g.run->machineCollectibles.size()==2,"resize remains staged");g.applyMapChanges();g.run->step({});check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->machineCollectibles.empty()&&g.run->itemStacks(Eye)==1&&g.run->haloFlies.size()==2&&g.run->player.hp==6,"Apply removes fixture pickups and retains owned build/helpers");
 flies.unload();items.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer:192 bounded flight poses, selected models, real acquisitions/backward shots/helper attack/interception,360-step state equality, exact save/retry/Apply and preset\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
