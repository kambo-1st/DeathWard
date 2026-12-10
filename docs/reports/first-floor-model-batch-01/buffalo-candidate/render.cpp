#include "render/SkinnedModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include "rlgl.h"
#include <array>
#include <filesystem>
#include <iostream>
#include <stdexcept>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-01/buffalo-candidate";
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1200,900,"Buffalo and wolf pack comparison");
 std::array<RenderTexture2D,4> cards{};MainFont font;
 for(int animal=0;animal<2;++animal){
  const char *name=animal?"wolf":"buffalo";SkinnedModel mesh;MissionLighting light;
  check(mesh.load(std::filesystem::path("assets/animals")/(std::string(name)+".glb")),"model load");
  check(mesh.poseBlend("Idle",.25f,"Idle",.25f,0),"Idle clip");
  const Vector3 forward{0,0,1};const auto reference=mesh.bounds({},forward,1);
  const float scale=1.8f/std::max(reference.max.x-reference.min.x,reference.max.z-reference.min.z);
  for(const char *clip:{"Idle","Walk","Run","Attack"})check(mesh.poseBlend(clip,.45f,clip,.45f,0),"existing action clip");
  Camera3D camera{{3.5f,2.8f,6},{0,.6f,0},{0,1,0},2.8f,CAMERA_ORTHOGRAPHIC};
  for(int pose=0;pose<2;++pose){
   const char *clip=pose?"Run":"Idle";const float phase=pose?.45f:.25f;check(mesh.poseBlend(clip,phase,clip,phase,0),"preview pose");
   const auto b=mesh.bounds({},forward,scale);const Vector3 at{-(b.max.x+b.min.x)*.5f,.025f-b.min.y,-(b.max.z+b.min.z)*.5f};
   auto draw=[&](Shader s,Texture2D shadow){mesh.draw(at,forward,scale,s,shadow);};
   light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,18,WHITE);EndShaderMode();},[&](Shader m,Shader){draw(m,{});});
   auto &card=cards[animal+2*pose];card=LoadRenderTexture(570,320);BeginTextureMode(card);ClearBackground({66,52,51,255});BeginMode3D(camera);
   light.beginPrimitives();DrawPlane({}, {18,18},{194,141,91,255});light.endPrimitives();draw(light.actorShader(),light.texture());
   DrawCircle3D({0,.03f,0},.6f,{1,0,0},90,{240,204,145,255});EndMode3D();EndTextureMode();
   std::cout<<name<<' '<<clip<<" scale="<<scale<<" height="<<b.max.y-b.min.y<<'\n';
  }mesh.unload();light.unload();
 }
 const Color paper{242,226,198,255},gold{244,210,150,255},muted{184,191,184,255};
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("CHARGER - BUFFALO CANDIDATE / CURRENT WOLF",{24,18},27,paper);
 font.draw("Actual owned models. Pack labels this animal Cape buffalo; it is not an American bison.",{24,61},16,muted);
 for(int animal=0;animal<2;++animal){const float x=20+590.f*animal;font.draw(animal?"WOLF - CURRENT":"CAPE BUFFALO - CANDIDATE",{x+6,100},22,gold);
  for(int pose=0;pose<2;++pose){const float y=145+pose*354.f;DrawTextureRec(cards[animal+2*pose].texture,{0,0,570,-320},{x,y},WHITE);font.draw(pose?"RUN":"IDLE",{x+8,y+326},16,paper);}
 }
 font.draw("Same 1.8 visual span at idle; rings show the existing 0.6 collision radius. Preview only.",{24,865},15,muted);
 rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/"buffalo-vs-wolf.png").string().c_str()),"image export");UnloadImage(im);EndDrawing();
 for(auto &c:cards)UnloadRenderTexture(c);font.unload();CloseWindow();std::cout<<"PASS original models / existing Idle Walk Run Attack clips / four previews\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
