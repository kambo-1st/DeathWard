#include "render/StaticPropModel.hpp"
#include "render/SkinnedModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-04/candidates";
struct Choice {const char *file,*label,*note;int count;float height,span;};
const std::array<Choice,6> Choices{{
 {"/tmp/deathward-model-batch-04/lookout_lantern.glb","E-A  LOOKOUT LANTERN","Owned lantern base; would add an eye / rear-shot cue.",0,1.1f,.9f},
 {"/tmp/deathward-model-batch-04/framed_keepsake.glb","E-B  FRAMED KEEPSAKE","Owned photo frame; would add an eye portrait.",0,1.1f,.9f},
 {"assets/animals/bumblebee.glb","H-A  BUMBLEBEE PAIR","Rounder defensive helpers; original Fly clip.",2,1,.9f},
 {"assets/animals/honeybee.glb","H-B  HONEYBEE PAIR","Slimmer defensive helpers; original Fly clip.",2,1,.9f},
 {"assets/animals/honeybee.glb","B-A  SMALL HONEYBEE","Slim attack helper; original Fly clip.",1,1,.65f},
 {"assets/animals/bumblebee.glb","B-B  SMALL BUMBLEBEE","Round attack helper; original Fly clip.",1,1,.65f}
}};
void check(bool b,const char *why){if(!b)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"export image");UnloadImage(im);}
int main(){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1200,1360,"Next three owned-model choices");SetTargetFPS(0);MainFont font;
 std::array<RenderTexture2D,12> cards{};int clips=0,samples=0;
 for(size_t i=0;i<Choices.size();++i){const auto &c=Choices[i];StaticPropModel prop;SkinnedModel insect;MissionLighting light;
  float scale=1;const Vector3 facing{0,0,1};
  if(c.count){check(insect.load(c.file),"insect load");check(insect.poseBlend("Fly",.25f,"Fly",.25f,0),"initial Fly pose");auto b=insect.bounds({},facing,1);scale=c.span/std::max(b.max.x-b.min.x,b.max.z-b.min.z);
   for(const auto &clip:insect.clipNames()){++clips;for(float phase:{0.f,.25f,.5f,.75f,1.f}){check(insect.poseBlend(clip.c_str(),phase,clip.c_str(),phase,0),"insect clip");auto box=insect.bounds({},facing,1);check(std::isfinite(box.max.y)&&box.max.y-box.min.y<12&&box.max.z-box.min.z<12,"bounded insect clip");++samples;}}
  }else{check(prop.prepare(c.file),"complete prop load");auto b=prop.bounds();scale=std::min(c.height/(b.max.y-b.min.y),c.span/std::max(b.max.x-b.min.x,b.max.z-b.min.z));}
  check(std::isfinite(scale)&&scale>0,"finite fitting scale");
  Camera3D camera{{3.5f,3.2f,6},{0,.65f,0},{0,1,0},2.15f,CAMERA_ORTHOGRAPHIC};
  for(int side=0;side<2;++side){
   auto transform=MatrixMultiply(MatrixScale(scale,scale,scale),MatrixRotateY(side?Pi/2:0));Box b{};Vector3 offset{};
   if(c.count){const float phase=side?.65f:.25f;check(insect.poseBlend("Fly",phase,"Fly",phase,0),"chosen Fly pose");b=insect.bounds({},facing,scale);offset={-(b.min.x+b.max.x)*.5f,.85f-(b.min.y+b.max.y)*.5f,-(b.min.z+b.max.z)*.5f};}
   else{b=prop.bounds(transform);transform=MatrixMultiply(transform,MatrixTranslate(-(b.min.x+b.max.x)*.5f,.025f-b.min.y,-(b.min.z+b.max.z)*.5f));auto fitted=prop.bounds(transform);check(fitted.min.y>=.024f&&fitted.max.y<=c.height+.026f,"grounded complete prop");}
   auto draw=[&](Shader shader,Texture2D shadow){if(!c.count){prop.draw(transform,shader,shadow);return;}for(int n=0;n<c.count;++n){auto at=offset;if(c.count==2){at.x+=(n?1:-1)*.52f;at.z+=(n?1:-1)*.12f;}insect.draw(at,facing,scale,shader,shadow);}};
   light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,18,WHITE);EndShaderMode();},[&](Shader sh,Shader){draw(sh,{});});
   auto &card=cards[i+6*side];card=LoadRenderTexture(570,310);BeginTextureMode(card);ClearBackground({66,52,51,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {18,18},{194,141,91,255});light.endPrimitives();draw(light.actorShader(),light.texture());
   // Preview role markers only. These are not production effects or new collision geometry.
   if(c.count)for(int n=0;n<c.count;++n){Vector3 at{c.count==2?(n?1.f:-1.f)*.52f:0,.025f,c.count==2?(n?1.f:-1.f)*.12f:0};for(float radius:{.20f,.21f,.22f})DrawCircle3D(at,radius,{1,0,0},90,c.count==2?Color{89,235,195,255}:Color{84,169,255,255});}
   EndMode3D();EndTextureMode();
   std::cout<<c.label<<" view="<<side<<" scale="<<scale<<" height="<<b.max.y-b.min.y<<" span="<<std::max(b.max.x-b.min.x,b.max.z-b.min.z)<<'\n';
  }light.unload();prop.unload();insect.unload();
 }
 const Color paper{242,226,198,255},gold{244,210,150,255},muted{184,191,184,255};
 const char *roles[]{"MOM'S EYE / BACKWARD-SHOT COLLECTIBLE","HALO OF FLIES / DEFENSIVE PAIR","BLUE FLIES / ATTACK HELPERS"};
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("NEXT THREE REPLACEMENTS - OWNED PACK CANDIDATES",{24,18},27,paper);font.draw("Original props, textures and animation. Colored rings are preview role markers only.",{24,62},16,muted);
 for(int row=0;row<3;++row){float y=110+row*405.f;font.draw(roles[row],{24,y},21,gold);for(int col=0;col<2;++col){size_t i=row*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,y+32},21,paper);DrawTextureRec(cards[i].texture,{0,0,570,-310},{x,y+64},WHITE);font.draw(Choices[i].note,{x+4,y+380},14,muted);}}
 shot("candidates.png");EndDrawing();SetWindowSize(1200,900);for(int frame=0;frame<2;++frame){BeginDrawing();ClearBackground(BLACK);EndDrawing();}
 const char *files[]{"eye-detail.png","halo-detail.png","blue-flies-detail.png"};
 for(int row=0;row<3;++row){BeginDrawing();ClearBackground({26,32,34,255});font.draw(roles[row],{24,18},26,paper);font.draw(row?"Original textures and two Fly poses. Friendly coloring and final gameplay scale are pending.":"Complete original props, front / side. Eye / rear-shot identity cue is still pending.",{24,62},16,muted);
  for(int col=0;col<2;++col){size_t i=row*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,106},22,gold);for(int side=0;side<2;++side){float y=146+side*348.f;DrawTextureRec(cards[i+6*side].texture,{0,0,570,-310},{x,y},WHITE);font.draw(row?(side?"Fly phase 0.65":"Fly phase 0.25"):(side?"Side":"Front"),{x+8,y+316},16,paper);}font.draw(Choices[i].note,{x+4,858},14,muted);}shot(files[row]);EndDrawing();
 }
 for(auto &card:cards)UnloadRenderTexture(card);font.unload();CloseWindow();std::cout<<"PASS two complete props; two insects loaded in four configurations; "<<clips<<" loaded clips / "<<samples<<" bounded samples; twelve lit views; no production changes\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
