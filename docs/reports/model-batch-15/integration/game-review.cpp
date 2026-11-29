#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/model-batch-15/integration";
void check(bool ok,const std::string &why){if(!ok)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name=""){
 const auto before=g.run?state(g):std::string{};const auto at=g.town.player.position;const auto clock=g.town.time;const auto flags=g.campaign.data().world.flags;
 const bool paused=g.paused;g.paused=false;g.updateCamera(10);BeginDrawing();r.draw(g);if(!name.empty())shot(name);EndDrawing();g.paused=paused;
 check(g.run?before==state(g):distance(at,g.town.player.position)==0&&clock==g.town.time&&flags==g.campaign.data().world.flags,"render leaves state unchanged");
}
void detail(Game &g,Renderer &r,Vector3 target,const std::string &name){
 auto before=state(g);Camera3D camera{add(target,{5,6,6}),target,{0,1,0},3.5f,CAMERA_ORTHOGRAPHIC};
 BeginDrawing();r.drawWorld(*g.run,camera,false);shot(name);EndDrawing();check(state(g)==before,"close view state equality");
}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1440,900,"Batch15 actual game review");SetExitKey(KEY_NULL);SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto configure=[&](Game &g){g.seedText="42";g.nextBalancePreset=preset;g.visualSettings=loadVisualSettings(std::filesystem::path(std::getenv("HOME"))/".local/share/deathward/visual.cfg");g.showStoryModelReview(0);check(g.run&&g.error.empty(),g.error);};
 if(argc==2&&std::string(argv[1])=="--boards"){
  const auto path=std::filesystem::path("/tmp/deathward-story-models-review")/("boards-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".save");
  Game g(path);g.nextBalancePreset=preset;g.balancePreset=g.balanceDraft=preset;Renderer r;
  for(int i=5;i<8;++i){
   g.showStoryModelReview(i);check(g.activeHub==Hubs[size_t(i-5)]&&g.town.walkable(g.town.player.position),"board review arrival");
   frame(g,r,"scene-"+std::to_string(i)+".png");
   const auto at=add(g.town.mission,{0,.9f,0});g.camera={add(at,{3,3,4}),at,{0,1,0},4.5f,CAMERA_ORTHOGRAPHIC};
   g.paused=false;BeginDrawing();r.draw(g);shot("board-detail-"+std::to_string(i)+".png");EndDrawing();
  }
  // Exercise the real button once, including its modal capture rectangle.
  g.paused=true;auto mouse=Vector2{640.f*GetScreenWidth()/1280,133.f*GetScreenHeight()/800};
  PlayAutomationEvent({0,5,{MOUSE_BUTTON_LEFT,0,0,0}});BeginDrawing();r.draw(g);EndDrawing();
  PlayAutomationEvent({0,7,{int(mouse.x),int(mouse.y),0,0}});PlayAutomationEvent({0,6,{MOUSE_BUTTON_LEFT,0,0,0}});
  check(g.pointerOverControls(),"review button captures world click");BeginDrawing();r.draw(g);EndDrawing();
  PlayAutomationEvent({0,7,{int(mouse.x),int(mouse.y),0,0}});PlayAutomationEvent({0,5,{MOUSE_BUTTON_LEFT,0,0,0}});
  BeginDrawing();const auto action=r.draw(g);EndDrawing();
  check(action==Action::NextStoryModelReview,"real Next Scene button");g.perform(action);check(g.reviewStoryModel==0&&g.run&&g.run->surveyTutorial&&g.paused,"button wraps to paused survey review");
  g.close();std::ofstream(path.string()+".expected")<<state(g);std::ofstream(Report/"final-review-save-path.txt")<<path.string()<<'\n';
  r.unload();CloseWindow();std::cout<<"PASS three hub views and real Next Scene button\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"refuse existing handoff save");Game g(argv[2]);configure(g);g.close();Game loaded(argv[2]);check(loaded.run&&loaded.paused&&state(loaded)==state(g),"exact prepared resume");
  CloseWindow();std::cout<<"PASS paused interactive survey handoff; normal health; original preset\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused,"live saved scenario");std::ifstream f(std::string(argv[2])+".expected");const std::string expected((std::istreambuf_iterator<char>(f)),{});check(state(g)==expected,"exact fresh-process resume");Renderer r;frame(g,r,"fresh-process-resume.png");r.unload();CloseWindow();std::cout<<"PASS fresh-process rendered resume\n";return 0;
 }
 const auto dir=std::filesystem::path("/tmp/deathward-story-models-review")/("save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Game g(dir/"campaign.save");configure(g);Renderer r;
 const auto update=[&](){g.update(1.f/60,[&](const Simulation &s,const Camera3D &c,Ray ray){return r.pickScenery(s,c,ray);});check(g.error.empty(),g.error);};
 const auto event=[](unsigned type,int a,int b=0){PlayAutomationEvent({0,type,{a,b,0,0}});};
 for(int scene=0;scene<8;++scene){
  check(g.reviewStoryModel==scene,"review scene progression");std::cout<<"BEGIN SCENE "<<scene<<'\n';frame(g,r,"scene-"+std::to_string(scene)+".png");
  check(g.balancePreset.json()==preset.json()&&g.visualSettings.vegetation==250&&!g.visualSettings.visualHelpers,"complete preset and visual preferences unchanged");
  if(scene<5){
   auto &s=*g.run;check(s.player.hp==6&&!s.godMode,"normal health without god mode");
   const int room=s.surveyTutorial?s.finalRoom():s.storyRoomIndex();check(s.room==room&&s.roomClear,"review at existing cleared site");
   const auto target=s.arena.rooms[size_t(room)].objective;
   check(s.surveyTutorial==bool(scene==0)&&(scene==0||int(s.arena.rooms[size_t(room)].story)==scene),"correct original story context");
   detail(g,r,{target.x,.15f,target.z},"detail-"+std::to_string(scene)+".png");
   if(scene==0){auto copy=s;for(int i=0;i<120;++i){Input in;in.movement={i<60?1.f:-1.f,0,0};s.step(in);copy.step(in);if(i%30==0)frame(g,r);}
    check(state(g)==encodeExpedition(copy,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"120 rendered/undrawn movement steps match");g.showStoryModelReview(0);}
   // Click the actual low record display, then let the real game's navigation reach it.
   g.paused=false;g.updateCamera(10);const auto point=GetWorldToScreen({target.x,.18f,target.z},g.camera);
   // Raylib automation IDs: 5 is button UP and 6 is button DOWN.
   event(5,MOUSE_BUTTON_LEFT);frame(g,r);
   event(7,int(point.x),int(point.y));event(6,MOUSE_BUTTON_LEFT);update();frame(g,r);
   event(5,MOUSE_BUTTON_LEFT);update();frame(g,r);
   for(int i=0;i<1200&&!g.letterVisible()&&!g.journalVisible();++i){update();if(i%120==0)frame(g,r);}
   if(!(scene==0?g.letterVisible()&&g.run->surveyRecovered:g.journalVisible()&&g.run->storySeen())){
    frame(g,r,"interaction-failure.png");auto p=g.run->player.position;
    std::cout<<"CLICK_FAILURE scene="<<scene<<" screen="<<point.x<<','<<point.y<<" player="<<p.x<<','<<p.z<<" target="<<target.x<<','<<target.z<<" distance="<<planarDistance(p,target)<<" room="<<g.run->room<<" clear="<<g.run->roomClear<<'\n';
   }
   check(scene==0?g.letterVisible()&&g.run->surveyRecovered:g.journalVisible()&&g.run->storySeen(),"actual click/walk/record interaction "+std::to_string(scene));
   frame(g,r,"interaction-"+std::to_string(scene)+".png");
   if(scene==0)g.perform(Action::CloseLetter);else g.perform(Action::CloseJournal);
   const auto count=g.run->evidence.size();g.run->enterRoom(0);g.run->enterRoom(room);
   check(scene==0?g.run->surveyRecovered:g.run->storySeen()&&g.run->evidence.size()==count,"revisit retains record");
   g.paused=true;g.close();g.quit=false;Game loaded(dir/"campaign.save");check(loaded.run&&state(loaded)==state(g),"same-build record resume");
   if(scene==4){const auto save=dir/"evidence.save";std::filesystem::copy_file(dir/"campaign.save",save);std::ofstream(save.string()+".expected")<<state(g);std::ofstream(Report/"review-save-path.txt")<<save.string()<<'\n';}
  }else{
   check(!g.run&&g.screen==Screen::Hub&&g.activeHub==Hubs[size_t(scene-5)],"correct real hub");
   check(g.town.walkable(g.town.player.position)&&g.town.findRoute(g.town.player.position,g.town.mission).has_value(),"reachable board at original nav location");
   std::cout<<"BOARD "<<hubFolder(g.activeHub)<<" ground="<<g.town.height(g.town.mission)<<" marker="<<g.town.mission.y<<'\n';
   if(!g.arrivalActive()){g.paused=false;g.perform(Action::Missions);for(int i=0;i<600&&!g.missionMenu;++i)update();check(g.missionMenu,"existing board mission interaction");g.perform(Action::CloseMissions);}
  }
  std::cout<<"PASS SCENE "<<scene<<'\n';g.perform(Action::NextStoryModelReview);
 }
 check(g.reviewStoryModel==0&&g.run&&g.run->surveyTutorial,"review wraps to restored case");
 g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run&&g.run->player.hp==6&&g.run->room==g.run->finalRoom(),"retry restores the case review");
 for(float size:{.75f,1.5f}){g.setRoomSize(size);check(g.hasPendingMapChanges(),"resize staged");g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges(),"Apply available");g.run->jumpDebug(g.run->finalRoom());g.run->clearRoomDebug();frame(g,r,size<1?"small.png":"large.png");}
 r.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer: eight scenes, real record clicks and board interactions, state equality, revisit, save, retry and Apply\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
