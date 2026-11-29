#include "render/StaticPropModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include "world/PedestalGeometry.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-12/candidates";
struct Choice{const char *file,*label,*note;float height,span,fov,target;};
const std::array<Choice,6> Choices{{
 {"","1A  KEEP CURRENT WEB","Retain the actual game web. Same slowing tile.",.06f,1.64f,2.1f,.03f},
 {"web-rope","1B  TANGLED ROPE","Two complete owned coils. Explicit snare substitution.",.065f,1.6f,2.1f,.03f},
 {"pedestal-stump","2A  CUT-STUMP PEDESTAL","Whole owned stump. Existing item shown for scale.",.7f,2.f,2.5f,.55f},
 {"pedestal-stone","2B  STONE PEDESTAL","Whole owned stone. Same eight-sided collision boundary.",.7f,2.f,2.5f,.55f},
 {"bomb-bundle","3A  DYNAMITE BUNDLE","Three owned TNT bodies + authored fuse/bindings.",.85f,1.f,1.25f,.29f},
 {"bomb-keg","3B  COMPACT POWDER KEG","Whole owned TNT barrel + fuse and identity paint.",.85f,1.f,1.25f,.29f}
}};
void check(bool b,const char *why){if(!b)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
// Same current Renderer web strands, at one illustrative cell size: h=.8.
void currentWeb(){const Vector3 center{0,.035f,0};constexpr float h=.8f;const Color thread{195,182,155,255};
 for(int spoke=0;spoke<8;++spoke){const auto direction=rotateY({h,0,0},spoke*Pi/4);DrawCylinderEx(center,add(center,direction),.018f,.012f,4,thread);
  for(float ring:{.33f,.66f,1.f})DrawCylinderEx(add(center,mul(direction,ring)),add(center,mul(rotateY({h,0,0},(spoke+1)*Pi/4),ring)),.016f,.012f,4,thread);}}
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1200,1380,"Batch12 candidate choices");SetTargetFPS(0);MainFont font;StaticPropModel sample;
 check(sample.prepare("pickups/collectible-models/sad-onion-bulb.glb"),"existing item sample loads");auto sb=sample.bounds();float sf=.42f/std::max({sb.max.x-sb.min.x,sb.max.y-sb.min.y,sb.max.z-sb.min.z});auto sm=MatrixMultiply(MatrixTranslate(-(sb.min.x+sb.max.x)/2,-sb.min.y,-(sb.min.z+sb.max.z)/2),MatrixScale(sf,sf,sf));sm=MatrixMultiply(sm,MatrixTranslate(0,1.05f,0));
 int rendered=0;
 const auto render=[&](size_t i,int side,bool offering,const std::string &variant=""){
  const auto &c=Choices[i];StaticPropModel model;Matrix m=MatrixRotateY(side?Pi/2:0);const bool web=i==0,pedestal=i==2||i==3;
  if(!web){check(model.prepare(std::filesystem::path("/tmp/deathward-model-batch-12")/(std::string(c.file)+variant+".glb")),"candidate model loads");const auto b=model.bounds();check(b.min.y>=-.001f&&b.max.y<=c.height+.001f,"grounded fitted height");check(b.max.x-b.min.x<=c.span+.01f&&b.max.z-b.min.z<=c.span+.01f,"bounded candidate span");
   if(pedestal)check(b.min.x>=-1.001f&&b.max.x<=1.001f&&b.min.z>=-1.001f&&b.max.z<=1.001f,"existing pedestal bounds");
  }
  MissionLighting light;Camera3D camera{{3.5f,4.5f,6},{0,c.target,0},{0,1,0},c.fov,CAMERA_ORTHOGRAPHIC};
  light.prepare(camera,[&](Shader,Shader sh){BeginShaderMode(sh);DrawCube({0,-.1f,0},18,.2f,18,WHITE);if(web)currentWeb();EndShaderMode();},[&](Shader sh,Shader){if(!web)model.draw(m,sh);if(pedestal&&offering)sample.draw(sm,sh);});
  auto card=LoadRenderTexture(570,310);BeginTextureMode(card);ClearBackground({42,35,34,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {18,18},{194,141,91,255});if(web)currentWeb();light.endPrimitives();if(!web)model.draw(m,light.actorShader(),light.texture());if(pedestal&&offering)sample.draw(sm,light.actorShader(),light.texture());EndMode3D();EndTextureMode();light.unload();model.unload();++rendered;
  std::cout<<c.label<<" side="<<side<<" offering="<<offering<<" variant="<<variant<<'\n';return card;
 };
 std::array<RenderTexture2D,12> cards;for(size_t i=0;i<6;++i)for(int side=0;side<2;++side)cards[i+6*side]=render(i,side,true);
 const Color paper{242,226,198,255},gold{244,210,150,255},muted{184,191,184,255};const char *roles[]{"1. WEB APPEARANCE / KEEP OR SUBSTITUTE","2. REWARD PEDESTALS / SAME HEIGHT AND SOLID FOOTPRINT","3. OTHER PHYSICAL BOMBS / ORDINARY PLAYER TNT STAYS"};
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("BATCH 12 - WEBS, PEDESTALS AND BOMB VARIANTS",{24,18},27,paper);font.draw("Choices only. 1A retains current geometry; other choices use owned bodies with labelled adaptations.",{24,62},16,muted);
 for(int row=0;row<3;++row){float y=110+row*410.f;font.draw(roles[row],{24,y},21,gold);for(int col=0;col<2;++col){size_t i=row*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,y+32},21,paper);DrawTextureRec(cards[i].texture,{0,0,570,-310},{x,y+64},WHITE);font.draw(Choices[i].note,{x+4,y+380},14,muted);}}
 shot("candidates.png");EndDrawing();SetWindowSize(1200,900);for(int f=0;f<2;++f){BeginDrawing();ClearBackground(BLACK);EndDrawing();}
 const char *details[]{"web-detail.png","pedestal-detail.png","bomb-detail.png"};
 for(int row=0;row<3;++row){BeginDrawing();ClearBackground({26,32,34,255});font.draw(roles[row],{24,18},25,paper);font.draw(row==0?"Both disappear when destroyed; no slowing/contact change is selected.":row==1?"Existing item sample shows scale only. No item, collision or reward rule is changed.":"Bodies only. Existing fuse, flight, blast warnings and actor-specific cues must remain.",{24,59},17,muted);
  for(int col=0;col<2;++col){size_t i=row*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,105},22,gold);for(int side=0;side<2;++side){float y=145+side*350.f;DrawTextureRec(cards[i+6*side].texture,{0,0,570,-310},{x,y},WHITE);font.draw(side?"SIDE":"FRONT",{x+8,y+316},16,paper);}}
  shot(details[row]);EndDrawing();}
 std::array<RenderTexture2D,4> empty;for(int col=0;col<2;++col)for(int side=0;side<2;++side)empty[col+2*side]=render(2+col,side,false);
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("EMPTY PEDESTALS / SAME BODY AFTER COLLECTION",{24,18},27,paper);for(int col=0;col<2;++col){float x=20+590.f*col;font.draw(Choices[2+col].label,{x+8,90},22,gold);for(int side=0;side<2;++side){float y=130+side*350.f;DrawTextureRec(empty[col+2*side].texture,{0,0,570,-310},{x,y},WHITE);}}shot("pedestal-empty.png");EndDrawing();for(auto &c:empty)UnloadRenderTexture(c);
 const std::array<const char *,5> variants{{"","-super","-hot","-sad","-brimstone"}};const char *labels[]{"ORDINARY","RED / SUPER TROLL","HOT","BLUE / SAD","LOW / CROSSED"};std::array<RenderTexture2D,10> payloads;
 for(int style=0;style<2;++style)for(int v=0;v<5;++v)payloads[style*5+v]=render(4+style,0,false,variants[v]);
 SetWindowSize(1560,810);for(int f=0;f<2;++f){BeginDrawing();ClearBackground(BLACK);EndDrawing();}BeginDrawing();ClearBackground({26,32,34,255});font.draw("BOMB FAMILY IDENTITY CHECK / EXISTING PAYLOAD CUES",{24,18},27,paper);font.draw("Style previews only. Hot cue is static here; supplied/carried/boss fitting and runtime timing remain integration work.",{24,60},17,muted);
 for(int style=0;style<2;++style){float y=110+style*335.f;font.draw(style?"B / COMPACT KEG":"A / TNT BUNDLE",{24,y},21,gold);for(int v=0;v<5;++v){float x=20+307*v;font.draw(labels[v],{x,y+36},18,paper);DrawTexturePro(payloads[style*5+v].texture,{0,0,570,-310},{x,y+75,294,160},{0,0},0,WHITE);}}
 shot("bomb-payloads.png");EndDrawing();for(auto &c:payloads)UnloadRenderTexture(c);for(auto &c:cards)UnloadRenderTexture(c);sample.unload();font.unload();CloseWindow();check(rendered==26,"26 lit views");std::cout<<"PASS six choices,13 candidate meshes,26 lit views; retained web shown directly; grounded/pedestal bounds; no production mapping\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
