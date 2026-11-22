#pragma once
#include "combat/Simulation.hpp"
namespace dw {
// Explicit CLI visual review. All six pickups use ordinary acquisition/effects.
inline void prepareFinalModelReview(Simulation &s){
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
    const std::array<Vector3,6> offsets{{{-5,0,0},{0,0,0},{5,0,0},{-5,0,-4},{0,0,-4},{5,0,-4}}};
    for(auto offset:offsets)if(!place(offset)){
        s.announce("ITEM MODEL REVIEW / No room for all six pickups. Resize remains available; Retry repeats the review.",15);return;
    }
    if(!player)return;
    if(!s.spawnTrinket(used[6],CancerKey,0x43524142,true)){
        s.announce("ITEM MODEL REVIEW / Trinket admission failed; no test collectibles placed.",15);return;
    }
    const std::array<int,5> items{{1,58,255,32,196}};
    for(size_t i=0;i<items.size();++i)s.machineCollectibles.push_back({used[i+1],0,items[i],items[i]==58?activeCapacity(BookOfShadowsKey):0});
    s.player.position=*player;
    s.announce("SIX TEST PICKUPS / Walk over each. Ward scroll uses your active-item key. Rabbit drops blue hearts. Crab is the held trinket. Retry resets the review.",25);
}
} // namespace dw
