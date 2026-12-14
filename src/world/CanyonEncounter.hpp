#pragma once
#include "world/CanyonCrossing.hpp"
#include <numbers>

namespace dw::canyonEncounter {
// Keep upper rooms out of the flat source-room and prop template pools.
inline constexpr int Template=1000001;

// main.js lookout() creates these blocks before populate() runs. The
// transformed sites are shared by the spawner, collision and Synty dressing.
inline std::span<const Vector2> cover(int kind) {
    static constexpr Vector2 ridge[]={{-3.6f,-1},{6,-2},{2.5f,2.4f}};
    static constexpr Vector2 perch[]={{-5.7f,3.8f},{3.6f,-1.2f},{-7,-1.6f}};
    static constexpr Vector2 temple[]={{-3.9f,1.4f},{3.6f,-7.7f}};
    if(kind==9) return temple;
    if(kind==13) return perch;
    return ridge;
}
inline constexpr float CoverReach=1.45f;
inline void constrainCover(const CanyonCrossing::Rise &rise,Vector3 &p) {
    for(auto site:cover(rise.kind)) {
        const auto b=rise.world(site.x,p.y,site.y);
        const auto delta=sub(p,b);
        const auto d=length(delta);
        if(d<CoverReach) p=add(b,d>0?mul(delta,CoverReach/d):Vector3{CoverReach,0,0});
    }
}
inline Box coverBox(const CanyonCrossing::Rise &r,Vector2 site) {
    const auto p=r.world(site.x,r.profile.height,site.y);
    return {sub(p,{.55f,0,.55f}),add(p,{.55f,site.x>0?1.32f:1.04f,.55f})};
}

// ffc1a9f main.js populate(). Original indices 16–20 determine the number
// of authored positions and the fallback angle, never the Roughshod population.
inline std::optional<Vector3> position(const CanyonCrossing &map,int room,size_t slot) {
    using C=CanyonCrossing;
    const auto *rise=map.rise(room);
    if(!rise && room!=C::West && room!=C::East) return {};
    const int level=rise?(rise->kind==0?16:rise->turn()?17:18):C::labels[room]-1;
    const size_t count=3+level%2;
    if(slot>=count) return {};
    const float side=room==C::West?-1.f:1.f;
    const Vector2 mesa[]={{-4*side,-2},{3*side,-3},{3*side,2.5f},{-3*side,3}};
    static constexpr Vector2 ridge[]={{8.4f,-3},{1,-5},{-4,1}};
    static constexpr Vector2 perch[]={{-8,6},{-4,-2},{5,-3},{-2,1}};
    static constexpr Vector2 temple[]={{-4,-2},{0,-9},{4,2}};
    const auto local=(!rise?mesa:rise->kind==0?ridge:rise->turn()?perch:temple)[slot];
    const float y=.85f+(rise?rise->profile.height:map.height(room));
    const auto world=[&](float x,float z) {
        return rise?rise->world(x,y,z):Vector3{side*C::Offset+x,y,z};
    };
    auto constrain=[&](Vector3 p) {
        if(rise) constrainCover(*rise,p);
        return p;
    };
    auto p=constrain(world(local.x,local.y));
    const auto h=map.floor(p,0);
    if(!h || *h+.85f!=y || !map.floor(p,.4f)) {
        const double a=slot*2*std::numbers::pi/count+level;
        p=constrain(add(world(0,0),{float(std::sin(a)*3.2),0,float(std::cos(a)*2.5)}));
    }
    return p;
}
} // namespace dw::canyonEncounter
