#pragma once
#include "combat/CanyonCampfire.hpp"
#include "raylib.h"
#include <array>
#include <cmath>

namespace dw {
// Dust Devils atmosphere.js campsite(). Only the newest hit displaces
// the flame. Older sparks can finish independently of the current heat.
struct CampfirePose {
    float heat=1, height=1;
    Vector3 recoil{};
    static CampfirePose sample(const Simulation &run,const Enemy &fire) {
        const float heat=campfireHeat(fire);
        CampfirePose pose{heat,heat};
        for(auto it=run.particleBursts.rbegin();it!=run.particleBursts.rend();++it) {
            if(it->age>=.2f || it->kind!=ParticleEffect::FireHit || distance(it->position,fire.position)>.001f)continue;
            const float k=1-it->age/.2f;
            pose.height*=1-.45f*k*k;
            pose.recoil=mul(it->direction,.3f*k*k*it->scale);
            break;
        }
        return pose;
    }
};

// Dust Devils atmosphere.js campsite() and main.js frame().
// Flames and embers share geometry. Only the light follows the active room.
// The simulation handles contact independently of the cosmetic sparks.
struct CanyonCamp {
    struct Spark {
        Vector3 position, scale;
        float turn;
    };
    Vector3 ring,glow;
    float halo;
    Vector4 light;
    std::array<Spark,27> sparks;

    static CanyonCamp at(Vector3 ring,double t,bool inStart,CampfirePose pose={}) {
        CanyonCamp result{};
        result.ring=ring;
        const double flicker=.88+.16*std::sin(13*t)+.06*std::sin(37*t);
        const float width=std::sqrt(pose.height);
        result.halo=float(3.1*flicker)*width;
        result.glow=add(add(ring,pose.recoil),{0,.4f+.49f*pose.height,0});
        result.light={ring.x,ring.y+1.42f,ring.z,inStart?pose.heat*float(13+2*std::cos(t*16)):0.f};
        for(int i=0;i<27;++i) {
            const double a=i*2.4,r=.32*std::sin(i*2.);
            auto &o=result.sparks[i];
            if(i<10) {
                const double h=(.38+.23*std::cos(a+t*9)+.25*std::abs(r))*flicker;
                o.position={float(.13*std::sin(t*7+a)+r),float(.46+h*.32),float(.23*std::cos(a))};
                o.scale={.18f,float(h),.19f};
                o.turn=float(.2*std::sin(t*5+a));
            } else {
                const double f=std::fmod(i*.123+t*.68,1.);
                o.position={float(r+f*f*1.1),float(.64+2.55*f),float(r*std::sin(t+a))};
                const float s=float((1-f)*.045);
                o.scale={s,s,s};
            }
            if(pose.height<1) {
                o.position=add(pose.recoil,{o.position.x*width,.4f+(o.position.y-.4f)*pose.height,o.position.z*width});
                o.scale={o.scale.x*width,o.scale.y*pose.height,o.scale.z*width};
            }
        }
        return result;
    }
};
} // namespace dw
