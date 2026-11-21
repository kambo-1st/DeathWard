#pragma once
#include <cmath>
#include <stdexcept>
namespace dw {
struct LatchKeyTuning {
    bool available=true;
    float luckStrength=1;
    int keys=2,soulHalfHearts=2;
    bool operator==(const LatchKeyTuning &) const = default;
    bool custom() const {return *this!=LatchKeyTuning{};}
    void validate() const {
        if(!std::isfinite(luckStrength)||luckStrength<0||luckStrength>2||keys<0||keys>4||soulHalfHearts<0||soulHalfHearts>4)
            throw std::invalid_argument("Latch Key strength must be 0-200%, key drops and soul half-hearts 0-4");
    }
};
}
