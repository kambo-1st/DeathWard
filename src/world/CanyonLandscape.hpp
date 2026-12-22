#pragma once

namespace dw {
// These choices shape the playable survey. The cliff extension is separate
// because it only moves vertices on the renderer's copy of the survey.
struct CanyonLandscape {
    bool roomOutlines = true;
    bool rockShelves = true;
    bool passageBanks = true;
    bool operator==(const CanyonLandscape &) const = default;
};
} // namespace dw
