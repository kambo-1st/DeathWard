#pragma once
#include "world/Dungeon.hpp"
#include "world/PedestalGeometry.hpp"

namespace dw {
// A resized clearing can contain the foot of a stair. The protected walk
// from its centre to doorApproach() then ends short of the actual slope.
// Check the remaining walk for solid props on either end of the crossing
// and on the additional north-facing and rotated lookout approaches.
inline bool obstructsCanyonLanding(const Arena &arena,int room,Box bounds) {
    if(!arena.isCanyonFloor()) return false;
    const auto &site=arena.rooms[room];
    if(site.center.y>1.f) return false;
    constexpr float clearance=pedestalGeometry::PlayerRadius+pedestalGeometry::ContactMargin;
    for(int id:site.passages) {
        const auto &link=arena.passages[id];
        const int low=link.rooms[0]==room?0:1;
        if(link.secret || arena.rooms[link.rooms[1-low]].center.y<=1.f) continue;
        const auto foot=arena.doorPosition(id,low);
        if(segmentBox(arena.doorApproach(id,low),foot,bounds,clearance).hit ||
           segmentBox(foot,arena.doorPosition(id,1-low),bounds,clearance).hit) return true;
    }
    return false;
}
} // namespace dw
