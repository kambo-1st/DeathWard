#include "render/SkinnedModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include "rlgl.h"
#include <array>
#include <iostream>
#include <stdexcept>
using namespace dw;
struct Candidate { const char *id,*label,*idle,*note; float span; bool height; };
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1500,1080,"Round Worm asset candidates");
 const std::array<Candidate,3> choices{{
  {"snake_yellow","A  DESERT SNAKE","Idle","Strong Western silhouette / long, low body",1.55f,false},
  {"meerkat","B  MEERKAT","IdleStanding","Upright burrower / existing stand transitions",1.12f,true},
  {"rat","C  RAT","Idle2","Scrappy burrower / low body and long tail",1.3f,false}}};
 std::array<RenderTexture2D,6> cards{};
 Camera3D camera{{1.8f,1.65f,3.1f},{0,.45f,0},{0,1,0},35,CAMERA_PERSPECTIVE};
 for(size_t i=0;i<choices.size();++i){const auto &c=choices[i];SkinnedModel mesh;MissionLighting light;
  if(!mesh.load(std::filesystem::path("assets/animals")/(std::string(c.id)+".glb")))throw std::runtime_error(c.id);
  if(!mesh.poseSequence(.2,{c.idle}))throw std::runtime_error("missing idle clip");
  const Vector3 face{0,0,1};const auto b=mesh.bounds({},face,1);
  const float scale=c.span/(c.height?b.max.y-b.min.y:std::max(b.max.x-b.min.x,b.max.z-b.min.z));
  // Same footprint reference, fixed scale across both poses. Position is only
  // centred for this gallery; there is no combat/spawn/animation adapter here.
  const Vector3 at{-(b.max.x+b.min.x)*.5f*scale,.015f-b.min.y*scale,-(b.max.z+b.min.z)*.5f*scale};
  std::cout<<c.id<<" scale="<<scale<<" authored_idle_xyz="<<b.max.x-b.min.x<<','<<b.max.y-b.min.y<<','<<b.max.z-b.min.z<<'\n';
  const char *clips[]{c.idle,"Attack"};
  for(int row=0;row<2;++row){
   const float seconds=row==0?.2f:mesh.clipDuration("Attack")*.45f;mesh.poseSequence(seconds,{clips[row]});
   auto draw=[&](Shader shader,Texture2D shadow){mesh.draw(at,face,scale,shader,shadow);};
   const auto actual=mesh.bounds(at,face,scale);
   std::cout<<"POSE "<<c.id<<' '<<clips[row]<<" time="<<seconds<<" height="<<actual.max.y-actual.min.y<<" ground="<<actual.min.y<<'\n';
   light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},12,.2f,12,WHITE);EndShaderMode();},[&](Shader m,Shader){draw(m,{});});
   auto &card=cards[i+size_t(row)*3];card=LoadRenderTexture(476,344);
   BeginTextureMode(card);ClearBackground({65,50,49,255});BeginMode3D(camera);
   light.beginPrimitives();DrawPlane({}, {12,12},{194,141,91,255});light.endPrimitives();draw(light.actorShader(),light.texture());
   DrawCircle3D({0,.025f,0},.39f,{1,0,0},90,{240,204,145,255});EndMode3D();EndTextureMode();
  }
  // Every original clip, using the actual game skinner, at start/middle/end.
  for(const auto &clip:mesh.clipNames())for(int frame=0;frame<3;++frame){
   mesh.poseSequence(mesh.clipDuration(clip)*float(frame)*.49f,{clip});const auto box=mesh.bounds({},face,1);
   if(!std::isfinite(box.min.x)||!std::isfinite(box.max.y)||box.max.y-box.min.y>5||box.max.z-box.min.z>8)throw std::runtime_error(std::string(c.id)+" invalid clip "+clip);
  }
  std::cout<<"PASS "<<c.id<<" clips="<<mesh.clipNames().size()<<" three samples per clip\n";
  mesh.unload();light.unload();
 }
 MainFont font;BeginDrawing();ClearBackground({26,32,34,255});font.draw("ROUND WORM - OWNED ASSET CANDIDATES",{24,22},30,{242,226,198,255});
 font.draw("Actual pack meshes and existing animations / preview sizes / ring = current 0.39 collision radius",{24,67},16,{184,191,184,255});
 for(size_t i=0;i<choices.size();++i){const float x=20+float(i)*494;
  font.draw(choices[i].label,{x+8,106},24,{244,210,150,255});
  DrawTextureRec(cards[i].texture,{0,0,476,-344},{x,146},WHITE);
  font.draw(choices[i].idle,{x+10,505},18,{222,220,205,255});
  DrawTextureRec(cards[i+3].texture,{0,0,476,-344},{x,548},WHITE);
  font.draw("Existing Attack clip",{x+10,907},18,{222,220,205,255});
 }
 font.draw("A: dangerous desert animal; needs a raised/coiled pose to fit this stationary shooter.",{24,961},18,{196,202,193,255});
 font.draw("B: strongest existing upright animation fit; friendlier animal silhouette.",{24,993},18,{196,202,193,255});
 font.draw("C: scrappy alternative; still needs a raised shooting pose. None has a dig clip.",{24,1025},18,{196,202,193,255});
 rlDrawRenderBatchActive();auto im=LoadImageFromScreen();bool ok=ExportImage(im,"docs/reports/first-floor-round-worm-models/candidates/pack-candidates.png");UnloadImage(im);EndDrawing();
 for(auto &card:cards)UnloadRenderTexture(card);font.unload();CloseWindow();if(!ok)throw std::runtime_error("image export");return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
