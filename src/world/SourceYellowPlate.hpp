#pragma once
#include "combat/SourceRoomRewards.hpp"
#include <array>

namespace dw {
struct YellowPlateRequest {
    bool grid=false;
    int type=0,variant=0,subtype=0;
    uint32_t seed=0;
};
struct YellowPlateOutcome {
    std::array<YellowPlateRequest,4> entries{};
    int count=0;
    bool combat=false;
};
// Installed1.7.9b8dc6e0, variant1, ordinary stage1/stageType0.
// The grid seed is copied, never advanced by activation. World placement and
// factory resolution remain separate from this original choice/child-seed order.
inline YellowPlateOutcome sourceYellowPlate(uint32_t seed,bool trapdoorEligible=true) {
    SourceAwardRng rng{seed};YellowPlateOutcome out;
    auto add=[&](bool grid,int type,int variant,uint32_t child){out.entries[size_t(out.count++)]={grid,type,variant,0,child};};
    if(rng.next()&1) {
        out.combat=true;const int count=int(rng.bounded(3))+2;
        constexpr int types[]{18,222,256,12,23,85};const int type=types[rng.bounded(6)];
        rng.next(); // Native anchor/door rotation precedes individual child seeds.
        for(int i=0;i<count;++i)add(false,type,0,rng.next());
    } else {
        const auto roll=rng.bounded(100);
        if(roll<5&&trapdoorEligible)add(true,17,0,rng.next());
        else if(roll<10)add(true,14,3,rng.next());
        else if(roll==10)add(true,14,0,rng.next());
        else if(roll==11)add(false,5,100,rng.next());
        else if(roll<70) {
            const int variant=roll<30?20:roll<50?10:40;
            const int count=int(rng.bounded(variant==20?3:2))+1;
            for(int i=0;i<count;++i)add(false,5,variant,rng.next());
        } else if(roll<80) {
            const auto child=rng.next();constexpr int variants[]{50,60,51,360};add(false,5,variants[rng.bounded(4)],child);
        } else if(roll<85) {
            const auto child=rng.next();add(false,6,rng.bounded(2)?3:1,child);
        } else if(roll<90)add(false,6,8,rng.next());
        else add(false,4,3,rng.next());
    }
    return out;
}
inline bool supportedYellowPlate(const YellowPlateOutcome &out) {
    for(int i=0;i<out.count;++i) {
        const auto &r=out.entries[size_t(i)];
        if(out.combat){if(r.type==256)return false;continue;} // Dart Fly has no enabled actor consumer yet.
        if(r.grid&&r.type==14&&r.variant==0)continue;
        if(!r.grid&&((r.type==4&&r.variant==3)||(r.type==6&&r.variant==8)))continue;
        if(!r.grid&&r.type==5&&(r.variant==10||r.variant==20||r.variant==40||r.variant==50||r.variant==60))continue;
        return false;
    }
    return out.count>0;
}
struct YellowPlateState {
    enum class Phase { Absent, Idle, Pressing, Pending, Combat, Spent };
    Phase phase=Phase::Absent;
    uint32_t seed=0;
    YellowPlateOutcome outcome{};
    int delivered=0;
    double elapsed=0;
    bool fighting()const{return outcome.combat&&(phase==Phase::Pending||phase==Phase::Combat);}
};
}
