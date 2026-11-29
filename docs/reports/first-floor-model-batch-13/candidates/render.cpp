#include "render/StaticPropModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-13/candidates";
void check(bool b,const char *why){if(!b)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
Matrix fitted(const StaticPropModel &model,Vector3 size,Vector3 at){const auto b=model.bounds();return MatrixMultiply(MatrixMultiply(MatrixTranslate(-(b.min.x+b.max.x)/2,-b.min.y,-(b.min.z+b.max.z)/2),MatrixScale(size.x/(b.max.x-b.min.x),size.y/(b.max.y-b.min.y),size.z/(b.max.z-b.min.z))),MatrixTranslate(at.x,at.y,at.z));}
int main(){try{
 SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1120,1110,"Batch13 remaining first-floor prop choices");SetTargetFPS(0);MainFont font;StaticPropModel post,lamp,key;
 check(post.prepare("/tmp/deathward-model-batch-13/fence-post.glb"),"fence post loads");check(lamp.prepare("/tmp/deathward-model-batch-13/retained-lantern.glb"),"current lantern loads");check(key.prepare("pickups/key/key.glb"),"owned key loads");
 const auto pb=post.bounds();check(pb.min.y>=-.001f&&pb.max.y<=2.401f&&pb.max.x-pb.min.x<=.301f&&pb.max.z-pb.min.z<=.301f,"post fits retained footprint/height");
 const auto lampFit=fitted(lamp,{.44f,.65f,.28f},{0,1.96f,0});
 auto keyFit=MatrixMultiply(MatrixMultiply(MatrixScale(.7f,.7f,.7f),MatrixRotateZ(Pi/2)),MatrixRotateY(Pi/4));keyFit=MatrixMultiply(keyFit,MatrixTranslate(0,.35f,0));
 const auto kb=key.bounds(keyFit);check(kb.min.y>=-.001f&&kb.max.y<=.701f,"fixed key marker matches current marker height");
 std::array<RenderTexture2D,8> cards;
 for(int side=0;side<2;++side)for(int choice=0;choice<4;++choice){
  const bool support=choice>=2;const auto spin=MatrixRotateY(side?Pi/2:0);const auto km=MatrixMultiply(keyFit,spin),lm=MatrixMultiply(lampFit,spin);
  const auto primitives=[&](){if(choice==0){DrawCube({0,.35f,0},.6f,.7f,.6f,{224,168,86,255});DrawSphere({0,.35f,0},.17f,{17,23,26,255});}if(choice==3)DrawCylinder({},.10f,.15f,2.4f,6,{65,54,43,255});};
  const auto meshes=[&](Shader shader,Texture2D shadow={}){if(choice==1)key.draw(km,shader,shadow,{255,202,55,255},true);if(choice==2)post.draw(spin,shader,shadow);if(support)lamp.draw(lm,shader,shadow);};
  Camera3D camera{{3.5f,4.5f,6},{0,support?1.25f:.28f,0},{0,1,0},support?3.25f:1.3f,CAMERA_ORTHOGRAPHIC};MissionLighting light;
  light.prepare(camera,[&](Shader,Shader shader){BeginShaderMode(shader);DrawCube({0,-.1f,0},12,.2f,12,WHITE);primitives();EndShaderMode();},[&](Shader shader,Shader){meshes(shader);});
  auto &c=cards[size_t(choice+side*4)];c=LoadRenderTexture(530,350);BeginTextureMode(c);ClearBackground({30,34,36,255});BeginMode3D(camera);light.beginPrimitives();DrawPlane({}, {12,12},{194,141,91,255});primitives();light.endPrimitives();meshes(light.actorShader(),light.texture());EndMode3D();EndTextureMode();light.unload();std::cout<<"VIEW choice="<<choice<<" side="<<side<<'\n';
 }
 const char *labels[]{"1A  KEEP CURRENT LOCK MARKER","1B  OWNED KEY SYMBOL","2A  OWNED WOODEN FENCE POST","2B  KEEP CURRENT PLAIN POST"};
 const char *notes[]{"Retain the actual locked-door primitive cue.","Fixed gold key; explicit marker substitution.","Complete pack post. Existing lantern retained.","Current support and current lantern retained."};
 for(int side=0;side<2;++side){BeginDrawing();ClearBackground({26,32,34,255});font.draw("BATCH13 / LAST TWO AUDITED PROP FAMILIES",{24,22},27,{242,226,198,255});font.draw("Choices only. Same lock rules and travel endpoints. No corridor posts or supply caches return.",{24,68},16,{184,191,184,255});
  for(int i=0;i<4;++i){float x=20+550*(i%2),y=130+465*(i/2);font.draw(labels[i],{x+5,y},20,{244,210,150,255});DrawTextureRec(cards[size_t(i+side*4)].texture,{0,0,530,-350},{x,y+37},WHITE);font.draw(notes[i],{x+5,y+397},14,{242,226,198,255});}
  font.draw(side?"SIDE VIEWS / RECOMMEND1A +2A":"FRONT VIEWS / RECOMMEND1A +2A",{24,1060},20,{184,191,184,255});shot(side?"side.png":"candidates.png");EndDrawing();}
 for(auto &c:cards)UnloadRenderTexture(c);post.unload();lamp.unload();key.unload();font.unload();CloseWindow();std::cout<<"PASS four choices, eight lit views, fitted complete post and fixed key; no production mapping\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
