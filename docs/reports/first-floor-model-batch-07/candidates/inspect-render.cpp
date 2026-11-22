#include "render/StaticPropModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-07/candidates";
struct Choice {const char *file,*label,*note;float height,span,tilt;};
const std::array<Choice,14> Choices{{
 {"vegetables1","vegetables1","Vegetables_Box_01",1.0f,1.1f,0},
 {"vegetables2","vegetables2","Vegetables_Box_02",1.0f,1.1f,0},
 {"vegetables3","vegetables3","Vegetables_Box_03",1.0f,1.1f,0},
 {"vegetables4","vegetables4","Vegetables_Box_04",1.0f,1.1f,0},
 {"vegetables5","vegetables5","Vegetables_Box_05",1.0f,1.1f,0},
 {"podium","podium","Church_Podium_01",1.0f,1.1f,0},
 {"map","map","Map_02",1.0f,1.1f,0},
 {"washing","washing","WashingLine_01",1.0f,1.1f,0},
 {"machine","machine","Quarry_Machine_01",1.0f,1.1f,0},
 {"rail","rail","Curtain_Rail_01",1.0f,1.1f,0},
 {"saddle","saddle","Saddle_01",1.0f,1.1f,0},
 {"pipes","pipes","Pipes_01",1.0f,1.1f,0},
 {"cards","cards","Card_Pile_01",1.0f,1.1f,0},
 {"fur","fur","Fur_Roll_01",1.0f,1.1f,0}
}};
void check(bool b,const char *why){if(!b)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"export image");UnloadImage(im);}
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1200,1360,"Collectible model choices");SetTargetFPS(0);MainFont font;
 std::array<RenderTexture2D,28> cards;
 for(size_t i=0;i<Choices.size();++i){const auto &c=Choices[i];StaticPropModel model;MissionLighting light;
  check(model.prepare(std::filesystem::path("/tmp/deathward-model-batch-07-research")/(std::string(c.file)+".glb")),"load selected prefab");
  const auto basis=MatrixRotateX(c.tilt);const auto original=model.bounds(basis);const float scale=std::min(c.height/(original.max.y-original.min.y),c.span/std::max(original.max.x-original.min.x,original.max.z-original.min.z));
  check(std::isfinite(scale)&&scale>0,"finite fitting scale");
  Camera3D camera{{3.5f,3.2f,6},{0,.43f,0},{0,1,0},1.8f,CAMERA_ORTHOGRAPHIC};
  for(int side=0;side<2;++side){auto matrix=MatrixMultiply(MatrixMultiply(basis,MatrixScale(scale,scale,scale)),MatrixRotateY(side?Pi/2:0));const auto b=model.bounds(matrix);
   matrix=MatrixMultiply(matrix,MatrixTranslate(-(b.min.x+b.max.x)*.5f,.025f-b.min.y,-(b.min.z+b.max.z)*.5f));const auto fit=model.bounds(matrix);
   check(fit.min.y>=.024f&&fit.max.y<=c.height+.026f,"grounded complete prefab");
   light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,18,WHITE);EndShaderMode();},[&](Shader sh,Shader){model.draw(matrix,sh);});
   auto &card=cards[i+14*side];card=LoadRenderTexture(570,310);BeginTextureMode(card);ClearBackground({66,52,51,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {18,18},{194,141,91,255});light.endPrimitives();model.draw(matrix,light.actorShader(),light.texture());EndMode3D();EndTextureMode();
   std::cout<<c.label<<" view="<<side<<" scale="<<scale<<" height="<<fit.max.y-fit.min.y<<" span="<<std::max(fit.max.x-fit.min.x,fit.max.z-fit.min.z)<<'\n';
  }light.unload();model.unload();
 }
 const Color paper{242,226,198,255},gold{244,210,150,255},muted{184,191,184,255};
 SetWindowSize(1200,1320);for(int i=0;i<3;++i){BeginDrawing();ClearBackground(BLACK);EndDrawing();}
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("SOURCE ASSEMBLY INSPECTION - NOT MODEL CHOICES",{24,12},24,paper);
 for(size_t i=0;i<Choices.size();++i){const float x=10+(i%3)*397,y=60+(i/3)*250;font.draw(Choices[i].note,{x+8,y},15,gold);DrawTexturePro(cards[i].texture,{0,0,570,-310},{x,y+30,380,206},{0,0},0,WHITE);}
 shot("inspection.png");EndDrawing();

 for(auto &card:cards)UnloadRenderTexture(card);font.unload();CloseWindow();std::cout<<"PASS fourteen complete static prefabs and twenty-eight lit views; no production mappings\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
