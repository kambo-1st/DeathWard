#pragma once
#include "combat/Simulation.hpp"
#include "world/CanyonAppearance.hpp"

namespace dw {
// A fixed terrain fixture, outside the sequence used to seed moving actors.
// Keep it in the room's normal resident list so hits, explosions, crossings
// and the save archive all see the same fireplace and its remaining health.
inline constexpr EntityId EntranceFireId = EntityId{1} << 62;

inline bool groundCampfire(const Enemy &e) {
    return e.environment && !e.railCarrier && e.monster==monsterId(33);
}

// Keep the native resident's health as the only saved durability. The
// original full value and 1 (spent ash) bound three equal hit steps.
inline int campfireSteps(const Enemy &fire) {
    if(!fire.alive || fire.environment->spent)return 0;
    return std::clamp(int(std::lround(3*(fire.hp-1)/std::max(.001f,fire.maxHp-1))),1,3);
}
inline float campfireHeat(const Enemy &fire) { return campfireSteps(fire)/3.f; }

inline float nearbyFireHeat(const Simulation &run) {
    float energy=0;
    for(const auto &fire:run.enemies) {
        if(!groundCampfire(fire) || fire.state==EnemyState::Teleporting)continue;
        const float gain=campfireHeat(fire)*std::max(0.f,1-distance(run.player.position,fire.position)/11);
        energy+=gain*gain;
    }
    return std::sqrt(energy);
}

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
