#include "render/SkinnedModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include "rlgl.h"
#include <array>
#include <iostream>
#include <stdexcept>
using namespace dw;
struct Candidate { const char *path,*label,*description; bool human; };
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1400,1080,"Frowning Gaper pack candidates");
 const std::array<Candidate,4> choices{{
 {"/tmp/deathward-gaper-candidates/thug_02.glb","A  THUG 02","Second Frontier thug",true},
 {"/tmp/deathward-gaper-candidates/frontier_bandit.glb","B  FRONTIER BANDIT","Different from the player model",true},
 {"assets/animals/boar.glb","C  BOAR","Ground creature; idle / walk / run / attack",false},
 {"assets/animals/wolf.glb","D  WOLF","Ground creature; idle / walk / run / attack",false}}};
 std::array<RenderTexture2D,4> cards{};Camera3D camera{{3.1f,2.8f,5.6f},{0,.95f,0},{0,1,0},32,CAMERA_PERSPECTIVE};
 for(size_t i=0;i<choices.size();++i){const auto &c=choices[i];SkinnedModel mesh;MissionLighting light;
  if(!mesh.load(c.path))throw std::runtime_error(c.path);
  if(c.human)mesh.posePursuer(.4,0,0,1);else mesh.pose(.4,0);
  const Vector3 face{0,0,1};const auto b=mesh.bounds({},face,1);float scale=c.human?2/(b.max.y-b.min.y):2/std::max(b.max.x-b.min.x,b.max.z-b.min.z);
  const Vector3 grounded{0,.015f-b.min.y*scale,0};
  const auto draw=[&](Shader shader,Texture2D shadow){mesh.draw(grounded,face,scale,shader,shadow);};
  light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},14,.2f,14,WHITE);EndShaderMode();},[&](Shader m,Shader){draw(m,{});});
  cards[i]=LoadRenderTexture(668,404);BeginTextureMode(cards[i]);ClearBackground({65,50,49,255});BeginMode3D(camera);
  light.beginPrimitives();DrawPlane({}, {14,14},{194,141,91,255});light.endPrimitives();draw(light.actorShader(),light.texture());DrawCircle3D({0,.025f,0},.6f,{1,0,0},90,{240,204,145,255});EndMode3D();EndTextureMode();mesh.unload();light.unload();
 }
 MainFont font;BeginDrawing();ClearBackground({26,32,34,255});font.draw("FROWNING GAPER - PACK CANDIDATES",{28,22},30,{242,226,198,255});font.draw("Actual owned 3D assets / preview only / ring shows the same collision footprint",{28,68},16,{184,191,184,255});
 for(size_t i=0;i<choices.size();++i){const float x=24+float(i%2)*688,y=104+float(i/2)*480;DrawTextureRec(cards[i].texture,{0,0,668,-404},{x,y},WHITE);font.draw(choices[i].label,{x+12,y+414},24,{244,210,150,255});font.draw(choices[i].description,{x+12,y+450},16,{196,202,193,255});}
 rlDrawRenderBatchActive();auto image=LoadImageFromScreen();const bool saved=ExportImage(image,"docs/reports/first-floor-gaper-models/candidates/pack-candidates.png");UnloadImage(image);EndDrawing();for(auto &card:cards)UnloadRenderTexture(card);font.unload();CloseWindow();if(!saved)throw std::runtime_error("image export");std::cout<<"PASS four actual pack candidates rendered, no gameplay edits\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
