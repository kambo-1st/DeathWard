#pragma once

namespace dw {
// Display percentages, except for count (individual cubes per burst).
struct BurstStyle {
    int count, intensity = 100, size = 100, lifetime = 100;
    bool operator==(const BurstStyle &) const = default;
    bool valid(int maximum) const {
        return count >= 0 && count <= maximum && intensity >= 0 && intensity <= 100 &&
               size >= 25 && size <= 200 && lifetime >= 25 && lifetime <= 200;
    }
};

struct CombatEffects {
    BurstStyle dodge{2}, hit{6}, death{16};
    bool operator==(const CombatEffects &) const = default;
    bool valid() const { return dodge.valid(8) && hit.valid(48) && death.valid(48); }
};
} // namespace dw
