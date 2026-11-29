#include "render/StaticPropModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-11/candidates";
struct Choice {const char *file,*label,*note;float height,span,fov,target;};
const std::array<Choice,6> Choices{{
 {"rock-angular","1A  ANGULAR ROCK","Whole Town rock. Existing crack/ore cues stay.",1.35f,2,2.85f,.5f},
 {"rock-cluster","1B  QUARRY ROCK CLUSTER","Whole Frontier group. Same blocking footprint.",1.35f,2,2.85f,.5f},
 {"spikes-iron","2A  IRON SPIKE BED","Owned panel + adapted fence tips and timber rim.",.8f,2.3f,3.15f,.22f},
 {"spikes-timber","2B  TIMBER STAKE BED","Owned boards + adapted wooden fence tips.",.8f,2.3f,3.15f,.22f},
 {"plate-iron","3A  METAL PRESSURE PLATE","Owned corrugated panel + yellow paint and fittings.",.28f,1.5f,2.15f,.1f},
 {"plate-timber","3B  TIMBER PRESSURE PLATE","Owned board assembly + yellow bands and fittings.",.28f,1.5f,2.15f,.1f}
}};
void check(bool b,const char *why){if(!b)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"export image");UnloadImage(im);}
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1200,1380,"Batch11 owned-part choices");SetTargetFPS(0);MainFont font;
 std::array<RenderTexture2D,24> cards;
 for(size_t i=0;i<Choices.size();++i){const auto &c=Choices[i];
  for(int spent=0;spent<2;++spent){StaticPropModel model;MissionLighting light;
   check(model.prepare(std::filesystem::path("/tmp/deathward-model-batch-11")/(std::string(c.file)+(spent?"-spent":"")+".glb")),"load complete preview");
   for(int side=0;side<2;++side){auto m=MatrixRotateY(side?Pi/2:0);auto b=model.bounds(m);
    m=MatrixMultiply(m,MatrixTranslate(-(b.min.x+b.max.x)*.5f,.02f-b.min.y,-(b.min.z+b.max.z)*.5f));b=model.bounds(m);
    check(b.min.y>=.0199f&&b.max.y<=c.height+.021f,"grounded height");check(b.max.x-b.min.x<=c.span+.002f&&b.max.z-b.min.z<=c.span+.002f,"unchanged illustrative footprint");
    if(spent)check(b.max.y-b.min.y<(i<2?.081f:i<4?.281f:.18f),"spent body stays visibly low");
    Camera3D camera{{3.5f,4.5f,6},{0,c.target,0},{0,1,0},c.fov,CAMERA_ORTHOGRAPHIC};
    light.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,18,WHITE);EndShaderMode();},[&](Shader sh,Shader){model.draw(m,sh);});
    auto &card=cards[i+6*(spent*2+side)];card=LoadRenderTexture(570,310);BeginTextureMode(card);ClearBackground({66,52,51,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {18,18},{194,141,91,255});light.endPrimitives();model.draw(m,light.actorShader(),light.texture());EndMode3D();EndTextureMode();
    std::cout<<c.label<<" spent="<<spent<<" side="<<side<<" height="<<b.max.y-b.min.y<<" span="<<std::max(b.max.x-b.min.x,b.max.z-b.min.z)<<'\n';
   }light.unload();model.unload();
  }
 }
 const Color paper{242,226,198,255},gold{244,210,150,255},muted{184,191,184,255};
 const char *roles[]{"1. DESTRUCTIBLE ROCKS / INTACT BODY + LOW DEBRIS","2. SACRIFICE SPIKES / RAISED AND RETRACTED STATES","3. YELLOW PLATES / RAISED AND DEPRESSED STATES"};
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("BATCH 11 - ROCKS, SPIKES AND YELLOW PLATES",{24,18},27,paper);font.draw("Candidate previews only. Owned bodies/parts; adaptations and additions are labelled. Gameplay unchanged.",{24,62},16,muted);
 for(int row=0;row<3;++row){float y=110+row*410.f;font.draw(roles[row],{24,y},21,gold);for(int col=0;col<2;++col){size_t i=row*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,y+32},21,paper);DrawTextureRec(cards[i].texture,{0,0,570,-310},{x,y+64},WHITE);font.draw(Choices[i].note,{x+4,y+380},14,muted);}}
 shot("candidates.png");EndDrawing();SetWindowSize(1200,1560);for(int n=0;n<2;++n){BeginDrawing();ClearBackground(BLACK);EndDrawing();}
 const char *files[]{"rocks-detail.png","spikes-detail.png","plates-detail.png"};
 for(int row=0;row<3;++row){BeginDrawing();ClearBackground({26,32,34,255});font.draw(roles[row],{24,18},25,paper);font.draw("Illustrative bounds only. Main-game fitting, collision and cues still require integration.",{24,57},17,muted);
  for(int col=0;col<2;++col){size_t i=row*2+col;float x=20+590.f*col;font.draw(Choices[i].label,{x+8,94},22,gold);for(int view=0;view<4;++view){float y=130+view*350.f;DrawTextureRec(cards[i+6*view].texture,{0,0,570,-310},{x,y},WHITE);const char *label=view==0?"INTACT / RAISED - FRONT":view==1?"INTACT / RAISED - SIDE":view==2?"DEBRIS / SPENT - FRONT":"DEBRIS / SPENT - SIDE";font.draw(label,{x+8,y+316},16,paper);}}
  shot(files[row]);EndDrawing();
 }
 for(auto &card:cards){UnloadRenderTexture(card);}font.unload();CloseWindow();std::cout<<"PASS six choices/twelve meshes;24 lit state/views; grounded bounds and low spent states; no production mappings\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
