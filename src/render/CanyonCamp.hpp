#pragma once
#include "raylib.h"
#include <array>
#include <cmath>

namespace dw {
// Dust Devils ffc1a9f, atmosphere.js campsite() and main.js frame().
// Flames and embers share geometry. Only the light follows the active room.
// There is no simulation entity and no dependency on gameplay randomness.
struct CanyonCamp {
    struct Spark {
        Vector3 position, scale;
        float turn;
    };
    Vector3 ring;
    float halo;
    Vector4 light;
    std::array<Spark,27> sparks;

    static CanyonCamp at(Vector3 ring,double t,bool inStart) {
        CanyonCamp result{};
        result.ring=ring;
        const double flicker=.88+.16*std::sin(13*t)+.06*std::sin(37*t);
        result.halo=float(3.1*flicker);
        result.light={ring.x,ring.y+1.42f,ring.z,inStart?float(13+2*std::cos(t*16)):0.f};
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
        }
        return result;
    }
};
} // namespace dw
