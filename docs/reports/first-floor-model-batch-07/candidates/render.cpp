#include "render/StaticPropModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-07/candidates";
struct Choice {const char *file,*label,*note;float height,span,tilt;};
const std::array<Choice,12> Choices{{
 {"onion_bulb","1A  VEGETABLE BULB","Crate produce; leaf/tear cue follows.",0.85f,0.85f,0.0f},
 {"red_bulb","1B  RED BULB","Red produce from a second crate.",0.85f,0.85f,0.0f},
 {"ward_scroll","2A  WARD SCROLL","Rolled map; ward emblem follows.",0.45f,1.05f,0.0f},
 {"ward_deck","2B  WARD DECK","Original card stack; ward emblem follows.",0.55f,0.9f,0.0f},
 {"engine_fitting","3A  HARDWARE BOLT","Machine shaft + rivet head, assembled.",1.0f,0.8f,0.0f},
 {"iron_collar","3B  IRON COLLAR","Original metal machine collar.",0.8f,0.9f,1.0472f},
 {"stirrup","4A  STIRRUP CHARM","Original metal saddle stirrup.",0.85f,0.85f,0.0f},
 {"looped_cord","4B  LOOPED CORD","Original hanging rope; equipment charm.",1.0f,0.9f,0.0f},
 {"rabbit_figurine","5A  RABBIT FIGURINE","Owned white rabbit as a static toy.",0.85f,1.0f,0.0f},
 {"soft_roll","5B  SOFT ROLL","Original fur roll; future soul-heart cue.",0.7f,0.95f,0.0f},
 {"crab_charm","6A  CRAB CHARM","Owned crab as a static trinket.",0.65f,0.9f,0.0f},
 {"charm_token","6B  ZODIAC TOKEN","Owned chip; Cancer emblem after selection.",0.7f,0.8f,0.7854f}
}};
void check(bool b,const char *why){if(!b)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"export image");UnloadImage(im);}
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1200,1360,"Collectible model choices");SetTargetFPS(0);MainFont font;
 std::array<RenderTexture2D,24> cards;
 for(size_t i=0;i<Choices.size();++i){const auto &c=Choices[i];StaticPropModel model;MissionLighting light;
  check(model.prepare(std::filesystem::path("/tmp/deathward-model-batch-07")/(std::string(c.file)+".glb")),"load selected prefab");
  const auto basis=MatrixRotateX(c.tilt);const auto original=model.bounds(basis);const float scale=std::min(c.height/(original.max.y-original.min.y),c.span/std::max(original.max.x-original.min.x,original.max.z-original.min.z));
  check(std::isfinite(scale)&&scale>0,"finite fitting scale");
  Camera3D camera{{3.5f,3.2f,6},{0,.43f,0},{0,1,0},1.8f,CAMERA_ORTHOGRAPHIC};
  for(int side=0;side<2;++side){auto matrix=MatrixMultiply(MatrixMultiply(basis,MatrixScale(scale,scale,scale)),MatrixRotateY(side?Pi/2:0));const auto b=model.bounds(matrix);
   matrix=MatrixMultiply(matrix,MatrixTranslate(-(b.min.x+b.max.x)*.5f,.025f-b.min.y,-(b.min.z+b.max.z)*.5f));const auto fit=model.bounds(matrix);
   check(fit.min.y>=.024f&&fit.max.y<=c.height+.026f,"grounded fitted candidate");
   light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,18,WHITE);EndShaderMode();},[&](Shader sh,Shader){model.draw(matrix,sh);});
   auto &card=cards[i+12*side];card=LoadRenderTexture(570,310);BeginTextureMode(card);ClearBackground({66,52,51,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {18,18},{194,141,91,255});light.endPrimitives();model.draw(matrix,light.actorShader(),light.texture());EndMode3D();EndTextureMode();
   std::cout<<c.label<<" view="<<side<<" scale="<<scale<<" height="<<fit.max.y-fit.min.y<<" span="<<std::max(fit.max.x-fit.min.x,fit.max.z-fit.min.z)<<'\n';
  }light.unload();model.unload();
 }
 const Color paper{242,226,198,255},gold{244,210,150,255},muted{184,191,184,255};
 const char *roles[]{"1 / SAD ONION - TEARS UP","2 / BOOK OF SHADOWS - ACTIVE PROTECTION","3 / SCREW - TEARS + SHOT SPEED","4 / WIRE COAT HANGER - TEARS UP","5 / SQUEEZY - TEARS + SOUL HEARTS","6 / CANCER - HELD TEARS BONUS"};
 const char *files[]{"onion-detail.png","book-detail.png","screw-detail.png","hanger-detail.png","squeezy-detail.png","cancer-detail.png"};
 const auto resize=[](int h){SetWindowSize(1200,h);for(int f=0;f<3;++f){BeginDrawing();ClearBackground(BLACK);EndDrawing();}};
 for(int sheet=0;sheet<2;++sheet){int first=sheet*3;resize(1335);
  BeginDrawing();ClearBackground({26,32,34,255});font.draw(sheet?"FINAL SIX / CHARMS (4-6)":"FINAL SIX / BULB, WARD AND HARDWARE (1-3)",{24,18},27,paper);
  font.draw("A = recommendation. Actual owned meshes / extracted parts. Names and effects stay unchanged.",{24,62},16,muted);
  for(int row=0;row<3;++row){int r=first+row;float y=110+row*405.f;font.draw(roles[r],{24,y},21,gold);
   for(int col=0;col<2;++col){size_t i=r*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,y+32},21,paper);DrawTextureRec(cards[i].texture,{0,0,570,-310},{x,y+64},WHITE);font.draw(Choices[i].note,{x+4,y+380},14,muted);}}
  shot(sheet?"charms-candidates.png":"relics-candidates.png");EndDrawing();
 }
 resize(900);for(int row=0;row<6;++row){BeginDrawing();ClearBackground({26,32,34,255});font.draw(roles[row],{24,18},26,paper);font.draw("Actual retained geometry/materials. Original parts or static animal rest-pose derivatives.",{24,62},16,muted);
  for(int col=0;col<2;++col){size_t i=row*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,106},22,gold);for(int side=0;side<2;++side){float y=146+side*348.f;DrawTextureRec(cards[i+12*side].texture,{0,0,570,-310},{x,y},WHITE);font.draw(side?"Side":"Front",{x+8,y+316},16,paper);}font.draw(Choices[i].note,{x+4,858},14,muted);}shot(files[row]);EndDrawing();
 }
 for(auto &card:cards)UnloadRenderTexture(card);font.unload();CloseWindow();std::cout<<"PASS twelve source-derived static candidates and twenty-four lit views; no production mappings\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
