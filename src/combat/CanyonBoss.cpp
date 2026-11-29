#include "combat/Simulation.hpp"

namespace dw {
const char *bossName(BossKind kind) {
    return retiredCustomBoss(kind)?"RETIRED BOSS":"CANYON GUARDIAN";
}
const char *bossHint(const Enemy &e) {
    if(e.duke)return "CLEAR THE FLIES / KEEP YOUR DISTANCE";
    if(e.monstro)return "KEEP MOVING / WATCH THE SPIT AND LANDING";
    if(e.monster==monsterId(906))return e.phase?"HE IS RUNNING FOR A RAIL DOOR":"WATCH THE TRACKS AND THE BOMBS";
    if(e.monster.type==69)return e.monster.variant==1?"CARDINAL / DIAGONAL / CARDINAL — WATCH BOTH HALVES":"CARDINAL / DIAGONAL / CARDINAL — WATCH THE FLIES";
    if(e.monster==monsterId(19,3))return "BOMBS BREAK BONE ARMOR / SHOOT EXPOSED SEGMENTS";
    if(e.segmentedEncounter)return "BOMBS BREAK STONE ARMOR / SHOOT EXPOSED SEGMENTS";
    if(e.bossKind==BossKind::Isaac)return e.monster==monsterId(68,1)?"LASERS TO THE SIDES AND BELOW / WATCH THE JUMPS":"WATCH THE LANDING / KEEP CLEAR OF EYES AND CREEP";
    return "KEEP MOVING / WATCH THE ATTACKS";
}
void Simulation::spawnCanyonBoss() {
    if(arena.profile.boss!=BossKind::Isaac)
        throw std::runtime_error("Custom DeathWard bosses are retired; a supported boss is required");
    if(!spawnMonster(arena.profile.bossMonster,arena.rooms[size_t(room)].bossSpawn,0,-1,arena.profile.bossForm))
        throw std::runtime_error("Configured boss cannot fit its complete encounter in this arena");
    flushMonsterSpawns(nullptr,6);
}
void Simulation::updateCanyonBoss(Enemy &e,float dt) {
    updateMonsterBoss(e,dt);
}
void Simulation::rewardCanyonBoss(const Enemy &enemy) {
    auto &progress=rooms[size_t(room)];
    const auto belongs=[&](EntityId source) {
        return source==enemy.id||(enemy.bossGroup&&std::any_of(enemies.begin(),enemies.end(),[&](const auto &body){return body.id==source&&body.bossGroup==enemy.bossGroup;}));
    };
    for(auto &p:projectiles)if(p.hostile&&belongs(p.context.sourceEntity)){p.alive=false;p.cancelled=true;}
    // Cancel queued attacks too. The death transition can occur before another
    // attack emitted in the same tick reaches the front of the event queue.
    std::erase_if(queue_,[&](const Event &e) {
        if(!belongs(e.context.sourceEntity)||(!e.hostile&&!e.playerDamageHostile))return false;
        auto it=chains.find(e.context.chainId);if(it!=chains.end()&&it->second.queued)--it->second.queued;
        return true;
    });
    clearHazards(true);
    for(auto &prop:arena.breakables)if(prop.room==room&&prop.kind==BreakableKind::PowderBarrel)prop.fuse=-1;
    if(!arena.profile.active()||progress.bossPaid)return; // Legacy Mine keeps its existing completion rewards.
    progress.bossPaid=true;
    if(hasSourceBoss(room)){checkpointNeeded=true;return;} // One collectible, no legacy money/dynamite payout.
    const auto &layout=arena.rooms[size_t(room)];
    const auto at=arena.rails?layout.reward:layout.center;
    moneyPickups.push_back({at,6+2*std::max(0,arena.profile.band),0,true});
    // Supply, never a required key or a healing-on-kill loop.
    const auto &hornfel=rooms[size_t(room)].hornfel;
    const int supply=content->hornfel(enemy.monster)?(hornfel&&hornfel->escaped?0:3):1;
    dynamite=std::min(MaxDynamite,dynamite+supply);
    checkpointNeeded=true;
}
} // namespace dw
