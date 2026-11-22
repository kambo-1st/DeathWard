#pragma once
#include "combat/Simulation.hpp"
namespace dw {
// CLI-only visual check. Ordinary pickup acquisition owns every item effect;
// no collectible, health, dynamite or money is granted at fixture creation.
inline void prepareSupplyModelReview(Simulation &s){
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
    const auto player=place({0,0,3}),box=place({-3,0,0}),bottle=place({0,0,-3}),sale=place({3,0,0});
    if(!player||!box||!bottle||!sale){s.announce("ITEM MODEL REVIEW / No room for all test pickups. Resize remains available; Retry repeats the review.",15);return;}
    s.player.position=*player;
    s.machineCollectibles.push_back({*box,0,250});s.machineCollectibles.push_back({*bottle,0,25});s.machineCollectibles.push_back({*sale,0,64});
    s.announce("TEST PICKUPS / TNT box: future dynamite pickups double. Tonic: health up. Register: shop discount. Walk over each; Retry resets the review.",25);
}
} // namespace dw
