#include "world/Dungeon.hpp"
#include "world/CanyonAppearance.hpp"

namespace dw {
namespace {
// Only the gate can enter the wall. Test both steel rails, the ends of the
// wooden ties and the cart centre against the original displaced facets.
// The shorter chord of a bend is never substituted for its six segments.
bool clearTrack(const CanyonAppearance &basin,const RailNetwork &yard) {
    constexpr float mouth=1.5f;
    for(const auto &path:yard.paths) {
        if(path.length()<=2*mouth)return false;
        for(size_t i=1;i<path.points.size();++i) {
            const float begin=std::max(path.distances[i-1],mouth);
            const float end=std::min(path.distances[i],path.length()-mouth);
            if(end<=begin)continue;
            const auto direction=unit(sub(path.points[i],path.points[i-1]));
            const Vector3 side{-direction.z,0,direction.x};
            auto a=add(path.points[i-1],mul(direction,begin-path.distances[i-1]));
            auto b=sub(path.points[i],mul(direction,path.distances[i]-end));
            a.y=b.y=.05f; // tie centre, below the rail crown
            for(float offset:{0.f,-.77f,.77f,-.55f,.55f}) {
                const auto v=mul(side,offset);
                if(basin.trace(add(a,v),add(b,v)).hit)return false;
            }
        }
    }
    return true;
}

RailNetwork fitYard(const Arena &arena,const RailLayout &layout,const Box &bounds) {
    auto yard=RailNetwork::fit(layout,bounds);
    if(!arena.isCanyonJunction())return yard;
    const auto &basin=*arena.canyon->basin();
    if(clearTrack(basin,yard))return yard;

    // Fit the rectangular layout inside the curved basin. Keep the centre,
    // proportions and route topology. Shrink the authored grid together in
    // small steps only when it intersects the rim. No survey or RNG edits.
    const auto centre=mul(add(bounds.min,bounds.max),.5f);
    const auto half=mul(horizontal(sub(bounds.max,bounds.min)),.5f);
    for(int steps=39;steps>0;--steps) {
        const auto edge=mul(half,float(steps)/40);
        Box inset{{centre.x-edge.x,bounds.min.y,centre.z-edge.z},
                  {centre.x+edge.x,bounds.max.y,centre.z+edge.z}};
        yard=RailNetwork::fit(layout,inset);
        if(clearTrack(basin,yard))return yard;
    }
    throw std::runtime_error("No clear rail footprint in the canyon boss room");
}
} // namespace
void Arena::prepareRailArena(int index) {
    if(!profile.bossRails)return;
    if(index<0)index=roomCount()-1;
    auto &room=rooms.at(size_t(index));const auto &layout=*profile.bossRails;
    rails=fitYard(*this,layout,room.bounds);
    // Only the legacy height field is flattened for a rectangular yard.
    // The survey mesh and its floorCells are immutable on generated floors.
    // Collision checks already consult rails->pits and live breakables.
    const bool flatten=canyon&&!isCanyonJunction();
    if(flatten)for(int z=0;z<canyon->depth;++z)for(int x=0;x<canyon->width;++x) {
        auto p=canyon->vertex(x,z);const auto &b=room.bounds;
        if(p.x<b.min.x-2||p.x>b.max.x+2||p.z<b.min.z-2||p.z>b.max.z+2)continue;
        float height=0;
        for(const auto &pit:rails->pits)if(p.x>pit.min.x+.15f&&p.x<pit.max.x-.15f&&p.z>pit.min.z+.15f&&p.z<pit.max.z-.15f){height=-2.4f;break;}
        const auto at=size_t(z*canyon->width+x);canyon->heights[at]=height;
        if(canyon->boundaryHeights.size()==canyon->heights.size())canyon->boundaryHeights[at]=height;
    }
    std::erase_if(breakables,[&](const auto &b){return b.room==index;});
    for(const auto &[x,z]:layout.rockCells) {
        const Vector3 c{rails->bounds.min.x+(x+.5f)*rails->cellSize.x,0,rails->bounds.min.z+(z+.5f)*rails->cellSize.z};
        // Rocks remain destructible and never occupy a cart's authored track.
        if(std::any_of(layout.cells.begin(),layout.cells.end(),[&](const auto &r){return r.x==x&&r.z==z;}))continue;
        Breakable b;b.id=0x5241494c0000ULL+breakables.size();b.room=index;b.paid=true;
        b.kind=BreakableKind::CrackedRock;b.bounds={sub(c,{rails->cellSize.x*.32f,0,rails->cellSize.z*.32f}),add(c,{rails->cellSize.x*.32f,1.5f,rails->cellSize.z*.32f})};
        b.rewardPosition=add(c,{0,.85f,0});breakables.push_back(b);
    }
    rebuildWalls();
    // buildCanyon derived navigation from the earlier irregular basin. Refresh
    // the authored footprint after flattening it: visible, walkable corners
    // must also exist in the grid used by player and fleeing-boss pathfinding.
    if(flatten)for(int x=int(std::floor(room.bounds.min.x/FloorTile));x<int(std::ceil(room.bounds.max.x/FloorTile));++x)
        for(int z=int(std::floor(room.bounds.min.z/FloorTile));z<int(std::ceil(room.bounds.max.z/FloorTile));++z) {
            const Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
            if(!blocked(p,0))floorCells.insert({x,z});else floorCells.erase({x,z});
        }
    // Gameplay passage mouths are independent of rail doors. Reserve their
    // existing approaches rather than placing an exit/reward inside a pit.
    auto safe=[&](Vector3 preferred) {
        preferred.y=.85f;
        if(!blocked(preferred,.7f)&&!path(room.entry,preferred,.48f).empty())return preferred;
        for(int ring=1;ring<=20;++ring)for(int n=0;n<32;++n) {
            auto p=add(preferred,rotateY({float(ring),0,0},float(n)*Pi/16));
            if(p.x<room.bounds.min.x+1||p.x>room.bounds.max.x-1||p.z<room.bounds.min.z+1||p.z>room.bounds.max.z-1)continue;
            if(!blocked(p,.7f)&&!path(room.entry,p,.48f).empty())return p;
        }
        return room.entry;
    };
    room.bossSpawn=safe(room.center);room.reward=safe(room.reward);room.objective=safe(room.objective);
    room.exit=safe(room.exit);if(index==roomCount()-1)exit=room.exit;
}
} // namespace dw
