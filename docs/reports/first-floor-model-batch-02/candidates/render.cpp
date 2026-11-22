#include "render/StaticPropModel.hpp"
#include "render/SkinnedModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-02/candidates";
struct Choice {const char *file,*label,*note,*idle,*action;float height,span,rotation;};
const std::array<Choice,6> choices{{
 {"/tmp/deathward-model-batch-02/coffin.glb","K-A  UPRIGHT COFFIN","Destructible relic; original body and lid.",nullptr,nullptr,1.55f,.96f,Pi/2},
 {"/tmp/deathward-model-batch-02/grave.glb","K-B  GRAVE MARKER","Buried cache; source marker and mound.",nullptr,nullptr,1.55f,.96f,0},
 {"/tmp/deathward-model-batch-02/quarry_machine.glb","M-A  QUARRY MACHINE","Pump base; needs clear blood / donation cues.",nullptr,nullptr,1.9f,1.3f,0},
 {"/tmp/deathward-model-batch-02/alcohol_barrel.glb","M-B  TAPPED BARREL","Reservoir base; needs medical fittings / cues.",nullptr,nullptr,1.9f,1.1f,0},
 {"assets/animals/eagle.glb","F-A  EAGLE","FlyIdle, Fly and FlyingAttack already exist.","FlyIdle","FlyingAttack",1,1.6f,0},
 {"assets/animals/vulture.glb","F-B  VULTURE","Fly exists; airborne shot pose needs adapting.","Fly","Attack",1,1.6f,0}
}};
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"image export");UnloadImage(im);}
int main(){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1200,1360,"Next owned-model candidate batch");SetTargetFPS(0);
 std::array<RenderTexture2D,12> cards{};MainFont font;int clips=0,samples=0;
 for(size_t i=0;i<choices.size();++i){const auto &c=choices[i];StaticPropModel prop;SkinnedModel bird;MissionLighting light;const bool flying=c.idle;const Vector3 face{0,0,1};float scale;
  auto basis=MatrixRotateX(c.rotation);
  if(flying){check(bird.load(c.file),"bird load");check(bird.poseBlend(c.idle,.25f,c.idle,.25f,0),"bird idle");const auto b=bird.bounds({},face,1);scale=c.span/std::max(b.max.x-b.min.x,b.max.z-b.min.z);
   for(const auto &clip:bird.clipNames()){++clips;for(float phase:{0.f,.25f,.5f,.75f,1.f}){check(bird.poseBlend(clip.c_str(),phase,clip.c_str(),phase,0),"bird clip");auto box=bird.bounds({},face,1);check(std::isfinite(box.max.y)&&box.max.y-box.min.y<12&&box.max.z-box.min.z<12,"bounded bird clip");++samples;}}
  }else{check(prop.prepare(c.file),"prop load");const auto b=prop.bounds(basis);scale=std::min(c.height/(b.max.y-b.min.y),c.span/std::max(b.max.x-b.min.x,b.max.z-b.min.z));}
  Camera3D camera{{3.5f,3.2f,6},{0,flying?.85f:.65f,0},{0,1,0},2.6f,CAMERA_ORTHOGRAPHIC};
  for(int pose=0;pose<2;++pose){
   Matrix transform{};Vector3 at{};Box bounds{};
   if(flying){const char *clip=pose?c.action:c.idle;const float phase=pose?.45f:.25f;check(bird.poseBlend(clip,phase,clip,phase,0),"bird chosen pose");bounds=bird.bounds({},face,scale);at={-(bounds.min.x+bounds.max.x)*.5f,.9f-(bounds.min.y+bounds.max.y)*.5f,-(bounds.min.z+bounds.max.z)*.5f};}
   else{transform=MatrixMultiply(MatrixMultiply(basis,MatrixScale(scale,scale,scale)),MatrixRotateY(pose?Pi/2:0));bounds=prop.bounds(transform);transform=MatrixMultiply(transform,MatrixTranslate(-(bounds.min.x+bounds.max.x)*.5f,.025f-bounds.min.y,-(bounds.min.z+bounds.max.z)*.5f));}
   auto draw=[&](Shader s,Texture2D shadow){if(flying)bird.draw(at,face,scale,s,shadow);else prop.draw(transform,s,shadow);};
   light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,18,WHITE);EndShaderMode();},[&](Shader m,Shader){draw(m,{});});
   auto &card=cards[i+size_t(pose)*6];card=LoadRenderTexture(570,310);BeginTextureMode(card);ClearBackground({66,52,51,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {18,18},{194,141,91,255});light.endPrimitives();draw(light.actorShader(),light.texture());EndMode3D();EndTextureMode();
   std::cout<<c.label<<" pose="<<pose<<" scale="<<scale<<" height="<<bounds.max.y-bounds.min.y<<" span="<<std::max(bounds.max.x-bounds.min.x,bounds.max.z-bounds.min.z)<<'\n';
  }light.unload();prop.unload();bird.unload();
 }
 const Color paper{242,226,198,255},gold{244,210,150,255},muted{184,191,184,255};
 const char *roles[]{"SECRET-ROOM KEEPER / DESTRUCTIBLE RELIC","BLOOD MACHINE / OWNED BASE PROPS","BROTHER BOBBY / FLYING COMPANION"};
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("NEXT THREE REPLACEMENTS - OWNED PACK CANDIDATES",{24,18},27,paper);font.draw("Actual meshes, textures and clips. No model selection or production changes in this preview.",{24,62},16,muted);
 for(int row=0;row<3;++row){float y=110+row*405.f;font.draw(roles[row],{24,y},21,gold);for(int col=0;col<2;++col){size_t i=size_t(row*2+col);float x=20+590.f*col;font.draw(choices[i].label,{x+8,y+32},21,paper);DrawTextureRec(cards[i].texture,{0,0,570,-310},{x,y+64},WHITE);font.draw(choices[i].note,{x+4,y+380},14,muted);}}
 shot("candidates.png");EndDrawing();
 SetWindowSize(1200,900);for(int i=0;i<2;++i){BeginDrawing();ClearBackground(BLACK);EndDrawing();}
 const char *files[]{"keeper-detail.png","machine-detail.png","familiar-detail.png"};
 for(int row=0;row<3;++row){BeginDrawing();ClearBackground({26,32,34,255});font.draw(roles[row],{24,18},26,paper);font.draw(row==2?"Existing flight / action samples. Flight anchoring and saved shot timing still need integration.":"Original complete props, front / side. Footprint fit and interactive cues still need integration.",{24,62},15,muted);
  for(int col=0;col<2;++col){size_t i=size_t(row*2+col);float x=20+590.f*col;font.draw(choices[i].label,{x+8,106},22,gold);for(int pose=0;pose<2;++pose){float y=146+pose*348.f;DrawTextureRec(cards[i+size_t(pose)*6].texture,{0,0,570,-310},{x,y},WHITE);font.draw(row==2?(pose?choices[i].action:choices[i].idle):(pose?"Side":"Front"),{x+8,y+316},16,paper);}font.draw(choices[i].note,{x+4,858},14,muted);}shot(files[row]);EndDrawing();
 }
 for(auto &card:cards)UnloadRenderTexture(card);font.unload();CloseWindow();std::cout<<"PASS four complete static assets, two birds, "<<clips<<" clips / "<<samples<<" samples; twelve lit previews\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
