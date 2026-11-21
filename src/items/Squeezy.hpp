#pragma once
#include "items/SadOnion.hpp"
namespace dw {
struct SqueezyTuning {
    bool available=true;
    float tearsStrength=1;
    int soulHearts=2;
    bool operator==(const SqueezyTuning &) const = default;
    bool custom() const {return *this!=SqueezyTuning{};}
    void validate() const {
        if(!std::isfinite(tearsStrength)||tearsStrength<0||tearsStrength>2||soulHearts<0||soulHearts>4)
            throw std::invalid_argument("Squeezy strength must be 0-200% and soul-heart drops 0-4");
    }
};
}
