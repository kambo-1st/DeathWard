#include "render/StaticPropModel.hpp"
#include "render/SkinnedModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/model-batch-16/candidates";
const std::string Work="/tmp/deathward-model-batch-16/";
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();bool ok=ExportImage(im,(Report/name).string().c_str());UnloadImage(im);check(ok,"capture");}
int main(){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);
 InitWindow(1120,1510,"Batch16 surgeon service choices");SetTargetFPS(0);MainFont font;
 std::array<StaticPropModel,6> props;
 const char *names[]{"counter-table","counter-desk","medical-case-01","medical-case-02","bottle","cup"};
 const Vector3 limits[]{{2.4f,.89f,1.4f},{2.4f,.89f,.85f},{.7f,.45f,.45f},{.7f,.45f,.45f},{.13f,.23f,.13f},{.18f,.15f,.18f}};
 for(size_t i=0;i<props.size();++i){
  check(props[i].prepare(Work+names[i]+".glb"),"static candidate loads");
  const auto b=props[i].bounds();const auto v=sub(b.max,b.min),lim=limits[i];
  check(std::abs(b.min.y)<.001f&&v.x<=lim.x+.001f&&v.y<=lim.y+.001f&&v.z<=lim.z+.001f,"ground and fitted bounds");
  std::cout<<"BOUNDS "<<names[i]<<' '<<v.x<<' '<<v.y<<' '<<v.z<<" ground="<<b.min.y<<'\n';
 }
 std::array<SkinnedModel,2> people;std::array<float,2> scales;
 const char *humanNames[]{"surgeon-salesman","surgeon-businessman"};
 for(size_t i=0;i<people.size();++i){auto &m=people[i];check(m.load(Work+humanNames[i]+".glb"),"human loads");
  check(m.clipNames().size()==2,"two retained clips");
  for(const auto &clip:m.clipNames())for(float phase:{0.f,.25f,.5f,.75f,1.f}){
   check(m.poseBlend(clip.c_str(),phase,clip.c_str(),phase,0),"clip pose");
   const auto b=m.bounds({},{0,0,1},1);const auto v=sub(b.max,b.min);
   check(std::isfinite(b.min.x)&&std::isfinite(b.min.y)&&std::isfinite(b.min.z)&&std::isfinite(b.max.x)&&std::isfinite(b.max.y)&&std::isfinite(b.max.z)&&v.x>0&&v.y>0&&v.z>0&&v.x<8&&v.y<8&&v.z<8,"bounded human animation");
   std::cout<<"POSE "<<humanNames[i]<<' '<<clip<<' '<<phase<<" PASS\n";
  }
  check(m.poseCinematic(.4,false,false,true),"standing conversation pose");const auto b=m.bounds({},{0,0,1},1);
  scales[i]=2.2f/(b.max.y-b.min.y);int triangles=0;for(int n=0;n<m.model().meshCount;++n)triangles+=m.model().meshes[n].triangleCount;
  std::cout<<"HUMAN "<<humanNames[i]<<" triangles="<<triangles<<" height=2.2\n";
 }
 std::array<RenderTexture2D,12> cards;
 for(int side=0;side<2;++side)for(int choice=0;choice<6;++choice){
  const int row=choice/2,col=choice%2;const auto spin=MatrixRotateY(side?Pi/2:0);
  const auto transform=[&](Vector3 p){return MatrixMultiply(MatrixTranslate(p.x,p.y,p.z),spin);};
  const auto kitBadge=[&](int kit,Vector3 p){
   const auto b=props[size_t(kit)].bounds();const float cy=(b.max.y+b.min.y)*.50f;
   const float z=b.max.z+(kit==3?.006f:-.018f);
   rlPushMatrix();rlRotatef(side?90:0,0,1,0);rlTranslatef(p.x,p.y,p.z);
   // Authored role badge, clearly distinguished from the intact pack case.
   DrawCube({0,cy,z},.16f,.11f,.009f,{242,226,198,255});
   DrawCube({0,cy,z+.007f},.032f,.085f,.009f,{66,120,110,255});
   DrawCube({0,cy,z+.008f},.105f,.028f,.009f,{66,120,110,255});rlPopMatrix();
  };
  const float tableTop=row==1?props[size_t(col)].bounds().max.y:0;
  const auto primitives=[&](){if(row==1)kitBadge(2,{-.25f,tableTop,0});if(row==2)kitBadge(2+col,{});};
  const auto meshes=[&](Shader shader,Texture2D shadow={}){
   if(row==0){auto &m=people[size_t(col)];Vector3 face=Vector3Transform({0,0,1},spin);const float s=scales[size_t(col)];const auto b=m.bounds({},face,s);
    m.draw({-(b.min.x+b.max.x)*.5f,-b.min.y,-(b.min.z+b.max.z)*.5f},face,s,shader,shadow);
   }else if(row==1){
    props[size_t(col)].draw(spin,shader,shadow);
    props[2].draw(transform({-.25f,tableTop,0}),shader,shadow);
    props[4].draw(transform({.32f,tableTop,-.06f}),shader,shadow);
    props[5].draw(transform({.56f,tableTop,.08f}),shader,shadow);
   }else props[size_t(2+col)].draw(spin,shader,shadow);
  };
  const float span=row==0?3.15f:row==1?3.1f:1.1f;
  Camera3D camera{{3.5f,3.5f,6},{0,row==0?1.05f:row==1?.5f:.2f,0},{0,1,0},span,CAMERA_ORTHOGRAPHIC};MissionLighting light;
  light.prepare(camera,[&](Shader,Shader shader){BeginShaderMode(shader);DrawCube({0,-.1f,0},30,.2f,30,WHITE);primitives();EndShaderMode();},[&](Shader shader,Shader){meshes(shader);});
  auto &card=cards[size_t(choice+side*6)];card=LoadRenderTexture(530,330);
  BeginTextureMode(card);ClearBackground({30,34,36,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {30,30},{194,141,91,255});primitives();light.endPrimitives();meshes(light.actorShader(),light.texture());EndMode3D();EndTextureMode();light.unload();
  std::cout<<"VIEW choice="<<choice<<" side="<<side<<'\n';
 }
 const char *labels[]{"1A  FRONTIER SALESMAN","1B  WESTERN BUSINESSMAN","2A  TREATMENT TABLE","2B  TREATMENT DESK","3A  MEDICAL CASE 01","3B  MEDICAL CASE 02"};
 const char *notes[]{"Owned civilian; proposed surgeon adaptation.","Owned civilian; proposed surgeon adaptation.","Complete table + owned bottle, cup and case.","Complete desk + the same medical props.","Intact owned case; authored teal medical badge.","Alternate intact case; same authored badge."};
 for(int side=0;side<2;++side){BeginDrawing();ClearBackground({26,32,34,255});font.draw("BATCH16 / SURGEON SERVICE",{24,22},28,{242,226,198,255});
  font.draw("Later-floor service (floor 3+). Actual pack meshes; choices only, not enabled.",{24,68},17,{184,191,184,255});
  for(int i=0;i<6;++i){const float x=20+550*(i%2),y=120+440*(i/2);font.draw(labels[i],{x+5,y},20,{244,210,150,255});DrawTextureRec(cards[size_t(i+side*6)].texture,{0,0,530,-330},{x,y+37},WHITE);font.draw(notes[i],{x+5,y+381},14,{242,226,198,255});}
  font.draw(side?"SIDE VIEWS / CANDIDATES ONLY":"FRONT VIEWS / CHOOSE ONE OPTION PER ROW",{24,1460},21,{184,191,184,255});shot(side?"side.png":"candidates.png");EndDrawing();
 }
 for(auto &card:cards)UnloadRenderTexture(card);
 for(auto &model:props)model.unload();
 for(auto &model:people)model.unload();
 font.unload();CloseWindow();
 std::cout<<"PASS six choices; twelve lit views; six grounded fitted props; twenty animated samples; no production mapping\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
