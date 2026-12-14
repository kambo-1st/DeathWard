#pragma once
#include "combat/Simulation.hpp"

namespace canyonTest {
using namespace dw;
constexpr int DecisionTicks=7;

// Choose an evasive direction only if the initial input predicts injury.
// Forecasts run on disposable copies. Replays use recorded inputs alone.
inline Input planCombat(const Simulation &s,Input attack,int frames) {
    if(s.player.dodge>0 || s.player.hurt>.32f) return attack;
    const auto hp=s.player.totalHealth();
    const auto score=[&](Input trial) {
        Simulation future=s;
        float value=trial.dodge?-1:0;
        for(int i=0;i<frames+13&&!future.roomClear&&!future.dead;++i) {
            future.step(trial);
            trial.dodge=false;
            if(future.player.totalHealth()<hp) return -100.f*(hp-future.player.totalHealth())+float(i);
        }
        if(future.roomClear) return 100.f;
        const auto p=future.player.position;
        for(auto &e:future.enemies)if(e.alive&&!e.friendly) {
            value-=std::max(0.f,e.radius+3.45f-planarDistance(p,e.position))*4;
        }
        if(attack.fire)value-=std::abs(planarDistance(p,attack.aim)-4.5f);
        if(!future.arena.sight(p,attack.aim))value-=4;
        return value;
    };
    float best=score(attack);
    if(best>=-45)return attack;
    Input chosen=attack;
    for(int i=0;i<16;++i){
        if(i==8 && (best>=-20 || s.player.dodgeCooldown>0))break;
        Input trial=attack;
        trial.movement={std::cos((i%8)*Pi/4),0,std::sin((i%8)*Pi/4)};
        trial.dodge=i>=8;
        auto val=score(trial);
        if(val>best) {chosen=trial;best=val;}
    }
    return chosen;
}
} // namespace canyonTest
