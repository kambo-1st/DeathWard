#include "combat/Simulation.hpp"
#include <iostream>
#include <stdexcept>
using namespace dw;
namespace {
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
constexpr std::array Retired{BossKind::Sheriff,BossKind::Ridgeback,BossKind::PowderForeman,BossKind::StormMarshal};
void schedules() {
    const auto content=defaultMechanics();std::set<int> lengths;std::set<MonsterId> selected;int floors=0;
    for(uint64_t seed=0;seed<512;++seed) {
        ExpeditionPlan plan(seed);lengths.insert(plan.floorCount);
        for(int f=0;f<plan.floorCount;++f) {
            const auto base=plan.profileOnFloor(f),p=content->configureFloor(base,plan.floorSeed(f));
            check(plan.bossOnFloor(f)==BossKind::Isaac&&base.bossMonster==monsterId(20),"unconfigured active floor uses supported Monstro fallback");
            check(p.boss==BossKind::Isaac&&content->monsterBoss(p.bossMonster),"configured floor only selects a supported monster controller");
            check(content->configureFloor(base,plan.floorSeed(f)).bossMonster==p.bossMonster,"selection remains seeded");
            selected.insert(p.bossMonster);++floors;
        }
        check(ExpeditionPlan(seed,true).bossOnFloor(0)==BossKind::None,"tutorial remains boss-free");
        check(ExpeditionPlan(seed,false,WitnessAccount::None,ExpeditionPacing::Classic).bossOnFloor(0)==BossKind::None,"Classic retains disabled floor-profile policy");
    }
    check(lengths.size()==5&&selected.size()>1,"all expedition lengths and existing source pool choices covered");
    for(auto kind:Retired)check(retiredCustomBoss(kind)&&!canyonBoss(kind),"reserved custom identities are inactive");
    std::cout<<"PASS "<<floors<<" configured floors across 512 seeds; "<<selected.size()<<" supported boss identities\n";
}
void generatedEncounters() {
    int floors=0;
    for(uint64_t seed:{0,1,42})for(int floor=0;floor<ExpeditionPlan(seed).floorCount;++floor) {
        Simulation run(seed,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,floor);
        const auto chosen=run.arena.profile.bossMonster;run.startBoss();
        check(run.boss()&&run.boss()->bossKind==BossKind::Isaac&&run.boss()->monster==chosen,"normal generation spawns configured supported encounter");
        check(!run.roomClear&&!run.canUseFloorExit(),"live encounter seals exit");
        for(const auto &e:run.enemies) {
            check(!retiredCustomBoss(e.bossKind),"no custom body in generated encounter");
            if(e.monster!=monsterId(20))check(!e.monstro,"supported boss does not inherit the fallback controller");
        }
        run.godMode=true;for(int i=0;i<12;++i)run.step({});
        run.killAll();run.step({});
        check(run.roomClear&&run.bossKilled&&run.canUseFloorExit()&&run.rooms.back().bossPaid,"boss clearance unlocks existing reward and exit");
        const auto money=run.moneyPickups.size(),ammo=size_t(run.dynamite);
        run.killAll();run.step({});
        check(run.moneyPickups.size()==money&&size_t(run.dynamite)==ammo,"repeated clearance does not duplicate payout");
        if(floor+1<run.expedition.floorCount) {
            run.player.position=run.arena.exit;run.interact();
            check(run.floorExitRequested&&run.advanceFloor()&&run.floor==floor+1,"replacement encounter supports ordinary descent");
            check(!retiredCustomBoss(run.arena.profile.boss),"next floor cannot restore custom boss");
        }
        ++floors;
    }
    std::cout<<"PASS "<<floors<<" actual generated fights, clearances and available descents\n";
}
void retiredRequests() {
    Simulation run(42,1,{},MissionTheme::Canyon);
    const auto room=run.room;const auto count=run.enemies.size();const auto selected=run.arena.profile.bossMonster;
    for(auto kind:Retired) {
        bool rejected=false;try{run.startBoss(kind);}catch(const std::invalid_argument &e){rejected=std::string(e.what()).find("retired")!=std::string::npos;}
        check(rejected&&run.room==room&&run.enemies.size()==count&&run.arena.profile.bossMonster==selected,"retired debug request rejects before changing run state");
    }
    for(auto pacing:{ExpeditionPacing::Compact,ExpeditionPacing::Classic}) {
        Simulation mine(42,1,{},MissionTheme::Mine,true,false,WitnessAccount::None,0,pacing);mine.startBoss();
        check(mine.boss()&&mine.boss()->monstro&&mine.boss()->bossKind==BossKind::Isaac,"legacy Mine replaces Sheriff with supported Monstro");
        const auto ammo=mine.dynamite;mine.killAll();mine.step({});
        check(mine.bossKilled&&mine.roomClear&&mine.dynamite==ammo&&!mine.rooms.back().bossPaid,"legacy Mine completion does not add the Canyon fixed payout");
    }
    run.startBoss();
    const auto id=run.spawn(EnemyKind::Boss,run.player.position);const auto *body=run.findEnemy(id);
    check(body&&body->monstro&&body->monster==monsterId(20),"generic boss factory cannot restore Sheriff");
    run.findEnemy(id)->bossKind=BossKind::Ridgeback;
    bool rejected=false;try{run.step({});}catch(const std::runtime_error &e){rejected=std::string(e.what()).find("Retired custom boss")!=std::string::npos;}
    check(rejected,"injected retired runtime state cannot run its old controller");
}
}
int main(){try{schedules();retiredRequests();generatedEncounters();std::cout<<"PASS custom boss retirement, supported replacement lifecycle and legacy entry guards\n";}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
