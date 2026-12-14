#pragma once
#include "world/Dungeon.hpp"

namespace dw {
// Spectral shots can cross room cover, but still meet cliffs, decks and gates.
SegmentHit traceFlightBoundary(const Arena &arena, Vector3 from, Vector3 to, float radius);

// A throw can start at the edge of a canyon room. Its swept footprint
// may retreat from that edge while still overlapping the room boundary.
bool thrownStepClear(const Arena &arena, Vector3 from, Vector3 to, float radius, int room);
}
