#pragma once
#include "world/CanyonAppearance.hpp"
#include "world/CanyonEncounter.hpp"
#include "world/Dungeon.hpp"
#include <iomanip>
#include <iostream>
#include <stdexcept>

namespace canyonMotion {
using namespace dw;
// ffc1a9f's survey is translated to these clearings in canyon-motion-reference.mjs.
inline void samples(const Arena &arena,bool emit) {
    const auto &mesh=*arena.canyon->basin();
    const auto &map=*mesh.crossing;
    if(emit) {
        std::cout<<std::setprecision(17);
        for(auto c:mesh.clearings)
            std::cout<<"field "<<c.x<<' '<<c.z<<' '<<c.w<<' '<<c.h<<'\n';
        for(const auto &r:map.rises)
            std::cout<<"rise "<<r.origin.x<<' '<<r.origin.z<<' '<<r.kind<<'\n';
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
    if(mesh.ford) {
        const auto &f=*mesh.ford;
        const Vector3 mid{float(f.x),.85f,float(f.z)};
        if(emit) {
            // Quarter-unit samples strictly inside the water rectangle.
            std::cout<<"water "<<mid.x<<' '<<mid.z<<' ';
            for(int z=-18;z<=18;++z) for(int x=-67;x<=67;++x)
                std::cout<<(arena.canyon->waterBlocked(add(mid,{x*.25f,0,z*.25f}))?'1':'0');
            std::cout<<'\n';
        }
        for(int s:{-1,1}) {
            const auto start=add(mid,{0,0,-5.f*s});
            const auto end=walk(s<0?"north":"south",start,0,.125f*s,80);
            expect(std::abs(end.z-mid.z-5*s)<.001f,"ford across");
            walk(s<0?"west":"east",mid,.125f*s,0,40);
            const auto slide=walk(s<0?"west-slide":"east-slide",start,.0625f*s,.125f*s,80);
            expect(s*(slide.z-mid.z)>0,"stuck at the bank while sliding along a rail");
        }
        return;
    }
    const float west=.85f+map.height(CanyonCrossing::West);
    const float east=.85f+map.height(CanyonCrossing::East);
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
        auto p=walk("cover"+key,add(centre,{2,0,.375f}),-.0625f,0,53);
        expect(p.z>centre.z+1.2f && planarDistance(p,centre)>=1.449f,"round cover slide");
    }
    if(!emit)std::cout<<"PASS canyon motion "<<steps<<" inputs"<<std::endl;
}
inline void samples(bool emit) {
    FloorDimensions d;
    d.canyonJunction=d.canyonCrossing=true;
    d.canyonRooms=15;
    d.smallerRooms=true;
    d.minHalfTiles=7; d.maxHalfTiles=9; d.roomSizeScale=1.1f;
    const Arena arena(42,MissionTheme::Canyon,false,false,StoryRoom::None,15,d);
    samples(arena,emit);
}
} // namespace canyonMotion
