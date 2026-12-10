#include "render/SkinnedModel.hpp"
#include "render/MissionLighting.hpp"
#include "render/MainFont.hpp"
#include "render/WesternScene.hpp"
#include "rlgl.h"
#include "raymath.h"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-01/candidates";
struct Candidate {const char *id,*path,*label,*action,*note;int role;};
const std::array<Candidate,9> Choices{{
 {"skull","assets/western/western.glb","A  CATTLE SKULL","Static mesh","Strong Weird West shape; needs a firing cue.",0},
 {"snake","assets/animals/snake_yellow.glb","B  YELLOW SNAKE","Attack","Existing strike; no spit or coiled idle clip.",0},
 {"vulture","assets/animals/vulture.glb","C  VULTURE","Attack","Perched idle and attack; shot cue needs fitting.",0},
 {"rat","assets/animals/rat.glb","A  RAT","Run","Distinct vermin silhouette; Run and Attack clips.",1},
 {"fox","assets/animals/fox.glb","B  FOX","Run","Lean frontier animal; Run and Attack clips.",1},
 {"wolf","assets/animals/wolf.glb","C  WOLF","Run","Broader predator shape; Run and Attack clips.",1},
 {"miner_01","/tmp/deathward-model-batch-01/miner_01.glb","A  MINER 01","Walk","Work clothes; seated pose uses existing rig.",2},
 {"hunter","/tmp/deathward-model-batch-01/hunter.glb","B  HUNTER","Walk","Frontier traveller; seated pose uses existing rig.",2},
 {"miner_02","/tmp/deathward-model-batch-01/miner_02.glb","C  MINER 02","Walk","Alternate miner; seated pose uses existing rig.",2}}};
void check(bool ok,const std::string &why){if(!ok)throw std::runtime_error(why);}
void shot(const char *name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"screenshot");UnloadImage(im);}
int main(){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1500,1450,"Three-model candidate batch");SetTargetFPS(0);
 std::array<RenderTexture2D,18> cards{};WesternScene western;MainFont font;int clipCount=0;
 // Read the actual catalogue so this preview does not assume a permanent mesh index.
 int skullFirst=-1,skullCount=0,crateFirst=-1,crateCount=0;Box skullBox{},crateBox{};std::ifstream catalog("assets/western/western.catalog");std::string key;int version;catalog>>key>>version;
 while(catalog>>key){int first,count;Box b;catalog>>first>>count>>b.min.x>>b.min.y>>b.min.z>>b.max.x>>b.max.y>>b.max.z;if(key=="skull"){skullFirst=first;skullCount=count;skullBox=b;}if(key=="crate"){crateFirst=first;crateCount=count;crateBox=b;}}
 check(skullFirst>=0&&crateFirst>=0&&western.load(),"owned cattle skull catalogue/model");
 for(size_t i=0;i<Choices.size();++i){const auto &c=Choices[i];const bool human=c.role==2,skull=i==0;SkinnedModel mesh;MissionLighting lighting;
  Camera3D camera{{3.5f,3.2f,6},{0,human?.9f:.65f,0},{0,1,0},3.3f,CAMERA_ORTHOGRAPHIC};Vector3 face{0,0,1};float scale=1;
  if(skull)scale=1.6f/(skullBox.max.x-skullBox.min.x);
  else {check(mesh.load(c.path),c.path);check(mesh.poseBlend("Idle",.25f,"Idle",.25f,0),"Idle clip");auto b=mesh.bounds({},face,1);scale=human?2/(b.max.y-b.min.y):1.8f/std::max(b.max.x-b.min.x,b.max.z-b.min.z);
   for(const auto &clip:mesh.clipNames())for(float phase:{0.f,.25f,.5f,.75f,1.f}){check(mesh.poseBlend(clip.c_str(),phase,clip.c_str(),phase,0),"clip sample");auto box=mesh.bounds({},face,1);check(std::isfinite(box.min.x)&&std::isfinite(box.max.y)&&box.max.y-box.min.y<12&&box.max.z-box.min.z<12,std::string(c.id)+" bounded clip "+clip);}
   clipCount+=int(mesh.clipNames().size());std::cout<<"CLIPS "<<c.id<<' '<<mesh.clipNames().size()<<" PASS five clamped samples per clip\n";
  }
  for(int pose=0;pose<2;++pose){
   if(!skull){if(human)check(mesh.poseCinematic(.4,pose==0,pose==1,pose==0),"seated/walk rig pose");else check(mesh.poseBlend(pose?c.action:"Idle",pose?.45f:.25f,pose?c.action:"Idle",pose?.45f:.25f,0),"chosen action");}
   const auto b=skull?skullBox:mesh.bounds({},face,1);
   const Vector3 at{-(b.max.x+b.min.x)*.5f*scale,(skull?.55f:.025f)-b.min.y*scale,-(b.max.z+b.min.z)*.5f*scale};
   auto staticDraw=[&](int first,int count,Matrix transform,Shader shader,Texture2D shadow){
    const auto &m=western.model();transform=MatrixMultiply(m.transform,transform);
    rlDrawRenderBatchActive();rlDisableBackfaceCulling();
    for(int n=first;n<first+count;++n){auto material=m.materials[m.meshMaterial[n]];std::array<MaterialMap,12> maps;std::copy_n(material.maps,maps.size(),maps.begin());material.maps=maps.data();if(shader.id){material.shader=shader;maps[MATERIAL_MAP_METALNESS].texture=shadow;}DrawMesh(m.meshes[n],material,transform);}rlEnableBackfaceCulling();
   };
   auto draw=[&](Shader shader,Texture2D shadow){
    if(skull){staticDraw(skullFirst,skullCount,MatrixMultiply(MatrixScale(scale,scale,scale),MatrixTranslate(at.x,at.y,at.z)),shader,shadow);return;}
    if(human&&pose==0){
     // Existing cinematic pose is chair-seated, not floor-seated. The owned
     // crate supports the pelvis in this preview; no invisible seat/levitation.
     const auto hip=mesh.jointPosition("Hips",{},at,face,scale);check(bool(hip),"seated hip attachment");
     const float height=hip->y-.13f;
     const auto dimensions=sub(crateBox.max,crateBox.min);
     const auto t=MatrixMultiply(MatrixScale(.65f/dimensions.x,height/dimensions.y,.58f/dimensions.z),MatrixTranslate(hip->x,0,hip->z));
     staticDraw(crateFirst,crateCount,t,shader,shadow);
    }
    mesh.draw(at,face,scale,shader,shadow);
   };
   lighting.prepare(camera,[](Shader,Shader p){BeginShaderMode(p);DrawCube({0,-.1f,0},18,.2f,18,WHITE);EndShaderMode();},[&](Shader m,Shader){draw(m,{});});
   auto &card=cards[i+size_t(pose)*9];card=LoadRenderTexture(476,326);BeginTextureMode(card);ClearBackground({66,52,51,255});BeginMode3D(camera);
   lighting.beginPrimitives();DrawPlane({}, {18,18},{194,141,91,255});lighting.endPrimitives();draw(lighting.actorShader(),lighting.texture());
   if(human)DrawCubeWires({0,.025f,0},.96f,.025f,.96f,{240,204,145,255});else DrawCircle3D({0,.03f,0},c.role==0?.65f:.6f,{1,0,0},90,{240,204,145,255});
   EndMode3D();EndTextureMode();std::cout<<"POSE "<<c.id<<' '<<(pose?c.action:human?"Seated":"Idle")<<" scale="<<scale<<" height="<<(b.max.y-b.min.y)*scale<<'\n';
  }
  mesh.unload();lighting.unload();
 }
 const char *roles[]{"1  HORF - STATIONARY SHOOTER","2  CHARGER - RUSHING ENEMY","3  COIN BEGGAR - SEATED NPC"};
 const char *rolesShort[]{"HORF","CHARGER","COIN BEGGAR"};
 const char *roleFiles[]{"horf-candidates.png","charger-candidates.png","beggar-candidates.png"};
 const Color paper{242,226,198,255},gold{244,210,150,255},muted{184,191,184,255};
 BeginDrawing();ClearBackground({26,32,34,255});font.draw("NEXT BATCH - CHOOSE ONE MODEL PER ROW",{24,18},30,paper);
 font.draw("Actual owned 3D meshes and materials. Preview only; current gameplay is unchanged.",{24,61},18,muted);
 for(int role=0;role<3;++role){const float y=108+role*437.f;font.draw(roles[role],{24,y},23,gold);
  for(int col=0;col<3;++col){size_t i=size_t(role*3+col);const float x=20+494.f*col;
   font.draw(Choices[i].label,{x+8,y+36},21,paper);DrawTextureRec(cards[i+(role==1?9:0)].texture,{0,0,476,-326},{x,y+70},WHITE);
   font.draw(Choices[i].note,{x+4,y+406},12,muted);
  }
 }
 shot("batch-candidates.png");EndDrawing();
 // Larger action comparisons retain the same camera and size between poses.
 SetWindowSize(1500,990);
 // Let the window resize update the default framebuffer before reading pixels.
 for(int frame=0;frame<2;++frame){BeginDrawing();ClearBackground(BLACK);EndDrawing();}
 for(int role=0;role<3;++role){BeginDrawing();ClearBackground({26,32,34,255});font.draw((std::string(rolesShort[role])+" - MODEL AND POSE COMPARISON").c_str(),{24,20},30,paper);
  font.draw(role==2?"Seated on owned crate / existing Walk clip; payment and departure cues still need integration.":"Idle / existing action clip. Grounded and centred stills; these are not implemented gameplay states.",{24,64},16,muted);
  for(int col=0;col<3;++col){size_t i=size_t(role*3+col);const float x=20+494.f*col;font.draw(Choices[i].label,{x+8,104},23,gold);
   for(int row=0;row<2;++row){const float y=145+row*383.f;DrawTextureRec(cards[i+size_t(row)*9].texture,{0,0,476,-326},{x,y},WHITE);font.draw(row?Choices[i].action:role==2?"Seated (rig adaptation)":"Idle",{x+8,y+338},18,paper);}
   font.draw(Choices[i].note,{x+4,935},12,muted);
  }shot(roleFiles[role]);EndDrawing();
 }
 for(auto &c:cards)UnloadRenderTexture(c);
 western.unload();font.unload();CloseWindow();std::cout<<"PASS nine actual pack candidates; "<<clipCount<<" clips / "<<clipCount*5<<" clamped samples; no production model or gameplay edits\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
