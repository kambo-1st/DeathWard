#include "combat/Simulation.hpp"
#include "core/BalancePreset.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <queue>
using namespace dw;
namespace {
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
Simulation generated(uint64_t seed,float scale=1,float route=.26f,bool enabled=true,int level=0) {
    return Simulation(seed,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,level,
        ExpeditionPacing::Compact,defaultMechanics(),scale,7,9,route,true,1,true,true,true,true,true,true,1,1,
        MonstroTuning{},DukeTuning{},true,25,RoomPropsTuning{},enabled);
}
void ticks(Simulation &s,int n){for(int i=0;i<n;++i)s.step({});}
void walk(Simulation &s,Vector3 at){Input in;in.moveTarget=at;s.step(in);for(int i=0;i<4000&&s.moveDestination();++i)s.step({});Input stop;stop.standStill=true;s.step(stop);}
std::pair<int,int> entrance(Simulation &s) {
    check(s.arena.secretRoom>=0,"compatible optional secret site");
    const int p=s.arena.rooms[size_t(s.arena.secretRoom)].passages.front();
    return {p,s.arena.passages[size_t(p)].rooms[0]==s.arena.secretRoom?1:0};
}
void approach(Simulation &s,int p,int side){s.jumpDebug(s.arena.passages[size_t(p)].rooms[size_t(side)]);s.clearRoomDebug();s.player.position=s.arena.doorApproach(p,side);s.player.position.y=.85f;s.player.hp=6;}
uint64_t witness() {
    for(uint64_t seed=1;seed<=100;++seed) {
        auto s=generated(seed);if(s.arena.secretRoom<0)continue;
        const auto [p,side]=entrance(s);const auto at=s.arena.doorApproach(p,side);
        if(s.arena.blocked(at,.48f))continue;
        std::cout<<"WITNESS seed="<<seed<<" secret="<<s.arena.secretRoom+1<<" parent="<<s.arena.passages[size_t(p)].rooms[size_t(side)]+1<<'\n';return seed;
    }
    throw std::runtime_error("No review witness in first 100 seeds");
}
void topology(uint64_t seed) {
    auto s=generated(seed),old=generated(seed,1,.26f,false);check(s.arena.rooms.size()==old.arena.rooms.size()&&s.arena.passages.size()==old.arena.passages.size(),"same graph counts");
    for(size_t i=0;i<s.arena.rooms.size();++i)check(distance(s.arena.rooms[i].center,old.arena.rooms[i].center)<.001f&&distance(s.arena.rooms[i].bounds.min,old.arena.rooms[i].bounds.min)<.001f,"room geometry retained");
    const auto [p,side]=entrance(s);const int secret=s.arena.secretRoom;
    check(s.arena.rooms[size_t(secret)].passages.size()==1&&!s.arena.roomRevealed(secret)&&!s.arena.passages[size_t(p)].locked,"hidden optional leaf, not keyed lock");
    check(s.arena.rooms[size_t(secret)].heartSpawns.empty()&&(s.arena.rooms[size_t(secret)].coinSpawns.empty()||s.arena.rooms[size_t(secret)].sourceSecretTemplate==8&&s.arena.rooms[size_t(secret)].coinSpawns.size()==3)&&s.roomEnemies(secret).empty(),"secret keeps peaceful room identity; complete D27 contents or access-only omission");
    std::vector<bool> seen(s.arena.rooms.size());std::queue<int> q;q.push(0);seen[0]=true;
    while(!q.empty()){int r=q.front();q.pop();for(int link:s.arena.rooms[size_t(r)].passages){const auto &d=s.arena.passages[size_t(link)];if(d.secret)continue;int next=d.rooms[d.rooms[0]==r?1:0];if(!seen[size_t(next)]){seen[size_t(next)]=true;q.push(next);}}}
    for(size_t i=0;i<seen.size();++i)check(seen[i]||(int(i)==secret),"secret closure does not block any required route");
    for(const auto &key:s.arena.keys)check(key.room!=secret,"no mandatory key behind hidden gate");
    check(old.arena.secretRoom<0&&generated(seed,1,.26f,true,1).arena.secretRoom<0,"OFF and later floors do not allocate opening secret access");
}
void play(uint64_t seed,float scale,float routes) {
    auto s=generated(seed,scale,routes);const auto [p,side]=entrance(s);approach(s,p,side);
    const int parent=s.room,secret=s.arena.secretRoom;const auto outside=s.player.position;
    auto inside=s.arena.doorApproach(p,1-side);inside.y=.85f;
    check(!s.arena.clear(outside,inside,.48f)&&s.arena.trace(outside,inside,.1f).hit,"closed entrance blocks bodies and shots");
    const auto blockedPath=s.arena.path(outside,inside,.48f);
    check(blockedPath.empty()||distance(blockedPath.back(),inside)>.2f,"navigation cannot flank the concealed wall");
    s.keys=99;s.goldenKey=true;check(!s.useDoor(p,side)&&s.keys==99,"keys/golden key cannot reveal");s.requestDoor(p,side);check(!s.moveDestination(),"click cannot bypass");
    Input push;push.movement=unit(sub(inside,outside));push.dodge=true;s.step(push);push.dodge=false;for(int i=0;i<90;++i)s.step(push);
    check(s.room==parent&&!s.arena.passages[size_t(p)].discovered,"movement/dodge cannot bypass");
    Input stop;stop.standStill=true;s.step(stop);s.player.position=outside;s.player.dodge=s.player.dodgeCooldown=0;
    // Ordinary shots impact the same blocker but do not invoke demolition.
    Input shot;shot.fire=true;shot.aim=inside;for(int i=0;i<90;++i)s.step(shot);
    check(!s.arena.passages[size_t(p)].discovered,"ordinary shots cannot reveal");
    s.player.position=outside;s.inventoryBombTuning=InventoryBombTuning{};const int bombs=s.dynamite;
    check(s.placeDynamite()&&s.dynamite==bombs-1,"ordinary placed dynamite admission");
    auto away=add(outside,mul(unit(sub(outside,s.arena.doorPosition(p,side))),5));walk(s,away);ticks(s,110);
    check(s.arena.passages[size_t(p)].discovered&&s.arena.roomRevealed(secret)&&s.arena.clear(outside,inside,.48f),"blast reveals map and removes both physical barriers");
    check(s.player.hp==6&&s.keys==99,"step away avoids damage, no key spent");
    walk(s,inside);check(s.room==secret&&s.roomClear,"real movement enters peaceful secret");
    walk(s,outside);check(s.room==parent&&s.arena.passages[size_t(p)].discovered,"real leave retains discovery");
    walk(s,inside);check(s.room==secret,"real revisit stays open");
    s.player.hp=4;s.resizeRooms(scale,7,9,routes==.26f?.27f:.26f);
    check(s.sourceSecretRooms&&(s.arena.secretRoom<0||!s.arena.roomRevealed(s.arena.secretRoom))&&s.room!=s.arena.secretRoom&&s.player.hp==4&&!s.arena.blocked(s.player.position,.48f),"Apply resets discovery and safely returns outside while retaining injury");
    std::cout<<"PASS physical access scale="<<scale<<" routes="<<routes<<'\n';
}
void rejected(uint64_t seed) {
    for(int mode=0;mode<4;++mode) {
        auto s=generated(seed);const auto [p,side]=entrance(s);approach(s,p,side);const auto outside=s.player.position;
        Event e;e.type=EventType::Explosion;e.position=outside;e.position.y=.18f;e.radius=3.2f;e.damage=320;e.demolition=Demolition::SpentDynamite;e.ordinaryRockBlast=true;e.explosionLineCheck=true;
        if(mode==0)e.position=add(e.position,mul(unit(sub(outside,s.arena.doorPosition(p,side))),8));
        if(mode==1)e.demolition=Demolition::Soft;
        if(mode==2)e.radius=0;
        if(mode==3){auto middle=mul(add(outside,s.arena.doorPosition(p,side)),.5f);s.arena.obstacles.push_back({add(middle,{-1,-2,-1}),add(middle,{1,4,1})});s.arena.rebuildWalls();}
        s.queueRoot(e);ticks(s,1);check(!s.arena.passages[size_t(p)].discovered,"distant/unsupported/occluded blast cannot reveal");
    }
}
void combatEscape(uint64_t seed) {
    auto s=generated(seed);const auto [p,side]=entrance(s);const int parent=s.arena.passages[size_t(p)].rooms[size_t(side)],secret=s.arena.secretRoom;
    s.jumpDebug(parent);check(!s.roomClear&&s.roomThreats()>0,"ordinary uncleared approach witness");
    s.player.position=s.arena.doorApproach(p,side);const auto outside=s.player.position;
    s.inventoryBombTuning=InventoryBombTuning{};s.inventoryBombTuning->damage=1;s.godMode=true;
    check(s.placeDynamite(),"low-damage ordinary test bomb");ticks(s,100);
    check(!s.roomClear&&s.arena.passages[size_t(p)].discovered&&s.arena.passages[size_t(p)].open(),"secret opens during combat without clearing enemies");
    auto inside=s.arena.doorApproach(p,1-side);inside.y=.85f;walk(s,inside);
    check(s.room==secret&&!s.rooms[size_t(parent)].cleared&&!s.roomEnemies(parent).empty(),"physical escape preserves resident encounter");
    walk(s,outside);check(s.room==parent&&!s.roomClear&&s.arena.passages[size_t(p)].open(),"re-entry restores fight but retains secret escape");
    walk(s,inside);check(s.room==secret,"escape remains usable after re-entry");
    std::cout<<"PASS uncleared combat escape/re-entry and resident persistence\n";
}
void presets(){
    auto p=BalancePreset::load(std::filesystem::path(DEATHWARD_TEST_ROOT)/"docs/reports/isaac-first-floor-parity/d14a25-latch-key/review-preset.json",defaultMechanics()->fingerprint());
    check(p.sourceSecretRooms&&p.defaultZoomPercent==165,"schema69 migration keeps accepted zoom and enables selected access");
    const auto file=std::filesystem::temp_directory_path()/("dw-secret-preset-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".json");
    for(bool enabled:{true,false}){p.sourceSecretRooms=enabled;p.save(file);check(BalancePreset::load(file,p.mechanicsFingerprint).json()==p.json(),"schema70 roundtrip");}
    for(const char *section:{"reference","resolved","overrides"}){auto bad=p.json();auto pos=bad.find("\"source_secret_rooms\":",bad.find(std::string("\"")+section+"\""));auto end=bad.find(',',pos);bad.replace(pos,end-pos,"\"source_secret_rooms\": 1");std::ofstream(file)<<bad;bool rejected=false;try{BalancePreset::load(file,p.mechanicsFingerprint);}catch(...){rejected=true;}check(rejected,"invalid reference/setting/override rejected");}
    std::filesystem::remove(file);
}
}
int main(int argc,char **argv){try{std::cout<<std::unitbuf;const auto seed=witness();if(argc>1)return 0;topology(seed);for(float scale:{.75f,1.f,1.5f})play(seed,scale,.26f);for(float routes:{.25f,2.f})play(seed,1,routes);rejected(seed);combatEscape(seed);presets();std::cout<<"PASS secret access delivery\n";}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
