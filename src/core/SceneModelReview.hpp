#pragma once
#include "combat/Simulation.hpp"

namespace dw {
// CLI-only review: keep a generated treasure pedestal, and supply two unlit
// carry/throw bombs through the existing supplier factory. No ordinary spawn
// pool, reward, inventory, health or fuse setting is changed.
inline void prepareSceneModelReview(Simulation &s){
    int room=-1;
    for(int i=0;i<s.arena.roomCount();++i)if(s.hasSourceTreasure(i)&&!s.hasSourceBoss(i)&&s.rewardAvailable(i)){room=i;break;}
    if(room<0){s.announce("SCENE MODEL REVIEW / No treasure pedestal on this floor. Resize remains available.",20);return;}
    s.jumpDebug(room);const auto pedestal=s.rewardPosition(room);
    std::vector<Vector3> positions;
    for(auto offset:std::array<Vector3,3>{{{-5,0,-3},{5,0,-3},{0,0,5}}}){
        std::optional<Vector3> best;float score=1e20f;
        for(auto [x,z]:s.arena.floorCells){Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
            if(s.arena.roomAt(p)!=room||s.arena.blocked(p,.8f)||planarDistance(p,pedestal)<3||
               s.arena.path(s.player.position,p,.48f).empty())continue;
            if(std::any_of(positions.begin(),positions.end(),[&](auto q){return planarDistance(p,q)<4;}))continue;
            const auto d=planarDistance(p,add(pedestal,offset));if(d<score){best=p;score=d;}
        }
        if(!best){s.announce("SCENE MODEL REVIEW / Bomb fixture did not fit. Resize remains available; Retry repeats the review.",20);return;}
        positions.push_back(*best);
    }
    s.player.position=positions[2];std::vector<EntityId> suppliers;
    const size_t first=s.suppliedBombs.size();
    for(int i=0;i<2;++i){auto id=s.spawnMonster(monsterId(809),positions[size_t(i)]);if(id)suppliers.push_back(id);}
    s.step({}); // Actual existing supplier creation, with allocated actor IDs.
    std::erase_if(s.enemies,[&](const auto &e){return std::find(suppliers.begin(),suppliers.end(),e.id)!=suppliers.end();});
    for(size_t i=first;i<s.suppliedBombs.size();++i)s.suppliedBombs[i].supplier=0;
    s.announce("MODEL TEST / Stump: walk to collect its normal reward. TEST BUNDLES: walk over one, then fire to throw or PLACE to put it down. The fuse starts on pickup! Retry resets.",35);
}
} // namespace dw
