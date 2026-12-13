#include "combat/Simulation.hpp"
#include <stdexcept>
namespace dw {
void Simulation::setExtraDynamiteChance(double percent) {
    if(!std::isfinite(percent)||percent<0||percent>100)throw std::runtime_error("Extra dynamite chance must be between 0 and 100 percent");
    extraDynamiteChance=percent;checkpointNeeded=true;
}
void Simulation::resolveExtraDynamiteAward() {
    auto &progress=rooms.at(size_t(room));const auto &layout=arena.rooms.at(size_t(room));
    if(extraDynamiteChance<=0||progress.extraDynamiteAward||!progress.cleared||floor!=0||surveyTutorial||
       !arena.profile.active()||arena.theme!=MissionTheme::Canyon||layout.kind!=RoomKind::Combat||
       layout.story!=StoryRoom::None||debugScenario||progress.trapOnly||progress.plateObjective)return;
    // A separate room-local stream never advances generation, ordinary loot or AI
    // RNG. Fixed tag versions this policy. The chance and decision snapshot once.
    Random rng(seed_^0x44594e414d495445ULL^(uint64_t(room+1)*0x9e3779b97f4a7c15ULL));
    ExtraDynamiteAward a;a.chance=extraDynamiteChance;
    a.roll=double(rng.next()>>11)*0x1.0p-53*100.0;
    a.pickupSeed=uint32_t(rng.next())|1u;
    if(const auto&normal=progress.redHeartAward)
        a.normalBomb=bombClearRewards&&normal->variant==40&&sourceOrdinaryBombValue(normal->subtype)>0;
    a.pending=!a.normalBomb&&a.roll<a.chance;
    progress.extraDynamiteAward=a;checkpointNeeded=true;
    deliverExtraDynamiteAward();
}
void Simulation::deliverExtraDynamiteAward() {
    auto &a=rooms.at(size_t(room)).extraDynamiteAward;
    if(!a||!a->pending||a->delivered||dead||finished||bombPickups.size()>=1024)return;
    if(const auto&normal=rooms.at(size_t(room)).redHeartAward;normal&&normal->pending)return;
    const auto &site=arena.rooms.at(size_t(room));
    const auto safe=[&](Vector3 at){
        if(arena.roomAt(at)!=room||arena.blocked(at,.48f)||arena.path(player.position,at,.48f).empty())return false;
        for(int p:site.passages)for(auto box:arena.passages[size_t(p)].gates)if(sphereBox(at,1.3f,box))return false;
        for(const auto&p:bombPickups)if(planarDistance(at,p.position)<1.2f)return false;
        for(const auto&p:heartPickups)if(planarDistance(at,p.position)<1.2f)return false;
        for(const auto&p:moneyPickups)if(planarDistance(at,p.position)<1.2f)return false;
        for(const auto&p:keyPickups)if(planarDistance(at,p.position)<1.2f)return false;
        for(const auto&p:chests)if(planarDistance(at,p.position)<2.3f)return false;
        return true;
    };
    for(int ring=1;ring<=20;++ring)for(int z=-ring;z<=ring;++z)for(int x=-ring;x<=ring;++x){
        if(std::abs(x)!=ring&&std::abs(z)!=ring)continue;
        Vector3 at{site.center.x+x*1.35f,.85f,site.center.z+z*1.35f};
        if(!safe(at))continue;
        if(!spawnOrdinaryBomb(at,1,a->pickupSeed))return;
        bombPickups.back().developmentAddition=true;
        a->pending=false;a->delivered=true;checkpointNeeded=true;return;
    }
    // A full/blocked room retains this decision. Retrying never rolls another reward.
}
} // namespace dw
