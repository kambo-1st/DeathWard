#include "combat/Simulation.hpp"
#include "combat/PlayerHurt.hpp"
namespace dw {
void Simulation::updateSacrifice() {
    if(room!=arena.sacrificeRoom||room<0)return;
    const auto at=arena.rooms[size_t(room)].center;
    auto &state=sacrificeState;
    // The resolved identity remains owned by the room until queue admission.
    if(state.pendingPenny&&pendingBloodRewards.size()<1024) {
        pendingBloodRewards.push_back({at,room,0,1,0,state.pendingPenny,20});
        state.pendingPenny=0;checkpointNeeded=true;
    }
    if(state.pendingPenny||state.offerings>=EnabledSacrificeOfferings||!sacrificeTuning.enabled||dead||finished||
       player.totalHealth()<=0||godMode||bookProtectionRemaining>1e-7||player.dodge>0||player.hurt>1e-6f||
       rewardOpen||shopOpen||letterOpen||storyOpen!=StoryRoom::None||floorExitRequested||
       planarDistance(player.position,at)>=SacrificeContactRadius+.48f)return;
    if(sacrificeTuning.healthCost>0&&!takeHeartDamage(float(sacrificeTuning.healthCost),false,{},false))return;
    // Zero cost still observes the ordinary cooldown: it cannot repeatedly pay per render frame.
    if(sacrificeTuning.healthCost==0)player.hurt=sourcePlayerHurtCounter(2)/60.f;
    ++state.offerings;state.pendingPenny=sourceEarlySacrifice(state.rng);checkpointNeeded=true;
    announce(state.offerings==EnabledSacrificeOfferings?"SACRIFICE / Two offerings complete. Later offerings are not available yet.":
        (state.pendingPenny?"SACRIFICE / A penny answers.":"SACRIFICE / No answer."),5);
}
}
