#pragma once
#include "world/plateau/Options.hpp"

namespace dw {
// These choices shape the playable survey. The cliff extension is separate
// because it only moves vertices on the renderer's copy of the survey.
struct CanyonLandscape {
    bool roomOutlines = true;
    bool rockShelves = true;
    bool passageBanks = true;
    int roomRelief = 0; // 0 keeps ordinary interiors flat. 100 is the full shallow grade.
    PlateauOptions plateaus;
    bool operator==(const CanyonLandscape &) const = default;
};
} // namespace dw
