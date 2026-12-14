#pragma once
#include "core/Types.hpp"
#include <optional>

namespace dw {
// Dust Devils main.js at ffc1a9f, flecks and frame(). This belongs to the
// visible game, not simulation ticks, cameras or repeated render passes.
struct CanyonDust {
    using Cloud = std::array<Vector3,140>;
    std::optional<Cloud> visible;
    // Pausing leaves the air moving behind the menu. Closing a restored
    // save without playing must not rewrite the saved frame.
    std::optional<Cloud> checkpoint;

    static Cloud initial(uint64_t seed) {
        Random random(seed ^ 0x464c45434b53ULL);
        // Supply a local, replayable stream in place of Math.random.
        auto range=[&](double a,double b) {
            return float(a+double(random.next()>>11)*0x1p-53*(b-a));
        };
        Cloud cloud;
        for(auto &p:cloud)p={range(-18,18),range(.2,8),range(-11,11)};
        return cloud;
    }
    static void step(Cloud &cloud,double seconds) {
        const double dt=std::clamp(seconds,0.,.05);
        for(auto &p:cloud) {
            // Each Float32Array write rounds before the next expression.
            p.x=float(double(p.x)+dt*1.1);
            p.y=float(double(p.y)+dt*std::sin(double(p.x))*.21);
            if(p.x>18)p.x=-18;
        }
    }
    void advance(uint64_t seed,float seconds,bool paused) {
        if(!(seconds>0))return;
        if(!visible)visible=initial(seed);
        step(*visible,seconds);
        if(!paused)checkpoint=visible;
    }
    void restore(const std::optional<Cloud> &saved) {
        visible=checkpoint=saved;
    }
};
} // namespace dw
