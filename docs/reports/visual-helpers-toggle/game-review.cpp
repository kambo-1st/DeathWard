#include "core/Game.hpp"
#include "core/FrontEnd.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
using namespace dw;
const std::filesystem::path Report="docs/reports/visual-helpers-toggle";
void check(bool b,const std::string &why){if(!b)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void shot(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();check(ExportImage(im,(Report/name).string().c_str()),"capture");UnloadImage(im);}
void frame(Game &g,Renderer &r,const std::string &name){g.updateCamera(10);const auto before=state(g);BeginDrawing();r.draw(g);if(!name.empty())shot(name);EndDrawing();check(state(g)==before,"render does not change expedition state");}
void event(unsigned type,int a,int b=0){PlayAutomationEvent({0,type,{a,b,0,0}});}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Visual helper review");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="2";g.visualSettings=loadVisualSettings(std::filesystem::path(std::getenv("HOME"))/".local/share/deathward/visual.cfg");g.visualSettings.visualHelpers=false;g.nextBalancePreset=preset;g.launch(true);check(g.run&&g.error.empty(),g.error);check(g.balancePreset.json()==preset.json(),"complete165 preset");check(!g.visualSettings.visualHelpers&&g.visualSettings.vegetation==250,"default helpers off;250 vegetation");};
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"fresh save");Game g(argv[2]);fresh(g);g.paused=true;g.close();check(saveVisualSettings(std::filesystem::path(argv[2]).parent_path()/"visual.cfg",g.visualSettings),"review preferences saved");Game reloaded(argv[2]);check(reloaded.run&&reloaded.paused&&state(g)==state(reloaded),"exact paused resume");CloseWindow();std::cout<<"PASS prepared normal paused run;helpers off,250 vegetation,165 preset\n";return 0;
 }
 auto dir=std::filesystem::path("/tmp/deathward-visual-helpers-review")/("save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));Game g(dir/"campaign.save");fresh(g);Renderer r;g.paused=false;
 // Normal shots/dynamite remain physical while their guides are toggled.
 Input attack;attack.fire=true;attack.aimDirection={1,0,0};attack.aim=add(g.run->player.position,{8,0,0});g.run->step(attack);Input bomb;bomb.placeDynamite=true;g.run->step(bomb);
 check(!g.run->projectiles.empty()&&!g.run->hazards.empty(),"actual shot and planted dynamite exist");const auto before=state(g);frame(g,r,"helpers-off.png");g.perform(Action::ToggleVisualHelpers);check(g.visualSettings.visualHelpers&&state(g)==before,"toggle preserves full gameplay and preset");frame(g,r,"helpers-on.png");g.collisionDebug=true;frame(g,r,"helpers-debug.png");g.perform(Action::ToggleVisualHelpers);frame(g,r,"helpers-off-debug-requested.png");check(!g.visualSettings.visualHelpers&&g.collisionDebug,"master toggle leaves debug preference intact");g.collisionDebug=false;
 auto undrawn=*g.run;for(int i=0;i<120;++i){Input input;input.movement={i<60?0.f:1.f,0,0};g.run->step(input);undrawn.step(input);if(i%30==0){g.perform(Action::ToggleVisualHelpers);frame(g,r,"");}}
 check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"120 steps exact state while toggling render guides");g.visualSettings.visualHelpers=false;g.paused=true;frame(g,r,"pause-toggle.png");g.close();Game loaded(dir/"campaign.save");check(loaded.run&&state(loaded)==state(g),"same-build resume unchanged");
 FrontEnd f(dir/"slots",dir/"audio.cfg",dir/"visual.cfg",AudioSettings{},VisualSettings{},AudioStatus::Disabled);f.page=FrontPage::Slots;
 const auto frontFrame=[&]{f.update(1.f/60);BeginDrawing();ClearBackground(BLACK);f.draw();EndDrawing();};
 const auto click=[&](int x,int y){event(7,x,y);event(6,MOUSE_BUTTON_LEFT);frontFrame();event(5,MOUSE_BUTTON_LEFT);frontFrame();};
 const auto key=[&](int k){event(2,k);frontFrame();event(1,k);frontFrame();};
 click(540,720);check(f.page==FrontPage::Settings,"open front settings");click(802,606);check(f.visualSettings.visualHelpers,"front mouse enables helpers");click(460,700);check(!f.visualSettings.visualHelpers&&f.page==FrontPage::Slots,"Cancel restores helpers");
 click(540,720);click(802,606);click(800,700);check(loadVisualSettings(dir/"visual.cfg").visualHelpers,"front Apply saves helpers on");
 click(540,720);click(802,606);key(KEY_ESCAPE);check(f.visualSettings.visualHelpers&&f.page==FrontPage::Slots,"Escape uses new Cancel index");
 click(540,720);for(int i=0;i<8;++i)key(KEY_DOWN);key(KEY_ENTER);check(!f.visualSettings.visualHelpers,"keyboard toggles helper row");key(KEY_TAB);key(KEY_ENTER);check(f.page==FrontPage::Slots&&!loadVisualSettings(dir/"visual.cfg").visualHelpers,"keyboard Apply saves helpers off");
 click(540,720);BeginDrawing();f.draw();shot("front-settings.png");EndDrawing();
 r.unload();CloseWindow();std::cout<<"PASS actual shots/bombs stay;live helper toggle;120 exact rendered/undrawn steps;save;front mouse/keyboard/Cancel/Escape/Apply on and off\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
