#pragma once
#include "combat/Simulation.hpp"

namespace dw {
// Apply to a transient health snapshot. Both the player and autoplay can
// check eligibility without awarding anything or triggering pickup effects.
inline bool applyHeartPickup(SourcePlayerHealth &health,HeartKind kind,int amount) {
    if(amount<=0)return false;
    amount=std::min(amount,24);
    const auto before=std::array{health.maxRed,health.red,health.eternal,health.soul,int(health.blackMask),
        health.golden,health.bone,int(health.boneMask),health.rotten};
    switch(kind) {
    case HeartKind::Red:health.addRed(amount);break;
    case HeartKind::Soul:health.addSoul(amount);break;
    case HeartKind::Black:health.addBlack(amount);break;
    case HeartKind::Eternal:health.addEternal(amount);break;
    case HeartKind::Golden:health.addGolden(amount);break;
    case HeartKind::Bone:health.addBone(amount);break;
    case HeartKind::Rotten:health.addRotten(amount);break;
    case HeartKind::Blended:if(amount!=2)return false;health.collectBlended();break;
    case HeartKind::Scared:if(amount!=2)return false;health.addRed(2);break;
    default:return false;
    }
    const auto after=std::array{health.maxRed,health.red,health.eternal,health.soul,int(health.blackMask),
        health.golden,health.bone,int(health.boneMask),health.rotten};
    return before!=after;
}
} // namespace dw
