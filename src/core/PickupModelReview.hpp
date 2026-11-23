#pragma once
#include "combat/Simulation.hpp"
namespace dw {
// CLI-only, labelled loose-pickup fixture. Test injury makes both red hearts
// usable immediately; ordinary expedition starting health remains six units.
inline void preparePickupModelReview(Simulation &s){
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
    for(const auto offset:std::array<Vector3,8>{{{0,0,4},{-4,0,0},{-4,0,-4},{0,0,0},{0,0,-4},{0,0,-8},{4,0,0},{4,0,-4}}})
        if(!place(offset)){s.announce("PICKUP MODEL REVIEW / Complete fixture did not fit. Resize remains available; Retry repeats the review.",20);return;}
    // Isolate the seven labelled test actors from any ordinary entrance coins.
    std::erase_if(s.moneyPickups,[&](const auto &p){return s.arena.roomAt(p.position)==0;});
    s.player.position=used[0];s.player.hp=3;
    for(int i=0;i<2;++i){HeartPickup p;p.position=used[1+i];p.room=0;p.amount=i?1:2;p.sourceSubtype=i?2:1;p.placedInLayout=true;s.heartPickups.push_back(p);}
    for(int i=0;i<3;++i){MoneyPickup p{used[3+i],i==0?1:i==1?5:10};p.room=0;p.sourceSubtype=i+1;p.placedInLayout=true;s.moneyPickups.push_back(p);}
    for(int i=0;i<2;++i){OrdinaryBombPickup p;p.position=used[6+i];p.room=0;p.sourceSubtype=i+1;p.seed=0x0900+i;p.placedInLayout=true;p.timing.collectFrames=i?BombTiming::DoubleCollectFrames:BombTiming::SingleCollectFrames;s.bombPickups.push_back(p);}
    s.announce("TEST INJURY: 3/6 health / Walk over full + half hearts, 1/5/10 coins and single/double dynamite. B places dynamite; step away before it explodes. Retry resets the review.",30);
}
} // namespace dw
