#include "render/StaticPropModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1480,1320,"Owned pack inspection");MainFont font;
 const std::array<const char *,14> names{{"bottle-01","bottle-02","bottle-03","bottle-04","bottle-05","bottle-06","bottle-07","card-01","card-02","card-03","pile-01","pile-02","pile-03","pile-04"}};
 std::array<RenderTexture2D,14> cards;
 for(size_t i=0;i<names.size();++i){StaticPropModel model;MissionLighting light;if(!model.prepare(std::filesystem::path("/tmp/deathward-model-batch-10-research")/(std::string(names[i])+".glb")))throw std::runtime_error("model load");
  const auto basis=MatrixRotateX(i>=7&&i<10?Pi/3:0);auto b=model.bounds(basis);const float scale=std::min(1.15f/std::max(.001f,b.max.y-b.min.y),1.3f/std::max(b.max.x-b.min.x,b.max.z-b.min.z));auto m=MatrixMultiply(basis,MatrixScale(scale,scale,scale));b=model.bounds(m);m=MatrixMultiply(m,MatrixTranslate(-(b.min.x+b.max.x)/2,.02f-b.min.y,-(b.min.z+b.max.z)/2));
  Camera3D camera{{3.5f,3.2f,6},{0,.45f,0},{0,1,0},1.8f,CAMERA_ORTHOGRAPHIC};
  light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,18,WHITE);EndShaderMode();},[&](Shader sh,Shader){model.draw(m,sh);});
  cards[i]=LoadRenderTexture(350,250);BeginTextureMode(cards[i]);ClearBackground({66,52,51,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {18,18},{194,141,91,255});light.endPrimitives();model.draw(m,light.actorShader(),light.texture());EndMode3D();EndTextureMode();light.unload();
 }
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("BATCH 10 - ORIGINAL PACK MESH INSPECTION",{22,18},27,{242,226,198,255});
 for(size_t i=0;i<names.size();++i){float x=20+365*(i%4),y=75+305*(i/4);font.draw(names[i],{x+6,y},21,{244,210,150,255});DrawTextureRec(cards[i].texture,{0,0,350,-250},{x,y+30},WHITE);}
 rlDrawRenderBatchActive();auto im=LoadImageFromScreen();if(!ExportImage(im,"docs/reports/first-floor-model-batch-10/candidates/inspection.png"))throw std::runtime_error("capture");UnloadImage(im);EndDrawing();for(auto &card:cards)UnloadRenderTexture(card);font.unload();CloseWindow();std::cout<<"PASS 14 complete source prefab previews\n";
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
