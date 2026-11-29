#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/model-batch-16/integration";
void check(bool ok,const std::string &why){if(!ok)throw std::runtime_error(why);}
std::string state(const Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name=""){
 const auto before=state(g);const bool paused=g.paused;g.paused=false;g.updateCamera(10);
 BeginDrawing();r.draw(g);if(!name.empty())shot(name);EndDrawing();g.paused=paused;
 check(state(g)==before,"render leaves simulation/save state unchanged");check(r.surgeonModelReady(),"surgeon assets ready in actual Renderer");
}
int surgeonRoom(const Simulation &s){for(int i=0;i<s.arena.roomCount();++i)if(s.arena.rooms[size_t(i)].kind==RoomKind::Service&&s.arena.rooms[size_t(i)].service==RoomService::Surgeon)return i;return -1;}
void footprint(Game &g){
 const auto &site=g.run->arena.rooms[size_t(g.run->room)];const auto face=SurgeonModel::facing(site);
 const auto turn=MatrixRotateY(std::atan2(face.x,face.z));
 for(float x:{-1.04771f,0.f,1.04771f})for(float z:{.4f,1.1f,1.8f}){
  const auto at=add(site.objective,Vector3Transform({x,0,z},turn));
  check(!g.run->arena.blocked(at,.05f),"table footprint clear of generated blocking scenery");
 }
}
void approach(Game &g){auto &s=*g.run;const int room=surgeonRoom(s);check(room>=0,"generated surgeon exists");s.jumpDebug(room);
 const auto p=s.arena.rooms[size_t(room)].objective;
 const auto face=SurgeonModel::facing(s.arena.rooms[size_t(room)]);
 const float start=std::atan2(face.x,face.z);
 Vector3 at{};bool found=false;
 for(float radius:{3.6f,3.f,2.5f})for(int n=0;n<16&&!found;++n){
  const float angle=start+float(n)*Pi/8;const auto candidate=add(p,{radius*std::sin(angle),0,radius*std::cos(angle)});
  if(s.arena.roomAt(candidate)!=room||s.arena.blocked(candidate,.48f)||s.arena.path(candidate,p,.48f).empty())continue;
  at=candidate;found=true;
 }
 check(found,"generated service has a walkable approach");
 std::cout<<"APPROACH relative="<<at.x-p.x<<','<<at.z-p.z<<" objective="<<p.x<<','<<p.z<<'\n';
 s.player.position=at;s.player.velocity={};s.player.facing=unit(horizontal(sub(p,at)));s.player.aim=p;
 g.paused=true;g.updateCamera(10);
}
void configure(Game &g,const BalancePreset &preset){
 g.visualSettings=loadVisualSettings(std::filesystem::path(std::getenv("HOME"))/".local/share/deathward/visual.cfg");
 for(uint64_t seed=42;seed<62;++seed){
  g.seedText=std::to_string(seed);g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);
  auto &s=*g.run;
  for(int i=0;i<3;++i){s.jumpDebug(s.finalRoom());s.clearRoomDebug();s.floorExitRequested=true;check(s.advanceFloor(),"debug travel through three ordinary floor transitions");}
  std::cout<<"SEARCH seed="<<seed<<" floor="<<s.floor<<" surgeon="<<surgeonRoom(s)<<'\n';
  if(surgeonRoom(s)>=0){
   approach(g);s.player.hp=3;s.moneyCollected=55;s.moneySpent=0;
   s.announce("MODEL REVIEW B/A/A / Test setup: 3/6 health, 55 coins. Walk to the surgeon and press E.",30);
   check(!s.godMode&&s.items.empty()&&s.player.maxHp==6&&s.money()==55,"labelled test injury/currency; no items or god mode");
   check(g.balancePreset.json()==preset.json()&&g.visualSettings.vegetation==250&&!g.visualSettings.visualHelpers,"full preset/visual preferences retained");
   std::cout<<"FIXTURE seed="<<seed<<" displayed_floor="<<s.floor+1<<" displayed_room="<<s.room+1<<" hp=3/6 coins=55\n";return;
  }
  g.finish(EndReason::Retreat);
 }
 throw std::runtime_error("No natural fourth-floor surgeon in bounded seed scan");
}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1440,900,"Surgeon B/A/A actual game review");SetExitKey(KEY_NULL);SetTargetFPS(0);
 const auto preset=BalancePreset::load(std::filesystem::path(std::getenv("HOME"))/".local/share/deathward/reviews/first-floor-d02/campaign.save.balance/export.json",defaultMechanics()->fingerprint());
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"refuse existing handoff save");Game g(argv[2]);configure(g,preset);g.close();
  std::ofstream(std::string(argv[2])+".expected")<<state(g);
  Game loaded(argv[2]);check(loaded.run&&loaded.paused&&state(loaded)==state(g),"exact prepared paused resume");
  CloseWindow();std::cout<<"PASS prepared main-game surgeon handoff\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused,"live saved surgeon review");std::ifstream f(std::string(argv[2])+".expected");std::string expected((std::istreambuf_iterator<char>(f)),{});
  check(state(g)==expected,"exact fresh-process resume");Renderer r;frame(g,r,"fresh-process-resume.png");r.unload();CloseWindow();std::cout<<"PASS fresh-process rendered resume\n";return 0;
 }
 const auto dir=std::filesystem::path("/tmp/deathward-surgeon-models-review")/("save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Game g(dir/"campaign.save");configure(g,preset);Renderer r;frame(g,r,"scene.png");
 const auto objective=g.run->arena.rooms[size_t(g.run->room)].objective;
 {const auto before=state(g);const Vector3 target{objective.x,.8f,objective.z+.5f};Camera3D c{add(target,{4,4.8f,6}),target,{0,1,0},5.f,CAMERA_ORTHOGRAPHIC};
  BeginDrawing();r.drawWorld(*g.run,c,false);shot("detail.png");EndDrawing();check(state(g)==before,"detail preserves state");}
 // Check actual room placement for the selected larger tabletop, not only the isolated candidate bounds.
 footprint(g);
 auto copy=*g.run;
 for(int i=0;i<120;++i){Input in;in.movement={i<60?1.f:-1.f,0,0};g.run->step(in);copy.step(in);if(i%30==0)frame(g,r);}
 check(state(g)==encodeExpedition(copy,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"120 rendered/undrawn movement steps identical");
 approach(g);g.run->player.hp=3;g.paused=false;g.updateCamera(10);
 const auto update=[&](){g.update(1.f/60,[&](const Simulation &s,const Camera3D &c,Ray ray){return r.pickScenery(s,c,ray);});check(g.error.empty(),g.error);};
 const auto event=[](unsigned type,int a,int b=0){PlayAutomationEvent({0,type,{a,b,0,0}});};
 const auto point=GetWorldToScreen(objective,g.camera);
 event(5,MOUSE_BUTTON_LEFT);frame(g,r);event(7,int(point.x),int(point.y));event(6,MOUSE_BUTTON_LEFT);update();frame(g,r);
 event(5,MOUSE_BUTTON_LEFT);update();frame(g,r);
 for(int i=0;i<900&&!g.run->shopOpen;++i){update();if(i%120==0)frame(g,r);}
 check(g.run->shopOpen,"actual click-to-walk opens existing surgeon menu");frame(g,r,"treatment-menu.png");
 g.perform(Action::BuyShop0);check(g.run->player.hp==6&&g.run->player.maxHp==6&&g.run->money()==35,"20-coin treatment heals without changing capacity");
 check(!g.run->buyShop(0),"treatment cannot repeat");
 g.perform(Action::BuyShop1);check(g.run->player.hp==8&&g.run->player.maxHp==8&&g.run->money()==0,"35-coin tonic adds one filled container");
 check(!g.run->buyShop(1),"tonic cannot repeat");frame(g,r,"sold-menu.png");g.perform(Action::CloseShop);
 const int room=g.run->room;g.run->enterRoom(0);g.run->enterRoom(room);
 check(g.run->rooms[size_t(room)].serviceSold[0]&&g.run->rooms[size_t(room)].serviceSold[1],"sold service state survives revisit");
 g.paused=true;g.close();g.quit=false;Game loaded(dir/"campaign.save");check(loaded.run&&state(g)==state(loaded),"same-build service outcome resume");
 for(float size:{.75f,1.5f}){
  g.setRoomSize(size);check(g.hasPendingMapChanges(),"size changes staged");g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges(),"Apply works at later-floor service");approach(g);
  check(g.run->player.maxHp==8&&g.run->money()==0,"Apply retains player/resources");footprint(g);frame(g,r,size<1?"small.png":"large.png");
 }
 const auto seed=g.run->expedition.seed;g.run->dead=true;g.run->player.hp=0;g.retryExpedition();
 check(g.run&&g.run->expedition.seed==seed&&g.run->floor==0&&g.run->player.hp==6&&g.run->player.maxHp==6,"ordinary retry keeps seed and returns to opening floor");
 r.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer: generated surgeon, supported placement, movement equality, real approach, both purchases, revisit, save, Apply and ordinary retry\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
