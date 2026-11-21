#include "combat/Simulation.hpp"
#include "core/BalancePreset.hpp"
#include "world/MinePortalGeometry.hpp"
#include <iostream>
#include <queue>
using namespace dw;
namespace {
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
Simulation generated(uint64_t seed=4,float scale=1,bool ordinary=true,bool super=false){return Simulation(seed,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,0,ExpeditionPacing::Compact,defaultMechanics(),scale,7,9,.26f,true,1,true,true,true,true,true,true,1,1,MonstroTuning{},DukeTuning{},false,255,RoomPropsTuning{},ordinary,super);}
void ticks(Simulation &s,int n){for(int i=0;i<n;++i)s.step({});}
void walk(Simulation &s,Vector3 p){Input in;in.moveTarget=p;s.step(in);for(int i=0;i<4000&&s.moveDestination();++i)s.step({});Input stop;stop.standStill=true;s.step(stop);}
void travel(Simulation &s,int link,int side){const int destination=s.arena.passages[size_t(link)].rooms[size_t(1-side)];Input in;in.doorTarget=std::pair{link,side};s.step(in);for(int i=0;i<2400&&s.room!=destination;++i)s.step({});check(s.room==destination,"mine command enters destination");}
void walkIntoMine(Simulation &s,int link,int side) {
 const int from=s.room,next=s.arena.passages[size_t(link)].rooms[size_t(1-side)];
 walk(s,s.arena.doorApproach(link,side));check(s.room==from,"approach does not teleport from a distance");
 Input move;move.movement=mul(s.arena.passages[size_t(link)].mineFacing[size_t(side)],-1);
 for(int i=0;i<240&&s.room==from;++i)s.step(move);
 check(s.room==next,"walking into opening travels without E or a door command");
}
void automaticReturn(Simulation &s,int link,int side) {
 const int from=s.room;walkIntoMine(s,link,side);const int inside=s.room;
 Input held;held.movement=mul(s.arena.passages[size_t(link)].mineFacing[size_t(1-side)],-1);
 for(int i=0;i<180;++i)s.step(held);
 check(s.room==inside,"held movement toward arrival mine cannot bounce back");
 ticks(s,120);check(s.room==inside,"release and idle at entrance do not teleport");
 // Walk out of the opening and back in: neither trip supplies Interact/doorTarget.
 walkIntoMine(s,link,1-side);check(s.room==from,"walk-in return restores host");
 ticks(s,90);check(s.room==from,"automatic return landing stays put");
}
void play(uint64_t seed,float scale,bool super) {
 auto s=generated(seed,scale,true,super);const int secret=super?s.arena.superSecretRoom:s.arena.secretRoom;check(secret>=0,"hidden room exists");const auto &site=s.arena.rooms[size_t(secret)];const int link=site.passages.front();auto &door=s.arena.passages[size_t(link)];const int side=door.rooms[0]==secret?1:0,parent=door.rooms[size_t(side)];check(door.portalReady,"both mine endpoints fit");check(s.arena.rooms[size_t(parent)].kind!=RoomKind::Boss&&!s.arena.rooms[size_t(parent)].secret,"host is seeded nonboss surface room");
 check(!s.arena.roomShownOnMap(secret)&&s.arena.roomShownOnMap(secret,true),"hidden map location requires explicit artifact capability");const auto map=s.arena.surfaceMapBounds();check(site.bounds.min.x>map.max.x+150,"hidden geometry is outside surface render range");
 s.jumpDebug(parent);s.rooms[size_t(parent)].cleared=true;s.clearRoomDebug();s.player.position=s.arena.doorApproach(link,side);s.player.position.y=.85f;const auto outside=s.player.position;
 check(s.demolitionHint().find("MINE")==std::string::npos&&s.demolitionHint().find("WALL")==std::string::npos,"no concealed entrance prompt");check(!s.useDoor(link,side),"undiscovered mine rejects interaction");s.requestDoor(link,side);check(!s.moveDestination(),"undiscovered mine cannot be targeted");check(s.arena.path(outside,s.arena.doorApproach(link,1-side),.48f).empty(),"no walkable surface connection");
 for(int end=0;end<2;++end) {
  const auto at=s.arena.doorPosition(link,end),facing=door.mineFacing[size_t(end)];const Vector3 right{facing.z,0,-facing.x};
  check(!s.arena.blocked(s.arena.doorApproach(link,end),.6f),"cliff mine retains clear approach");
  for(float offset:{-1.25f,-.65f,0.f,.65f,1.25f}) {
   const auto back=add(add(at,mul(right,offset)),mul(facing,-.45f));
   check(s.arena.canyon->height(back.x,back.z)>CanyonTerrain::WalkableHeight,"entire smaller frame seats against cliff within 45cm");
  }
 }
 const auto body=minePortalGeometry::frame(s.arena.doorPosition(link,side),door.mineFacing[size_t(side)])[0];auto pillar=mul(add(body.min,body.max),.5f);pillar.y=.85f;
 const auto hasFrame=[&]{return std::any_of(s.arena.walls.begin(),s.arena.walls.end(),[&](const Box &b){return distance(b.min,body.min)<.001f&&distance(b.max,body.max)<.001f;});};
 check(!hasFrame(),"concealed entrance has no invisible timber collider (natural cliff retained)");
 Input toward;toward.movement=mul(door.mineFacing[size_t(side)],-1);for(int i=0;i<100;++i)s.step(toward);
 check(s.room==parent&&!door.discovered,"walking at concealed spot does not reveal or enter");s.player.position=outside;ticks(s,1);
 Event wrong;wrong.type=EventType::Explosion;wrong.position=s.arena.rooms[size_t(parent)].center;wrong.radius=1;wrong.damage=100;wrong.demolition=Demolition::SpentDynamite;wrong.ordinaryRockBlast=true;s.queueRoot(wrong);ticks(s,1);check(!door.discovered,"bomb elsewhere does not reveal mine");
 const int count=s.dynamite;check(s.placeDynamite()&&s.dynamite==count-1,"normal bomb placed near precise spot");walk(s,add(outside,mul(door.mineFacing[size_t(side)],5)));ticks(s,110);check(door.discovered&&s.player.hp==6,"correct spot reveals mine with safe retreat");check(hasFrame()&&s.arena.blocked(pillar,.1f),"revealed wood frame has physical collision");check(!s.arena.roomShownOnMap(secret),"discovery does not grant map artifact");
 automaticReturn(s,link,side);
 travel(s,link,side);check(s.roomClear&&s.arena.rooms[size_t(s.room)].secret,"portal reaches peaceful hidden room");const auto position=s.player.position;ticks(s,90);check(s.room==secret&&distance(position,s.player.position)<.01f,"arrival does not bounce back");travel(s,link,1-side);check(s.room==parent&&door.discovered,"return retains discovered entrance");travel(s,link,side);check(s.room==secret,"repeat entry remains usable");s.player.hp=4;s.resizeRooms(scale,7,9,.27f);check(s.player.hp==4&&!s.arena.rooms[size_t(s.room)].secret&&!s.arena.blocked(s.player.position,.48f),"Apply safely returns outside and preserves injury");
 std::cout<<"PASS mine reveal/automatic walk/held-input guard/travel/return/map/Apply seed="<<seed<<" scale="<<scale<<" super="<<super<<'\n';
}
void combatEscape() {
 auto s=generated(159,1,true,true);const int secret=s.arena.superSecretRoom,link=s.arena.rooms[size_t(secret)].passages.front();auto &portal=s.arena.passages[size_t(link)];const int side=portal.rooms[0]==secret?1:0,parent=portal.rooms[size_t(side)];
 s.jumpDebug(parent);check(!s.roomClear&&s.roomThreats()>0,"live combat host witness");s.player.position=s.arena.doorApproach(link,side);s.godMode=true;s.inventoryBombTuning=InventoryBombTuning{};s.inventoryBombTuning->damage=1;check(s.placeDynamite(),"combat discovery bomb");ticks(s,100);check(portal.discovered&&!s.roomClear,"mine opens without clearing host");walkIntoMine(s,link,side);check(!s.rooms[size_t(parent)].cleared&&!s.roomEnemies(parent).empty(),"escape preserves resident encounter");travel(s,link,1-side);check(!s.roomClear&&s.roomThreats()>0&&portal.discovered,"return restores unfinished combat");travel(s,link,side);check(s.room==secret,"mine remains usable during combat");
 std::cout<<"PASS mine combat escape / resident persistence / return\n";
}
void topology(){auto s=generated(159,1,true,true);auto old=generated(159,1,false,false);check(s.arena.roomCount()==old.arena.roomCount(),"surface count retained");for(size_t i=0;i<s.arena.rooms.size();++i)if(!s.arena.rooms[i].secret)check(distance(s.arena.rooms[i].center,old.arena.rooms[i].center)<.001f,"normal rooms retain coordinates");std::vector<bool> seen(s.rooms.size());std::queue<int> q;q.push(0);seen[0]=true;while(!q.empty()){auto r=q.front();q.pop();for(int p:s.arena.rooms[size_t(r)].passages){auto &d=s.arena.passages[size_t(p)];if(d.secret)continue;int n=d.rooms[d.rooms[0]==r?1:0];if(!seen[size_t(n)]){seen[size_t(n)]=true;q.push(n);}}}for(size_t i=0;i<seen.size();++i)check(seen[i]||s.arena.rooms[i].secret,"required surface routes remain open");for(const auto &key:s.arena.keys)check(!s.arena.rooms[size_t(key.room)].secret,"mandatory keys never hidden");auto duplicate=generated(159,1,true,true);for(size_t i=0;i<s.arena.passages.size();++i)if(s.arena.passages[i].secret){check(s.arena.passages[i].rooms==duplicate.arena.passages[i].rooms&&distance(s.arena.passages[i].from,duplicate.arena.passages[i].from)<.001f,"host and spot repeat with same seed");}}
}
int main(){try{std::cout<<std::unitbuf;topology();combatEscape();for(float scale:{.75f,1.f,1.5f})play(4,scale,false);play(159,1,true);std::cout<<"PASS concealed mine access\n";}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
