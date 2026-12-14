#pragma once
#include "combat/Simulation.hpp"

namespace dw {
// The simulation emits shots in this order. The wheel shows the next volley
// even while the previous shots are still travelling through the room.
inline int statueLaneCount(StatueAttack attack) {
    return attack==StatueAttack::Cross?4:attack==StatueAttack::Triple?3:1;
}
inline Vector3 statueLane(const Enemy &e,const StatueDefinition &rule,int lane) {
    if(rule.attack==StatueAttack::Cross) {
        const float angle=rule.angle+float(e.statueVolley%2)*Pi/4;
        return rotateY({1,0,0},angle+float(lane)*Pi/2);
    }
    if(rule.attack==StatueAttack::Triple)return rotateY(e.facing,float(lane-1)*rule.spread);
    return e.facing;
}
} // namespace dw
