#pragma once
#include "core/Types.hpp"
#include <numbers>

namespace dw {
// A surveyed rim is still in trail.js number precision. Rounding before
// canyon.js subdivides a 1.45-unit span can add or remove a whole column.
struct CanyonRimPoint { double x, y; };

// Dust Devils trail.js generate(). canyon.js normally takes its cosmetic
// variation from Math.random. Give each independent rock mesh a replayable
// stream, without consuming any encounter or reward RNG.
struct CliffRandom {
    uint32_t state;
    double operator()() {
        uint32_t n=state+=0x6d2b79f5U;
        n=(n^(n>>15))*(n|1U);
        n^=n+(n^(n>>7))*(n|61U);
        return (n^(n>>14))/4294967296.;
    }
};
// canyon.js scrub(). Coordinates are relative to the owning room, even
// on distant shelves. Retain the draw order for the trunk, twigs and leaves.
struct ScrubProfile { double palette,top; };
template<class Emit>
ScrubProfile scrubProfile(CliffRandom &random,double localX,bool tree,Emit emit) {
    if(tree) random();
    ScrubProfile result{random(),0};
    for(int j=0;j<(tree?5:3);++j) {
        const double angle=j*2.4+localX;
        const double y=(tree?2.16:.34)+random()*(tree?1:.36);
        result.top=std::max(result.top,y+.78);
        if(tree) random();
        for(int k=0;k<4;++k) {
            emit(std::sin(angle)*.88+std::sin(k*2)*.44,y+k*.14,
                 std::cos(angle)*.88+std::cos(k*2)*.43,k?.45:.85,
                 random()*2*std::numbers::pi);
        }
    }
    return result;
}
constexpr Color cliffPalette(unsigned rgb) {
    return {static_cast<unsigned char>(rgb>>16),static_cast<unsigned char>(rgb>>8),
            static_cast<unsigned char>(rgb),255};
}
} // namespace dw
