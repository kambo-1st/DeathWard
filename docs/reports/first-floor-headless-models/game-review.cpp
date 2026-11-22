#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <iostream>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/first-floor-headless-models");
void check(bool yes,const std::string &why){if(!yes)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void screenshot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();ExportImage(im,(Report/name).string().c_str());UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name){
 g.update(0,[&](const auto&s,const auto&c,Ray ray){return r.pickScenery(s,c,ray);});
 check(g.error.empty(),g.error);const auto before=state(g);
 BeginDrawing();r.draw(g);screenshot(name);EndDrawing();
 check(state(g)==before,"render leaves every serialized gameplay/preset field unchanged");
}
bool same(Box a,Box b){return distance(a.min,b.min)<1e-6f&&distance(a.max,b.max)<1e-6f;}
unsigned morphSeed(unsigned choice){for(unsigned seed=0;seed<10000;++seed){Random r(seed);if(r.bounded(2)==0&&r.bounded(3)==choice)return seed;}throw std::runtime_error("no morph seed");}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Headless Western model integration");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g,int source,int seed=2){g.seedText=std::to_string(seed);g.reviewSourceRoomTemplate=source;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);check(g.run->player.hp==6&&!g.run->godMode&&!g.run->debugScenario,"ordinary health/generation");check(g.balancePreset.json()==preset.json(),"all78 accepted settings retained");check(g.run->arena.rooms[size_t(g.run->room)].sourceCombatTemplate==source,"naturally selected complete source room");};
 if(argc>=3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"new save required");Game g(argv[2]);fresh(g,51,argc>3?std::stoi(argv[3]):2);g.close();Game restored(argv[2]);check(restored.run&&restored.paused&&state(restored)==state(g),"pristine paused normal-health handoff");CloseWindow();std::cout<<"PASS pristine saved review\n";return 0;
 }
 const auto root=std::filesystem::path("/tmp/deathward-headless-models")/("game-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 if(argc>=2&&std::string(argv[1])=="--find"){
  for(int seed=3;seed<50;++seed){Game g(root/std::to_string(seed)/"campaign.save");g.seedText=std::to_string(seed);g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);auto&s=*g.run;if(!s.enterSourceRoomReview(51))continue;g.reviewSourceRoomTemplate=51;
   if(s.arena.rooms[size_t(s.room)].sourceCombatTemplate!=51)continue;
   bool morphed=false;for(int n=0;n<1800&&!s.roomClear&&!s.dead;++n){Input in;for(const auto&e:s.enemies)if(e.alive&&!e.environment){if(e.monster.type==11){morphed=true;break;}for(auto dir:std::array<Vector3,4>{{{0,0,-1},{0,0,1},{1,0,0},{-1,0,0}}}){auto p=add(e.position,mul(dir,2));if(s.arena.roomAt(p)==s.room&&!s.arena.blocked(p,.48f)&&s.arena.clear(p,e.position,.15f)){s.player.position=p;in.fire=true;in.aim=e.position;break;}}if(in.fire)break;}if(morphed)break;s.step(in);}
   if(morphed){check(!s.godMode&&!s.debugScenario,"natural morph without immunity/debug or forced RNG");std::cout<<"FOUND seed="<<seed<<" room="<<s.room+1<<" hp="<<s.player.hp<<" shots="<<s.stats.shots<<'\n';Renderer r;for(int n=0;n<20;++n)s.step({});g.updateCamera(10);frame(g,r,"natural-morph.png");r.unload();g.close();std::cout<<"CHECKPOINT "<<(root/std::to_string(seed)/"campaign.save")<<'\n';CloseWindow();return 0;}
  }throw std::runtime_error("no natural witness in bounded seed scan");
 }
 Renderer renderer;EnemyModels models;std::vector<Enemy> gallery;
 for(int source:{47,51}){
  const auto save=root/std::to_string(source)/"campaign.save";Game g(save);fresh(g,source);g.updateCamera(10);
  auto &s=*g.run;check(s.enemies.size()==2,"complete natural source pair");
  const MonsterId origin=monsterId(10,source==47?1:0);auto parent=s.enemies.front();
  parent.position={0,.85f,0};parent.velocity={};parent.facing={0,0,1};parent.gaper->eyeOpenness=1;gallery.push_back(parent);
  for(int child=0;child<2;++child){
   const auto id=s.enemies[size_t(child)].id;auto *e=s.findEnemy(id);check(e->monster==origin,"natural parent identity");
   // Controlled source RNG inputs exercise both outcomes; no production odds change.
   s.combatRng=Random(morphSeed(child==0?1:0));Random expected=s.combatRng;expected.bounded(2);expected.bounded(3);expected.bounded(20);
   Event hit;hit.type=EventType::Damage;hit.target=id;hit.damage=e->hp+1;hit.context.damageSource=DamageSource::Player;s.queueRoot(hit);s.drainEvents();e=s.findEnemy(id);
   check(e&&e->alive&&e->monster==monsterId(11,child)&&e->visualOrigin==origin,"both child variants preserve parent clothing identity");
   check(e->hp==32&&e->radius==.6f&&s.stats.kills==0&&s.roomThreats()==2&&s.combatRng.state==expected.state,"unchanged HP/body/kill/room-clear/RNG boundaries");
   EnemyModels cold;check(cold.prepare(*e),"headless first load resolves full-model reference scale");
   check(std::string(EnemyModels::selection(*e)->asset)==(source==47?"thug_headless":"thug_02_headless"),"matching coat on either child outcome");
   auto childPose=*e;childPose.flash=0;childPose.position=parent.position;childPose.velocity={};childPose.facing=parent.facing;childPose.age=parent.age;
   auto full=*models.bounds(parent),cut=*cold.bounds(childPose);
   check(cut.max.y<full.max.y-.2f&&cut.max.y>full.max.y*.65f&&std::abs(cut.min.y-full.min.y)<.07f,"shorter headless silhouette retains leg/body scale and ground contact");
   models.prepare(childPose);check(same(cut,*models.bounds(childPose)),"cold/reused model cache produces identical scale");cold.unload();
   childPose.velocity={2,0,0};auto atStart=*models.bounds(childPose);childPose.age+=.2f;check(!same(atStart,*models.bounds(childPose)),"walk clip advances after morph");
   auto frozen=childPose;frozen.statuses.emplace();frozen.statuses->freeze=30;frozen.statuses->frozenPoseTime=childPose.animationTime();frozen.statuses->frozenSpeed=childPose.animationSpeed();auto held=*models.bounds(frozen);frozen.age+=10;check(same(held,*models.bounds(frozen)),"Freeze holds headless pose");
   auto small=childPose;small.statuses.emplace();small.statuses->visualScale=.5f;auto normal=*models.bounds(childPose),half=*models.bounds(small);check(std::abs((half.max.y-half.min.y)/(normal.max.y-normal.min.y)-.5f)<1e-5f,"headless shrink scales once");
   gallery.push_back(childPose);
   std::cout<<"MORPH source="<<source<<" child="<<child<<" full_height="<<full.max.y-full.min.y<<" cut_height="<<cut.max.y-cut.min.y<<'\n';
  }
  for(int n=0;n<20;++n)s.step({}); // Let the real hit flash expire before inspecting clothing.
  frame(g,renderer,"morphed-room-"+std::to_string(source)+".png");
  const auto bytes=state(g);g.close();Game restored(save);check(restored.run&&restored.paused&&state(restored)==bytes,"morphed identity and all live state round trip exactly");
  const int room=s.room;s.enterRoom(0);s.enterRoom(room);for(const auto&e:s.enemies)check(e.visualOrigin==origin&&e.monster.type==11,"morphed clothing retained on room revisit");
  s.godMode=true;for(int n=0;n<1800&&!s.roomClear;++n){Input in;for(const auto&e:s.enemies)if(e.alive&&!e.environment){for(auto dir:std::array<Vector3,4>{{{0,0,-1},{0,0,1},{1,0,0},{-1,0,0}}}){auto p=add(e.position,mul(dir,2));if(s.arena.roomAt(p)==s.room&&!s.arena.blocked(p,.48f)&&s.arena.clear(p,e.position,.15f)){s.player.position=p;in.fire=true;in.aim=e.position;break;}}if(in.fire)break;}s.step(in);}
  check(s.roomClear&&s.stats.kills==2,"real projectiles kill both headless variants and pay final kills once");
  // Natural real-projectile review: placement helper only in this test, with normal
  // shooting/HP/morph odds; no event injection or forced RNG for this combat pass.
  Game shots(root/(std::to_string(source)+"-shots")/"campaign.save");fresh(shots,source);auto &combat=*shots.run;combat.godMode=true;
  for(int n=0;n<90;++n)combat.step({});
  int morphs=0;std::vector<EntityId> seen;
  for(int n=0;n<3000&&!combat.roomClear;++n){Input in;for(const auto&e:combat.enemies)if(e.alive&&!e.environment){
    if(e.monster.type==11&&std::find(seen.begin(),seen.end(),e.id)==seen.end()){check(e.visualOrigin==origin&&models.prepare(e),"real-shot morph selects original clothing");seen.push_back(e.id);++morphs;}
    for(auto dir:std::array<Vector3,4>{{{0,0,-1},{0,0,1},{1,0,0},{-1,0,0}}}){auto p=add(e.position,mul(dir,2));if(combat.arena.roomAt(p)==combat.room&&!combat.arena.blocked(p,.48f)&&combat.arena.clear(p,e.position,.15f)){combat.player.position=p;in.fire=true;in.aim=e.position;break;}}if(in.fire)break;
   }combat.step(in);
  }
  check(combat.roomClear&&combat.stats.kills==2&&combat.stats.shots>=6,"real bullets clear parents and any actual headless forms exactly once");
  std::cout<<"REAL_SHOTS source="<<source<<" morphs="<<morphs<<" shots="<<combat.stats.shots<<" kills="<<combat.stats.kills<<'\n';
 }
 for(size_t i=0;i<gallery.size();++i){gallery[i].position={float(i%3)*2.6f-2.6f,.85f,float(i/3)*3.8f-1.9f};gallery[i].facing=unit(Vector3{.35f,0,1});}
 Camera3D camera{{7,8,14},{0,.8f,0},{0,1,0},38,CAMERA_PERSPECTIVE};MissionLighting lighting;
 lighting.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,14,WHITE);EndShaderMode();},[&](Shader m,Shader){for(const auto&e:gallery)models.draw(e,m);});
 BeginDrawing();ClearBackground({43,36,43,255});BeginMode3D(camera);lighting.beginPrimitives();DrawPlane({}, {18,14},{190,135,83,255});for(const auto&e:gallery)models.drawEffects(e);lighting.endPrimitives();
 for(const auto&e:gallery){models.draw(e,lighting.actorShader(),lighting.texture());DrawCircle3D({e.position.x,.02f,e.position.z},e.radius,{1,0,0},90,RED);}EndMode3D();
 DrawText("Same coat and body scale: parent -> Gusher / Pacer",20,20,24,WHITE);
 for(size_t i=0;i<gallery.size();++i){auto p=GetWorldToScreen(add(gallery[i].position,{-.5f,-.3f,1}),camera);DrawText(i%3==0?"Parent":i%3==1?"Gusher":"Pacer",int(p.x),int(p.y),18,WHITE);}screenshot("models-and-morphs.png");EndDrawing();
 for(const char *name:{"thug_headless","thug_02_headless"}){SkinnedModel asset;check(asset.load(std::filesystem::path("assets/enemies/western")/(std::string(name)+".glb")),"embedded cropped mesh");check(asset.clipNames().size()==2,"two retained clips");for(const char *clip:{"Idle","Walk"})for(int n=0;n<20;++n){asset.poseSequence(n*asset.clipDuration(clip)/20,{clip});auto b=asset.bounds({}, {0,0,1},1);check(std::isfinite(b.min.x)&&b.min.y>-.15f&&b.max.y<1.7f&&b.max.x-b.min.x<2,"finite bounded headless animation");check(asset.jointPosition("Neck",{}, {},{0,0,1},1).has_value(),"neck cue attachment exists");}asset.unload();}
 lighting.unload();models.unload();renderer.unload();CloseWindow();std::cout<<"PASS four parent/child combinations, state/RNG, cold scale, clip/freeze/shrink, actual renderer, save/revisit, natural real-shot clear and80 clip samples\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
