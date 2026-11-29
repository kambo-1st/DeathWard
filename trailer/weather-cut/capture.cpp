#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "render/EnemyModels.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "rlgl.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <chrono>
#include <unistd.h>
#include <sstream>
#include <map>
extern unsigned long long TrailerSuppressedWarnings,TrailerSuppressedRings;
using namespace dw;
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
Vector3 snap8(Vector3 v){auto result=Vector3{};float best=-1e9;for(int i=0;i<8;++i){auto d=rotateY({1,0,0},i*Pi/4);float score=dot(d,v);if(score>best){best=score;result=d;}}return length(v)>.08f?result:Vector3{};}
struct Options {std::string mode="audit",out,stage;int seed=2,room=-1,frames=180,fps=30,width=1920,height=1080,fd=-1,warmup=0;int vegetation=300;float zoom=165,yaw=0,storm=0,stormStart=0,stormEnd=1000;};
Options options(int argc,char**argv){Options o;for(int i=1;i+1<argc;i+=2){std::string k=argv[i],v=argv[i+1];if(k=="--vegetation")o.vegetation=std::stoi(v);else if(k=="--storm")o.storm=std::stof(v);else if(k=="--storm-start")o.stormStart=std::stof(v);else if(k=="--storm-end")o.stormEnd=std::stof(v);else if(k=="--stage")o.stage=v;else if(k=="--yaw")o.yaw=std::stof(v);else if(k=="--mode")o.mode=v;else if(k=="--out")o.out=v;else if(k=="--seed")o.seed=std::stoi(v);else if(k=="--room")o.room=std::stoi(v);else if(k=="--frames")o.frames=std::stoi(v);else if(k=="--fps")o.fps=std::stoi(v);else if(k=="--width")o.width=std::stoi(v);else if(k=="--height")o.height=std::stoi(v);else if(k=="--video-fd")o.fd=std::stoi(v);else if(k=="--warmup")o.warmup=std::stoi(v);else if(k=="--zoom")o.zoom=std::stof(v);else throw std::runtime_error("Unknown option "+k);}return o;}

void prepareTrailerRoom(Simulation &s,const std::string &file,const std::filesystem::path &out) {
 // Only this standalone capture tool calls this function. The shipped generator is unchanged.
 s.enemies.clear();s.projectiles.clear();s.arena.movementBodies.clear();
 s.rooms[size_t(s.room)].pendingSpawns.clear();s.roomClear=false;s.rooms[size_t(s.room)].cleared=false;
 const auto center=s.arena.rooms[size_t(s.room)].center;
 auto here=[&](const Box &box){return s.arena.roomAt({(box.min.x+box.max.x)/2,.85f,(box.min.z+box.max.z)/2})==s.room;};
 std::erase_if(s.arena.breakables,[&](const auto&p){return p.room==s.room;});
 std::erase_if(s.arena.floorProps,[&](const auto&p){return here(p.bounds);});
 std::erase_if(s.arena.storyProps,[&](const auto&p){return here(p.bounds);});
 std::erase_if(s.arena.obstacles,here);s.arena.rebuildWalls();
 std::vector<std::pair<Vector3,float>> occupied;
 std::ofstream placed(out/"room-layout.csv");placed<<"kind,type,variant,x,z,hp,radius,model\n";
 auto position=[&](float x,float z,float radius){
  auto wanted=add(center,{x,.85f-center.y,z});Vector3 best{};float distance=1e9;
  for(int ix=-6;ix<=6;++ix)for(int iz=-6;iz<=6;++iz){auto at=add(wanted,{ix*.25f,0,iz*.25f});
   if(s.arena.roomAt(at)!=s.room||s.arena.blocked(at,radius))continue;
   if(std::any_of(occupied.begin(),occupied.end(),[&](const auto &p){return planarDistance(p.first,at)<p.second+radius+.25f;}))continue;
   float d=planarDistance(wanted,at);if(d<distance){distance=d;best=at;}
  }
  check(distance<2.2f,"authored room placement must fit within2.2 units");occupied.push_back({best,radius});return best;
 };
 std::ifstream input(file);check(bool(input),"authored room specification");std::string row;uint64_t id=0x545241494c0000ULL;
 while(std::getline(input,row)){
  std::istringstream in(row);std::string kind;in>>kind;
  if(kind=="player"){float x,z;in>>x>>z;s.player.position=position(x,z,.6f);placed<<"player,0,0,"<<s.player.position.x<<','<<s.player.position.z<<",6,.48,bandit\n";}
  else if(kind=="prop"){
   std::string type;float x,z;in>>type>>x>>z;const float half=type=="rock"?.85f:.6f;auto at=position(x,z,half+.05f);
   Breakable p;p.id=id++;p.room=s.room;p.kind=type=="tnt"?BreakableKind::SourceTnt:type=="barrel"?BreakableKind::PowderBarrel:BreakableKind::CrackedRock;
   p.rewardPosition=at;p.bounds={{at.x-half,0,at.z-half},{at.x+half,type=="barrel"?1.5f:1.35f,at.z+half}};
   p.health=p.initialHealth=type=="tnt"?4:type=="barrel"?30:1;p.lootSeed=p.id;p.paid=type!="barrel";s.arena.breakables.push_back(p);
   placed<<type<<",0,0,"<<at.x<<','<<at.z<<','<<p.health<<','<<half<<",owned_prop\n";
  }else if(kind=="enemy"){
   int type,variant;float x,z;in>>type>>variant>>x>>z;auto monster=monsterId(type,variant);const auto *def=s.content->monster(monster);check(bool(def),"stage actor exists");
   auto at=position(x,z,def->radius);auto actor=s.spawnMonster(monster,at);check(actor!=0,"stage actor spawns normally");auto *e=s.findEnemy(actor);auto model=EnemyModels::selection(*e);check(bool(model),"stage actor has an accepted pack model");
   placed<<"enemy,"<<type<<','<<variant<<','<<at.x<<','<<at.z<<','<<e->hp<<','<<e->radius<<','<<model->asset<<'\n';
  }else check(kind.empty(),"unknown stage command");
 }
 s.arena.rebuildWalls();check(!s.arena.blocked(s.player.position,.48f),"stage player is clear");
 for(const auto &e:s.enemies)check(!s.arena.blocked(e.position,e.radius),"stage actors are clear of solid props");
 s.player.aim=add(s.player.position,{5,0,0});s.stats.shots=0;s.stats.kills=0;s.audioCues.clear();
}
struct Controller {
 Vector3 target{},bombAt{};std::vector<Vector3> path;int bombTick=-1;EntityId lastTarget=0;
 Input next(Simulation &s,const std::string &mode,int tick){
  Input in;
  if(mode=="loot"&&tick<45)return in;
  if(mode=="loot"||mode=="walk"){
   auto goal=mode=="loot"?s.rewardPosition(s.room):s.arena.rooms[size_t(s.room)].exit;
   if(mode=="loot"&&!s.rewardAvailable(s.room))goal=add(s.rewardPosition(s.room),{-3,0,1});
   if(tick%20==0||path.empty())path=s.arena.path(s.player.position,goal,.48f);
   while(!path.empty()&&planarDistance(path.front(),s.player.position)<.45f)path.erase(path.begin());
   if(!path.empty())in.movement=snap8(sub(path.front(),s.player.position));
   if(planarDistance(goal,s.player.position)<3)in.movement=snap8(sub(goal,s.player.position));
   in.interact=tick%30==0;return in;
  }
  const Enemy *enemy=nullptr;float near=1e9;
  for(const auto &e:s.enemies)if(e.alive&&!e.environment&&e.state!=EnemyState::Teleporting){float d=planarDistance(e.position,s.player.position);if(d<near){near=d;enemy=&e;}}
  if(!enemy)return in;
  in.fire=true;in.aimDirection=snap8(sub(enemy->position,s.player.position));
  if(tick%12==0||enemy->id!=lastTarget||path.empty()){
   lastTarget=enemy->id;float best=1e9;target=s.player.position;
   for(float distance:{4.8f,6.5f})for(int a=0;a<8;++a){auto goal=sub(enemy->position,mul(rotateY({1,0,0},a*Pi/4),distance));goal.y=.85f;
    if(s.arena.roomAt(goal)!=s.room||s.arena.blocked(goal,.65f)||!s.arena.clear(goal,enemy->position,.15f))continue;
    float score=planarDistance(goal,s.player.position)+std::abs(distance-5.8f)*.4f;
    for(const auto &e:s.enemies)if(e.alive&&!e.environment)score+=std::max(0.f,3.8f-planarDistance(goal,e.position))*4;
    if(score<best){auto route=s.arena.path(s.player.position,goal,.48f);if(!route.empty()){best=score;target=goal;path=std::move(route);}}
   }
  }
  while(!path.empty()&&planarDistance(path.front(),s.player.position)<.35f)path.erase(path.begin());
  if(!path.empty())in.movement=snap8(sub(path.front(),s.player.position));
  if(mode=="bomb"&&bombTick<0){in.fire=false;in.movement=snap8(sub(enemy->position,s.player.position));}
  if(mode=="bomb"&&bombTick<0&&tick>=45&&near<3.8f){in.placeDynamite=true;bombTick=tick;bombAt=s.player.position;}
  if(bombTick>=0&&tick-bombTick<210&&planarDistance(s.player.position,bombAt)<6)in.movement=snap8(sub(s.player.position,enemy->position));
  bool danger=near<2.8f;
  for(const auto &p:s.projectiles)if(p.hostile&&planarDistance(p.position,s.player.position)<3.2f&&dot(sub(s.player.position,p.position),p.velocity)>0)danger=true;
  if((danger||(mode=="dodge"&&tick==70)||(mode=="bomb"&&tick==90))&&s.player.dodgeCooldown<=0){
   if(length(in.movement)<.1f)in.movement=snap8(sub(s.player.position,enemy->position));
   auto p=add(s.player.position,mul(in.movement,3));if(!s.arena.blocked(p,.6f)&&s.arena.roomAt(p)==s.room)in.dodge=true;
  }
  if(mode=="bait"){
   const Enemy *bull=nullptr;float dist=1e9;
   for(const auto &e:s.enemies)if(e.alive&&e.monster==monsterId(23)){auto d=planarDistance(e.position,s.player.position);if(d<dist){dist=d;bull=&e;}}
   if(bull){auto delta=sub(bull->position,s.player.position);in.aimDirection=snap8(delta);in.fire=true;
    in.movement=std::abs(delta.z)>.3f?Vector3{0,0,delta.z>0?1.f:-1.f}:Vector3{};
    if(bull->state==EnemyState::Charging&&dist<5){in.movement={0,0,delta.z>0?-1.f:1.f};if(s.player.dodgeCooldown<=0)in.dodge=true;}
    else if(dist<2.8f){in.movement=snap8(sub(s.player.position,bull->position));if(s.player.dodgeCooldown<=0)in.dodge=true;}
   }
  }
  if(mode=="barrel"&&tick<220){
   const Breakable *targetProp=nullptr;float d=1e9;
   for(const auto &p:s.arena.breakables)if(p.room==s.room&&!p.destroyed&&p.kind==BreakableKind::SourceTnt){float now=planarDistance(p.rewardPosition,s.player.position);if(now<d){d=now;targetProp=&p;}}
   if(targetProp){in.aimDirection=snap8(sub(targetProp->rewardPosition,s.player.position));in.fire=true;if(tick<160)in.movement={};}
  }
  return in;
 }
};
int main(int argc,char**argv){try{
 auto o=options(argc,argv);std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(o.width,o.height,"Roughshod trailer capture");SetTargetFPS(0);
 auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto temp=std::filesystem::path("/tmp/roughshod-weather-trailer")/("take-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 if(o.mode=="audit"){
  std::ofstream out(o.out);out<<"seed,room,kind,source,actors,description\n";
  for(int seed=0;seed<12;++seed){Game g(temp/(std::to_string(seed)+".save"));g.seedText=std::to_string(seed);g.nextBalancePreset=preset;g.launch(true);check(bool(g.run),"audit launch");auto &s=*g.run;
   for(int i=0;i<s.arena.roomCount();++i){const auto &r=s.arena.rooms[size_t(i)];std::string desc;int alive=0;for(const auto &e:s.roomEnemies(i))if(e.alive&&!e.environment){++alive;auto model=EnemyModels::selection(e);desc+=std::to_string(e.monster.type)+"."+std::to_string(e.monster.variant)+"="+(model?model->asset:"procedural")+";";}
    out<<seed<<','<<i<<','<<int(r.kind)<<','<<r.sourceCombatTemplate<<','<<alive<<','<<desc<<'\n';}
  }
  CloseWindow();return 0;
 }
 check(o.fps>0&&60%o.fps==0&&o.frames>0,"capture cadence");std::filesystem::create_directories(o.out);
 Game g(temp/"campaign.save");g.debug=false;g.seedText=std::to_string(o.seed);g.nextBalancePreset=preset;g.visualSettings=loadVisualSettings("/home/kambo/.local/share/deathward/visual.cfg");g.visualSettings.vegetation=o.vegetation;g.launch(true);check(bool(g.run),"capture launch");auto &s=*g.run;
 if(o.room>=0)s.jumpDebug(o.room);if(!o.stage.empty())prepareTrailerRoom(s,o.stage,o.out);check(!s.godMode&&!s.debugScenario&&s.player.hp==6,"normal starting health and mechanics");s.message.clear();s.messageTime=0;g.paused=false;g.setDefaultZoom(o.zoom);g.updateCamera(10);
 Renderer renderer;renderer.shotSize=35;renderer.setGroundDetail(g.visualSettings.groundDetail);
 // Prime the normal renderer once so vegetation preference and scene resources are initialized.
 BeginDrawing();renderer.draw(g);EndDrawing();s.audioCues.clear();Controller control;Vector3 focus=g.camera.target;
 std::ofstream visual(std::filesystem::path(o.out)/"visual.csv");visual<<"frame,vegetation_percent,vegetation_instances,storm,offset_x,offset_y,offset_z,fovy\n";
 std::ofstream actions(std::filesystem::path(o.out)/"actions.csv");actions<<"time,kind,entity,x,z\n";
 std::ofstream audio(std::filesystem::path(o.out)/"events.csv"),trace(std::filesystem::path(o.out)/"trace.csv");audio<<"time,kind,x,z,listener_x,listener_z,camera_x,camera_z,target_x,target_z\n";trace<<"frame,time,hp,shots,kills,living,projectiles,x,z,dynamite,dodge,powerups,room,charging,boss_airborne,hostile_projectiles\n";
 for(int t=0;t<o.warmup;++t){s.step(control.next(s,o.mode,t));s.audioCues.clear();}control=Controller{};check(!s.dead,"warmup survived");
 for(int f=0;f<o.frames;++f){
  for(int substep=0;substep<60/o.fps;++substep){int tick=f*(60/o.fps)+substep;
   std::map<EntityId,std::pair<float,bool>> previous;
   for(const auto&e:s.enemies)if(e.alive)previous[e.id]={e.lift,e.state==EnemyState::Charging};
   s.step(control.next(s,o.mode,tick));g.updateCamera(Tick);
   for(const auto&e:s.enemies)if(e.alive&&previous.contains(e.id)){
    const auto before=previous.at(e.id);std::string kind;
    if(e.monstro&&before.first>0&&e.lift<=0)kind="boss_landing";
    if(e.monstro&&before.first<=0&&e.lift>0)kind="boss_takeoff";
    if(e.monster==monsterId(23)&&!before.second&&e.state==EnemyState::Charging)kind="buffalo_charge";
    if(!kind.empty())actions<<tick*double(Tick)<<','<<kind<<','<<e.id<<','<<e.position.x<<','<<e.position.z<<'\n';
   }
   auto audioCamera=g.camera;audioCamera.position=add(audioCamera.target,rotateY(sub(g.camera.position,g.camera.target),o.yaw));
   for(auto cue:s.audioCues.cues())audio<<tick*double(Tick)<<','<<int(cue.kind)<<','<<cue.position.x<<','<<cue.position.z<<','<<s.player.position.x<<','<<s.player.position.z<<','<<audioCamera.position.x<<','<<audioCamera.position.z<<','<<audioCamera.target.x<<','<<audioCamera.target.z<<'\n';s.audioCues.clear();
  }
  if(!o.stage.empty()) {
   auto offset=rotateY(sub(g.camera.position,g.camera.target),o.yaw);Vector3 centroid{};float weight=0;
   for(const auto &e:s.enemies)if(e.alive&&!e.environment&&planarDistance(e.position,s.player.position)<18){float w=e.kind==EnemyKind::Boss?2:1;centroid=add(centroid,mul(e.position,w));weight+=w;}
   auto target=weight>0?add(mul(s.player.position,.60f),mul(centroid,.40f/weight)):s.player.position;target.y=1.5f;
   focus=f==0?target:add(focus,mul(sub(target,focus),1-std::exp(-5.f/o.fps)));g.camera.target=focus;g.camera.position=add(focus,offset);
  }
  auto before=encodeExpedition(s,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);
  BeginDrawing();ClearBackground(BLACK);const float storm=o.storm*std::clamp(std::min((float(f)/o.fps-o.stormStart)/.25f,(o.stormEnd-float(f)/o.fps)/.25f),0.f,1.f);renderer.drawWorld(s,g.camera,false,0,0,storm,false);rlDrawRenderBatchActive();auto image=LoadImageFromScreen();ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  if(f%o.fps==0||f==o.frames-1)ExportImage(image,(std::filesystem::path(o.out)/("frame-"+std::to_string(f)+".png")).string().c_str());
  if(o.fd>=0){const char *at=static_cast<char*>(image.data);size_t left=size_t(o.width)*o.height*4;while(left){const auto n=write(o.fd,at,left);check(n>0,"video encoder pipe");at+=n;left-=size_t(n);}}
  UnloadImage(image);EndDrawing();check(before==encodeExpedition(s,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"renderer mutated gameplay");
  auto offset=sub(g.camera.position,g.camera.target);visual<<f<<','<<g.visualSettings.vegetation<<','<<renderer.missionVegetationCount()<<','<<storm<<','<<offset.x<<','<<offset.y<<','<<offset.z<<','<<g.camera.fovy<<'\n';
  trace<<f<<','<<double(f+1)/o.fps<<','<<s.player.hp<<','<<s.stats.shots<<','<<s.stats.kills<<','<<s.livingEnemies()<<','<<s.projectiles.size()<<','<<s.player.position.x<<','<<s.player.position.z<<','<<s.dynamite<<','<<s.player.dodge<<','<<s.powerUpsTaken<<','<<s.room<<','<<std::count_if(s.enemies.begin(),s.enemies.end(),[](const auto&e){return e.alive&&e.monster.type==23&&e.state==EnemyState::Charging;})<<','<<std::count_if(s.enemies.begin(),s.enemies.end(),[](const auto&e){return e.alive&&e.monstro&&e.lift>.5f;})<<','<<std::count_if(s.projectiles.begin(),s.projectiles.end(),[](const auto&p){return p.hostile;})<<'\n';
  if(s.dead){std::cout<<"TAKE death at frame "<<f<<'\n';break;}
 }
 std::cout<<"CLEAN_CAPTURE skipped_warnings="<<TrailerSuppressedWarnings<<" skipped_rings="<<TrailerSuppressedRings<<'\n';renderer.unload();CloseWindow();std::cout<<"CAPTURE seed="<<o.seed<<" room="<<o.room<<" mode="<<o.mode<<" hp="<<s.player.hp<<" shots="<<s.stats.shots<<" kills="<<s.stats.kills<<" dead="<<s.dead<<'\n';return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
