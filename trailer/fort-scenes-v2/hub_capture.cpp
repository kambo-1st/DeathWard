#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "rlgl.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <chrono>
#include <unistd.h>
using namespace dw;
void check(bool value,const char *why){if(!value)throw std::runtime_error(why);}
struct Shot{Vector3 start{},goal{},focus{},offset{},travel{};float wait=0,preroll=4.2f;};
// The scene, geometry, navigation, animation and actor systems are the shipped hub.
// Only the starting position, ordinary walk destination and camera are staged.
std::string state(const Game &g){
 std::ostringstream out;out<<std::setprecision(17)<<g.town.time<<' '<<g.townObjects.time();
 auto vector=[&](Vector3 p){out<<' '<<p.x<<' '<<p.y<<' '<<p.z;};
 vector(g.town.player.position);vector(g.town.player.facing);
 out<<' '<<g.town.player.hp;
 for(const auto&r:g.characters.residents()){out<<' '<<r.definition.id<<' '<<r.phase;vector(r.position);vector(r.facing);}
 for(const auto&r:g.questCharacters.residents()){out<<' '<<r.definition.id<<' '<<r.phase;vector(r.position);}
 return out.str();
}
int main(int argc,char**argv){try{
 std::string spec,out;int frames=120,width=1920,height=1080,fd=-1;
 for(int i=1;i+1<argc;i+=2){std::string k=argv[i],v=argv[i+1];if(k=="--spec")spec=v;else if(k=="--out")out=v;else if(k=="--frames")frames=std::stoi(v);else if(k=="--width")width=std::stoi(v);else if(k=="--height")height=std::stoi(v);else if(k=="--video-fd")fd=std::stoi(v);else throw std::runtime_error("Unknown argument "+k);}
 Shot shot;std::ifstream file(spec);std::string key;
 while(file>>key){if(key=="start")file>>shot.start.x>>shot.start.z;else if(key=="goal")file>>shot.goal.x>>shot.goal.z;else if(key=="focus")file>>shot.focus.x>>shot.focus.y>>shot.focus.z;else if(key=="offset")file>>shot.offset.x>>shot.offset.y>>shot.offset.z;else if(key=="travel")file>>shot.travel.x>>shot.travel.y>>shot.travel.z;else if(key=="wait")file>>shot.wait;else if(key=="preroll")file>>shot.preroll;else throw std::runtime_error("Unknown shot field "+key);}
 check(!out.empty()&&frames>0,"valid output and frames");std::filesystem::create_directories(out);
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(width,height,"Roughshod / Fort Mercy capture");SetTargetFPS(0);
 auto temp=std::filesystem::path("/tmp/roughshod-fort-scenes-v2")/("take-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Game g(temp/"campaign.save",HubKind::Redstone);check(g.town.loaded()&&g.error.empty(),"original Fort Mercy loads");
 g.visualSettings=loadVisualSettings("/home/kambo/.local/share/deathward/visual.cfg");g.visualSettings.vegetation=350;g.visualSettings.visualHelpers=false;g.debug=false;g.paused=false;g.sandstorm=false;
 auto place=[&](Vector3 wanted){Vector3 best{};float nearest=1e9;for(int x=-4;x<=4;++x)for(int z=-4;z<=4;++z){auto p=add(wanted,{x*.2f,0,z*.2f});if(!g.town.walkable(p))continue;float d=planarDistance(wanted,p);if(d<nearest){nearest=d;best=p;}}check(nearest<1,"shot position fits normal navigation");best.y=g.town.height(best)+.85f;return best;};
 g.town.player.position=place(shot.start);const auto goal=place(shot.goal);g.town.player.facing=unit(sub(goal,g.town.player.position));g.town.stop();
 auto step=[&](){g.townObjects.update(Tick,[&](Vector3 p){return g.town.height(p);},g.town.player.position);g.town.setMovingSolids(g.townObjects.solids());g.town.step({},Tick);g.animals.update(Tick,g.town);g.characters.update(Tick,g.town);g.questCharacters.update(Tick,g.town);};
 for(int i=0;i<int(shot.preroll*60);++i)step();
 Renderer renderer;g.camera.target=shot.focus;g.camera.position=add(shot.focus,shot.offset);g.camera.up={0,1,0};g.camera.fovy=45;g.camera.projection=CAMERA_PERSPECTIVE;
 BeginDrawing();renderer.draw(g);EndDrawing();
 std::ofstream trace(std::filesystem::path(out)/"trace.csv");trace<<"frame,time,hp,x,y,z,walkable,draw_state_unchanged,screen_x,screen_y,speed\n";
 std::ofstream events(std::filesystem::path(out)/"events.csv");events<<"time,kind,x,z,listener_x,listener_z,camera_x,camera_z,target_x,target_z\n";
 std::ofstream visual(std::filesystem::path(out)/"visual.csv");visual<<"frame,vegetation_percent,offset_x,offset_y,offset_z,fovy\n";
 bool walking=false;
 for(int f=0;f<frames;++f){
  if(!walking&&f/30.f>=shot.wait){check(g.town.moveTo(goal),"ordinary hub route exists");walking=true;}
  for(int i=0;i<2;++i)step();
  float progress=f/120.f;g.camera.target=shot.focus;g.camera.position=add(add(shot.focus,shot.offset),mul(shot.travel,progress));
  auto before=state(g);BeginDrawing();renderer.draw(g);rlDrawRenderBatchActive();auto image=LoadImageFromScreen();ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
  if(f%30==0||f==frames-1)ExportImage(image,(std::filesystem::path(out)/("frame-"+std::to_string(f)+".png")).string().c_str());
  if(fd>=0){const char *at=static_cast<char*>(image.data);size_t left=size_t(width)*height*4;while(left){auto n=write(fd,at,left);check(n>0,"encoder pipe");left-=size_t(n);at+=n;}}
  UnloadImage(image);EndDrawing();check(before==state(g),"hub drawing mutated actor state");
  const auto offset=sub(g.camera.position,g.camera.target);visual<<f<<",350,"<<offset.x<<','<<offset.y<<','<<offset.z<<','<<g.camera.fovy<<'\n';
  const auto p=g.town.player.position;trace<<f<<','<<(f+1)/30.0<<','<<g.town.player.hp<<','<<p.x<<','<<p.y<<','<<p.z<<','<<g.town.walkable(p)<<",1,"<<GetWorldToScreen(p,g.camera).x<<','<<GetWorldToScreen(p,g.camera).y<<','<<length(g.town.player.velocity)<<'\n';
 }
 std::cout<<"FORT_CAPTURE frames="<<frames<<" residents="<<g.characters.residents().size()<<" position="<<g.town.player.position.x<<','<<g.town.player.position.z<<" original_scene=1 hud=0 helpers=0\n";
 renderer.unload();CloseWindow();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
