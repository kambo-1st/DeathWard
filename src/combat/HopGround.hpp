#pragma once
#include "combat/Simulation.hpp"
#include "world/CanyonAppearance.hpp"

namespace dw {
// Use the walking surface below the hop. The previous support selects the
// layer at a bridge, so a high arc on the low road cannot select its deck.
inline Vector3 hopGround(const Arena& arena,const Enemy& e,Vector3 p) {
    if(arena.isCanyonCrossing()) {
        p.y=e.targetHop&&e.targetHop->initialized?e.targetHop->lastGround.y:e.position.y;
        const auto& crossing=*arena.canyon->basin()->crossing;
        // A missing floor still fails Arena::blocked at the same walking pad.
        p.y=.85f+crossing.floor(p,CanyonCrossing::walkingPad(e.radius)).value_or(0.f);
    } else p.y=.85f;
    return p;
}
} // namespace dw
