#pragma once
#include "world/CanyonAppearance.hpp"
#include "world/CanyonPlan.hpp"
#include "world/Dungeon.hpp"
#include "world/PedestalGeometry.hpp"
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace canyonRoad {
using namespace dw;

// Follow ground pathfinding and body collision. Count only the part of
// each step between the facing edges of these two room envelopes.
inline double walk(const Arena &arena,int link,int side,bool alongX) {
    constexpr float radius=pedestalGeometry::PlayerRadius;
    const auto &road=arena.passages[link];
    auto axis=[&](Vector3 p){return alongX?p.x:p.z;};
    auto a=arena.rooms[road.rooms[0]].bounds,b=arena.rooms[road.rooms[1]].bounds;
    if(axis(a.min)>axis(b.min))std::swap(a,b);
    const auto lo=axis(a.max),hi=axis(b.min);
    if(hi<=lo)throw std::runtime_error("overlapping ground envelopes");
    Vector3 p=arena.doorApproach(link,side),goal=arena.doorApproach(link,1-side);
    const auto path=arena.path(p,goal,radius);
    double walked=0;
    for(auto waypoint:path) {
        int steps=0;
        while(planarDistance(p,waypoint)>.001f) {
            if(++steps>2000)throw std::runtime_error("ground path stalled");
            auto delta=sub(waypoint,p);
            if(length(delta)>.08f)delta=mul(unit(delta),.08f);
            const auto next=arena.move(p,delta,radius);
            auto clip=[&](Vector3 q){return std::clamp(axis(q),lo,hi);};
            const auto across=axis(next)-axis(p);
            if(across!=0)walked+=planarDistance(p,next)*std::abs((clip(next)-clip(p))/across);
            else if(axis(p)>lo && axis(p)<hi)walked+=planarDistance(p,next);
            p=next;
        }
    }
    if(distance(p,goal)>.01f || walked<hi-lo-.01)
        throw std::runtime_error("ground path stopped before far edge "+std::to_string(link));
    return walked;
}

inline void dump() {
    std::cout<<std::setprecision(17);
    // Compare growth before the game assigns its own room roles.
    for(int count:{7,8,9,10})for(int seed=1;seed<=256;++seed) {
        canyonPlan::Graph graph(seed);
        const bool ok=graph.grow(count,false);
        std::cout<<"G "<<seed<<' '<<count<<' '<<ok<<'\n';
        for(const auto &n:graph.nodes) {
            std::cout<<"N "<<n.col<<' '<<n.row<<' '<<n.x<<' '<<n.z;
            for(int j:n.neighbors)std::cout<<' '<<j;
            std::cout<<'\n';
        }
    }
    for(auto [seed,count]:{std::pair{42,9},{72,10},{13,11},{255,12},{38,13},{83,14},{879,15}}) {
        for(int percent:{75,110,111,150}) {
            FloorDimensions d;
            d.canyonJunction=d.canyonCrossing=d.smallerRooms=true;
            d.canyonRooms=count;
            d.minHalfTiles=percent==75?5:percent==150?10:7;
            d.maxHalfTiles=percent==75?5:percent==150?10:9;
            d.roomSizeScale=percent/100.f;
            // Opening-floor shop and treasure access. The campaign travel
            // tests check locked doors, combat seals and payment separately.
            Arena arena(seed,MissionTheme::Canyon,false,false,StoryRoom::None,count,d);
            arena.applyRoomLockPolicy();
            arena.rebuildWalls();
            const auto plan=canyonPlan::generate(arena.visualSeed,count,d);
            std::cout<<"F "<<seed<<' '<<count<<' '<<percent<<' '<<plan.north<<' '<<plan.south<<std::endl;
            const auto &cuts=arena.canyon->basin()->clearings;
            size_t cut=0;
            for(int i=0;i<count;++i) {
                if(arena.rooms[i].center.y>2.85f)continue;
                const auto &r=plan.sites[i];
                std::cout<<"R "<<i<<' '<<r.x<<' '<<r.z<<' '<<r.width<<' '<<r.height<<' '<<r.angle<<' '<<r.col<<' '<<r.row<<'\n';
                cut+=2;
                for(const auto &e:plan.links)if(e.from==i) {
                    int link=-1;
                    for(int id:arena.rooms[i].passages) {
                        const auto &ends=arena.passages[id].rooms;
                        if(ends[0]==i && ends[1]==e.to)link=id;
                    }
                    if(link<0)throw std::runtime_error("missing passage");
                    std::cout<<"E "<<i<<' '<<e.to<<' '<<e.bend<<' '<<walk(arena,link,0,e.horizontal)
                             <<' '<<walk(arena,link,1,e.horizontal)<<'\n';
                    for(auto p:arena.canyon->trails.at(link)) {
                        auto c=cuts.at(cut++);
                        if(c.x!=p.x || c.z!=p.z || c.w!=c.h)throw std::runtime_error("road and clearing differ");
                        std::cout<<"P "<<p.x<<' '<<p.z<<' '<<c.w<<'\n';
                    }
                }
            }
        }
    }
}
}
