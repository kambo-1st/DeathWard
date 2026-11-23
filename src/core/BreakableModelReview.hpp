#pragma once
#include "combat/Simulation.hpp"

namespace dw {
inline constexpr uint64_t BreakableModelReviewId=0x4d4f44454c0800ULL;
// CLI-only fixture in the entrance room. Existing Simulation code owns shots,
// blasts, rewards and persistence. No resources, immunity or effects are granted.
inline void prepareBreakableModelReview(Simulation &s) {
    s.jumpDebug(0);
    const auto center=s.arena.rooms[0].center;
    std::vector<Vector3> used;
    const auto place=[&](Vector3 offset,float radius) {
        std::optional<Vector3> best;float score=1e20f;
        for(auto [x,z]:s.arena.floorCells) {
            Vector3 at{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
            if(s.arena.roomAt(at)!=0||s.arena.blocked(at,radius)||s.arena.path(center,at,.48f).empty())continue;
            if(std::any_of(used.begin(),used.end(),[&](auto p){return planarDistance(p,at)<5.f;}))continue;
            // Leave existing doorway approaches clear even in small rooms.
            bool door=false;
            for(int link:s.arena.rooms[0].passages) {
                const auto &passage=s.arena.passages[size_t(link)];
                if(planarDistance(at,s.arena.doorApproach(link,passage.rooms[0]==0?0:1))<3)door=true;
            }
            if(door)continue;
            const float distance=planarDistance(at,add(center,offset));
            if(distance<score){best=at;score=distance;}
        }
        if(best)used.push_back(*best);
        return best;
    };
    const auto player=place({0,0,4},.6f),pot=place({-5,0,-3},1.2f),tnt=place({0,0,-3},1.2f),barrel=place({5,0,-3},1.2f);
    if(!player||!pot||!tnt||!barrel) {
        s.announce("PROP MODEL REVIEW / No room for all three test props. Resize remains available; Retry repeats the review.",20);return;
    }
    const auto original=s.arena.breakables;
    const std::array<Vector3,3> points{{*pot,*tnt,*barrel}};
    const std::array<BreakableKind,3> kinds{{BreakableKind::BasementAltRock,BreakableKind::SourceTnt,BreakableKind::PowderBarrel}};
    for(size_t i=0;i<3;++i) {
        Breakable p;p.id=BreakableModelReviewId+i;p.room=0;p.kind=kinds[i];p.rewardPosition=points[i];
        const float half=i==2?.6f:.55f,height=i==2?1.5f:1.35f;
        p.bounds={{points[i].x-half,0,points[i].z-half},{points[i].x+half,height,points[i].z+half}};
        p.health=p.initialHealth=i==1?4:i==2?30:1;p.lootSeed=0x0800+i;p.paid=i!=2;
        s.arena.breakables.push_back(p);
    }
    s.arena.rebuildWalls();
    bool reachable=!s.arena.blocked(*player,.48f);
    for(auto at:points) {
        bool access=false;
        for(Vector3 direction:std::array<Vector3,4>{{{1,0,0},{-1,0,0},{0,0,1},{0,0,-1}}}) {
            const auto approach=add(at,mul(direction,1.5f));
            access|=!s.arena.blocked(approach,.48f)&&!s.arena.path(*player,approach,.48f).empty();
        }
        reachable&=access;
    }
    if(!reachable) {
        s.arena.breakables=original;s.arena.rebuildWalls();
        s.announce("PROP MODEL REVIEW / Complete fixture did not fit. Resize remains available; Retry repeats the review.",20);return;
    }
    s.player.position=*player;
    s.announce("TEST PROPS / Clay pot: dynamite only. TNT box and red barrel: shoot or bomb, then retreat. Retry resets all three.",25);
}
} // namespace dw
