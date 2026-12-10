#include "render/StaticPropModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1440,1010,"Stationary Horf candidates");SetTargetFPS(0);
 std::array<RenderTexture2D,4> cards{};MainFont font;
 const char *names[]{"mounted_gun","cactus"};const char *labels[]{"A  MOUNTED CHAIN GUN","B  ROOTED CACTUS"};
 for(int i=0;i<2;++i){StaticPropModel model;MissionLighting light;
  if(!model.prepare(std::filesystem::path("/tmp/deathward-stationary-horf")/(std::string(names[i])+".glb")))throw std::runtime_error("candidate load");
  auto source=model.bounds();float scale=1.5f/std::max(source.max.x-source.min.x,source.max.z-source.min.z);
  Camera3D camera{{3.5f,3.2f,6},{0,.65f,0},{0,1,0},2.8f,CAMERA_ORTHOGRAPHIC};
  for(int view=0;view<2;++view){auto transform=MatrixMultiply(MatrixScale(scale,scale,scale),MatrixRotateY(view?Pi/2:0));const auto b=model.bounds(transform);
   transform=MatrixMultiply(transform,MatrixTranslate(-(b.max.x+b.min.x)*.5f,.025f-b.min.y,-(b.max.z+b.min.z)*.5f));
   light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},16,.2f,16,WHITE);EndShaderMode();},[&](Shader m,Shader){model.draw(transform,m);});
   auto &card=cards[size_t(view*2+i)];card=LoadRenderTexture(688,338);BeginTextureMode(card);ClearBackground({66,52,51,255});BeginMode3D(camera);
   light.beginPrimitives();DrawPlane({}, {16,16},{194,141,91,255});light.endPrimitives();model.draw(transform,light.actorShader(),light.texture());DrawCircle3D({0,.03f,0},.65f,{1,0,0},90,{240,204,145,255});EndMode3D();EndTextureMode();
   std::cout<<names[i]<<" view="<<view<<" scale="<<scale<<" height="<<b.max.y-b.min.y<<" grounded="<<model.bounds(transform).min.y<<'\n';
  }light.unload();model.unload();
 }
 const Color paper{242,226,198,255},muted{184,191,184,255},gold{244,210,150,255};
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("HORF - MODELS THAT BELONG IN ONE PLACE",{24,18},28,paper);
 font.draw("Actual pack assets. Both are static meshes. No model choice or gameplay changes yet.",{24,63},16,muted);
 for(int i=0;i<2;++i){const float x=22+708.f*i;font.draw(labels[i],{x+6,108},24,gold);
  for(int row=0;row<2;++row){const float y=150+row*370.f;DrawTextureRec(cards[size_t(row*2+i)].texture,{0,0,688,-338},{x,y},WHITE);font.draw(row?"Side view":"Front view",{x+8,y+344},14,muted);}
  font.draw(i?"Naturally rooted; needs a readable thorn-shot cue.":"Fixed shooting emplacement; would act as a gun trap.",{x+6,903},16,paper);
  font.draw(i?"Needs clear separation from harmless scenery.":"Original barrel, magazine and mounted body retained.",{x+6,934},15,muted);
 }
 font.draw("Ring: unchanged Horf body radius 0.65. Preview scale and firing presentation still need final fitting.",{24,980},14,muted);
 rlDrawRenderBatchActive();auto image=LoadImageFromScreen();const bool ok=ExportImage(image,"docs/reports/first-floor-model-batch-01/stationary-candidates/candidates.png");UnloadImage(image);EndDrawing();
 for(auto &card:cards)UnloadRenderTexture(card);
 font.unload();CloseWindow();if(!ok)throw std::runtime_error("image export");std::cout<<"PASS two owned static candidates; four lit/grounded views; no production edits\n";return 0;
 }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}}
