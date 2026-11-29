#include "render/StaticPropModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/model-batch-15/candidates";
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
void shot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();bool ok=ExportImage(im,(Report/name).string().c_str());UnloadImage(im);check(ok,"capture");}
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);
 InitWindow(1120,1510,"Batch15 story and town choices");SetTargetFPS(0);MainFont font;
 std::array<StaticPropModel,5> models;
 const char *names[]{"suitcase-01","suitcase-02","map","message-board","evidence-revolver"};
 const Vector3 limits[]{{1.4f,.38f,.9f},{1.4f,.38f,.9f},{1.08f,.26f,.72f},{1.5f,2.075f,.8f},{.76f,.18f,.48f}};
 for(size_t i=0;i<models.size();++i){
  check(models[i].prepare(std::string("/tmp/deathward-model-batch-15/")+names[i]+".glb"),"candidate loads");
  const auto b=models[i].bounds();const auto v=sub(b.max,b.min),lim=limits[i];
  check(std::abs(b.min.y)<.001f&&v.x<=lim.x+.001f&&v.y<=lim.y+.001f&&v.z<=lim.z+.001f,"ground and fitted bounds");
 }
 std::array<RenderTexture2D,12> cards;
 for(int side=0;side<2;++side)for(int choice=0;choice<6;++choice){
  const int row=choice/2;const auto spin=MatrixRotateY(side?Pi/2:0);
  const auto primitives=[&](){
   rlPushMatrix();rlRotatef(side?90:0,0,1,0);
   if(choice==3){
    DrawCube({0,.13f,0},1.25f,.26f,.85f,{91,55,32,255});DrawCube({0,.27f,0},1.08f,.025f,.72f,{242,226,198,255});
    DrawCube({-.06f,.34f,-.08f},.63f,.09f,.12f,{37,38,34,255});DrawCylinderEx({.04f,.34f,-.08f},{.26f,.34f,-.08f},.105f,.105f,8,{137,145,134,255});DrawCube({.25f,.33f,.08f},.14f,.08f,.33f,{69,43,29,255});
   }
   if(choice==5){
    // Same dimensions/placement as the current hub primitive board.
    DrawCylinder({},.09f,.12f,1.8f,6,{62,42,30,255});DrawCube({0,1.6f,0},1.5f,.95f,.12f,{91,62,39,255});DrawCube({0,1.6f,.075f},1.05f,.65f,.025f,{242,226,198,255});
   }
   rlPopMatrix();
  };
  const auto meshes=[&](Shader shader,Texture2D shadow={}){
   if(choice<2){
    models[size_t(choice)].draw(spin,shader,shadow);
    const float top=models[size_t(choice)].bounds().max.y;
    auto transform=MatrixMultiply(MatrixMultiply(MatrixScale(.65f,.65f,.65f),MatrixTranslate(0,top,0)),spin);
    models[2].draw(transform,shader,shadow);
   }
   if(choice==2){
    models[2].draw(MatrixMultiply(MatrixMultiply(MatrixScale(.65f,.65f,.65f),MatrixTranslate(-.2f,0,-.1f)),spin),shader,shadow);
    // Dry Creek example; the other existing evidence types remain distinct.
    models[4].draw(MatrixMultiply(MatrixMultiply(MatrixScale(.8f,.8f,.8f),MatrixTranslate(.15f,0,.255f)),spin),shader,shadow);
   }
   if(choice==4)models[3].draw(spin,shader,shadow);
  };
  const float span=row==2?2.55f:1.65f;
  Camera3D camera{{3.5f,4.5f,6},{0,row==2?1.f:.22f,0},{0,1,0},span,CAMERA_ORTHOGRAPHIC};MissionLighting light;
  light.prepare(camera,[&](Shader,Shader shader){BeginShaderMode(shader);DrawCube({0,-.1f,0},12,.2f,12,WHITE);primitives();EndShaderMode();},[&](Shader shader,Shader){meshes(shader);});
  auto &card=cards[size_t(choice+side*6)];card=LoadRenderTexture(530,330);
  BeginTextureMode(card);ClearBackground({30,34,36,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {12,12},{194,141,91,255});primitives();light.endPrimitives();meshes(light.actorShader(),light.texture());EndMode3D();EndTextureMode();light.unload();
  std::cout<<"VIEW choice="<<choice<<" side="<<side<<'\n';
 }
 const char *labels[]{"1A  SURVEY CASE / SUITCASE 01","1B  SURVEY CASE / SUITCASE 02","2A  OWNED MAP + EVIDENCE","2B  KEEP CURRENT EVIDENCE","3A  OWNED MESSAGE BOARD","3B  KEEP CURRENT BOARD"};
 const char *notes[]{"Complete pack case + map; laid flat.","Alternate complete case + the same map.","Dry Creek shown; original pack map + revolver.","Current low box, paper and gun-shaped blocks.","Complete pack board; original notices retained.","Current single post and blank paper panel."};
 for(int side=0;side<2;++side){BeginDrawing();ClearBackground({26,32,34,255});font.draw("BATCH15 / TUTORIAL, STORY AND TOWN",{24,22},28,{242,226,198,255});
  font.draw("These are existing story / hub props, outside the ordinary opening-floor pass.",{24,68},17,{184,191,184,255});
  for(int i=0;i<6;++i){const float x=20+550*(i%2),y=120+440*(i/2);font.draw(labels[i],{x+5,y},20,{244,210,150,255});DrawTextureRec(cards[size_t(i+side*6)].texture,{0,0,530,-330},{x,y+37},WHITE);font.draw(notes[i],{x+5,y+381},14,{242,226,198,255});}
  font.draw(side?"SIDE VIEWS / CANDIDATES ONLY":"FRONT VIEWS / RECOMMEND A / A / A",{24,1460},21,{184,191,184,255});shot(side?"side.png":"candidates.png");EndDrawing();
 }
 for(auto &card:cards)UnloadRenderTexture(card);
 for(auto &model:models)model.unload();font.unload();CloseWindow();
 std::cout<<"PASS six choices; twelve lit views; five grounded fitted meshes; no production mapping\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
