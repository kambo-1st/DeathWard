#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "rlgl.h"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/trailer-shooting";
void check(bool b,const std::string &s){if(!b)throw std::runtime_error(s);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void capture(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name={}){g.updateCamera(10);auto before=state(g);BeginDrawing();r.draw(g);if(!name.empty())capture(name);EndDrawing();check(state(g)==before,"render leaves complete saved gameplay unchanged");}
void event(unsigned type,int a,int b=0){PlayAutomationEvent({0,type,{a,b,0,0}});}
int main(int argc,char**argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);InitWindow(1440,900,"Roughshod shooting presentation check");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 auto fresh=[&](Game &g){g.debug=false;g.seedText="2";g.nextBalancePreset=preset;g.visualSettings=loadVisualSettings(std::filesystem::path(std::getenv("HOME"))/".local/share/deathward/visual.cfg");g.launch(true);check(g.run&&g.error.empty(),g.error);check(g.balancePreset.json()==preset.json(),"entire accepted preset retained");check(g.run->player.hp==6&&!g.run->godMode,"ordinary health, no cheats");};
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"fresh handoff save");Game g(argv[2]);fresh(g);g.paused=true;g.close();check(saveVisualSettings(std::filesystem::path(argv[2]).parent_path()/"visual.cfg",g.visualSettings),"review preferences saved");
  Game loaded(argv[2]);check(loaded.run&&state(g)==state(loaded),"exact prepared resume");CloseWindow();std::cout<<"PASS normal paused seed2; full165 preset; shot size35; 6/6HP; no supplied actors/items\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused,"saved run");std::ifstream f(std::string(argv[2])+".expected");std::string expected((std::istreambuf_iterator<char>(f)),{});check(state(g)==expected,"fresh-process exact save");Renderer r;frame(g,r,"resume.png");r.unload();CloseWindow();std::cout<<"PASS fresh-process rendered resume\n";return 0;
 }
 auto dir=std::filesystem::path("/tmp/deathward-trailer-shooting")/("save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);Renderer r;g.paused=false;
 const auto original=*g.run;
 std::ofstream positions(Report/"projectile-screens.csv");positions<<"direction,x,y,radius,visual_radius,zoom\n";
 for(int d=0;d<8;++d){*g.run=original;Input in;in.fire=true;in.aimDirection=rotateY({1,0,0},d*Pi/4);for(int t=0;t<12;++t)g.run->step(in);
  check(g.run->stats.shots==1,"one normal volley per sample");frame(g,r,"direction-"+std::to_string(d)+".png");
  for(const auto &p:g.run->projectiles){auto pos=p.position;if(p.playerFlight)pos.y=reviewTearVisualY(*p.playerFlight,pos.y);const auto xy=GetWorldToScreen(pos,g.camera);positions<<d<<','<<xy.x<<','<<xy.y<<','<<p.radius<<','<<p.radius*(p.playerFlight?2:1)*.35f<<','<<g.cameraZoomPercent()<<'\n';}
 }
 *g.run=original;auto undrawn=original;
 for(int tick=0;tick<240;++tick){Input in;in.fire=true;in.aimDirection=rotateY({1,0,0},int(tick/30)*Pi/4);g.run->step(in);undrawn.step(in);if(tick%30==0){g.visualSettings.shotSize=tick%60?15:100;frame(g,r);}}
 check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"240 rendered/undrawn shooting steps identical while resizing");
 *g.run=original;Input in;in.fire=true;in.aimDirection={0,0,1};for(int t=0;t<6;++t)g.run->step(in);
 for(int size:{15,35,100}){g.visualSettings.shotSize=size;frame(g,r,"size-"+std::to_string(size)+".png");}
 g.visualSettings.shotSize=35;SetWindowSize(1024,640);frame(g,r);frame(g,r);frame(g,r,"small-window.png");SetWindowSize(1440,900);frame(g,r);frame(g,r);
 g.setDefaultZoom(100);frame(g,r,"zoom-100.png");g.setDefaultZoom(165);frame(g,r,"zoom-165.png");
 g.paused=true;const auto before=state(g);
 auto uiFrame=[&]{g.update(Tick);BeginDrawing();auto action=r.draw(g);EndDrawing();g.perform(action);};
 auto click=[&](int x,int y){event(7,x*1440/1280,y*900/800);event(6,MOUSE_BUTTON_LEFT);uiFrame();event(5,MOUSE_BUTTON_LEFT);uiFrame();uiFrame();};
 click(620,96);check(g.visualSettings.shotSize==30&&state(g)==before,"actual LESS click changes visuals only");click(810,96);check(g.visualSettings.shotSize==35&&state(g)==before,"actual MORE click changes visuals only");frame(g,r,"pause-shot-size.png");g.debug=true;frame(g,r,"pause-debug-shot-size.png");g.debug=false;
 for(int i=0;i<30;++i)g.perform(Action::ShotSizeLess);check(g.visualSettings.shotSize==15,"lower visual size bound");for(int i=0;i<30;++i)g.perform(Action::ShotSizeMore);check(g.visualSettings.shotSize==100,"upper visual size bound");g.visualSettings.shotSize=35;
 check(saveVisualSettings(dir/"visual.cfg",g.visualSettings)&&loadVisualSettings(dir/"visual.cfg")==g.visualSettings,"all visual preferences export/reload exactly");
 for(int v=1;v<=4;++v){std::ofstream f(dir/"old.cfg");f<<"DEATHWARD_VISUAL "<<v<<"\n250\n1\n0\n0\n";f.close();auto old=loadVisualSettings(dir/"old.cfg");check(old.shotSize==35&&old.vegetation==250,"legacy preferences adopt new presentation default");}
 for(int invalid:{0,14,101}){std::ofstream f(dir/"invalid.cfg");f<<"DEATHWARD_VISUAL 5\n250\n1\n0\n0\n"<<invalid<<'\n';f.close();check(loadVisualSettings(dir/"invalid.cfg")==VisualSettings{},"invalid visual config rejected");}
 check(state(g)==before&&g.balancePreset.json()==preset.json(),"size controls preserve preset and gameplay");g.close();Game loaded(dir/"campaign.save");check(loaded.run&&state(g)==state(loaded),"exact same-build save");
 std::ofstream(dir/"campaign.save.expected")<<state(g);std::ofstream(Report/"review-save-path.txt")<<(dir/"campaign.save").string()<<'\n';
 r.unload();CloseWindow();std::cout<<"PASS eight ordinary shooting directions;240 exact state steps;3 widths;2 window sizes;100/165 zoom;actual pause buttons;v1-4 migration;v5 export/reload;invalid config;save\n";return 0;
 }catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
