#pragma once
#include "combat/Simulation.hpp"
namespace dw {
inline constexpr uint32_t MedicineModelReviewSeed=0x4d4f1000;
// CLI-only supplied actors. Normal health/inventory and the expedition's
// shuffled unknown pill effects stay intact. Poop is not changed or injected.
inline void prepareMedicineModelReview(Simulation &s){
    s.jumpDebug(0);const auto center=s.arena.rooms[0].center;std::vector<Vector3> used;
    const auto place=[&](Vector3 offset){
        std::optional<Vector3> best;float score=1e20f;
        for(auto [x,z]:s.arena.floorCells){Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
            if(s.arena.roomAt(p)!=0||s.arena.blocked(p,.8f)||s.arena.path(center,p,.48f).empty())continue;
            if(std::any_of(used.begin(),used.end(),[&](auto v){return planarDistance(v,p)<3.f;}))continue;
            const float d=planarDistance(p,add(center,offset));if(d<score){best=p;score=d;}
        }
        if(best)used.push_back(*best);
        return best;
    };
    for(const auto offset:std::array<Vector3,5>{{{0,0,4},{-4,0,0},{0,0,-4},{4,0,0},{4,0,-4}}})
        if(!place(offset)){s.announce("MEDICINE MODEL REVIEW / Complete fixture did not fit. Resize remains available; Retry repeats the review.",20);return;}
    const auto original=s.pillPickups;
    const std::array<int,4> colors{{2,5,10,TemperanceCard}};
    for(size_t i=0;i<colors.size();++i)if(!s.spawnPill(used[i+1],colors[i],MedicineModelReviewSeed+uint32_t(i),true)){
        s.pillPickups=original;s.announce("MEDICINE MODEL REVIEW / Pickups unavailable; Retry repeats the review.",20);return;
    }
    s.player.position=used[0];
    s.announce(std::string("TEST PICKUPS / Flasks keep unknown pill effects. Walk over one; ")+s.pillTuning.useKey()+" uses, "+s.pillTuning.dropKey()+" drops. Temperance creates the existing blood machine. Retry resets the review.",30);
}
} // namespace dw
