#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <iostream>
#include <set>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/first-floor-model-batch-01/mounted-gun");
void check(bool ok,const std::string &why){if(!ok)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void screenshot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"image export");UnloadImage(im);}
void frame(Game &g,Renderer &r,const char *name){g.updateCamera(10);auto before=state(g);BeginDrawing();r.draw(g);screenshot(name);EndDrawing();check(state(g)==before,"renderer leaves every gameplay/preset field unchanged");}
int changed(Image a,Image b){int n=0;for(int y=0;y<a.height;++y)for(int x=0;x<a.width;++x){auto p=GetImageColor(a,x,y),q=GetImageColor(b,x,y);n+=std::abs(p.r-q.r)+std::abs(p.g-q.g)+std::abs(p.b-q.b)>5;}return n;}
bool same(Box a,Box b){return distance(a.min,b.min)<1e-5f&&distance(a.max,b.max)<1e-5f;}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Three-model main-game review");SetTargetFPS(0);
 auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 auto fresh=[&](Game &g){g.seedText="2";g.reviewModelBatch=true;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);check(g.run->room==0&&g.run->enemies.size()==2&&g.run->coinBeggars.size()==1,"complete combined main-game fixture");check(g.run->player.hp==6&&!g.run->godMode&&!g.run->debugScenario&&g.run->money()==20,"normal-health20-coin fixture");check(g.balancePreset.json()==preset.json(),"accepted preset unchanged");};
 if(argc==3&&std::string(argv[1])=="--prepare"){check(!std::filesystem::exists(argv[2]),"fresh save required");Game g(argv[2]);fresh(g);check(g.run->stats.duration==0,"no gameplay ticks before handoff");g.close();Game resumed(argv[2]);check(resumed.run&&resumed.paused&&state(resumed)==state(g),"pristine review snapshot");CloseWindow();std::cout<<"PASS prepared paused main-game review\n";return 0;}
 auto root=std::filesystem::path("/tmp/deathward-mounted-gun")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(root/"campaign.save");fresh(g);Renderer renderer;EnemyModels models;CoinBeggarModel beggar;
 for(const auto&e:g.run->enemies){check(models.prepare(e)&&models.bounds(e),"owned enemy model loads");check(e.hp==(e.monster.type==12?32:64),"source HP unchanged");check(e.radius==(e.monster.type==12?.65f:.6f),"physical radius unchanged");}
 check(beggar.prepare()&&g.run->arena.blocked(g.run->coinBeggars[0].position,.48f),"owned seated NPC with existing solid body");frame(g,renderer,"entry.png");
 // The complete selected asset keeps its carriage fixed while the upper gun traverses.
 MountedGunModel gun;check(gun.prepare(),"complete owned mounted gun");auto subject=g.run->enemies[0];subject.position={0,.85f,0};subject.facing={0,0,1};subject.headShooter.emplace();subject.headShooter->initialized=true;subject.target={0,.85f,5};
 const auto fixed=gun.carriageBounds(subject);int posesChecked=0;
 for(int angle=0;angle<4;++angle)for(int f:{-1,0,3,4,5,10,19}){subject.target=add(subject.position,rotateY({0,0,5},float(angle)*Pi/2));subject.headShooter->attackFrame=f;subject.headShooter->fired=f>=4;
  check(same(fixed,gun.carriageBounds(subject)),"carriage stays fixed through aiming and firing");const auto muzzle=*gun.muzzle(subject);check(std::abs(muzzle.y-.69f)<.0001f,"barrel height matches retained projectile birth height");++posesChecked;
 }
 std::cout<<"POSES "<<posesChecked<<" fixed-carriage aim/fire samples, barrel height0.69\n";
 subject.target={0,.85f,5};subject.headShooter->attackFrame=-1;subject.headShooter->fired=false;
 Camera3D detail{{3,2.5f,6},{0,.6f,0},{0,1,0},2.5f,CAMERA_ORTHOGRAPHIC};MissionLighting light;
 StaticPropModel candidate;check(candidate.prepare("/tmp/deathward-stationary-horf/mounted_gun.glb"),"original selected candidate");
 const float referenceScale=(.69f-.025f)/1.1248518f;
 const auto referenceTransform=MatrixMultiply(MatrixScale(referenceScale,referenceScale,referenceScale),MatrixTranslate(0,.025f,0));
 auto capture=[&](bool split){BeginDrawing();ClearBackground(BLACK);BeginMode3D(detail);if(split)models.draw(subject);else candidate.draw(referenceTransform);EndMode3D();rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
 auto source=capture(false),assembled=capture(true);const int difference=changed(source,assembled);std::cout<<"ASSEMBLY changed_pixels="<<difference<<'\n';check(difference<200,"split assembly matches original selected mesh at rest");UnloadImage(source);UnloadImage(assembled);candidate.unload();
 for(int view=0;view<4;++view){subject.headShooter->attackFrame=view==3?4:-1;subject.headShooter->fired=view==3;subject.target=add(subject.position,rotateY({0,0,5},float(view)*Pi/2));
  light.prepare(detail,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader m,Shader){models.draw(subject,m);});
  BeginDrawing();ClearBackground({40,35,40,255});BeginMode3D(detail);light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();models.draw(subject,light.actorShader(),light.texture());models.drawEffects(subject);EndMode3D();screenshot(("gun-detail-"+std::to_string(view)+".png").c_str());EndDrawing();
 }light.unload();gun.unload();
 auto original=*g.run;g.run->godMode=true;auto undrawn=*g.run;bool shot=false,dash=false;
 for(int i=0;i<900;++i){
  if(i==90){const auto charger=std::find_if(g.run->enemies.begin(),g.run->enemies.end(),[](const auto&e){return e.monster==monsterId(23);});
   for(auto d:std::array<Vector3,4>{{{0,0,4},{0,0,-4},{4,0,0},{-4,0,0}}}){auto at=add(charger->position,d);if(!g.run->arena.blocked(at,.48f)&&g.run->arena.clear(at,charger->position,.15f)){g.run->player.position=undrawn.player.position=at;break;}}}
  g.run->step({});undrawn.step({});for(const auto&e:g.run->enemies){if(e.headShooter&&e.headShooter->attackFrame==4&&!shot){frame(g,renderer,"horf-firing.png");shot=true;}if(e.monster==monsterId(23)&&e.state==EnemyState::Charging&&!dash){frame(g,renderer,"wolf-dashing.png");dash=true;}}}
 std::cout<<"CONTROLLERS shot="<<shot<<" dash="<<dash<<'\n';check(shot&&dash,"existing shoot and aligned dash states reached");check(encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub)==state(g),"900 drawn/undrawn simulation ticks identical");
 // Check per-instance statuses/flash, held pose, and procedural fallback isolation.
 for(auto actor:original.enemies){actor.position={0,.85f,0};actor.facing={0,0,1};actor.age=.4f;auto b=*models.bounds(actor);check(b.min.y>-.1f&&b.max.y<3,"bounded ordinary visual size");auto frozen=actor;frozen.statuses.emplace();frozen.statuses->freeze=10;frozen.statuses->frozenPoseTime=actor.animationTime();auto held=*models.bounds(frozen);frozen.age+=10;check(same(held,*models.bounds(frozen)),"frozen pose holds");
  auto small=actor;small.statuses.emplace();small.statuses->visualScale=.5f;auto half=*models.bounds(small);check(std::abs((half.max.y-half.min.y)/(b.max.y-b.min.y)-.5f)<.001f,"shrink scales once");
  Camera3D camera{{3,3,7},{0,.85f,0},{0,1,0},3.5f,CAMERA_ORTHOGRAPHIC};auto capture=[&](const Enemy &e){BeginDrawing();ClearBackground(BLACK);BeginMode3D(camera);models.draw(e);EndMode3D();rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
  auto a=capture(actor);auto flash=actor;flash.flash=1;auto bright=capture(flash),reset=capture(actor);check(changed(a,bright)>80&&changed(a,reset)==0,"per-draw flash resets");for(auto im:{a,bright,reset})UnloadImage(im);
 }
 PostProcess post;Camera3D front{{0,2,10},{0,1,0},{0,1,0},4,CAMERA_ORTHOGRAPHIC};
 for(int kind=0;kind<3;++kind){auto actor=original.enemies[std::min(kind,1)];actor.position={0,.85f,0};auto npc=original.coinBeggars[0];npc.position={0,.85f,0};
  const auto draw=[&](Shader shader){if(kind==2)beggar.draw(npc,shader);else models.draw(actor,shader);};
  const auto capture=[&](bool outline){BeginDrawing();post.begin({40,45,50,255});BeginMode3D(front);DrawCube({0,3,4},12,12,.2f,GRAY);draw({});EndMode3D();post.end();if(outline)post.outlineOccluded(front,[]{},draw);rlDrawRenderBatchActive();auto im=LoadImageFromScreen();EndDrawing();return im;};
  auto hidden=capture(false),visible=capture(true);check(changed(hidden,visible)>80,"each selected asset has an occluded silhouette");ExportImage(visible,(Report/("outline-"+std::to_string(kind)+".png")).string().c_str());UnloadImage(hidden);UnloadImage(visible);
 }post.unload();
 auto sample=original.coinBeggars[0];sample.position={0,.85f,0};int poses=0;
 for(auto phase:{CoinBeggar::Phase::Idle,CoinBeggar::Phase::Nothing,CoinBeggar::Phase::PayPrize,CoinBeggar::Phase::Prize,CoinBeggar::Phase::Leaving})for(int f:{0,7,13,21}){sample.phase=phase;sample.frame=f;auto b=beggar.bounds(sample);check(b&&b->min.y>-.05f&&b->max.y<2.4f,"seated/payment/departure bounded");++poses;}
 sample.phase=CoinBeggar::Phase::Gone;check(!beggar.bounds(sample),"gone NPC omitted");std::cout<<"POSES "<<poses<<" beggar states\n";
 // Real projectiles exercise the unchanged enemy bodies and clear path.
 auto &s=*g.run;for(int tick=0;tick<6000&&s.roomThreats()>0;++tick){Input in;auto target=std::find_if(s.enemies.begin(),s.enemies.end(),[](const auto&e){return e.alive;});if(target!=s.enemies.end())for(auto dir:std::array<Vector3,8>{{{0,0,-1},{0,0,1},{1,0,0},{-1,0,0},{.707f,0,.707f},{-.707f,0,.707f},{.707f,0,-.707f},{-.707f,0,-.707f}}}){auto p=add(target->position,mul(dir,target->radius+1.2f));p.y=.85f;if(s.arena.roomAt(p)==0&&!s.arena.blocked(p,.48f)&&s.arena.clear(p,target->position,.15f)){s.player.position=p;in.fire=true;in.aim=target->position;break;}}s.step(in);}
 check(s.roomThreats()==0,"both selected enemies killed with real shots");frame(g,renderer,"enemies-cleared.png");
 auto &npc=s.coinBeggars[0];const auto cost=s.coinBeggarTuning.cost;std::set<CoinBeggar::Phase> seen;bool saved=false;
 for(int tick=0;tick<3600&&npc.phase!=CoinBeggar::Phase::Gone&&s.money()>0;++tick){s.player.position=add(npc.position,{.99f,0,0});s.step({});if(seen.insert(npc.phase).second){frame(g,renderer,("beggar-phase-"+std::to_string(int(npc.phase))+".png").c_str());}
  if(!saved&&npc.phase!=CoinBeggar::Phase::Idle){g.close();auto bytes=state(g);Game restored(root/"campaign.save");check(restored.run&&restored.paused&&state(restored)==bytes,"paying NPC exact save/resume");saved=true;}
 }
 check(saved&&s.moneySpent>=uint64_t(cost)&&seen.count(CoinBeggar::Phase::Prize),"actual contact pays and resolves natural prize");check(npc.phase==CoinBeggar::Phase::Gone&&!s.arena.blocked(npc.position,.48f),"natural reward departure releases body");
 std::cout<<"INTERACTION spent="<<s.moneySpent<<" remaining="<<s.money()<<" phase="<<int(npc.phase)<<'\n';s.enterRoom(0);check(s.coinBeggars[0].phase==CoinBeggar::Phase::Gone&&s.roomThreats()==0,"revisit retains clear/gone state");
 // Destruction is checked from the untouched fixture through the real bomb path.
 *g.run=original;g.run->godMode=true;auto &bombed=*g.run;bombed.player.position=add(bombed.coinBeggars[0].position,{1.1f,0,0});check(bombed.placeDynamite(),"real inventory demolition");bombed.player.position=original.player.position;for(int i=0;i<180;++i)bombed.step({});check(bombed.coinBeggars[0].blastDestroyed,"beggar destruction and original drops");frame(g,renderer,"beggar-destroyed.png");
 g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run->player.hp==6&&!g.run->godMode&&g.run->enemies.size()==2&&g.run->coinBeggars.size()==1&&g.run->money()==20&&g.balancePreset.json()==preset.json(),"retry repeats full fixture and unchanged settings");
 g.setRoomSize(1.01f);check(g.run->enemies.size()==2&&g.run->coinBeggars.size()==1,"map edits stay pending");g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->player.hp==6&&g.run->enemies.empty()&&g.run->coinBeggars.empty(),"Apply restores ordinary generated floor without blocking resize or changing player health");
 beggar.unload();models.unload();renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer, both native-identity controllers, real shots/payment/prize/departure/demolition, exact save/retry/Apply and unchanged preset\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
