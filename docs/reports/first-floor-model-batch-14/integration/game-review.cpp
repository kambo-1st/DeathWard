#include "core/Game.hpp"
#include "render/Renderer.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/ShopCartGeometry.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <set>
using namespace dw;
const std::filesystem::path Report="docs/reports/first-floor-model-batch-14/integration";
void check(bool ok,const std::string &why){if(!ok)throw std::runtime_error(why);}
std::string state(Game &g){return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);}
void capture(const std::string &name){rlDrawRenderBatchActive();auto im=LoadImageFromScreen();bool ok=ExportImage(im,(Report/name).string().c_str());UnloadImage(im);check(ok,"capture "+name);}
void frame(Game &g,Renderer &renderer,const std::string &name){
 g.updateCamera(10);auto before=state(g);bool paused=g.paused;g.paused=false;
 BeginDrawing();renderer.draw(g);if(!name.empty())capture(name);EndDrawing();g.paused=paused;
 check(before==state(g),"draw preserves all gameplay/preset fields");
}
void closeup(Game &g,Renderer &r,Vector3 at,float span,const std::string &name){
 auto before=state(g);Camera3D camera{add(at,{6,6,6}),at,{0,1,0},span,CAMERA_ORTHOGRAPHIC};
 BeginDrawing();r.drawWorld(*g.run,camera,false,0,0,0,g.visualSettings.visualHelpers);capture(name);EndDrawing();
 check(before==state(g),"detail render leaves state unchanged");
}
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1440,900,"Batch14 main-game support details review");SetTargetFPS(0);
 const auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/d14a37-yellow-plate/baseline-export.json",defaultMechanics()->fingerprint());
 const auto fresh=[&](Game &g){g.seedText="6";g.reviewSupportDetails=true;g.nextBalancePreset=preset;
  g.visualSettings=loadVisualSettings(std::filesystem::path(std::getenv("HOME"))/".local/share/deathward/visual.cfg");g.launch(true);g.paused=true;
  check(g.run&&g.error.empty(),g.error);auto &s=*g.run;
  check(s.room==s.arena.shopRoom&&s.arena.rooms[size_t(s.room)].sourceShopTemplate==0&&s.coinBeggars.size()==1&&!s.arena.rooms[size_t(s.room)].keeper.destroyed,"supported shop plus live miner fixture");
  check(s.player.hp==6&&s.money()==20&&s.dynamite==3&&!s.godMode&&!s.debugScenario,"normal-health test fixture with20 coins");
  check(g.balancePreset.json()==preset.json()&&g.visualSettings.vegetation==250&&!g.visualSettings.visualHelpers,"full165 preset,250 vegetation,helpers off");
 };
 if(argc==3&&std::string(argv[1])=="--prepare"){
  check(!std::filesystem::exists(argv[2]),"fresh handoff save required");Game g(argv[2]);fresh(g);g.close();
  Game loaded(argv[2]);check(loaded.run&&loaded.paused&&state(loaded)==state(g),"exact paused fixture resume");
  CloseWindow();std::cout<<"PASS paused main-game shop/miner handoff;normal health;20 labelled test coins;full preset\n";return 0;
 }
 if(argc==3&&std::string(argv[1])=="--resume"){
  Game g(argv[2]);check(g.run&&g.paused,"saved run available");std::ifstream file(std::string(argv[2])+".expected");
  const std::string expected((std::istreambuf_iterator<char>(file)),{});check(state(g)==expected,"exact fresh-process saved state");
  Renderer r;frame(g,r,"fresh-process-resume.png");r.unload();CloseWindow();std::cout<<"PASS fresh-process rendered resume\n";return 0;
 }
 const auto dir=std::filesystem::path("/tmp/deathward-support-details-review")/("save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 Game g(dir/"campaign.save");fresh(g);Renderer renderer;frame(g,renderer,"entry.png");check(renderer.missionShadowsReady(),"main-game shadows ready");
 const auto original=*g.run;auto undrawn=original;
 for(int i=0;i<120;++i){Input in;in.movement={i<60?1.f:-1.f,0,0};g.run->step(in);undrawn.step(in);if(i%30==0)frame(g,renderer,"");}
 check(state(g)==encodeExpedition(undrawn,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub),"120 rendered/undrawn movement steps match exactly");
 *g.run=original;auto &s=*g.run;auto &miner=s.coinBeggars.front();
 closeup(g,renderer,add(miner.position,{0,.15f,0}),3.5f,"miner-idle.png");
 const int shop=s.room;const auto shopCenter=s.arena.rooms[size_t(shop)].center;
 // Normal touch/payment processing, with unchanged source RNG and outcomes.
 s.player.position=add(miner.position,{1.01f,0,0});
 std::set<CoinBeggar::Phase> phases;bool savedPaying=false;
 for(int tick=0;tick<3600&&miner.phase!=CoinBeggar::Phase::Gone&&s.money()>0;++tick){
  s.step({});
  if(phases.insert(miner.phase).second){frame(g,renderer,"phase-"+std::to_string(int(miner.phase))+".png");
   if(miner.phase==CoinBeggar::Phase::PayPrize||miner.phase==CoinBeggar::Phase::Nothing)
    closeup(g,renderer,add(miner.position,{0,.15f,0}),3.5f,"miner-payment.png");
  }
  if(!savedPaying&&miner.phase!=CoinBeggar::Phase::Idle){
   g.close();Game loaded(dir/"campaign.save");check(loaded.run&&state(loaded)==state(g),"exact paying miner save/resume");savedPaying=true;
  }
 }
 check(savedPaying&&s.moneySpent>0&&phases.contains(CoinBeggar::Phase::Prize)&&miner.phase==CoinBeggar::Phase::Gone,"real donation, payout and natural departure");
 check(!miner.blastDestroyed&&!s.arena.blocked(miner.position,.48f),"ordinary departure has no destruction hat or collision");
 // Evaluate the same saved poses in the real world renderer, including late fade.
 for(int f:{0,7,13,21}){auto pose=original;pose.coinBeggars[0].phase=CoinBeggar::Phase::Leaving;pose.coinBeggars[0].frame=f;*g.run=pose;frame(g,renderer,"leaving-"+std::to_string(f)+".png");}
 // Use real inventory dynamite and normal player health for each destruction path.
 for(int kind=0;kind<2;++kind){
  *g.run=original;auto &run=*g.run;const auto target=kind==0?run.coinBeggars[0].position:shopCenter;
  std::optional<Vector3> placement;
  for(float radius:kind==0?std::vector<float>{1.1f,1.5f,2.f}:std::vector<float>{shopCartGeometry::HalfDepth+.65f,2.5f,3.f})
   for(auto direction:std::array<Vector3,4>{{{0,0,1},{1,0,0},{0,0,-1},{-1,0,0}}}){
    auto p=add(target,mul(direction,radius));p.y=.85f;
    if(!placement&&run.arena.roomAt(p)==shop&&!run.arena.blocked(p,.48f)&&!run.arena.path(run.player.position,p,.48f).empty())placement=p;
   }
  check(bool(placement),"reachable bomb position outside the existing solid body");
  const auto place=*placement;run.player.position=place;
  check(run.placeDynamite(),"real inventory dynamite placement");
  // Select a reachable inspection position outside the existing blast radius.
  Vector3 retreat=run.player.position;float farthest=0;
  for(auto [x,z]:run.arena.floorCells){Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
   if(run.arena.roomAt(p)!=shop||run.arena.blocked(p,.6f)||run.arena.path(run.player.position,p,.48f).empty())continue;
   float d=planarDistance(p,place);if(d>farthest){farthest=d;retreat=p;}}
  // Positioning the inspection actor outside the blast isolates the unchanged damage rules.
  run.player.position=retreat;
  for(int i=0;i<180;++i)run.step({});
  check(kind==0?run.coinBeggars[0].blastDestroyed:run.arena.rooms[size_t(shop)].keeper.destroyed,"actual destruction state");
  check(run.dynamite==2,"one existing inventory charge consumed");
  frame(g,renderer,kind==0?"hat-in-room.png":"debris-in-room.png");
  closeup(g,renderer,{target.x,.15f,target.z},kind==0?2.2f:5.5f,kind==0?"hat-close.png":"debris-close.png");
  run.enterRoom(0);run.enterRoom(shop);check(kind==0?run.coinBeggars[0].blastDestroyed:run.arena.rooms[size_t(shop)].keeper.destroyed,"revisit retains destruction");
 }
 g.paused=true;g.close();
 // Retry/Apply below save to campaign.save; retain the actual checkpoint before those operations.
 const auto resumeSave=dir/"destroyed-shop.save";
 std::filesystem::copy_file(dir/"campaign.save",resumeSave);
 std::ofstream(resumeSave.string()+".expected")<<state(g);
 std::ofstream(Report/"review-save-path.txt")<<resumeSave.string()<<'\n';
 Game loaded(dir/"campaign.save");check(loaded.run&&state(loaded)==state(g),"destroyed shop exact save/resume");
 g.run->dead=true;g.run->player.hp=0;g.retryExpedition();check(g.run->coinBeggars.size()==1&&g.run->player.hp==6&&g.run->money()==20&&!g.run->arena.rooms[size_t(g.run->room)].keeper.destroyed,"retry restores both review actors");
 frame(g,renderer,"retry.png");
 for(float size:{.75f,1.5f}){g.setRoomSize(size);check(g.hasPendingMapChanges(),"resize staged");g.applyMapChanges();check(g.error.empty()&&!g.hasPendingMapChanges()&&g.run->coinBeggars.empty(),"Apply ends test additions and preserves resize");frame(g,renderer,size<1?"small.png":"large.png");}
 renderer.unload();CloseWindow();std::cout<<"PASS actual Game/Renderer: state equality, contact/payment/payout/departure, dynamite/destruction/revisit, same-build saves, retry and Apply\n";return 0;
 }catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
