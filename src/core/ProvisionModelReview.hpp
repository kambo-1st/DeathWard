#pragma once
#include "combat/Simulation.hpp"
namespace dw {
// Explicit CLI fixture only. Ordinary pickup/use code owns all effects.
inline void prepareProvisionModelReview(Simulation &s){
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
    const auto player=place({0,0,4});
    const std::array<Vector3,7> offsets{{{-6,0,0},{-2,0,0},{2,0,0},{6,0,0},{-4,0,-4},{0,0,-4},{4,0,-4}}};
    const std::array<int,7> items{{22,23,24,26,119,135,45}};
    for(auto offset:offsets)if(!place(offset)){
        s.announce("ITEM MODEL REVIEW / No room for all seven pickups. Resize remains available; Retry repeats the review.",15);return;
    }
    if(!player)return;
    s.player.position=*player;
    for(size_t i=0;i<items.size();++i)s.machineCollectibles.push_back({used[i+1],0,items[i],items[i]==45?activeCapacity(YumHeartKey):0});
    s.announce("SEVEN TEST PICKUPS / Walk over each. IV Bag and Yum Heart use your active-item key; picking the other swaps them. Retry resets this review.",25);
}
} // namespace dw
