#pragma once
#include "world/CanyonCliff.hpp"
#include "world/CanyonCrossing.hpp"

namespace dw {
// Dust Devils main.js, the two trestle tops. Keep layout and the asset fit
// separate. These are cosmetic anchors, never collision or reward locations.
enum class MesaDetail { Pebble, RimRock, Cactus, Outcrop };
struct MesaAnchor {
    MesaDetail kind;
    Vector3 local;
    float radius, height, yaw;
};

// Return the rotation of the lone cargo-side cactus, drawn after the last
// outcrop. The caller places this plant after the existing density groups.
template<class Emit>
float dressMesa(const CanyonCrossing &crossing, uint64_t seed, int room, Emit emit) {
    using C=CanyonCrossing;
    const int side=room==C::West ? -1 : 1;
    CliffRandom random{uint32_t(seed)^0x52494d00U^uint32_t(room)};
    auto range=[&](double a,double b){return a+random()*(b-a);};
    auto rock=[&](MesaDetail kind,double x,double z,double s) {
        double height=s*range(.55,1.1);
        const double yaw=random()*6;
        if(kind==MesaDetail::Outcrop) height=.5+random()*.8;
        emit(MesaAnchor{kind,{float(x),kind==MesaDetail::Outcrop?.08f:0.f,float(z)},
                        float(s),float(height),float(yaw)});
    };
    for(int j=0;j<190;++j) {
        const double u=range(-9,9),v=range(-C::Ledge,C::Ledge);
        if(crossing.distanceToRim(room,{float(u+side*C::Offset),0,float(v)})<-.1f)
            rock(MesaDetail::Pebble,u,v,range(.035,.13));
    }
    for (auto [u,v]:crossing.rim(room)) {
        if(std::abs(u)<2.7f || (side*u<-4 && std::abs(v)<2.1f)) continue;
        rock(MesaDetail::RimRock,u,v,range(.45,.84));
        if(random()<.4) {
            emit(MesaAnchor{MesaDetail::Cactus,{float(u),0,float(v)},.53f,3.8f*.53f,float(range(-.6,.6))});
            // main.js cactus() consumes six flower draws, one colour, six
            // crown draws and 30 spine draws. Keep the next anchor stable
            // when the whole plant is drawn as a single Synty asset.
            for(int j=0;j<6+1+6+30;++j) random();
        }
    }
    for(int i=0;i<4;++i) {
        const double u=side*range(6.7,7.55),v=range(-1.6,.6);
        rock(MesaDetail::Outcrop,u,v,.75+random()*.36);
    }
    return room==C::East ? float(range(-.6,.6)) : 0.f;
}
// main.js lookout(). Use the donor's local coordinates, even when the
// whole lookout is turned through 90 degrees. Fence length is in cap units.
template<class Emit,class Fence>
void dressLookout(const CanyonCrossing::Rise &rise,uint64_t seed,Emit emit,Fence fence) {
    CliffRandom random{uint32_t(seed)^0x52494d00U^uint32_t(rise.room)};
    auto range=[&](double a,double b){return a+random()*(b-a);};
    auto rock=[&](MesaDetail kind,double x,double z,double s) {
        const float h=float(s*range(.55,1.1));
        emit(MesaAnchor{kind,{float(x),0,float(z)},float(s),h,float(random()*6)});
    };
    const auto &rim=rise.profile.rim;
    for(size_t i=0;i<rim.size();++i) {
        const auto a=rim[i],b=rim[(i+1)%rim.size()];
        if(a.y==rise.lip() && b.y==rise.lip()) continue;
        if(rise.west>=0 && a.x==-rise.lip() && b.x==-rise.lip())continue;
        const auto length=std::hypot(b.x-a.x,b.y-a.y);
        const bool panel=rise.kind!=9 && length>3.2f && i%3!=0;
        const int steps=int(std::ceil(length/1.8));
        for(int j=0;j<steps;++j) {
            const float u=a.x+(b.x-a.x)*j/steps,v=a.y+(b.y-a.y)*j/steps;
            rock(MesaDetail::RimRock,u,v,range(.35,.91)*.65);
            if(!panel && !j && i%4==1) {
                emit(MesaAnchor{MesaDetail::Cactus,{u,0,v},.7f,3.8f*.7f,float(range(-.6,.6))});
                for(int k=0;k<43;++k) random();
            }
            if(panel) fence(u+(b.x-a.x)/steps*.5f,v+(b.y-a.y)/steps*.5f,
                            -std::atan2(b.y-a.y,b.x-a.x),length/steps);
        }
    }
    for(int j=0;j<320;++j) {
        const float x=float(range(-11,12))*rise.scale,z=float(range(-14,10))*rise.scale;
        if(rise.profile.distance(x,z)<=-.25f)
            rock(MesaDetail::Pebble,x,z,range(.03,.15));
    }
}
} // namespace dw
