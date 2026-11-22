#include "render/SkinnedModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include "rlgl.h"
#include <array>
#include <iostream>
#include <stdexcept>
using namespace dw;
struct Candidate { const char *id,*label,*idle,*attack; };
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1500,1080,"Duke boss asset candidates");
 const std::array<Candidate,3> choices{{
  {"bumblebee","A  BUMBLEBEE","Fly","Attack"},
  {"vulture","B  VULTURE","Fly","Attack"},
  {"eagle","C  EAGLE","FlyIdle","FlyingAttack"}}};
 std::array<RenderTexture2D,6> cards{};
 Camera3D camera{{5.4f,5.0f,10.2f},{0,1.8f,0},{0,1,0},35,CAMERA_PERSPECTIVE};
 for(size_t i=0;i<choices.size();++i){const auto &c=choices[i];SkinnedModel mesh;MissionLighting light;
  if(!mesh.load(std::filesystem::path("assets/animals")/(std::string(c.id)+".glb")))throw std::runtime_error(c.id);
  mesh.poseBlend(c.idle,.25f,c.idle,.25f,0);
  const Vector3 face{0,0,1};const auto b=mesh.bounds({},face,1);
  const float scale=4.6f/std::max(b.max.x-b.min.x,b.max.z-b.min.z);
  // Provisional fixed gallery scale across poses; centre each still so source
  // root travel (especially the bee's attack ascent) cannot crop the preview.
  std::cout<<c.id<<" scale="<<scale<<" authored_flight_xyz="<<b.max.x-b.min.x<<','<<b.max.y-b.min.y<<','<<b.max.z-b.min.z<<'\n';
  const char *clips[]{c.idle,c.attack};
  for(int row=0;row<2;++row){
   const float phase=row==0?.25f:.45f;mesh.poseBlend(clips[row],phase,clips[row],phase,0);
   const auto posed=mesh.bounds({},face,1);
   const Vector3 at{-(posed.max.x+posed.min.x)*.5f*scale,2.6f-(posed.max.y+posed.min.y)*.5f*scale,-(posed.max.z+posed.min.z)*.5f*scale};
   auto draw=[&](Shader shader,Texture2D shadow){mesh.draw(at,face,scale,shader,shadow);};
   const auto actual=mesh.bounds(at,face,scale);
   std::cout<<"POSE "<<c.id<<' '<<clips[row]<<" phase="<<phase<<" height="<<actual.max.y-actual.min.y<<" ground="<<actual.min.y<<'\n';
   light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},25,.2f,25,WHITE);EndShaderMode();},[&](Shader m,Shader){draw(m,{});});
   auto &card=cards[i+size_t(row)*3];card=LoadRenderTexture(476,344);
   BeginTextureMode(card);ClearBackground({65,50,49,255});BeginMode3D(camera);
   light.beginPrimitives();DrawPlane({}, {25,25},{194,141,91,255});light.endPrimitives();draw(light.actorShader(),light.texture());
   DrawCircle3D({0,.025f,0},1.61538462f,{1,0,0},90,{240,204,145,255});EndMode3D();EndTextureMode();
  }
  for(const auto &clip:mesh.clipNames())for(int frame=0;frame<3;++frame){
   mesh.poseBlend(clip.c_str(),float(frame)*.5f,clip.c_str(),float(frame)*.5f,0);const auto box=mesh.bounds({},face,1);
   if(!std::isfinite(box.min.x)||!std::isfinite(box.max.y)||box.max.y-box.min.y>10||box.max.z-box.min.z>10)throw std::runtime_error(std::string(c.id)+" invalid clip "+clip);
  }
  std::cout<<"PASS "<<c.id<<" clips="<<mesh.clipNames().size()<<" three clamped samples per clip\n";
  mesh.unload();light.unload();
 }
 MainFont font;BeginDrawing();ClearBackground({26,32,34,255});font.draw("DUKE - OPENING BOSS ASSET CANDIDATES",{24,22},30,{242,226,198,255});
 font.draw("Actual owned models / existing poses centred for comparison / ring = current boss collision radius",{24,67},16,{184,191,184,255});
 for(size_t i=0;i<choices.size();++i){const float x=20+float(i)*494;
  font.draw(choices[i].label,{x+8,106},24,{244,210,150,255});
  DrawTextureRec(cards[i].texture,{0,0,476,-344},{x,146},WHITE);
  font.draw(choices[i].idle,{x+10,505},18,{222,220,205,255});
  DrawTextureRec(cards[i+3].texture,{0,0,476,-344},{x,548},WHITE);
  font.draw(choices[i].attack,{x+10,907},18,{222,220,205,255});
 }
 font.draw("A: closest swarm-boss theme; shares the Pooter / Full Fly mesh family.",{24,961},18,{196,202,193,255});
 font.draw("B: distinct frontier scavenger; insect minions and spawn cue need a visual interpretation.",{24,993},18,{196,202,193,255});
 font.draw("C: existing hover / flying-attack transitions; slimmer body needs careful collision fitting.",{24,1025},18,{196,202,193,255});
 rlDrawRenderBatchActive();auto im=LoadImageFromScreen();bool ok=ExportImage(im,"docs/reports/first-floor-duke-models/candidates/pack-candidates.png");UnloadImage(im);EndDrawing();
 for(auto &card:cards) { UnloadRenderTexture(card); }
 font.unload();CloseWindow();if(!ok)throw std::runtime_error("image export");return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
