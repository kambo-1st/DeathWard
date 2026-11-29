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
using namespace dw;
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
Vector3 snap8(Vector3 v){auto result=Vector3{};float best=-1e9;for(int i=0;i<8;++i){auto d=rotateY({1,0,0},i*Pi/4);float score=dot(d,v);if(score>best){best=score;result=d;}}return length(v)>.08f?result:Vector3{};}
struct Options {std::string mode="audit",out;int seed=2,room=-1,frames=180,fps=30,width=1920,height=1080,fd=-1,warmup=0;float zoom=165;};
Options options(int argc,char**argv){Options o;for(int i=1;i+1<argc;i+=2){std::string k=argv[i],v=argv[i+1];if(k=="--mode")o.mode=v;else if(k=="--out")o.out=v;else if(k=="--seed")o.seed=std::stoi(v);else if(k=="--room")o.room=std::stoi(v);else if(k=="--frames")o.frames=std::stoi(v);else if(k=="--fps")o.fps=std::stoi(v);else if(k=="--width")o.width=std::stoi(v);else if(k=="--height")o.height=std::stoi(v);else if(k=="--video-fd")o.fd=std::stoi(v);else if(k=="--warmup")o.warmup=std::stoi(v);else if(k=="--zoom")o.zoom=std::stof(v);else throw std::runtime_error("Unknown option "+k);}return o;}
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
  return in;
 }
};
int main(int argc,char**argv){try{
 auto o=options(argc,argv);std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(o.width,o.height,"Roughshod trailer capture");SetTargetFPS(0);
 auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto temp=std::filesystem::path("/tmp/roughshod-trailer")/("take-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 if(o.mode=="audit"){
  std::ofstream out(o.out);out<<"seed,room,kind,source,actors,description\n";
  for(int seed=0;seed<12;++seed){Game g(temp/(std::to_string(seed)+".save"));g.seedText=std::to_string(seed);g.nextBalancePreset=preset;g.launch(true);check(bool(g.run),"audit launch");auto &s=*g.run;
   for(int i=0;i<s.arena.roomCount();++i){const auto &r=s.arena.rooms[size_t(i)];std::string desc;int alive=0;for(const auto &e:s.roomEnemies(i))if(e.alive&&!e.environment){++alive;auto model=EnemyModels::selection(e);desc+=std::to_string(e.monster.type)+"."+std::to_string(e.monster.variant)+"="+(model?model->asset:"procedural")+";";}
    out<<seed<<','<<i<<','<<int(r.kind)<<','<<r.sourceCombatTemplate<<','<<alive<<','<<desc<<'\n';}
  }
  CloseWindow();return 0;
 }
 check(o.fps>0&&60%o.fps==0&&o.frames>0,"capture cadence");std::filesystem::create_directories(o.out);
 Game g(temp/"campaign.save");g.debug=false;g.seedText=std::to_string(o.seed);g.nextBalancePreset=preset;g.visualSettings=loadVisualSettings("/home/kambo/.local/share/deathward/visual.cfg");g.launch(true);check(bool(g.run),"capture launch");auto &s=*g.run;
 if(o.room>=0)s.jumpDebug(o.room);check(!s.godMode&&!s.debugScenario&&s.player.hp==6,"normal starting health and mechanics");s.message.clear();s.messageTime=0;g.paused=false;g.setDefaultZoom(o.zoom);g.updateCamera(10);
 Renderer renderer;renderer.shotSize=35;renderer.setGroundDetail(g.visualSettings.groundDetail);
 // Prime the normal renderer once so vegetation preference and scene resources are initialized.
 BeginDrawing();renderer.draw(g);EndDrawing();s.audioCues.clear();Controller control;
 std::ofstream audio(std::filesystem::path(o.out)/"events.csv"),trace(std::filesystem::path(o.out)/"trace.csv");audio<<"time,kind,x,z,listener_x,listener_z,camera_x,camera_z,target_x,target_z\n";trace<<"frame,time,hp,shots,kills,living,projectiles,x,z,dynamite,dodge,powerups,room\n";
 for(int t=0;t<o.warmup;++t){s.step(control.next(s,o.mode,t));s.audioCues.clear();}control=Controller{};check(!s.dead,"warmup survived");
 for(int f=0;f<o.frames;++f){
  for(int substep=0;substep<60/o.fps;++substep){int tick=f*(60/o.fps)+substep;s.step(control.next(s,o.mode,tick));g.updateCamera(Tick);
   for(auto cue:s.audioCues.cues())audio<<tick*double(Tick)<<','<<int(cue.kind)<<','<<cue.position.x<<','<<cue.position.z<<','<<s.player.position.x<<','<<s.player.position.z<<','<<g.camera.position.x<<','<<g.camera.position.z<<','<<g.camera.target.x<<','<<g.camera.target.z<<'\n';s.audioCues.clear();
  }
  auto before=encodeExpedition(s,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);
  BeginDrawing();ClearBackground(BLACK);renderer.drawWorld(s,g.camera,false,0,0,0,false);rlDrawRenderBatchActive();auto image=LoadImageFromScreen();ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  if(f%o.fps==0||f==o.frames-1)ExportImage(image,(std::filesystem::path(o.out)/("frame-"+std::to_string(f)+".png")).string().c_str());
  if(o.fd>=0){const char *at=static_cast<char*>(image.data);size_t left=size_t(o.width)*o.height*4;while(left){const auto n=write(o.fd,at,left);check(n>0,"video encoder pipe");at+=n;left-=size_t(n);}}
  UnloadImage(image);EndDrawing();check(before==encodeExpedition(s,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"renderer mutated gameplay");
  trace<<f<<','<<double(f+1)/o.fps<<','<<s.player.hp<<','<<s.stats.shots<<','<<s.stats.kills<<','<<s.livingEnemies()<<','<<s.projectiles.size()<<','<<s.player.position.x<<','<<s.player.position.z<<','<<s.dynamite<<','<<s.player.dodge<<','<<s.powerUpsTaken<<','<<s.room<<'\n';
  if(s.dead){std::cout<<"TAKE death at frame "<<f<<'\n';break;}
 }
 renderer.unload();CloseWindow();std::cout<<"CAPTURE seed="<<o.seed<<" room="<<o.room<<" mode="<<o.mode<<" hp="<<s.player.hp<<" shots="<<s.stats.shots<<" kills="<<s.stats.kills<<" dead="<<s.dead<<'\n';return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
