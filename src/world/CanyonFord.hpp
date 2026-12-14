#pragma once
#include <algorithm>
#include <cmath>

namespace dw {
// Dust Devils trail.js plan()/survey() and canyon.js sample(). The river
// cuts the rock surface only. Walking still uses the narrow survey trail.
struct CanyonFord {
    int north,bank;
    double x,z;
    static constexpr double HalfRoad=2.08;
    static constexpr float HalfLength=17,HalfWidth=4.7f;

    bool connects(int a,int b) const {
        return (a==north && b==bank) || (a==bank && b==north);
    }
    double cut(double px,double pz) const {
        return std::max(std::abs(px-x)-15.4,std::abs(pz-z)-4.28);
    }
    bool covers(double px,double pz) const {
        return std::abs(px-x)<=HalfLength && std::abs(pz-z)<=HalfWidth;
    }
    bool excludesPlant(double px,double pz) const {
        return std::abs(px-x)<18 && std::abs(pz-z)<4.4;
    }
};
} // namespace dw
