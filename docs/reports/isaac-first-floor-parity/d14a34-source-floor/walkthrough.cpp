#include "core/Game.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "render/Renderer.hpp"
#include "rlgl.h"
#include "world/PedestalGeometry.hpp"
#include <chrono>
#include <iostream>
#include <queue>
#include <set>
using namespace dw;
const auto Report=std::filesystem::path("docs/reports/isaac-first-floor-parity/d14a34-source-floor");
void require(bool ok,const std::string &why){if(!ok)throw std::runtime_error(why);}
struct Audit {
 Game &game;Renderer &renderer;int captures=0;
 Simulation &s(){return *game.run;}
 void log(const std::string &event){auto &r=s();std::cout<<event<<" floor="<<r.floor+1<<" room="<<r.room+1<<" hp="<<r.player.totalHealth()<<" coins="<<r.money()<<" keys="<<r.keys<<" bombs="<<r.dynamite<<" kills="<<r.stats.kills<<" seconds="<<r.stats.duration<<"\n";
 if(event=="COMBAT_BEGIN"||event=="COMBAT_CLEAR"||event=="SHOP_PURCHASE"||event=="TREASURE_TAKEN"||event=="BOSS_REWARD"||event=="DESCENDED") {
  game.close();game.quit=false;Game restored(game.campaign.path());
  require(restored.run&&restored.paused&&restored.campaign.data().history.empty(),"live checkpoint reopens paused without resolving");
  require(encodeExpedition(r,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub)==encodeExpedition(*restored.run,restored.balancePreset,restored.balanceDraft,restored.nextBalancePreset,restored.activeHub),"full-floor milestone changed after reopening");
  std::cout<<"LIVE_RESUME_MATCH "<<event<<"\n";
 }
 }
 void frame(){game.update(Tick,[&](const Simulation &r,const Camera3D &c,Ray ray){return renderer.pickScenery(r,c,ray);});require(game.error.empty(),game.error);}
 void capture(const std::string &name){if(name!="floor-two"&&name!="failed-attempt")return;game.updateCamera(10);BeginDrawing();renderer.draw(game);rlDrawRenderBatchActive();auto image=LoadImageFromScreen();ExportImage(image,(Report/(name+".png")).string().c_str());UnloadImage(image);EndDrawing();}
 void step(Input in={}){require(!s().godMode&&!s().debugScenario,"unexpected debug mode");s().step(in);if(s().dead){log("AUTOMATION_DIED");capture("failed-attempt");const auto revision=game.balancePreset.revision();game.perform(Action::RetryExpedition);require(game.run&&!game.run->dead&&game.run->room==0&&game.run->player.hp==6&&game.balancePreset.revision()==revision,"retry retains preset and returns to ordinary entrance");log("RETRY_VERIFIED");throw std::runtime_error("Normal-health automation died; this alone does not establish a gameplay defect");}}
 void wait(int n){for(int i=0;i<n;++i)step();}
 bool walk(Vector3 at,bool avoid=true){
  auto &r=s();if(r.arena.path(r.player.position,at,.48f).empty())return false;
  const auto &site=r.arena.rooms[size_t(r.room)];
  if(avoid&&site.sacrifice&&r.sacrificeTuning.enabled&&r.sacrificeState.offerings<2&&segmentSphere(r.player.position,at,site.center,1.25f)<=1){
   bool routed=false;for(int i=0;i<16;++i){const auto via=add(site.center,{std::cos(i*Pi/8)*3.5f,0,std::sin(i*Pi/8)*3.5f});if(segmentSphere(r.player.position,via,site.center,1.3f)>1&&segmentSphere(via,at,site.center,1.3f)>1&&r.arena.clear(r.player.position,via,.48f)&&r.arena.clear(via,at,.48f)){routed=walk(via,false);break;}}if(!routed)return false;
  }
  Input go;go.moveTarget=at;step(go);for(int t=0;t<3600&&r.moveDestination()&&!r.floorExitRequested;++t){if(!r.roomClear)return false;step();}
  Input stop;stop.standStill=true;step(stop);return planarDistance(r.player.position,at)<1.8f||(r.floorExitRequested&&planarDistance(at,r.arena.exit)<.01f);
 }
 Input combat(){
  auto &r=s();const auto at=r.player.position;const Enemy *target=nullptr;float nearest=1e9;
  for(const auto &e:r.enemies)if(e.alive&&!e.friendly&&!(e.environment&&e.environment->spent)){const float d=planarDistance(at,e.position);if(d<nearest){nearest=d;target=&e;}}
  if(const auto *boss=r.boss();boss&&boss->alive&&nearest>3.5f)target=boss;
  Input in;if(!target)return in;
  const float speed=Player::AcceptedWalkingPace*r.effectivePlayerStats().speed;
  const auto targetAt=add(target->position,mul(target->velocity,.12f));
  const float a=std::round(std::atan2(targetAt.z-at.z,targetAt.x-at.x)/(Pi/4))*(Pi/4);
  in.aimDirection=Vector3{std::cos(a),0,std::sin(a)};in.aim=targetAt;in.fire=true;
  float best=1e20;Vector3 heading{};float bestRisk=0;
  for(int i=0;i<9;++i){const Vector3 dir=i==8?Vector3{}:Vector3{std::cos(i*Pi/4),0,std::sin(i*Pi/4)};const auto p=add(at,mul(dir,speed*.38f));
   if(r.arena.roomAt(p)!=r.room||!r.arena.clear(at,p,.50f))continue;
   float danger=0;
   for(const auto &e:r.enemies)if(e.alive&&!e.friendly){const auto ep=add(e.position,mul(e.velocity,.22f));const float d=planarDistance(p,ep)-e.radius-.48f;danger+=std::pow(std::max(0.f,2.6f-d),2)*8;}
   for(const auto &b:r.projectiles)if(b.alive&&b.hostile){for(float t:{.12f,.24f,.38f}){const float d=planarDistance(add(at,mul(dir,speed*t)),add(b.position,mul(b.velocity,t)))-b.radius-.48f;danger+=std::pow(std::max(0.f,.85f-d),2)*18;}}
   const auto delta=sub(targetAt,p);const float d=planarDistance(p,targetAt);const float angle=std::round(std::atan2(delta.z,delta.x)/(Pi/4))*(Pi/4);const float lateral=std::abs(delta.x*std::sin(angle)-delta.z*std::cos(angle));
   float score=danger+std::pow(d-6.0f,2)*.4f+lateral*lateral*2;
   if(!r.arena.sight(p,targetAt))score+=10;
   if(i==8)score+=.08f;
   if(score<best){best=score;heading=dir;bestRisk=danger;}
  }
  in.movement=heading;in.dodge=r.player.dodgeCooldown<=0&&(nearest<2.8f||bestRisk>10)&&length(heading)>.1f;return in;
 }
 void fight(){if(s().roomClear)return;log("COMBAT_BEGIN");for(int t=0;t<18000&&!s().roomClear;++t){step(combat());if(t%1800==1799){log("COMBAT_PROGRESS");if(const auto *b=s().boss())std::cout<<"BOSS_HP "<<b->hp<<"\n";}}require(s().roomClear,"Automation timed out in combat; manual pressure review required");log("COMBAT_CLEAR");frame();}
 void loot(){auto &r=s();wait(60);
  // Exercise existing, visible ore scenery through ordinary inventory bombs.
  // This is explicitly DeathWard economy, not evidence of Isaac drop parity.
  for(auto &prop:r.arena.breakables)if(prop.room==r.room&&prop.kind==BreakableKind::OreSeam&&!prop.destroyed&&r.dynamite>0&&r.money()<5){
   auto center=mul(add(prop.bounds.min,prop.bounds.max),.5f);center.y=r.player.position.y;
   const float radius=std::max(prop.bounds.max.x-prop.bounds.min.x,prop.bounds.max.z-prop.bounds.min.z)*.5f+1;
   for(int side=0;side<8;++side){const Vector3 dir{std::cos(side*Pi/4),0,std::sin(side*Pi/4)};auto approach=add(center,mul(dir,radius)),escape=add(approach,mul(dir,5));
    if(r.arena.blocked(approach,.5f)||r.arena.blocked(escape,.5f)||!r.arena.clear(approach,escape,.5f)||!walk(approach))continue;
    Input bomb;bomb.placeDynamite=true;step(bomb);require(walk(escape),"escape placed dynamite");wait(100);log(prop.destroyed?"ORE_DEMOLISHED_CUSTOM_ECONOMY":"ORE_DEMOLITION_UNRESOLVED");break;
   }
  }
 for(int pass=0;pass<3;++pass){std::vector<Vector3> points;
  for(const auto &p:r.arena.keys)if(p.room==r.room&&!p.collected)points.push_back(p.position);
  for(const auto &p:r.keyPickups)if(p.room==r.room&&!p.shopStock)points.push_back(p.position);
  for(const auto &p:r.bombPickups)if(p.room==r.room&&!p.shopStock)points.push_back(p.position);
  for(const auto &p:r.moneyPickups)if(p.room==r.room||(p.room<0&&r.arena.roomAt(p.position)==r.room))points.push_back(p.position);
  for(const auto &p:r.heartPickups)if(p.room==r.room&&!p.shopStock&&r.player.totalHealth()<6)points.push_back(p.position);
  for(const auto &p:r.chests)if(p.room==r.room&&!p.opened&&!p.golden)points.push_back(p.position);
  for(auto at:points){if(walk(at))wait(45);} }
  if(r.hasSourceTreasure(r.room)&&!r.rooms[size_t(r.room)].rewardTaken){const auto count=r.items.size();require(walk(r.rewardPosition(r.room)),"treasure pedestal unreachable");wait(30);require(r.items.size()>count,"treasure contact did not grant item");log(r.room==r.finalRoom()?"BOSS_REWARD":"TREASURE_TAKEN");capture(r.room==r.finalRoom()?"boss-reward":"treasure");}
 }
 std::vector<std::pair<int,int>> route(int target){auto &r=s();std::queue<int> q;q.push(r.room);std::vector<int> parent(r.arena.roomCount(),-1),via(parent);parent[size_t(r.room)]=r.room;
  while(!q.empty()){int at=q.front();q.pop();for(int link:r.arena.rooms[size_t(at)].passages){const auto &p=r.arena.passages[size_t(link)];int next=p.rooms[p.rooms[0]==at?1:0];if(p.secret||p.concealed()||(next==r.finalRoom()&&target!=next)||(p.locked&&!r.goldenKey&&r.keys<r.keyedDoorCost)||parent[size_t(next)]>=0)continue;parent[size_t(next)]=at;via[size_t(next)]=link;q.push(next);}}
  if(parent[size_t(target)]<0)return {};
  std::vector<std::pair<int,int>> result;for(int at=target;at!=r.room;at=parent[size_t(at)]){const auto &p=r.arena.passages[size_t(via[size_t(at)])];result.push_back({via[size_t(at)],p.rooms[0]==parent[size_t(at)]?0:1});}std::reverse(result.begin(),result.end());return result;
 }
 void travel(int target){auto plan=route(target);require(target==s().room||!plan.empty(),"no accessible route to room "+std::to_string(target+1));for(auto [link,side]:plan){auto &r=s();const int next=r.arena.passages[size_t(link)].rooms[1-side],old=r.room;require(walk(r.arena.doorApproach(link,side)),"unreachable passage approach");Input door;door.doorTarget=std::pair{link,side};step(door);for(int t=0;t<3600&&r.room==old;++t)step();require(r.room==next,"physical corridor crossing failed");log("ENTER");fight();loot();} }
 void shop(){auto &r=s();require(r.room==r.arena.shopRoom,"shop room");log("SHOP_VISIT");capture("shop");const auto before=r.moneySpent;
  std::vector<Vector3> stock;for(const auto &p:r.keyPickups)if(p.shopStock)stock.push_back(p.position);for(const auto &p:r.bombPickups)if(p.shopStock)stock.push_back(p.position);for(const auto &p:r.heartPickups)if(p.shopStock)stock.push_back(p.position);stock.push_back(r.shopUpgradePosition());if(r.shopCardSlot>=0)stock.push_back(r.shopCardPosition());
  for(auto at:stock){walk(at);wait(30);if(r.moneySpent>before)break;}
  log(r.moneySpent>before?"SHOP_PURCHASE":"SHOP_NO_AFFORDABLE_PURCHASE");frame();
 }
};
int main(int argc,char **argv){try{
 std::cout<<std::unitbuf;SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Complete-floor audit");SetTargetFPS(0);
 if(argc>1&&std::string(argv[1])=="--scan") {
  auto preset=BalancePreset::load("docs/reports/isaac-first-floor-parity/complete-floor-walkthrough/user-preset.json",defaultMechanics()->fingerprint());
  for(int seed=1;seed<=64;++seed){Game candidate(std::filesystem::path("/tmp/deathward-source-floor-walkthrough")/("scan-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))/"campaign.save");candidate.themeChoice=ThemeChoice::Canyon;candidate.seedText=std::to_string(seed);candidate.nextBalancePreset=preset;candidate.launch(true);require(bool(candidate.run),candidate.error);auto &r=*candidate.run;int freeCoins=0;
   for(const auto &site:r.arena.rooms)if(!site.secret)for(const auto &coin:site.coinSpawns)if(!r.arena.blocked(coin.preferred,.48f)&&!r.arena.path(site.entry,coin.preferred,.48f).empty())freeCoins+=sourceOrdinaryCoinValue(coin.subtype);
   std::cout<<"SCAN seed="<<seed<<" accessible_layout_coins="<<freeCoins<<" shop="<<r.arena.shopRoom+1<<" key_slot="<<r.shopKeySlot<<" bomb_slot="<<r.shopBombSlot<<" card_slot="<<r.shopCardSlot<<"\n";candidate.close();
   if(freeCoins>=5){std::cout<<"CANDIDATE "<<seed<<"\n";break;}
  }CloseWindow();return 0;
 }
 const auto seed=argc>1?argv[1]:"2";const auto save=std::filesystem::path("/tmp/deathward-source-floor-walkthrough")/(std::string("run-")+seed+"-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))/"campaign.save";
 Game game(save);game.themeChoice=ThemeChoice::Canyon;game.seedText=seed;game.nextBalancePreset=BalancePreset::load("docs/reports/isaac-first-floor-parity/complete-floor-walkthrough/user-preset.json",defaultMechanics()->fingerprint());game.launch(true);require(game.run&&game.error.empty(),game.error);Renderer renderer;Audit a{game,renderer};a.frame();auto &s=*game.run;
 std::cout<<"SAVE "<<save<<"\n";a.log("START");require(s.room==0&&s.player.hp==6&&!s.debugScenario&&!s.godMode,"ordinary entrance start");
 int layoutCoins=0;for(const auto &site:s.arena.rooms)if(!site.secret)for(const auto &coin:site.coinSpawns)layoutCoins+=sourceOrdinaryCoinValue(coin.subtype);std::cout<<"LAYOUT_COINS "<<layoutCoins<<"\n";
 for(int i=0;i<s.arena.roomCount();++i){const auto &r=s.arena.rooms[size_t(i)];std::cout<<"ROOM "<<i+1<<" kind="<<int(r.kind)<<" secret="<<r.secret<<" sacrifice="<<r.sacrifice<<" source="<<r.sourceCombatTemplate<<"/"<<r.sourceObstacleTemplate<<" center="<<r.center.x<<","<<r.center.z<<" enemies=";for(const auto &e:s.roomEnemies(i))std::cout<<monsterIdText(e.monster)<<":"<<e.hp<<",";std::cout<<"\n";}
 for(size_t i=0;i<s.arena.passages.size();++i){const auto &p=s.arena.passages[i];std::cout<<"PASSAGE "<<i<<" "<<p.rooms[0]+1<<"->"<<p.rooms[1]+1<<" locked="<<p.locked<<" secret="<<p.secret<<"\n";}
 a.capture("entrance");if(argc>2&&std::string(argv[2])=="--inventory"){game.close();renderer.unload();CloseWindow();return 0;}
 std::set<int> visited{0};a.fight();a.loot();bool purchased=false;
 for(int rounds=0;rounds<30;++rounds){int next=-1;size_t best=1000;for(int i=1;i<s.arena.roomCount()-1;++i){if(visited.contains(i)||s.arena.rooms[size_t(i)].secret)continue;auto path=a.route(i);if(!path.empty()&&path.size()<best){best=path.size();next=i;}}if(next<0)break;a.travel(next);visited.insert(next);if(next==s.arena.shopRoom){a.shop();purchased=s.moneySpent>0;}}
 if(!purchased&&!a.route(s.arena.shopRoom).empty()){a.travel(s.arena.shopRoom);a.shop();purchased=s.moneySpent>0;}
 a.log("PRE_BOSS");a.capture("before-boss");a.travel(s.finalRoom());require(s.bossKilled,"boss defeated by ordinary attacks");a.capture("boss-clear");
 require(s.rooms[size_t(s.room)].rewardTaken,"boss reward collected on physical contact");a.log("BOSS_REWARD");a.capture("boss-reward");
 const auto health=s.player.totalHealth();const auto coins=s.money();const auto keys=s.keys;const auto owned=s.items;
 require(a.walk(s.arena.exit),"floor exit reachable");Input interact;interact.interact=true;a.step(interact);a.frame();require(game.run&&game.run->floor==1,"ordinary Game descent into floor2");require(game.run->items==owned&&game.run->money()==coins&&game.run->keys==keys&&game.run->player.totalHealth()==health,"inventory/health continuity after descent");a.log("DESCENDED");a.capture("floor-two");
 std::cout<<"RESULT continuous_floor=pass shop_purchase="<<purchased<<" review_flags=none debug_mutations=none human_acceptance=pending\n";
 // Audit real checkpoint recovery from a separate copy without disturbing the running expedition.
 const auto copy=save.parent_path()/"reopen.save";std::filesystem::copy_file(save,copy);Game reopened(copy);std::cout<<"REOPEN live_run="<<bool(reopened.run)<<" interrupted="<<reopened.lastSummary.interrupted<<" floor_summary="<<reopened.lastSummary.floor+1<<"\n";reopened.close();
 game.close();renderer.unload();CloseWindow();return 0;
}catch(const std::exception &e){std::cerr<<"AUDIT_STOP "<<e.what()<<'\n';return 1;}}
