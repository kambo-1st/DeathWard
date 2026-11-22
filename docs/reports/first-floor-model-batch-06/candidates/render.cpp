#include "render/StaticPropModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-06/candidates";
struct Choice {const char *file,*label,*note;float height,span,tilt;};
const std::array<Choice,14> Choices{{
 {"lunch_sack","1A  LUNCH SACK","Open provision sack; compact food collectible.",0.85f,1.05f,0.0f},
 {"lunch_basket","1B  LUNCH BASKET","Woven basket alternative; add a ration tag.",0.8f,1.05f,0.0f},
 {"dinner_pot","2A  CAMP BOWL","Owned metal pan; add a simple meal cue.",0.8f,1.05f,0.0f},
 {"dinner_cup","2B  CAMP CUP","Frontier camp cup as an alternative meal item.",0.8f,0.9f,0.0f},
 {"dessert_basket","3A  DESSERT BASKET","Small basket; needs a sweet-provision cue.",0.8f,1.05f,0.0f},
 {"dessert_milk","3B  MILK CAN","Dairy provision alternative; preserve health effect.",1.0f,0.9f,0.0f},
 {"ration_sack","4A  WORN RATION SACK","Ration parcel; add worn tint and spoilage badge.",0.8f,1.0f,0.0f},
 {"ration_bone","4B  CRACKED BONE","Bone keeps the meat remains association.",0.7f,1.05f,0.0f},
 {"blood_sack","5A  MEDICAL POUCH","Cloth medical parcel with a red health badge.",0.85f,1.0f,0.0f},
 {"blood_bottle","5B  BLOOD TONIC","Bottle alternative; add red medical label.",1.0f,0.8f,0.0f},
 {"iv_bottle","6A  INFUSION BOTTLE","Tall bottle; add tube and active-use cue.",1.0f,0.75f,0.0f},
 {"iv_bottle2","6B  SMALL INFUSION BOTTLE","Alternate bottle base; same tube and active cue.",1.0f,0.75f,0.0f},
 {"yum_case","7A  HEALING CASE","Reusable medical case; add a red heart badge.",0.75f,1.05f,0.0f},
 {"yum_bottle","7B  HEALING FLASK","Bottle alternative; reusable red-heart label.",1.0f,0.8f,0.0f}
}};
void check(bool b,const char *why){if(!b)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"export image");UnloadImage(im);}
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1200,1360,"Collectible model choices");SetTargetFPS(0);MainFont font;
 std::array<RenderTexture2D,28> cards;
 for(size_t i=0;i<Choices.size();++i){const auto &c=Choices[i];StaticPropModel model;MissionLighting light;
  check(model.prepare(std::filesystem::path("/tmp/deathward-model-batch-06")/(std::string(c.file)+".glb")),"load selected prefab");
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
 const char *roles[]{"1 / LUNCH22 - HEALTH CAPACITY","2 / DINNER23 - HEALTH CAPACITY","3 / DESSERT24 - HEALTH CAPACITY","4 / ROTTEN MEAT26 - HEALTH CAPACITY","5 / BLOOD BAG119 - HEALTH + SPEED","6 / IV BAG135 - ACTIVE BLOOD PAYMENT","7 / YUM HEART45 - ACTIVE HEALING"};
 const char *files[]{"lunch-detail.png","dinner-detail.png","dessert-detail.png","rotten-meat-detail.png","blood-bag-detail.png","iv-bag-detail.png","yum-heart-detail.png"};
 const auto resize=[](int h){SetWindowSize(1200,h);for(int f=0;f<3;++f){BeginDrawing();ClearBackground(BLACK);EndDrawing();}};
 for(int sheet=0;sheet<2;++sheet){int first=sheet?4:0,count=sheet?3:4;resize(120+count*405);
  BeginDrawing();ClearBackground({26,32,34,255});font.draw(sheet?"BATCH06 / MEDICAL ITEMS (5-7)":"BATCH06 / PROVISIONS (1-4)",{24,18},28,paper);
  font.draw("A = recommendation. Actual owned props; labels/tubes added after selection. No effect changes.",{24,62},16,muted);
  for(int row=0;row<count;++row){int r=first+row;float y=110+row*405.f;font.draw(roles[r],{24,y},21,gold);
   for(int col=0;col<2;++col){size_t i=r*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,y+32},21,paper);DrawTextureRec(cards[i].texture,{0,0,570,-310},{x,y+64},WHITE);font.draw(Choices[i].note,{x+4,y+380},14,muted);}}
  shot(sheet?"medical-candidates.png":"food-candidates.png");EndDrawing();
 }
 resize(900);for(int row=0;row<7;++row){BeginDrawing();ClearBackground({26,32,34,255});font.draw(roles[row],{24,18},26,paper);font.draw("Complete original meshes and textures; proposed compact collectible fitting.",{24,62},17,muted);
  for(int col=0;col<2;++col){size_t i=row*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,106},22,gold);for(int side=0;side<2;++side){float y=146+side*348.f;DrawTextureRec(cards[i+14*side].texture,{0,0,570,-310},{x,y},WHITE);font.draw(side?"Side":"Front",{x+8,y+316},16,paper);}font.draw(Choices[i].note,{x+4,858},14,muted);}shot(files[row]);EndDrawing();
 }
 for(auto &card:cards)UnloadRenderTexture(card);font.unload();CloseWindow();std::cout<<"PASS fourteen complete static prefabs and twenty-eight lit views; no production mappings\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
