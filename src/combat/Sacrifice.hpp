#pragma once
#include "world/RoomProps.hpp"
namespace dw {
struct SacrificeTuning {
    bool enabled=true;
    int healthCost=2; // Half hearts. Zero is explicitly a testing override.
    bool operator==(const SacrificeTuning&)const=default;
    bool custom()const{return *this!=SacrificeTuning{};}
    void validate()const {if(healthCost<0||healthCost>6)throw std::invalid_argument("Sacrifice cost must be0-6 half hearts");}
};
struct SacrificeState {
    uint32_t rng=1;
    int offerings=0;
    uint32_t pendingPenny=0;
};
// Native6db397 and6db659: grid RNG advances once per accepted payment;
// rewards use a separate local RNG. Ordinary profile, special bomb flag absent.
inline uint32_t sourceEarlySacrifice(uint32_t &gridRng) {
    auto local=propRandom(gridRng,5,9,7);
    if(propRandom(local,1,5,19)%2)return 0;
    return propRandom(local,1,5,19);
}
inline constexpr int EnabledSacrificeOfferings=2; // Delivery boundary, NOT a source rule.
inline constexpr float SacrificePlateHalfSize=1.05f;
inline constexpr float SacrificeContactRadius=.58f; // Adapted source11 radius + retained player.48.
}
