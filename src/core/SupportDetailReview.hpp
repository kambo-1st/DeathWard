#pragma once
#include "combat/Simulation.hpp"
namespace dw {
// Explicit CLI-only visual review in an ordinary generated shop. No normal run
// receives the extra beggar or demonstration coins, and no outcomes are forced.
inline void prepareSupportDetailReview(Simulation &s) {
    const int room=s.arena.shopRoom;
    if(room<0){s.announce("DETAIL REVIEW / No shop in this layout. Resize remains available.",15);return;}
    if(s.arena.rooms[size_t(room)].sourceShopTemplate!=0){
        s.announce("DETAIL REVIEW / This layout has no supported destroyable shopkeeper. Use seed 6 for the combined review.",20);return;
    }
    s.jumpDebug(room);
    const auto center=s.arena.rooms[size_t(room)].center;
    const auto start=s.player.position,wanted=add(center,{-4,0,4.5f});
    std::optional<Vector3> chosen;float best=1e20f;
    for(auto [x,z]:s.arena.floorCells) {
        Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
        if(s.arena.roomAt(p)!=room||s.arena.blocked(p,1.1f)||planarDistance(p,center)<4.5f||
           planarDistance(p,start)<1.4f||s.arena.path(start,p,.48f).empty())continue;
        const float score=planarDistance(p,wanted);if(score<best){best=score;chosen=p;}
    }
    if(!chosen){s.announce("DETAIL REVIEW / Shop too small for the extra miner. Resize remains available.",15);return;}
    CoinBeggar beggar;beggar.position=*chosen;beggar.room=room;beggar.rng=0x4d4f444c;
    s.coinBeggars.push_back(beggar);s.enterRoom(room);s.player.position=start;
    const auto viewStart=add(center,{0,0,3.9f});float startScore=1e20f;
    for(auto [x,z]:s.arena.floorCells) {
        Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
        if(s.arena.roomAt(p)!=room||s.arena.blocked(p,.6f)||planarDistance(p,*chosen)<1.8f||
           s.arena.path(start,p,.48f).empty())continue;
        const float score=planarDistance(p,viewStart);if(score<startScore){startScore=score;s.player.position=p;}
    }
    if(s.money()<20)s.moneyCollected+=20-s.money();
    s.announce("DETAIL REVIEW / 20 TEST COINS. Touch miner to donate. Place dynamite near miner or cart, then retreat. Retry restores both.",25);
}
}
