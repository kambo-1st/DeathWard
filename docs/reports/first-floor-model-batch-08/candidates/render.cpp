#include "render/StaticPropModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-08/candidates";
struct Choice {const char *file,*label,*note;float height,span,tilt;};
const std::array<Choice,6> Choices{{
 {"pot_02","1A  CLAY PLANTER","Original clay pot with no plant; recommended.",1.0f,1.15f,0},
 {"pot_town","1B  HANDLED CAMP POT","Original handled vessel; more of a camp-prop style.",1.0f,1.15f,0},
 {"tnt_box","2A  OPEN TNT BOX","Original explosive crate; retains damage and fuse states.",.95f,1.25f,0},
 {"closed_crate","2B  CLOSED WOOD CRATE","Would need an explosive mark and fuse at integration.",.95f,1.25f,0},
 {"powder_tnt_barrel","3A  EXPLOSIVE BARREL","Original explosive barrel; keeps the powder-barrel rules.",1.1f,1.0f,0},
 {"powder_wood_barrel","3B  WOODEN KEG","Would need an explosive mark and fuse at integration.",1.1f,1.0f,0}
}};
void check(bool b,const char *why){if(!b)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"export image");UnloadImage(im);}
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1200,1360,"Destructible prop model choices");SetTargetFPS(0);MainFont font;
 std::array<RenderTexture2D,12> cards;
 for(size_t i=0;i<Choices.size();++i){const auto &c=Choices[i];StaticPropModel model;MissionLighting light;
  check(model.prepare(std::filesystem::path("/tmp/deathward-model-batch-08")/(std::string(c.file)+".glb")),"load selected prefab");
  const auto basis=MatrixRotateX(c.tilt);const auto original=model.bounds(basis);const float scale=std::min(c.height/(original.max.y-original.min.y),c.span/std::max(original.max.x-original.min.x,original.max.z-original.min.z));
  check(std::isfinite(scale)&&scale>0,"finite fitting scale");
  Camera3D camera{{3.5f,3.2f,6},{0,.43f,0},{0,1,0},1.8f,CAMERA_ORTHOGRAPHIC};
  for(int side=0;side<2;++side){auto matrix=MatrixMultiply(MatrixMultiply(basis,MatrixScale(scale,scale,scale)),MatrixRotateY(side?Pi/2:0));const auto b=model.bounds(matrix);
   matrix=MatrixMultiply(matrix,MatrixTranslate(-(b.min.x+b.max.x)*.5f,.025f-b.min.y,-(b.min.z+b.max.z)*.5f));const auto fit=model.bounds(matrix);
   check(fit.min.y>=.024f&&fit.max.y<=c.height+.026f,"grounded complete prefab");
   light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,18,WHITE);EndShaderMode();},[&](Shader sh,Shader){model.draw(matrix,sh);});
   auto &card=cards[i+6*side];card=LoadRenderTexture(570,310);BeginTextureMode(card);ClearBackground({66,52,51,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {18,18},{194,141,91,255});light.endPrimitives();model.draw(matrix,light.actorShader(),light.texture());EndMode3D();EndTextureMode();
   std::cout<<c.label<<" view="<<side<<" scale="<<scale<<" height="<<fit.max.y-fit.min.y<<" span="<<std::max(fit.max.x-fit.min.x,fit.max.z-fit.min.z)<<'\n';
  }light.unload();model.unload();
 }
 const Color paper{242,226,198,255},gold{244,210,150,255},muted{184,191,184,255};
 const char *roles[]{"1. BREAKABLE POTS","2. SHOOTABLE TNT CRATES","3. POWDER BARRELS"};
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("BATCH 08 - POTS, TNT AND POWDER BARRELS",{24,18},27,paper);font.draw("Actual pack meshes and textures. Candidate previews; final fitting and damage states follow selection.",{24,62},16,muted);
 for(int row=0;row<3;++row){float y=110+row*405.f;font.draw(roles[row],{24,y},21,gold);for(int col=0;col<2;++col){size_t i=row*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,y+32},21,paper);DrawTextureRec(cards[i].texture,{0,0,570,-310},{x,y+64},WHITE);font.draw(Choices[i].note,{x+4,y+380},14,muted);}}
 shot("candidates.png");EndDrawing();SetWindowSize(1200,900);for(int frame=0;frame<2;++frame){BeginDrawing();ClearBackground(BLACK);EndDrawing();}
 const char *files[]{"pots-detail.png","tnt-detail.png","barrels-detail.png"};
 for(int row=0;row<3;++row){BeginDrawing();ClearBackground({26,32,34,255});font.draw(roles[row],{24,18},26,paper);font.draw("Complete original meshes and textures. Front and side views; preview fitting only.",{24,62},17,muted);
  for(int col=0;col<2;++col){size_t i=row*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,106},22,gold);for(int side=0;side<2;++side){float y=146+side*348.f;DrawTextureRec(cards[i+6*side].texture,{0,0,570,-310},{x,y},WHITE);font.draw(side?"Side":"Front",{x+8,y+316},16,paper);}font.draw(Choices[i].note,{x+4,858},14,muted);}shot(files[row]);EndDrawing();
 }
 for(auto &card:cards){UnloadRenderTexture(card);}
 font.unload();CloseWindow();std::cout<<"PASS six complete static prefabs and twelve lit views; no production mappings\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
