#pragma once
#include "items/SadOnion.hpp"
namespace dw {
// Source item32 requires achievement139. This explicit supported-content
// override is not a native achievement/profile implementation.
struct WireCoatHangerTuning {
    bool available=true;
    float tearsStrength=1;
    bool operator==(const WireCoatHangerTuning &) const = default;
    bool custom() const {return *this!=WireCoatHangerTuning{};}
    void validate() const {
        if(!std::isfinite(tearsStrength)||tearsStrength<0||tearsStrength>2)
            throw std::invalid_argument("Wire Coat Hanger strength must be between 0 and 200%");
    }
};
}
