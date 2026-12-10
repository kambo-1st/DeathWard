#include "render/SkinnedModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include "rlgl.h"
#include <array>
#include <filesystem>
#include <iostream>
#include <stdexcept>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-01/grounded-candidates";
struct Candidate {const char *path,*label,*action,*note;bool human=false;};
const std::array<Candidate,6> Choices{{
 {"/tmp/deathward-gaper-candidates/frontier_bandit.glb","H-A  FRONTIER BANDIT","Idle","Human sentry; gun / aim pose still needs fitting.",true},
 {"assets/animals/vulture.glb","H-B  VULTURE","Attack","Grounded bird; no authored projectile-spit clip."},
 {"assets/animals/snake_yellow.glb","H-C  YELLOW SNAKE","Attack","Existing strike; no spit or coiled idle clip."},
 {"assets/animals/wolf.glb","C-A  WOLF","Run","Predator silhouette; existing Run and Attack."},
 {"assets/animals/boar.glb","C-B  BOAR","Run","Clear rushing shape; also used by Monstro."},
 {"assets/animals/goat.glb","C-C  GOAT","Run","Head-first threat; existing Run and Attack."}}};
void check(bool ok,const std::string &why){if(!ok)throw std::runtime_error(why);}
void screenshot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"image export");UnloadImage(im);}
int main(){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1500,1020,"Grounded pack alternatives");SetTargetFPS(0);
 std::array<RenderTexture2D,12> cards{};MainFont font;int clips=0,samples=0;
 for(size_t i=0;i<Choices.size();++i){const auto &c=Choices[i];SkinnedModel mesh;MissionLighting light;check(mesh.load(c.path),c.path);
  check(mesh.poseBlend("Idle",.25f,"Idle",.25f,0),"Idle pose");const Vector3 forward{0,0,1};auto reference=mesh.bounds({},forward,1);
  const float scale=c.human?2/(reference.max.y-reference.min.y):1.8f/std::max(reference.max.x-reference.min.x,reference.max.z-reference.min.z);
  for(const auto &clip:mesh.clipNames()){++clips;for(float t:{0.f,.25f,.5f,.75f,1.f}){check(mesh.poseBlend(clip.c_str(),t,clip.c_str(),t,0),"clip sample");auto b=mesh.bounds({},forward,1);check(std::isfinite(b.min.x)&&std::isfinite(b.max.y)&&b.max.y-b.min.y<12&&b.max.z-b.min.z<12,"bounded clip");++samples;}}
  Camera3D camera{{3.5f,3.2f,6},{0,c.human?.9f:.6f,0},{0,1,0},3.3f,CAMERA_ORTHOGRAPHIC};
  for(int pose=0;pose<2;++pose){const char *clip=pose?c.action:"Idle";const float phase=pose?.45f:.25f;check(mesh.poseBlend(clip,phase,clip,phase,0),"preview pose");
   const Vector3 face=c.human&&pose?Vector3{.85f,0,.52f}:forward;const auto b=mesh.bounds({},face,scale);
   const Vector3 at{-(b.max.x+b.min.x)*.5f,.025f-b.min.y,-(b.max.z+b.min.z)*.5f};
   auto draw=[&](Shader shader,Texture2D shadow){mesh.draw(at,face,scale,shader,shadow);};
   light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,18,WHITE);EndShaderMode();},[&](Shader m,Shader){draw(m,{});});
   auto &card=cards[i+size_t(pose)*6];card=LoadRenderTexture(476,326);BeginTextureMode(card);ClearBackground({66,52,51,255});BeginMode3D(camera);
   light.beginPrimitives();DrawPlane({}, {18,18},{194,141,91,255});light.endPrimitives();draw(light.actorShader(),light.texture());
   DrawCircle3D({0,.03f,0},i<3?.65f:.6f,{1,0,0},90,{240,204,145,255});EndMode3D();EndTextureMode();
   std::cout<<"POSE "<<c.label<<' '<<clip<<" scale="<<scale<<" minY="<<b.min.y+at.y<<" height="<<b.max.y-b.min.y<<'\n';
  }mesh.unload();light.unload();
 }
 const Color paper{242,226,198,255},gold{244,210,150,255},muted{184,191,184,255};
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("GROUNDED ALTERNATIVES - TWO CHOICES TO MAKE",{24,18},28,paper);
 font.draw("Actual pack models. Candidate previews; no replacements selected or integrated in this revision.",{24,61},16,muted);
 for(int row=0;row<2;++row){const float y=103+row*437.f;font.draw(row?"CHARGER - RUSHING ENEMY":"HORF - STATIONARY SHOOTER",{24,y},24,gold);
  for(int col=0;col<3;++col){const size_t i=size_t(row*3+col);const float x=20+494.f*col;font.draw(Choices[i].label,{x+8,y+36},21,paper);
   DrawTextureRec(cards[i+(row?6:0)].texture,{0,0,476,-326},{x,y+70},WHITE);font.draw(Choices[i].note,{x+4,y+406},12,muted);
  }
 }font.draw("Miner01 remains a separate review. Rings show the retained gameplay footprint; visual sizes are provisional.",{24,993},14,muted);screenshot("grounded-candidates.png");EndDrawing();
 for(int row=0;row<2;++row){BeginDrawing();ClearBackground({26,32,34,255});font.draw(row?"CHARGER - IDLE / RUN":"HORF - IDLE / ATTACK COMPARISON",{24,20},28,paper);
  font.draw(row?"Existing clips at fixed scale. Movement speed and collision would stay unchanged.":"The bandit shows two idle views; weapon and aiming pose are pending. Animals use their existing Attack clip.",{24,64},14,muted);
  for(int col=0;col<3;++col){const size_t i=size_t(row*3+col);const float x=20+494.f*col;font.draw(Choices[i].label,{x+8,104},21,gold);
   for(int pose=0;pose<2;++pose){const float y=145+pose*383.f;DrawTextureRec(cards[i+size_t(pose)*6].texture,{0,0,476,-326},{x,y},WHITE);font.draw(pose?(Choices[i].human?"Second idle view / aim pose pending":Choices[i].action):"Idle",{x+8,y+338},16,paper);}
   font.draw(Choices[i].note,{x+4,935},12,muted);
  }screenshot(row?"charger-idle-run.png":"horf-idle-attack.png");EndDrawing();
 }
 for(auto &card:cards)UnloadRenderTexture(card);
 font.unload();CloseWindow();std::cout<<"PASS six candidates / "<<clips<<" clips / "<<samples<<" bounded samples; preview only\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
