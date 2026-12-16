#pragma once
#include "combat/Simulation.hpp"
#include "world/CanyonAppearance.hpp"

namespace dw {
// A fixed terrain fixture, outside the sequence used to seed moving actors.
// Keep it in the room's normal resident list so hits, explosions, crossings
// and the save archive all see the same fireplace and its remaining health.
inline constexpr EntityId EntranceFireId = EntityId{1} << 62;

inline Enemy entranceFire(const CanyonAppearance::Camp &camp, const MechanicsLibrary &content, int stage) {
    Enemy fire;
    fire.id=EntranceFireId;
    fire.kind=EnemyKind::Monster;
    fire.monster=monsterId(33);
    fire.position=fire.home=camp.contact();
    fire.radius=camp.Radius;
    fire.hp=fire.maxHp=content.monsterHealth(fire.monster,stage);
    // The entrance has never paid a prop reward. Do not add a free roll.
    auto &reward=fire.environment.emplace().propReward;
    reward.resolved=reward.delivered=true;
    return fire;
}

inline const Enemy *entranceFire(const Simulation &run) {
    for(const auto &fire:run.roomEnemies(0))
        if(fire.id==EntranceFireId && fire.alive && fire.environment)return &fire;
    return nullptr;
}
} // namespace dw
