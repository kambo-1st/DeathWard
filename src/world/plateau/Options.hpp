#pragma once
#include <array>

namespace dw {
// The master switch also disables optional timber routes. The mandatory
// crossing, raised lookouts and river fords never depend on these settings.
struct PlateauOptions {
    bool enabled=false, automatic=true;
    int limit=1, chance=65, gap=8, height=100;
    bool bridges=false;
    int bridgeLimit=1, bridgeChance=75, maxLength=65, maxSlope=20;
    std::array<bool,5> allow{true,true,true,true,true};
    std::array<int,5> weight{100,100,100,100,100};

    bool operator==(const PlateauOptions&) const = default;
    int sites(int count) const {
        return enabled ? (automatic ? 1+(count>=11)+(count>=13) : limit) : 0;
    }
    int spans(int count) const {
        return enabled && bridges ? (automatic ? 1+(count>=13) : bridgeLimit) : 0;
    }
};
}
