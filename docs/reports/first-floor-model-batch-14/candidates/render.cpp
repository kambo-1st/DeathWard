#include "render/StaticPropModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-14/candidates";
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();bool ok=ExportImage(im,(Report/name).string().c_str());UnloadImage(im);check(ok,"capture");}
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1120,1510,"Batch14 support detail choices");SetTargetFPS(0);MainFont font;
 StaticPropModel cup,token,hat,debris;
 check(cup.prepare("/tmp/deathward-model-batch-14/cup.glb"),"cup loads");
 check(token.prepare("/tmp/deathward-model-batch-14/cue-token.glb"),"cue token loads");
 check(hat.prepare("/tmp/deathward-model-batch-14/miner-hat.glb"),"hat loads");
 check(debris.prepare("/tmp/deathward-model-batch-14/shop-debris.glb"),"debris loads");
 for(const auto &[model,size]:std::array<std::pair<StaticPropModel*,Vector3>,4>{{{&cup,{.28f,.165f,.28f}},{&token,{.13f,.13f,.13f}},{&hat,{.76f,.25f,.76f}},{&debris,{3,.12f,.90f}}}}){
  auto b=model->bounds();check(b.min.y>=-.001f&&b.max.y<=size.y+.001f&&b.max.x-b.min.x<=size.x+.001f&&b.max.z-b.min.z<=size.z+.001f,"ground and fitted bounds");
 }
 std::array<RenderTexture2D,12> cards;
 for(int side=0;side<2;++side)for(int choice=0;choice<6;++choice){
  int row=choice/2;float span=row==0?.60f:row==1?1.25f:3.2f;
  auto spin=MatrixRotateY(side?Pi/2:0);
  const auto primitives=[&](){
   rlPushMatrix();rlRotatef(side?90:0,0,1,0);
   if(choice==1){DrawCylinderEx({}, {0,.16f,0},.105f,.14f,8,{145,148,132,255});DrawCylinderEx({0,.16f,0},{0,.165f,0},.115f,.115f,8,{31,37,38,255});DrawSphereEx({0,.22f,0},.065f,5,6,{239,190,83,255});}
   if(choice==3){DrawCylinderEx({0,.04f,0},{0,.10f,0},.38f,.38f,8,{74,49,33,255});DrawCylinderEx({0,.10f,0},{0,.25f,0},.22f,.19f,7,{74,49,33,255});}
   if(choice==5)for(int i=0;i<3;++i)DrawCube({float(i-1)*.6f,.06f,float(i%2)*.7f-.35f},1.8f,.12f,.2f,{69,44,33,255});
   rlPopMatrix();
  };
  const auto meshes=[&](Shader shader,Texture2D shadow={}){
   if(choice==0){cup.draw(spin,shader,shadow,{145,148,132,255},true);token.draw(MatrixMultiply(MatrixTranslate(0,.22f,0),spin),shader,shadow);}
   if(choice==2)hat.draw(spin,shader,shadow);
   if(choice==4)debris.draw(spin,shader,shadow);
  };
  Camera3D camera{{3.5f,4.5f,6},{0,row==0?.13f:.08f,0},{0,1,0},span,CAMERA_ORTHOGRAPHIC};MissionLighting light;
  light.prepare(camera,[&](Shader,Shader shader){BeginShaderMode(shader);DrawCube({0,-.1f,0},12,.2f,12,WHITE);primitives();EndShaderMode();},[&](Shader shader,Shader){meshes(shader);});
  auto &card=cards[size_t(choice+side*6)];card=LoadRenderTexture(530,330);BeginTextureMode(card);ClearBackground({30,34,36,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {12,12},{194,141,91,255});primitives();light.endPrimitives();meshes(light.actorShader(),light.texture());EndMode3D();EndTextureMode();light.unload();std::cout<<"VIEW choice="<<choice<<" side="<<side<<'\n';
 }
 const char *labels[]{"1A  OWNED CUP + TOKEN CUE","1B  KEEP CURRENT CUP + CUE","2A  THE MINER'S OWN HAT","2B  KEEP CURRENT HAT","3A  OWNED LOW PLANK DEBRIS","3B  KEEP CURRENT THREE PLANKS"};
 const char *notes[]{"Owned cup with tin finish; existing token cue.","Current cylinder cup and small gold sphere.","Original hat component, detached as a remnant.","Current procedural dropped-hat silhouette.","Complete pack assembly, fitted deliberately flat.","Current three plain wooden blocks."};
 for(int side=0;side<2;++side){BeginDrawing();ClearBackground({26,32,34,255});font.draw("BATCH14 / REMAINING SUPPORT DETAILS",{24,22},28,{242,226,198,255});font.draw("A: owned assets. B: current appearance. Enlarged previews; no gameplay changes.",{24,68},17,{184,191,184,255});
  for(int i=0;i<6;++i){float x=20+550*(i%2),y=120+440*(i/2);font.draw(labels[i],{x+5,y},20,{244,210,150,255});DrawTextureRec(cards[size_t(i+side*6)].texture,{0,0,530,-330},{x,y+37},WHITE);font.draw(notes[i],{x+5,y+381},14,{242,226,198,255});}
  font.draw(side?"SIDE VIEWS / RECOMMEND A / A / A":"FRONT VIEWS / RECOMMEND A / A / A",{24,1460},21,{184,191,184,255});shot(side?"side.png":"candidates.png");EndDrawing();
 }
 for(auto &card:cards){UnloadRenderTexture(card);}
 cup.unload();token.unload();hat.unload();debris.unload();font.unload();CloseWindow();
 std::cout<<"PASS six choices; twelve lit views; four loaded meshes within retained bounds; no production mapping\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
