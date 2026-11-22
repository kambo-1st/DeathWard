#pragma once
#include "combat/Simulation.hpp"
namespace dw {
// Explicit CLI-only presentation fixture in the real expedition. Ordinary
// generation never inserts this combination or grants these demonstration coins.
inline void prepareModelBatchReview(Simulation &s) {
    s.jumpDebug(0);const auto center=s.arena.rooms[0].center;std::vector<Vector3> used;
    const auto place=[&](Vector3 offset) {
        const auto desired=add(center,offset);std::optional<Vector3> best;float distanceBest=1e20f;
        for(float x=-6;x<=6;x+=.5f)for(float z=-6;z<=6;z+=.5f){auto at=add(center,{x,0,z});at.y=.85f;
            if(s.arena.roomAt(at)!=0||s.arena.blocked(at,1.f)||s.arena.path(center,at,.48f).empty())continue;
            if(std::any_of(used.begin(),used.end(),[&](auto p){return planarDistance(p,at)<3.2f;}))continue;
            const float d=planarDistance(at,desired);if(d<distanceBest){best=at;distanceBest=d;}
        }
        if(best)used.push_back(*best);
        return best;
    };
    const auto player=place({2,0,3}),horf=place({-3,0,-3}),charger=place({3,0,-3}),beggar=place({-3,0,3});
    if(!player||!horf||!charger||!beggar){s.announce("MODEL REVIEW / Entrance too small for the complete fixture. Map changes still applied; enlarge it to restore the review.",15);return;}
    for(auto [type,at]:std::array<std::pair<int,Vector3>,2>{{{12,*horf},{23,*charger}}}){
        auto id=s.spawnMonster(monsterId(type),at);if(!id)throw std::runtime_error("Model batch actor admission failed");s.findEnemy(id)->keeperSpawn=true;
    }
    CoinBeggar m;m.position=*beggar;m.room=0;m.rng=0x4d4f444c;s.coinBeggars.push_back(m);
    s.rooms[0].cleared=false;s.enterRoom(0);s.player.position=*player;s.roomClear=false;s.arena.sealRoom(0);
    if(s.money()<20)s.moneyCollected+=20-s.money();
    s.announce("MODEL REVIEW / Mounted gun, Cape buffalo Charger, seated miner. 20 test coins. Retry repeats this room.",18);
}
}
