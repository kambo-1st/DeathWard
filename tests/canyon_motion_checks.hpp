#pragma once
#include "world/CanyonAppearance.hpp"
#include "world/CanyonEncounter.hpp"
#include "world/CanyonRoute.hpp"
#include "world/Dungeon.hpp"
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace canyonMotion {
using namespace dw;
// Exercise the native detour independently of the Dust Devils grid.
// Both ways around the centre cost exactly the same. The lower-index
// landing wins until a gate cuts its approach without covering the node.
inline void detour() {
    Arena arena;
    arena.bounds={{-5,0,-4},{5,3,4}};
    arena.rooms.resize(2);
    arena.rooms[0].center={0,.85f,2};
    arena.rooms[1].center={0,.85f,-2};
    arena.walls.push_back({{-.5f,0,-.5f},{.5f,2,.5f}});
    const CanyonCrossing crossing{};
    const Vector3 start{-4,.85f,0},end{4,.85f,0};
    auto verify=[&](int side) {
        const auto path=crossing.path(arena,start,end,.48f);
        if(side<0 ? !path.empty() :
           path.size()!=2 || distance(path.front(),arena.rooms[side].center)!=0 ||
           distance(path.back(),end)!=0)
            throw std::runtime_error("crossing detour order or seal");
    };
    verify(0);
    arena.walls.push_back({{-2.1f,0,.9f},{-1.9f,2,1.1f}});
    verify(1);
    arena.walls.push_back({{-2.1f,0,-1.1f},{-1.9f,2,-.9f}});
    verify(-1);
    arena.walls.resize(1);
    verify(0);
}
inline void samples(bool emit) {
    detour();
    // Movement through the actual generated arena. ffc1a9f's survey is
    // translated to these clearings in canyon-motion-reference.mjs.
    constexpr uint32_t seed=42;
    FloorDimensions d;
    d.canyonJunction=d.canyonCrossing=true;
    d.canyonRooms=15;
    d.smallerRooms=true;
    d.minHalfTiles=7; d.maxHalfTiles=9; d.roomSizeScale=1.1f;
    const Arena arena(seed,MissionTheme::Canyon,false,false,StoryRoom::None,15,d);
    const auto &mesh=*arena.canyon->basin();
    const auto &map=*mesh.crossing;
    if(emit) {
        std::cout<<std::setprecision(17);
        for(auto c:mesh.clearings)
            std::cout<<"field "<<c.x<<' '<<c.z<<' '<<c.w<<' '<<c.h<<'\n';
        for(const auto &r:map.rises)
            std::cout<<"rise "<<r.origin.x<<' '<<r.origin.z<<'\n';
    }
    int steps=0;
    auto walk=[&](std::string label,Vector3 p,float dx,float dz,int n) {
        if(emit) std::cout<<"start "<<label<<' '<<p.x<<' '<<p.y-.85f<<' '<<p.z<<' '<<dx<<' '<<dz<<'\n';
        for(int i=0;i<n;++i) {
            const auto v=arena.move(p,{dx,0,dz},.48f);
            if(!mesh.insideSurvey(v)||arena.blocked(v,.48f))
                throw std::runtime_error(label+" invalid position at "+std::to_string(i));
            p=v;
            if(emit) std::cout<<"step "<<p.x<<' '<<p.y-.85f<<' '<<p.z<<'\n';
            ++steps;
        }
        return p;
    };
    auto expect=[](bool ok,const std::string &name) {
        if(!ok) throw std::runtime_error("motion "+name);
    };
    const float west=.85f+map.height(CanyonCrossing::West);
    const float east=.85f+map.height(CanyonCrossing::East);
    auto route=[&](const std::string &name,Vector3 start,Vector3 target,bool reaches=true) {
        const auto points=canyonRoute(mesh,start,target);
        const auto arrival=points.empty()?start:points.back();
        if(emit) {
            std::cout<<"route "<<name;
            auto print=[](Vector3 p){std::cout<<' '<<p.x<<' '<<p.y-.85f<<' '<<p.z;};
            print(start);
            print(target);
            for(auto p:points)print(p);
            std::cout<<'\n';
        }
        expect((distance(arrival,target)<.001f)==reaches,"route "+name);
    };
    route("underpass",{0,.85f,-7},{0,.85f,7});
    route("climb",{-15,.85f,-12},{-15,west,0});
    route("descend",{-15,west,0},{-15,.85f,-12});
    route("deck",{-15,west,0},{15,east,0});
    route("chute",{15,east,0},{15,.85f,12});
    route("uphill",{15,.85f,12},{15,east,0},false);
    route("near",{-14.75f,west,0},{-15,west,0});
    route("here",{-15,west,0},{-15,west,0});
    expect(walk("road",{0,.85f,-7},0,.125f,112).z>6.99f,"walk under deck");
    expect(walk("stair",{-15,.85f,-12},0,.125f,64).y==west,"ascent");
    expect(walk("return",{-15,west,-4},0,-.125f,64).y<.86f,"return down stairs");
    expect(walk("deck",{-8,west,0},.375f,0,43).x>8,"cross sagging deck");
    expect(walk("railing",{-5,.85f+map.deck(-5),0},.125f,.0625f,66).x>3,"slide along deck");
    expect(walk("slide",{15,east,4},0,.375f,22).y<.86f,"chute");
    expect(walk("reverse",{15,.85f,12},0,-.375f,22).z>=11.8f,"no reverse ascent");
    expect(walk("stair-edge",{-15,.85f,-12},.0625f,.125f,45).z> -6.5f,"stair slide");
    // Contact with the lower cliff wall, away from either stair.
    auto edge=walk("basin",{0,.85f,5},.0625f,.015625f,62);
    expect(edge.x<3.5f,"clearing projection");
    int id=0;
    for(const auto &r:map.rises) {
        const auto key=std::to_string(id++);
        const auto start=r.world(0,.85f,14.25f);
        expect(walk("up"+key,start,r.turn()?-.125f:0,r.turn()?0:-.125f,60).y>3,"lookout stairs");
        const auto site=canyonEncounter::cover(r.kind).front();
        const auto centre=r.world(site.x,.85f+r.profile.height,site.y);
        const auto top=r.world(0,.85f+r.profile.height,0);
        route("lookout"+key,r.world(0,.85f,14.25f),top);
        route("cover"+key,r.world(site.x-2,centre.y,site.y),r.world(site.x+2,centre.y,site.y));
        auto p=walk("cover"+key,add(centre,{2,0,.375f}),-.0625f,0,53);
        expect(p.z>centre.z+1.2f && planarDistance(p,centre)>=1.449f,"round cover slide");
    }
    if(!emit)std::cout<<"PASS canyon motion "<<steps<<" inputs"<<std::endl;
}
} // namespace canyonMotion
