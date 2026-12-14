#include "combat/Simulation.hpp"
#include "canyon_motion_checks.hpp"
#include "canyon_test_route.hpp"
#include "world/FlightNavigation.hpp"
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace dw;
using canyonTest::nextLink;
void check(bool ok,const std::string &message) {
    if(!ok)throw std::runtime_error(message);
}
std::string location(Vector3 p) {
    return std::to_string(p.x)+","+std::to_string(p.y)+","+std::to_string(p.z);
}
void edgeThrow(Arena arena) {
    // Drop the survey edge just beside the start in four directions on
    // real terrain. All physical walls, gates and bodies remain present.
    constexpr float radius=.4f;
    const auto start=arena.rooms.front().center;
    const auto bounds=arena.rooms.front().bounds;
    auto &area=arena.rooms.front().bounds;
    check(arena.roomAt(start)==0 && !arena.flightBlocked(start,radius,0),"free start");
    for(Vector3 dir:{Vector3{1,0,0},{-1,0,0},{0,0,1},{0,0,-1}}) {
        area=bounds;
        if(dir.x>0)area.max.x=start.x+.05f;
        if(dir.x<0)area.min.x=start.x-.05f;
        if(dir.z>0)area.max.z=start.z+.05f;
        if(dir.z<0)area.min.z=start.z-.05f;
        const auto inward=sub(start,mul(dir,.8f)),outward=add(start,mul(dir,.02f));
        check(arena.flightBlocked(start,radius,0)&&!arena.flightClear(start,inward,radius,0),"standard flight unchanged");
        check(thrownStepClear(arena,start,start,radius,0)&&thrownStepClear(arena,start,inward,radius,0),"inward throw");
        check(!thrownStepClear(arena,start,outward,radius,0)&&!thrownStepClear(arena,inward,start,radius,0),"no outward throw");
        check(!thrownStepClear(arena,add(start,dir),start,radius,0),"no throw from outside");
        auto &walls=arena.flightCollisionPrepared?arena.flightWalls:arena.walls;
        walls.push_back({sub(inward,{.1f,1,.1f}),add(inward,{.1f,1,.1f})});
        check(!thrownStepClear(arena,start,inward,radius,0),"solid walls stop inward throws");
        walls.pop_back();
    }
    arena.canyon.reset();
    check(!thrownStepClear(arena,start,start,radius,0),"other arenas retain original bounds");
}
void travel(int seed,float scale,int minimum,int maximum) {
    Simulation s(seed,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,0,
                 ExpeditionPacing::Compact,defaultMechanics(),scale,minimum,maximum,.26f,
                 true,1,true,true,true,true,true,true,1,1,MonstroTuning{},DukeTuning{},
                 false,25,RoomPropsTuning{},true,true,false,true,true,true,9);
    s.multiplyInitialRoomEnemies(1);
    if(seed==42 && minimum==7)edgeThrow(s.arena);
    // This is a physical reachability test. Only the fight is skipped.
    // No warps, free keys, unlocked passages or artificial room entries.
    s.godMode=true;
    int passages=0,locks=0,picked=0,visited=0;
    for(;;) {
        auto &a=s.arena;
        const int level=s.floor;
        const auto context="seed "+std::to_string(seed)+" floor "+std::to_string(level+1)+" scale "+std::to_string(scale);
        std::cout<<"WALK "<<context<<" rooms "<<a.roomCount()<<" boss "<<a.profile.bossMonster.type<<std::endl;
        check(a.visualSeed==s.expedition.floorSeed(level)&&a.roomCount()==s.expedition.roomsOnFloor(level),"schedule");
        auto walk=[&](Vector3 target,int room,std::string what) {
            const int from=s.room;
            const auto start=s.player.position;
            s.walkWithoutInteraction(target);
            int steps=0;
            while(s.moveDestination()&&s.roomClear&&steps<3500){s.step({});++steps;}
            const auto p=s.player.position;
            if(s.room!=room || (s.roomClear&&planarDistance(p,target)>.6f)) {
                std::cout<<"MISS "<<context<<" "<<what<<" "<<from<<" -> "<<room<<" got "<<s.room
                         <<" at "<<location(p)<<" from "<<location(start)<<" wanted "<<location(target)
                         <<" steps "<<steps<<" blocked "<<a.blocked(target,.48f)<<" "<<s.message<<std::endl;
                throw std::runtime_error("physical walk");
            }
        };
        for(int n=0;s.room!=s.finalRoom()&&n<100;++n) {
            check(s.roomClear,"starting room is clear");
            for(const auto &key:a.keys)if(key.room==s.room&&!key.collected) {
                walk(key.position,s.room,"key");
                check(key.collected,"guaranteed key pickup");
                ++picked;
            }
            int link=nextLink(s,false);
            if(link<0)link=nextLink(s,true);
            check(link>=0,"unreachable public room");
            const auto &p=a.passages[link];
            const int side=p.rooms[0]==s.room?0:1,target=p.rooms[1-side];
            walk(a.doorApproach(link,side),s.room,"approach "+std::to_string(link));
            if(p.locked) {
                const int before=s.keys;
                check(s.useDoor(link,side)&&!p.locked&&s.keys==before-1,"once-only payment");
                ++locks;
            }
            walk(a.doorApproach(link,1-side),target,"cross "+std::to_string(link));
            ++passages;
            if(!s.roomClear) {
                check(!p.open(),"active encounter seals the route");
                s.clearRoomDebug();
                check(p.open(),"clear reopens the route");
            }
        }
        check(s.canUseFloorExit(),"boss reached");
        for(size_t i=0;i<s.rooms.size();++i)if(!a.rooms[i].secret) {
            check(s.rooms[i].visited&&s.rooms[i].cleared,"all public rooms visited");
            ++visited;
        }
        walk(a.exit,s.finalRoom(),"exit");
        s.interact();
        if(s.lastFloor()){check(s.finished,"last floor");break;}
        check(s.advanceFloor(),"physical descent");
    }
    std::cout<<"PASS "<<seed<<" scale "<<scale<<" floors "<<s.expedition.floorCount<<" visited "<<visited
             <<" crossings "<<passages<<" locked "<<locks<<" keys "<<picked<<std::endl;
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string(argv[1])=="--motion") { canyonMotion::samples(true); return 0; }
    canyonMotion::samples(false);
    int rejected=0;
    // Covers each native expedition length, from four through eight floors.
    for(int seed:{3,13,2,42,879}) {
        for(int percent:{110,75,150})try {
            travel(seed,percent/100.f,percent==75?5:percent==150?10:7,percent==75?5:percent==150?10:9);
        } catch(const std::exception &e) {
            ++rejected;
            std::cerr<<"FAIL "<<seed<<" "<<percent<<" "<<e.what()<<std::endl;
        }
    }
    return rejected?1:0;
}
