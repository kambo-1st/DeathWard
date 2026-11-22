#pragma once
#include "combat/Simulation.hpp"
#include "world/SourceSecretRoom.hpp"
namespace dw {
// CLI-only handoff: use the generated secret-room keeper and normal machine /
// familiar producers. No ordinary expedition receives this test item or machine.
inline void prepareSupportModelReview(Simulation &s){
    const int room=s.arena.secretRoom;
    if(room<0||s.arena.rooms[size_t(room)].sourceSecretTemplate!=8){s.announce("MODEL REVIEW / No compatible secret room. Map settings remain available; Retry restores the review when a room fits.",15);return;}
    // Direct review access also opens the existing mine, so leaving/revisiting
    // uses its normal portal instead of trapping the player behind a hidden gate.
    for(int link:s.arena.rooms[size_t(room)].passages)if(s.arena.passages[size_t(link)].secret)s.arena.passages[size_t(link)].discovered=true;
    s.arena.rebuildWalls();
    s.jumpDebug(room);
    const auto center=s.arena.rooms[size_t(room)].center;
    std::vector<Vector3> places;
    for(auto [x,z]:s.arena.floorCells){Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
        if(s.arena.roomAt(p)==room&&!s.arena.blocked(p,1.2f)&&!s.arena.path(s.player.position,p,.48f).empty())places.push_back(p);
    }
    const auto wanted=add(center,{3,0,0});
    std::sort(places.begin(),places.end(),[&](auto a,auto b){return planarDistance(a,wanted)<planarDistance(b,wanted);});
    bool born=false;
    for(auto p:places)if(s.spawnBloodMachine(p,0x424c4f44U)){born=true;break;}
    if(!born){s.announce("MODEL REVIEW / No room for the complete fixture. Resize remains available; Retry restores the review.",15);return;}
    s.grant({"isaac",ItemKind::Collectible,8});
    s.step({}); // Instantiate the familiar through its normal producer.
    s.announce("MODEL REVIEW / Test eagle granted. Shoot to see it fire; touch the pump to trade health; bomb the coffin. Retry resets all three.",20);
}
} // namespace dw
