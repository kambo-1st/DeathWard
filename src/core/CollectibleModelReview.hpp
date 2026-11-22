#pragma once
#include "combat/Simulation.hpp"
namespace dw {
// Explicit visual review only. Three test pickups use ordinary acquisition;
// no item, stat bonus or currency is granted until the player collects them.
inline void prepareCollectibleModelReview(Simulation &s){
    s.jumpDebug(0);const auto center=s.arena.rooms[0].center;std::vector<Vector3> used;
    const auto place=[&](Vector3 offset){
        const auto wanted=add(center,offset);std::optional<Vector3> best;float score=1e20f;
        for(auto [x,z]:s.arena.floorCells){Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
            if(s.arena.roomAt(p)!=0||s.arena.blocked(p,.8f)||s.arena.path(center,p,.48f).empty())continue;
            if(std::any_of(used.begin(),used.end(),[&](auto v){return planarDistance(v,p)<3.f;}))continue;
            const float d=planarDistance(p,wanted);if(d<score){best=p;score=d;}
        }
        if(best)used.push_back(*best);
        return best;
    };
    const auto player=place({0,0,3}),purse=place({-3,0,0}),rope=place({0,0,-3}),skull=place({3,0,0});
    if(!player||!purse||!rope||!skull){s.announce("ITEM MODEL REVIEW / No room for all test pickups. Resize remains available; Retry repeats the review.",15);return;}
    if(!s.spawnTrinket(*rope,WhipWormKey,0x524f5045,true)){s.announce("ITEM MODEL REVIEW / Trinket admission failed; no test collectibles placed.",15);return;}
    s.machineCollectibles.push_back({*purse,0,195});s.machineCollectibles.push_back({*skull,0,4});
    s.player.position=*player;
    s.announce("TEST PICKUPS / Case: four pills. Rope: Shot Speed. Skull: Damage. Walk over each; Retry resets the review.",20);
}
} // namespace dw
