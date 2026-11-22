#pragma once
#include "combat/Simulation.hpp"
namespace dw {
// CLI-only handoff: two ordinary collectible pickups and two labelled test
// attack helpers. The existing producer allocates IDs/damage; health is retained.
inline void prepareFlyModelReview(Simulation &s){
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
    const auto player=place({0,0,3}),eye=place({-3,0,0}),halo=place({3,0,0});
    if(!player||!eye||!halo){s.announce("FLY MODEL REVIEW / No room for test pickups. Resize remains available; Retry repeats the review.",15);return;}
    s.player.position=*player;s.machineCollectibles.push_back({*eye,0,55});s.machineCollectibles.push_back({*halo,0,10});
    const int rotten=s.player.rottenHearts;s.player.rottenHearts=1;s.refillRottenHeartFlies();s.player.rottenHearts=rotten;
    s.announce("TEST PICKUPS / Eye lamp: backward shots. Mint bees: defensive orbiters. Two blue attack helpers supplied. Retry resets the review.",25);
}
} // namespace dw
