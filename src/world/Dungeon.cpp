#include "world/plateau/Surface.hpp"
#include "world/SourceRecordedShop.hpp"
#include "world/Dungeon.hpp"
#include "world/FlightNavigation.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/CanyonEncounter.hpp"
#include "world/SourceSecretRoom.hpp"
#include "world/MinePortalGeometry.hpp"
#include "world/SourceTreasureStock.hpp"
#include "world/SourceHeartRockRoom.hpp"
#include "world/SourceRoomSelection.hpp"
#include "world/ShopCartGeometry.hpp"
#include "world/PedestalGeometry.hpp"
#include "world/SourceCombatRoom.hpp"
#include <map>
#include <queue>

namespace dw {
namespace {
bool inside(Vector3 p, Box box, float inset = 0) {
    return p.x >= box.min.x + inset && p.x <= box.max.x - inset && p.z >= box.min.z + inset &&
           p.z <= box.max.z - inset;
}
Vector3 cellCenter(FloorCell c) {
    return {(float(c.first) + 0.5f) * FloorTile, 0.85f, (float(c.second) + 0.5f) * FloorTile};
}
// Compress adjacent tiles into strips for rendering; all collision walls come from the same tiles.
std::vector<Box> strips(const std::set<FloorCell> &cells) {
    std::map<int, std::vector<int>> rows;
    for (auto [x, z] : cells)
        rows[z].push_back(x);
    std::vector<Box> result;
    for (const auto &[z, xs] : rows) {
        int first = xs.front(), last = first;
        auto emit = [&] {
            result.push_back({{float(first) * FloorTile, -0.4f, float(z) * FloorTile},
                              {float(last + 1) * FloorTile, 0, float(z + 1) * FloorTile}});
        };
        for (size_t i = 1; i < xs.size(); ++i) {
            if (xs[i] != last + 1) {
                emit();
                first = xs[i];
            }
            last = xs[i];
        }
        emit();
    }
    return result;
}
bool connectedFloor(const Arena &arena, Box bounds, float radius) {
    std::set<FloorCell> walkable;
    std::vector<Box> localWalls;
    for (auto wall : arena.walls)
        if (wall.max.x >= bounds.min.x - 2 && wall.min.x <= bounds.max.x + 2 &&
            wall.max.z >= bounds.min.z - 2 && wall.min.z <= bounds.max.z + 2)
            localWalls.push_back(wall);
    auto clear = [&](Vector3 a, Vector3 b) {
        for (auto wall : localWalls)
            if (segmentBox(a, b, wall, radius).hit)
                return false;
        return true;
    };
    for (int x = int(bounds.min.x / FloorTile); x < int(bounds.max.x / FloorTile); ++x)
        for (int z = int(bounds.min.z / FloorTile); z < int(bounds.max.z / FloorTile); ++z) {
            FloorCell cell{x, z};
            if (!arena.floorCells.contains(cell))
                continue;
            auto p = cellCenter(cell);
            bool blocked = false;
            for (auto wall : localWalls)
                blocked = blocked || sphereBox(p, radius, wall);
            if (!blocked)
                walkable.insert(cell);
        }
    if (walkable.empty())
        return false;
    std::set<FloorCell> reached{*walkable.begin()};
    std::queue<FloorCell> frontier;
    frontier.push(*walkable.begin());
    while (!frontier.empty()) {
        auto cell = frontier.front();
        frontier.pop();
        for (auto [dx, dz] : {FloorCell{0, -1}, FloorCell{1, 0}, FloorCell{0, 1}, FloorCell{-1, 0}}) {
            FloorCell next{cell.first + dx, cell.second + dz};
            if (walkable.contains(next) && !reached.contains(next) &&
                clear(cellCenter(cell), cellCenter(next))) {
                reached.insert(next);
                frontier.push(next);
            }
        }
    }
    return reached.size() == walkable.size();
}
} // namespace

Arena::Arena(uint64_t seed, MissionTheme missionTheme, bool canyonRiver, bool tutorial, StoryRoom story,
             int requestedRooms, FloorDimensions dimensions, FloorProfile floorProfile, bool sourceCombatRoom,int roomHeartLayouts,bool requestedRoomLocks,int propLayouts,int treasurePool,bool recordedShop,bool secretRooms,bool superSecretRooms,bool sacrificeRooms,bool sourceFloorContents)
    : visualSeed(seed), theme(missionTheme), profile(floorProfile) {
    if(roomHeartLayouts<0||roomHeartLayouts>2)throw std::invalid_argument("Invalid room-heart layout mode");
    if(dimensions.minHalfTiles<5||dimensions.maxHalfTiles<dimensions.minHalfTiles||dimensions.maxHalfTiles>10||
       dimensions.minGapTiles<4||dimensions.maxGapTiles<dimensions.minGapTiles||dimensions.maxGapTiles>16)
        throw std::invalid_argument("Invalid floor dimensions");
    if(!std::isfinite(dimensions.routeLengthScale)||dimensions.routeLengthScale<.25f||dimensions.routeLengthScale>2)
        throw std::invalid_argument("Route length must be between 25% and 200%");
    if(!std::isfinite(dimensions.roomSizeScale)||dimensions.roomSizeScale<.75f||dimensions.roomSizeScale>1.5f)
        throw std::invalid_argument("Room size must be between 75% and 150%");
    if (dimensions.canyonJunction) {
        if (theme != MissionTheme::Canyon || tutorial!=(dimensions.canyonRooms==5) ||
            (story!=StoryRoom::None && !dimensions.canyonRooms))
            throw std::invalid_argument("Invalid canyon mission layout");
        buildCanyonJunction(*this, dimensions,!tutorial&&secretRooms&&profile.floor==0,!tutorial&&superSecretRooms&&profile.floor==0,canyonRiver);
        if (!dimensions.canyonRooms) return;
        if(story!=StoryRoom::None) {
            // Evidence must be accessible without opening a mine or spending
            // a key. The final Dry Creek clue belongs in the guardian room.
            int chosen=roomCount()-1;
            if(story!=StoryRoom::DryCreek && story!=StoryRoom::SignalMast) {
                std::vector<int> sites;
                for(int i=1;i<roomCount()-1;++i) {
                    const auto &r=rooms[size_t(i)];
                    if(r.kind==RoomKind::Combat && !r.secret && !r.superSecret && r.center.y<2.85f)
                        sites.push_back(i);
                }
                if(sites.empty())throw std::runtime_error("No public clearing for the evidence");
                Random placement(seed^0x53544f5259524f4fULL);
                const auto first=placement.bounded(uint32_t(sites.size()));
                const auto attempt=story==StoryRoom::BlindBend?dimensions.bendAttempt:0;
                if(attempt>=sites.size())
                    throw std::runtime_error("No safe Blind Bend placement on floor seed "+std::to_string(seed));
                chosen=sites[(first+attempt)%sites.size()];
            }
            rooms[size_t(chosen)].story=story;
        }
        if(profile.active()&&profile.floor>0)allocateServices();
    }
    if (!dimensions.canyonRooms) {
    Random layout(seed ^ 0x4c41594f55544d31ULL);
    std::set<std::pair<int, int>> usedSizes;
    const auto graph = generateRoomGraph(seed,tutorial,requestedRooms,
        theme==MissionTheme::Canyon&&profile.active());
    rooms.resize(graph.cells.size());
    const int powerRooms = graph.powerRooms;
    if(!tutorial)rooms.back().kind = RoomKind::Boss;
    for (int i = 0; i < powerRooms; ++i)
        rooms[size_t(roomCount() - 2 - i)].kind = RoomKind::Power;
    auto shuffle = [&](auto &values) {
        for (size_t i = values.size(); i > 1; --i)
            std::swap(values[i - 1], values[layout.bounded(uint32_t(i))]);
    };
    for (auto edge : graph.links) {
        Passage passage;
        passage.rooms = edge;
        passage.locked = rooms[size_t(edge[0])].kind != RoomKind::Combat ||
                         rooms[size_t(edge[1])].kind != RoomKind::Combat;
        if(profile.active())passage.locked=rooms[size_t(edge[0])].kind==RoomKind::Power||
            rooms[size_t(edge[1])].kind==RoomKind::Power;
        const int index = int(passages.size());
        passages.push_back(passage);
        rooms[size_t(edge[0])].passages.push_back(index);
        rooms[size_t(edge[1])].passages.push_back(index);
    }
    if(profile.bossRails&&!rooms.back().passages.empty()) {
        const auto &p=passages[size_t(rooms.back().passages.front())];
        const int parent=p.rooms[0]==roomCount()-1?p.rooms[1]:p.rooms[0];
        const auto a=graph.cells.back(),b=graph.cells[size_t(parent)];
        const auto side=b.first<a.first?RailSide::West:b.first>a.first?RailSide::East:b.second<a.second?RailSide::North:RailSide::South;
        if(profile.bossRails->closedEntrances&(1u<<unsigned(side)))
            profile.bossRails=std::make_shared<RailLayout>(profile.bossRails->reversed());
    }
    // Unequal row/column spacing changes corridor lengths while keeping crossings
    // impossible: a corridor only joins neighboring occupied cells of the graph.
    auto axis = [&](bool xAxis) {
        int low = 0, high = 0;
        for (auto cell : graph.cells) {
            const int value = xAxis ? cell.first : cell.second;
            low = std::min(low, value);
            high = std::max(high, value);
        }
        std::map<int, int> positions{{0, 0}};
        for (int i = 1; i <= high; ++i)
            positions[i] = positions[i - 1] + 24 + 2 * int(layout.bounded(5));
        for (int i = -1; i >= low; --i)
            positions[i] = positions[i + 1] - 24 - 2 * int(layout.bounded(5));
        return positions;
    };
    const auto xs = axis(true), zs = axis(false);
    for (int i = 0; i < roomCount(); ++i) {
        auto &room = rooms[size_t(i)];
        const auto cell = graph.cells[size_t(i)];
        const int cx = xs.at(cell.first), cz = zs.at(cell.second);
        room.center = {float(cx) * FloorTile, 0.85f, float(cz) * FloorTile};
        int halfX, halfZ;
        const bool small=dimensions.smallerRooms;
        const bool boss=room.kind==RoomKind::Boss;
        const int minimum=profile.active()&&boss?8:small?(boss?8:dimensions.minHalfTiles):6;
        const int maximum=small?(boss?10:dimensions.maxHalfTiles):10;
        if(small||profile.active()) {
            bool available=false;
            for(int x=minimum;x<=maximum;++x)for(int z=minimum;z<=maximum;++z)
                available=available||!usedSizes.contains({x,z});
            // Compact rooms and the narrower modern boss size pool can exhaust
            // their pairs. Start a fresh cycle rather than retrying forever.
            if(!available)
                for(int x=minimum;x<=maximum;++x)for(int z=minimum;z<=maximum;++z)usedSizes.erase({x,z});
        }
        do {
            halfX = minimum + int(layout.bounded(uint32_t(maximum-minimum+1)));
            halfZ = minimum + int(layout.bounded(uint32_t(maximum-minimum+1)));
        } while (!usedSizes.insert({halfX, halfZ}).second);
        if(boss&&profile.doubleBossRoom) {
            if(seed&1)halfX*=2;else halfZ*=2;
        }
        if(boss&&profile.bossRails){halfX=profile.bossRails->width;halfZ=profile.bossRails->height;}
        float envelopeHalfX=float(halfX),envelopeHalfZ=float(halfZ);
        if(!boss) {
            envelopeHalfX=std::max(5.f,halfX*dimensions.roomSizeScale);
            envelopeHalfZ=std::max(5.f,halfZ*dimensions.roomSizeScale);
            // Canyon basins already accept continuous dimensions. Keep fine
            // edits here; the mine's tile floor still needs integer half-spans.
            halfX=std::max(5,int(std::lround(envelopeHalfX)));
            halfZ=std::max(5,int(std::lround(envelopeHalfZ)));
            if(theme!=MissionTheme::Canyon){envelopeHalfX=float(halfX);envelopeHalfZ=float(halfZ);}
        }
        room.bounds = {
            {room.center.x - envelopeHalfX * FloorTile, 0, room.center.z - envelopeHalfZ * FloorTile},
            {room.center.x + envelopeHalfX * FloorTile, 3, room.center.z + envelopeHalfZ * FloorTile}};
        // Cycle a seeded sequence of footprints so every expedition has visible shape variety.
        room.shape = profile.active() && boss ? 1 : (int(seed % 4) + i) % 4;
        if(boss&&profile.bossRails)room.shape=0;
        const bool mirrorX = layout.bounded(2), mirrorZ = layout.bounded(2);
        std::set<FloorCell> local;
        for (int x = -halfX; x < halfX; ++x)
            for (int z = -halfZ; z < halfZ; ++z) {
                const int ax = std::min(x + halfX, halfX - 1 - x);
                const int az = std::min(z + halfZ, halfZ - 1 - z);
                const float px = (float(x) + 0.5f) * (mirrorX ? -1 : 1);
                const float pz = (float(z) + 0.5f) * (mirrorZ ? -1 : 1);
                bool cut = room.shape == 1   ? ax < 2 && az < 2
                           : room.shape == 2 ? px > 1.5f && pz > 1.5f
                           : room.shape == 3 ? std::abs(px) > 3.5f && std::abs(pz) > 3.5f
                                             : false;
                if (!cut)
                    local.insert({cx + x, cz + z});
            }
        room.floors = strips(local);
        floorCells.insert(local.begin(), local.end());
        room.objective = room.center;
        // Objectives sit off the main axis in a seeded, walkable part of the room.
        std::vector<Vector3> sites;
        for (const auto &cell : local) {
            Vector3 p = cellCenter(cell);
            if (!inside(p, room.bounds, 3) || distance(p, room.center) < 5)
                continue;
            bool safe = true;
            for (int dx = -1; dx <= 1; ++dx)
                for (int dz = -1; dz <= 1; ++dz)
                    safe = safe && local.contains({cell.first + dx, cell.second + dz});
            if (safe)
                sites.push_back(p);
        }
        if (!sites.empty())
            room.objective = sites[layout.bounded(uint32_t(sites.size()))];
        room.bossSpawn = room.center;
    }
    const bool compactSpacing=dimensions.roomSizeScale!=1||dimensions.shorterCorridors||profile.doubleBossRoom||profile.bossRails;
    if(compactSpacing||dimensions.routeLengthScale!=1) {
        // Repack whole rows/columns after choosing each room's footprint. This
        // preserves the graph and cardinal entrances without crossing trails.
        // A separate stream leaves sizes, shapes and objectives unchanged in the
        // corridors-only trial. Larger boss envelopes retain the space they need.
        Random spacing(seed^0x434f525249444f52ULL);
        auto compactAxis=[&](bool xAxis) {
            std::map<int,int> extents;
            std::map<int,float> positions{{0,0}};
            for(size_t i=0;i<rooms.size();++i) {
                const auto &r=rooms[i];const auto cell=graph.cells[i];
                const int coordinate=xAxis?cell.first:cell.second;
                const float width=xAxis?r.bounds.max.x-r.bounds.min.x:r.bounds.max.z-r.bounds.min.z;
                extents[coordinate]=std::max(extents[coordinate],int(std::lround(width/(2*FloorTile))));
            }
            auto gap=[&](int a,int b) {
                const auto &original=xAxis?xs:zs;
                const int baseGap=compactSpacing?dimensions.minGapTiles+
                    int(spacing.bounded(uint32_t(dimensions.maxGapTiles-dimensions.minGapTiles+1))):
                    original.at(b)-original.at(a)-extents.at(a)-extents.at(b);
                float scaledGap=baseGap*dimensions.routeLengthScale;
                if(theme!=MissionTheme::Canyon)scaledGap=std::max(1.f,std::round(scaledGap));
                return extents.at(a)+extents.at(b)+scaledGap;
            };
            for(int i=1;i<=extents.rbegin()->first;++i)positions[i]=positions.at(i-1)+gap(i-1,i);
            for(int i=-1;i>=extents.begin()->first;--i)positions[i]=positions.at(i+1)-gap(i,i+1);
            return positions;
        };
        const auto compactX=compactAxis(true),compactZ=compactAxis(false);
        floorCells.clear();
        for(size_t i=0;i<rooms.size();++i) {
            auto &r=rooms[i];const auto cell=graph.cells[i];
            const Vector3 delta{compactX.at(cell.first)*FloorTile-r.center.x,0,compactZ.at(cell.second)*FloorTile-r.center.z};
            r.center=add(r.center,delta);r.objective=add(r.objective,delta);r.bossSpawn=add(r.bossSpawn,delta);
            r.bounds.min=add(r.bounds.min,delta);r.bounds.max=add(r.bounds.max,delta);
            for(auto &floor:r.floors) {
                floor.min=add(floor.min,delta);floor.max=add(floor.max,delta);
                for(int x=int(floor.min.x/FloorTile);x<int(floor.max.x/FloorTile);++x)
                    for(int z=int(floor.min.z/FloorTile);z<int(floor.max.z/FloorTile);++z)floorCells.insert({x,z});
            }
        }
    }
    std::vector<bool> hasEntry(rooms.size(), false);
    for (auto &passage : passages) {
        auto &a = rooms[size_t(passage.rooms[0])];
        auto &b = rooms[size_t(passage.rooms[1])];
        Vector3 direction = unit(sub(b.center, a.center));
        const bool eastWest = std::abs(direction.x) > 0.5f;
        const float extentA =
            eastWest ? (a.bounds.max.x - a.bounds.min.x) / 2 : (a.bounds.max.z - a.bounds.min.z) / 2;
        const float extentB =
            eastWest ? (b.bounds.max.x - b.bounds.min.x) / 2 : (b.bounds.max.z - b.bounds.min.z) / 2;
        passage.from = add(a.center, mul(direction, extentA));
        passage.to = sub(b.center, mul(direction, extentB));
        if (!hasEntry[size_t(passage.rooms[0])]) {
            a.entry = a.exit = sub(passage.from, mul(direction, 2));
            hasEntry[size_t(passage.rooms[0])] = true;
        }
        if (!hasEntry[size_t(passage.rooms[1])]) {
            b.entry = b.exit = add(passage.to, mul(direction, 2));
            hasEntry[size_t(passage.rooms[1])] = true;
        }
        // Four floor cells across (8 units), with no discontinuity at either doorway.
        passage.floor = {{std::min(passage.from.x, passage.to.x) - (eastWest ? 0 : 4), -0.4f,
                          std::min(passage.from.z, passage.to.z) - (eastWest ? 4 : 0)},
                         {std::max(passage.from.x, passage.to.x) + (eastWest ? 0 : 4), 0,
                          std::max(passage.from.z, passage.to.z) + (eastWest ? 4 : 0)}};
        for (int side = 0; side < 2; ++side) {
            const auto at = side == 0 ? passage.from : passage.to;
            passage.gates[size_t(side)] = {
                sub(at, eastWest ? Vector3{0.25f, 0.85f, 4} : Vector3{4, 0.85f, 0.25f}),
                add(at, eastWest ? Vector3{0.25f, 2.15f, 4} : Vector3{4, 2.15f, 0.25f})};
        }
        for (int x = int(passage.floor.min.x / FloorTile); x < int(passage.floor.max.x / FloorTile); ++x)
            for (int z = int(passage.floor.min.z / FloorTile); z < int(passage.floor.max.z / FloorTile); ++z)
                floorCells.insert({x, z});
    }
    entrance = rooms[0].entry = {0, 0.85f, rooms[0].bounds.max.z - 3};
    // Keep the tutorial return interaction clear of the document case on every
    // seed. The center cross is reserved from obstacles during cover placement.
    exit = rooms.back().exit = tutorial
        ? add(rooms.back().center,mul(unit(sub(rooms.back().center,rooms.back().objective)),2.f))
        : add(rooms.back().center, {0, 0, -4});
    miners = rooms[2].objective;
    altar = rooms[3].objective;
    floors = strips(floorCells);
    bounds = {{std::numeric_limits<float>::infinity(), -1, std::numeric_limits<float>::infinity()},
              {-std::numeric_limits<float>::infinity(), 4, -std::numeric_limits<float>::infinity()}};
    // Merge exposed tile edges into continuous walls, including all concave corners.
    std::map<std::pair<int, int>, std::set<int>> edges;
    for (auto [x, z] : floorCells) {
        bounds.min.x = std::min(bounds.min.x, float(x) * FloorTile);
        bounds.min.z = std::min(bounds.min.z, float(z) * FloorTile);
        bounds.max.x = std::max(bounds.max.x, float(x + 1) * FloorTile);
        bounds.max.z = std::max(bounds.max.z, float(z + 1) * FloorTile);
        if (!floorCells.contains({x - 1, z}))
            edges[{0, x}].insert(z);
        if (!floorCells.contains({x + 1, z}))
            edges[{0, x + 1}].insert(z);
        if (!floorCells.contains({x, z - 1}))
            edges[{1, z}].insert(x);
        if (!floorCells.contains({x, z + 1}))
            edges[{1, z + 1}].insert(x);
    }
    for (const auto &[key, offsets] : edges) {
        const auto [axis, line] = key;
        int first = *offsets.begin(), last = first;
        auto emit = [&] {
            float lo = float(first) * FloorTile, hi = float(last + 1) * FloorTile;
            float at = float(line) * FloorTile;
            boundaryWalls.push_back(
                axis == 0 ? Box{{at - 0.18f, -0.2f, lo - 0.18f}, {at + 0.18f, 2.2f, hi + 0.18f}}
                          : Box{{lo - 0.18f, -0.2f, at - 0.18f}, {hi + 0.18f, 2.2f, at + 0.18f}});
        };
        for (auto it = std::next(offsets.begin()); it != offsets.end(); ++it) {
            if (*it != last + 1) {
                emit();
                first = *it;
            }
            last = *it;
        }
        emit();
    }
    walls = boundaryWalls;
    for (auto &room : rooms) {
        const int desired = 4 + int(layout.bounded(6));
        for (int attempt = 0; attempt < 404 && int(room.obstacles.size()) < desired; ++attempt) {
            Vector3 p{layout.real(room.bounds.min.x + 2, room.bounds.max.x - 2), 0,
                      layout.real(room.bounds.min.z + 2, room.bounds.max.z - 2)};
            const float maxSize = attempt < 160 ? 4.5f : 2.2f;
            const bool fallback = attempt >= 400;
            if (fallback)
                p = add(room.center, {(attempt % 2 ? -4.0f : 4.0f), 0, (attempt % 4 < 2 ? -4.0f : 4.0f)});
            const float w = fallback ? 1.4f : layout.real(1.4f, maxSize);
            const float d = fallback ? 1.4f : layout.real(1.4f, maxSize);
            Box box{{p.x - w / 2, 0, p.z - d / 2}, {p.x + w / 2, layout.real(1.2f, 2.8f), p.z + d / 2}};
            // Keep a broad cross through the room and a direct route to its objective clear.
            if ((box.min.x < room.center.x + 2.7f && box.max.x > room.center.x - 2.7f) ||
                (box.min.z < room.center.z + 2.7f && box.max.z > room.center.z - 2.7f) ||
                segmentBox(room.center, room.objective, box, 2.5f).hit)
                continue;
            bool safe = true;
            for (float x : {box.min.x - 1.4f, box.max.x + 1.4f})
                for (float z : {box.min.z - 1.4f, box.max.z + 1.4f})
                    safe = safe && inside({x, 0.85f, z}, room.bounds, 0.8f) && !blocked({x, 0.85f, z}, 0.6f);
            for (const auto &other : room.obstacles)
                if (box.min.x < other.max.x + 2.8f && box.max.x > other.min.x - 2.8f &&
                    box.min.z < other.max.z + 2.8f && box.max.z > other.min.z - 2.8f)
                    safe = false;
            if (safe) {
                walls.push_back(box);
                // Reject cover that creates pockets too narrow for navigation or enemy spawns.
                for (float radius : {0.48f, 0.6f, 0.8f})
                    safe = safe && connectedFloor(*this, room.bounds, radius);
                if (!safe) {
                    walls.pop_back();
                    continue;
                }
                room.obstacles.push_back(box);
                obstacles.push_back(box);
            }
        }
    }
    // Small floors reserve a shop before allocating keys/quiet rooms. Otherwise
    // those roles can consume the last eligible ordinary room. Classic stays exact.
    int reservedShop = graph.shopRoom;
    if (reservedShop < 0 && !tutorial && roomCount() < RoomCount) {
        std::vector<int> sites;
        for (int i = 4; i < roomCount(); ++i)
            if (rooms[size_t(i)].kind == RoomKind::Combat) sites.push_back(i);
        Random shopPlacement(seed ^ 0x53484f50524f4f4dULL);
        reservedShop = sites.at(shopPlacement.bounded(uint32_t(sites.size())));
    }
    // Every key starts in the unlocked combat network, never behind the lock it opens.
    std::vector<int> keyRooms;
    for (int i = 0; i < roomCount(); ++i)
        if (rooms[size_t(i)].kind == RoomKind::Combat && i != 2 && i != 3 && i != reservedShop)
            keyRooms.push_back(i);
    shuffle(keyRooms);
    for (int i = 0; !tutorial && i < powerRooms + 1; ++i)
        keys.push_back({keyRooms[size_t(i)], rooms[size_t(keyRooms[size_t(i)])].objective, false});
    std::queue<int> breadth;
    std::vector<bool> seen(rooms.size(), false);
    seen[0] = true;
    breadth.push(0);
    while (!breadth.empty()) {
        const int at = breadth.front();
        breadth.pop();
        for (int index : rooms[size_t(at)].passages) {
            const auto &p = passages[size_t(index)];
            const int next = p.rooms[0] == at ? p.rooms[1] : p.rooms[0];
            if (!seen[size_t(next)]) {
                seen[size_t(next)] = true;
                rooms[size_t(next)].depth = rooms[size_t(at)].depth + 1;
                breadth.push(next);
            }
        }
    }
    // Keep objective rooms combat-ready. Quiet rooms belong to
    // the unlocked network and can still contain a key, but never a power pedestal.
    std::vector<int> quietRooms;
    for (int i = 1; i < roomCount(); ++i)
        if (rooms[size_t(i)].kind == RoomKind::Combat && rooms[size_t(i)].depth > 1 && i != 2 && i != 3 && i != reservedShop)
            quietRooms.push_back(i);
    shuffle(quietRooms);
    const int quietCount = 1 + int(layout.bounded(10) < 2);
    // Always keep the safe entrance; only 20% of floors offer one extra quiet room.
    rooms.front().kind = RoomKind::Empty;
    for (int i = 1; !tutorial && i < quietCount && size_t(i - 1) < quietRooms.size(); ++i)
        rooms[size_t(quietRooms[size_t(i - 1)])].kind = RoomKind::Empty;
    // Convert one ordinary room in the unlocked network into a peaceful shop.
    // Preserve the entrance, objective rooms, key sites and separate power caches.
    std::vector<int> shopSites;
    for (int i = 4; i < roomCount(); ++i)
        if (rooms[size_t(i)].kind == RoomKind::Combat &&
            std::none_of(keys.begin(), keys.end(), [i](const auto &key) { return key.room == i; }))
            shopSites.push_back(i);
    Random shop(seed ^ 0x53484f50524f4f4dULL);
    if(tutorial) {
        rooms[2].kind=rooms.back().kind=RoomKind::Empty;
    } else {
        shopRoom = reservedShop >= 0 ? reservedShop : shopSites.at(shop.bounded(uint32_t(shopSites.size())));
        rooms[size_t(shopRoom)].kind = RoomKind::Shop;
    }
    if(!tutorial&&story!=StoryRoom::None) {
        int chosen=roomCount()-1;
        if(story!=StoryRoom::DryCreek) {
            std::vector<int> candidates;
            for(int i=1;i<roomCount()-1;++i)
                if((rooms[size_t(i)].kind==RoomKind::Combat||rooms[size_t(i)].kind==RoomKind::Empty)&&
                   rooms[size_t(i)].depth>=2&&i!=2&&i!=3&&
                   std::none_of(keys.begin(),keys.end(),[&](const auto &k){return k.room==i;}))candidates.push_back(i);
            // Small floors may have no unassigned ordinary room. Overlay a
            // combat room in that case; shops and power caches stay separate,
            // while any key at the same objective remains collectible.
            if(candidates.empty())for(int i=1;i<roomCount()-1;++i)
                if(rooms[size_t(i)].kind==RoomKind::Combat)candidates.push_back(i);
            Random placement(seed^0x53544f5259524f4fULL);
            chosen=candidates.at(placement.bounded(uint32_t(candidates.size())));
        }
        rooms[size_t(chosen)].story=story;
        if(story==StoryRoom::DryCreek)
            exit=rooms.back().exit=add(rooms.back().center,mul(unit(sub(rooms.back().center,rooms.back().objective)),2.f));
    }
    if(profile.active())allocateServices();
    if(secretRooms&&!tutorial&&theme==MissionTheme::Canyon&&profile.active()&&profile.floor==0)prepareSecretAccess();
    if(superSecretRooms&&!tutorial&&theme==MissionTheme::Canyon&&profile.active()&&profile.floor==0)prepareSecretAccess(true);
    if(sacrificeRooms&&!tutorial&&theme==MissionTheme::Canyon&&profile.active()&&profile.floor==0&&roomHeartLayouts==1&&propLayouts==1)prepareSacrificeAccess();
    if(secretRoom>=0||superSecretRoom>=0)detachSecretRooms();
    }
    // Both terrain paths feed the same room, stock and encounter policies.
    sourceRoomLocks=requestedRoomLocks&&!tutorial&&theme==MissionTheme::Canyon&&profile.active();
    if(sourceRoomLocks)applyRoomLockPolicy();
    if(sourceCombatRoom&&!tutorial&&theme==MissionTheme::Canyon&&profile.active()&&profile.floor==0) {
        // Keep story, key, shop and service roles. Prefer the earliest available combat room.
        int chosen=-1;
        for(int i=1;i<roomCount()-1;++i) {
            const auto &r=rooms[size_t(i)];
            if(r.kind!=RoomKind::Combat||r.story!=StoryRoom::None||
               (isCanyonFloor()&&r.center.y>2.85f)||
               std::any_of(keys.begin(),keys.end(),[&](const auto &k){return k.room==i;}))continue;
            if(chosen<0||r.depth<rooms[size_t(chosen)].depth)chosen=i;
        }
        if(chosen>=0)rooms[size_t(chosen)].sourceCombatTemplate=BasementGaperTemplate;
    }
    if(recordedShop&&!tutorial&&theme==MissionTheme::Canyon&&profile.active()&&profile.floor==0&&shopRoom>=0&&roomHeartLayouts==1&&propLayouts==1) {
        auto &site=rooms[size_t(shopRoom)];
        if(site.kind==RoomKind::Shop&&site.story==StoryRoom::None) {
            site.sourceShopTemplate=0;site.sourceRoomSelectionSeed=canyonShopStockSeed(seed);
            site.sourceRoomSpawnSeed=sourceRoomDescriptorSeeds(site.sourceRoomSelectionSeed).spawn;
        }
    }
    const bool wholeSource=sourceFloorContents&&sourceCombatRoom&&!tutorial&&theme==MissionTheme::Canyon&&profile.active()&&profile.floor==0&&roomHeartLayouts==1&&propLayouts==1;
    if(wholeSource)for(int i=1;i<roomCount()-1;++i) {
        auto &r=rooms[size_t(i)];
        if(!(isCanyonFloor()&&r.center.y>2.85f)&&!r.secret&&!r.sacrifice&&!r.vacantServiceSite&&r.story==StoryRoom::None&&(r.kind==RoomKind::Combat||r.kind==RoomKind::Empty)) {
            r.wholeSourceContents=true;r.sourceCombatTemplate=-1;
        }
    }
    if(!tutorial)prepareRoomHeartLayouts(seed,roomHeartLayouts,propLayouts);
    if(!tutorial&&profile.active()&&profile.floor==0&&theme==MissionTheme::Canyon&&roomHeartLayouts==1&&treasurePool>=0) {
        for(int i=0;i<roomCount();++i) {
            auto &site=rooms[size_t(i)];if(site.kind!=RoomKind::Power)continue;
            const auto seed=canyonTreasureSeed(visualSeed,i);
            if(sourceTreasureItem(treasurePool,seed)!=55)continue;
            site.sourceTreasureTemplate=6;site.sourceRoomSelectionSeed=seed;
            site.sourceRoomSpawnSeed=sourceRoomDescriptorSeeds(seed).spawn;
            auto state=site.sourceRoomSpawnSeed;
            for(int slot=0;slot<3;++slot) {
                sourceRoomSpawnRandom(state); // Include the middle collectible slot.
                if(slot==1)continue;
                const int x=slot==0?4:8;
                site.coinSpawns.push_back({sourceHeartCell(site,x,3),state,x,3,slot,1,1});
            }
        }
    }
    rebuildWalls();
    if (theme == MissionTheme::Canyon && !dimensions.canyonRooms) {
        buildCanyon(*this, canyonRiver);
        if(!fitRecordedPropRoom())buildCanyon(*this,canyonRiver);
    }
    if(wholeSource)prepareSourceFloorContents(seed);
    dressStoryRoom();
    if(profile.active()) { dressFloor(); prepareBossArena(); }
    if(profile.bossRails)prepareRailArena();
    prepareSourceHeartRocks();
    for(auto &key:keys)if(rooms[size_t(key.room)].wholeSourceContents&&(blocked(key.position,.48f)||path(rooms[size_t(key.room)].entry,key.position,.48f).empty())) {
        const auto start=rooms[size_t(key.room)].entry;key.position=start;
        for(const auto &tile:floorCells) {
            Vector3 at{(tile.first+.5f)*FloorTile,.85f,(tile.second+.5f)*FloorTile};
            if(roomAt(at)==key.room&&!blocked(at,.6f)&&planarDistance(start,at)<3&&!path(start,at,.48f).empty()){key.position=at;break;}
        }
    }
    if(secretRoom>=0||superSecretRoom>=0)prepareMinePortals();
    if(secretRoom>=0&&roomHeartLayouts==1&&propLayouts==1)prepareSecretContents();
    if(superSecretRoom>=0&&roomHeartLayouts==1&&propLayouts==1)prepareSuperSecretMachine();
    if(sacrificeRoom>=0) {
        auto &site=rooms[size_t(sacrificeRoom)];bool fit=!blocked(site.center,2.2f);
        for(int link:site.passages){const int side=passages[size_t(link)].rooms[0]==sacrificeRoom?0:1;if(path(doorApproach(link,side),site.center,.48f).empty())fit=false;}
        if(!fit){site.sacrifice=false;sacrificeRoom=-1;} // Safe omission, never block resize.
    }
    if(sacrificeRoom>=0)prepareSacrificeContents();
    // Treasure pedestals and shop carts use the reserved room center. Do this after
    // seeded layout/terrain placement so moving the offering cannot reroll
    // other room contents. Center clearance is shared with terrain and decor.
    for(auto &room:rooms)if(room.kind==RoomKind::Power||room.kind==RoomKind::Shop)room.objective=room.center;
}
bool Arena::roomRevealed(int index) const {
    const auto &site=rooms.at(size_t(index));
    return !site.secret || std::any_of(site.passages.begin(),site.passages.end(),
        [&](int i){return passages[size_t(i)].discovered;});
}
void Arena::prepareSecretAccess(bool super) {
    std::vector<int> sites;
    for(int i=1;i<roomCount()-1;++i) {
        const auto &site=rooms[size_t(i)];
        if(site.secret||(isCanyonFloor()?site.center.y>2.85f:i==2||i==3)||site.story!=StoryRoom::None||site.passages.size()!=1||
           (site.kind!=RoomKind::Empty&&site.kind!=RoomKind::Combat)||
           std::any_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==i;}))continue;
        const auto &door=passages[size_t(site.passages.front())];
        const int other=door.rooms[door.rooms[0]==i?1:0];
        if(door.locked||rooms[size_t(other)].secret||rooms[size_t(other)].kind==RoomKind::Boss||rooms[size_t(other)].kind==RoomKind::Power)continue;
        sites.push_back(i);
    }
    if(sites.empty())return; // No compatible optional site: never seal a required route or block resize.
    std::stable_sort(sites.begin(),sites.end(),[&](int a,int b){
        if(super&&rooms[size_t(a)].depth!=rooms[size_t(b)].depth)return rooms[size_t(a)].depth>rooms[size_t(b)].depth;
        return rooms[size_t(a)].vacantServiceSite>rooms[size_t(b)].vacantServiceSite;
    });
    const int selected=sites.front();
    (super?superSecretRoom:secretRoom)=selected;auto &site=rooms[size_t(selected)];site.superSecret=super;
    site.secret=true;site.kind=RoomKind::Empty;
    auto &door=passages[size_t(site.passages.front())];door.secret=true;door.locked=false;
    // Seeded host assignment and terrain-fitted mine endpoints follow separately.
}
void Arena::applyRoomLockPolicy() {
    // Ordinary source family: both room types are free on source stage1.
    // Keep the existing room identities, geometry and graph exactly as generated.
    for(auto &p:passages) {
        const auto a=rooms[size_t(p.rooms[0])].kind,b=rooms[size_t(p.rooms[1])].kind;
        if(a==RoomKind::Shop||b==RoomKind::Shop||a==RoomKind::Power||b==RoomKind::Power)
            p.locked=profile.sourceStage>1;
    }
    // Canyon shops can be transit rooms. Retain the existing guaranteed-key
    // count, relocating only keys behind a new lock into the open network.
    std::set<int> reachable{0};std::queue<int> pending;pending.push(0);
    while(!pending.empty()) {
        const int at=pending.front();pending.pop();
        for(int i:rooms[size_t(at)].passages) {
            const auto &p=passages[size_t(i)];if(p.locked)continue;
            const int next=p.rooms[0]==at?p.rooms[1]:p.rooms[0];
            if(reachable.insert(next).second)pending.push(next);
        }
    }
    for(auto &key:keys) {
        if(reachable.contains(key.room))continue;
        int site=-1;
        for(int pass=0;pass<2&&site<0;++pass)for(int candidate:reachable) {
            const auto &r=rooms[size_t(candidate)];
            if(r.kind==RoomKind::Shop||r.kind==RoomKind::Power||r.kind==RoomKind::Boss)continue;
            if(pass==0&&(candidate==0||candidate==2||candidate==3||r.story!=StoryRoom::None))continue;
            if(std::any_of(keys.begin(),keys.end(),[&](const auto &k){return k.room==candidate;}))continue;
            site=candidate;break;
        }
        if(site>=0){key.room=site;key.position=rooms[size_t(site)].objective;continue;}
        // A transit shop can leave fewer open rooms than guaranteed keys.
        // Use a distinct protected anchor instead of rejecting that seed.
        bool placed=false;
        for(int candidate:reachable) {
            const auto &r=rooms[size_t(candidate)];
            if(r.kind==RoomKind::Shop||r.kind==RoomKind::Power||r.kind==RoomKind::Boss)continue;
            for(auto point:{r.center,r.entry}) {
                if(std::any_of(keys.begin(),keys.end(),[&](const auto &k){return distance(k.position,point)<3;}))continue;
                key.room=candidate;key.position=point;placed=true;break;
            }
            if(placed)break;
        }
        if(!placed)throw std::runtime_error("Room locks leave no distinct accessible key anchor");
    }
}
void Arena::rebuildWalls() {
    flightCollisionPrepared = true;
    flightWalls = boundaryWalls;
    flightCover = obstacles;
    for(const auto &prop:storyProps)flightCover.push_back(prop.bounds);
    for(const auto &prop:floorProps)flightCover.push_back(prop.bounds);
    for(const auto &prop:breakables)if(prop.solid())flightCover.push_back(prop.bounds);
    walls = boundaryWalls;
    walls.insert(walls.end(), obstacles.begin(), obstacles.end());
    for(const auto &prop:storyProps)if(prop.bounds.max.y>.45f)walls.push_back(prop.bounds);
    for(const auto &prop:floorProps)if(prop.bounds.max.y>.45f)walls.push_back(prop.bounds);
    for(const auto &prop:breakables)if(prop.solid())walls.push_back(prop.bounds);
    if(isCanyonFloor())if(const auto &f=canyon->basin()->ford;f && f->landing()) {
        for(const auto &load:CanyonFord::cargo) {
            const auto base=f->at(load.x,f->halfSpan+load.z);
            const Vector3 pad{load.halfWidth,0,load.halfWidth};
            const Box box{sub(base,pad),add(add(base,pad),{0,load.height,0})};
            walls.push_back(box);
            flightCover.push_back(box);
        }
    }
    if(isCanyonCrossing()) for(const auto &rise:canyon->basin()->crossing->rises)
        for(auto site:canyonEncounter::obstacles(rise)) {
            const auto body=canyonEncounter::coverBox(rise,site);
            walls.push_back(body);
            flightCover.push_back(body);
        }
    for(const auto &portal:passages)if(portal.secret&&portal.discovered&&portal.portalReady)
        for(int side=0;side<2;++side)for(auto body:minePortalGeometry::frame(side==0?portal.from:portal.to,portal.mineFacing[size_t(side)])) {
            walls.push_back(body);flightWalls.push_back(body);
        }
    for (const auto &passage : passages)
        for (int side = 0; side < 2; ++side)
            if (!passage.secret&&passage.closed(side)) {
                walls.push_back(passage.gates[size_t(side)]);
                flightWalls.push_back(passage.gates[size_t(side)]);
            }
}
void Arena::dressStoryRoom() {
    // Authored small clusters use the generated basin, never replace its room
    // shape or passages. Keep the central walking routes and terrain features clear.
    for(const auto &room:rooms) {
        if(room.story==StoryRoom::None)continue;
        std::vector<Vector3> routes{room.entry,room.exit,room.objective};
        for(int link:room.passages) {
            const auto &p=passages[size_t(link)];
            const int side=p.rooms[0]==int(&room-rooms.data())?0:1;
            routes.push_back(doorApproach(link,side));
        }
        auto safe=[&](Box box) {
            if(profile.active() && room.kind==RoomKind::Boss && sphereBox(room.center,11.5f,box))return false;
            for(const auto &prop:storyProps)
                if(box.min.x<prop.bounds.max.x+.5f&&box.max.x>prop.bounds.min.x-.5f&&
                   box.min.z<prop.bounds.max.z+.5f&&box.max.z>prop.bounds.min.z-.5f)return false;
            for(float x=box.min.x-.7f;x<=box.max.x+.71f;x+=.5f)
                for(float z=box.min.z-.7f;z<=box.max.z+.71f;z+=.5f) {
                    const Vector3 p{x,.85f,z};
                    if(roomAt(p)!=roomAt(room.center)||blocked(p,.2f))return false;
                    for(const auto &end:routes) {
                        const auto delta=sub(end,room.center);
                        const float t=std::clamp(dot(sub(p,room.center),delta)/std::max(.001f,dot(delta,delta)),0.f,1.f);
                        if(distance(p,add(room.center,mul(delta,t)))<2.f)return false;
                    }
                    if(canyon) {
                        const float height=canyon->height(x,z);
                        const auto river=canyon->riverSample(p);const auto road=canyon->roadSample(p);
                        if(height<-.01f||height>.06f||river.distance<river.width+1||road.distance<road.width+1)return false;
                    }
                }
            return true;
        };
        std::vector<std::pair<StoryPropKind,Vector3>> props;
        switch(room.story) {
        case StoryRoom::SignalCamp:
        case StoryRoom::SurveyCamp:props={{StoryPropKind::Cart,{2.8f,1.8f,4.f}},{StoryPropKind::Crate,{1.1f,.8f,1.1f}}};break;
        case StoryRoom::SplitRock:props={{StoryPropKind::SplitRock,{4.f,2.8f,2.4f}}};break;
        case StoryRoom::SignalCutting:
        case StoryRoom::RailwayCutting:props={{StoryPropKind::Rail,{3.4f,.16f,6.f}},{StoryPropKind::Timber,{1.4f,.65f,2.4f}}};break;
        case StoryRoom::SignalMast:
        case StoryRoom::DryCreek:props={{StoryPropKind::Crate,{1.2f,.65f,1.2f}}};break;
        default:break;
        }
        for(const auto &[kind,size]:props) {
            bool placed=false;
            auto place=[&](Vector3 p,Vector3 footprint) {
                Box box{{p.x-footprint.x*.5f,0,p.z-footprint.z*.5f},{p.x+footprint.x*.5f,footprint.y,p.z+footprint.z*.5f}};
                if(!safe(box))return false;
                if(kind==StoryPropKind::SplitRock) {
                    auto left=box,right=box;
                    left.max.x=p.x-.3f;right.min.x=p.x+.3f;right.max.y*=.85f;
                    storyProps.push_back({kind,left});storyProps.push_back({kind,right});
                } else storyProps.push_back({kind,box});
                rebuildWalls();return true;
            };
            for(float radius=5;radius<22&&!placed;radius+=2)
                for(int step=0;step<24&&!placed;++step) {
                    const float angle=float(step)*2*Pi/24+float(visualSeed%31)*.1f;
                    const auto p=add(room.objective,{std::cos(angle)*radius,0,std::sin(angle)*radius});
                    placed=place(p,size);
                }
            // A narrow basin can leave safe pockets between the coarse radial
            // samples. Search the whole room before reducing a prop's footprint.
            for(float scale:{1.f,.8f,.65f})
                for(float x=room.bounds.min.x+2;x<room.bounds.max.x-2&&!placed;x+=.5f)
                    for(float z=room.bounds.min.z+2;z<room.bounds.max.z-2&&!placed;z+=.5f)
                        placed=place({x,0,z},mul(size,scale));
        }
    }
}
void Arena::sealRoom(int index) {
    for (auto &passage : passages)
        for (int side = 0; side < 2; ++side)
            passage.sealed[size_t(side)] = passage.rooms[size_t(side)] == index &&
                (isCanyonJunction() || !passage.secret || !passage.discovered);
    rebuildWalls();
}
Vector3 Arena::doorPosition(int passage, int side) const {
    const auto &p = passages[size_t(passage)];
    if(isCanyonFloor() && p.locked && !p.secret) {
        const auto &gate=p.gates[size_t(side)];
        return mul(add(gate.min,gate.max),.5f);
    }
    return side == 0 ? p.from : p.to;
}
Vector3 Arena::doorApproach(int passage, int side) const {
    const auto &p = passages[size_t(passage)];
    const auto at = doorPosition(passage, side);
    const auto* routes=highRoutes::get(*this);
    if(routes)if(auto* l=routes->link(passage))return l->landing(side,2.4f);
    if(p.secret)return add(at,mul(p.mineFacing[size_t(side)],2.4f));
    if(isCanyonFloor()) {
        const auto *rise=canyon->basin()->crossing->rise(p.rooms[1]);
        if(rise && rise->west>=0) {
            // End upper walks on the tiled path, beyond the stair lip.
            if(side)return rise->stairWorld(p.rooms[0]==rise->west,0,at.y,rise->lip()-2);
            // Unlike a dead-end lookout the foot can be well outside the
            // clearing. Continue along its cut to the room entry threshold.
            const auto &r=rooms[p.rooms[0]];
            const auto v=sub(at,r.center);
            const auto extent=sub(r.bounds.max,r.center);
            const float ratio=std::max(std::abs(v.x)/(extent.x-1.6f),std::abs(v.z)/(extent.z-1.6f));
            return add(r.center,mul(v,1.f/ratio));
        }
    }
    auto point=add(at,mul(unit(sub(rooms[size_t(p.rooms[size_t(side)])].center,at)),2));
    const int other=p.rooms[1-side];
    if(isCanyonFloor() && !p.locked && rooms[p.rooms[side]].center.y<1.1f &&
       (rooms[other].center.y<1.1f || (routes && routes->lifted(other)))) {
        // Winding trails can put gates beyond the usual .65 margin, including
        // at the foot of a plateau. Allow for the final .04 of a click path
        // so the walk still crosses the 1.1 room-entry threshold.
        const auto &bounds=rooms[p.rooms[side]].bounds;
        point.x=std::clamp(point.x,bounds.min.x+1.2f,bounds.max.x-1.2f);
        point.z=std::clamp(point.z,bounds.min.z+1.2f,bounds.max.z-1.2f);
    }
    if(isCanyonCrossing() && ((passage==CanyonCrossing::Stairs && side==0) ||
                              (passage==CanyonCrossing::Chute && side==1))) {
        // The fixed stair can reach past the side of a small clearing.
        // Follow the same cut to the room side of any lateral trail gate.
        if(isCanyonFloor()) {
            const auto &room=rooms[p.rooms[side]];
            const float dx=std::abs(at.x-room.center.x);
            const float inset=(room.bounds.max.x-room.bounds.min.x)*.5f-1.6f;
            if(std::abs(point.x-room.center.x)>inset)
                point=add(at,mul(sub(room.center,at),1.f-inset/dx));
        }
        // Keep a full body clear of a nearly parallel gate after it closes.
        if(std::abs(point.z-at.z)<1.f)
            point.z=at.z+std::copysign(1.f,at.z);
        if(isCanyonFloor()) {
            // A lateral road meets the foot round a bend. A straight inset
            // towards the room centre can land on the bank instead of sand.
            // Keep the landing on the surveyed trail, inside the encounter
            // and beyond both the combat seal and the room-entry threshold.
            const auto &bounds=rooms[p.rooms[side]].bounds;
            const auto &trail=canyon->trails.at(passage);
            float nearest=std::numeric_limits<float>::max();
            const auto desired=point;
            for(auto q:trail) {
                if(q.y!=at.y || std::abs(q.z-at.z)<1.f ||
                   q.x<bounds.min.x+1.6f || q.x>bounds.max.x-1.6f ||
                   q.z<bounds.min.z+1.6f || q.z>bounds.max.z-1.6f)continue;
                const float d=planarDistance(q,desired);
                if(d<nearest) {nearest=d;point=q;}
            }
        }
    }
    if(routes && routes->lifted(p.rooms[side]))point.y=.85f+routes->ground(point);
    return point;
}
float RoomLayout::usableArea() const {
    if (floorArea >= 0)
        return floorArea;
    // Generated floor strips and cover boxes do not overlap each other. Intersect
    // cover with each strip so clipped corners and missing floor never count.
    float area = 0;
    for (const auto &floor : floors) {
        area += (floor.max.x - floor.min.x) * (floor.max.z - floor.min.z);
        for (const auto &cover : obstacles)
            area -= std::max(0.0f, std::min(floor.max.x, cover.max.x) - std::max(floor.min.x, cover.min.x)) *
                    std::max(0.0f, std::min(floor.max.z, cover.max.z) - std::max(floor.min.z, cover.min.z));
    }
    return std::max(0.0f, area);
}
int Arena::roomAt(Vector3 p) const {
    if(auto* routes=highRoutes::get(*this)){
        if(routes->onDeck(p))return -1;
        for(auto& t:routes->sites){
            auto& box=rooms[t.id].bounds;
            if(p.x>=box.min.x&&p.x<=box.max.x&&p.z>=box.min.z&&p.z<=box.max.z&&contains(p))return t.id;
        }
    }
    if (isCanyonCrossing() && (!isCanyonFloor() || p.y>1.1f)) {
        const int id=canyon->basin()->crossing->roomAt(p);
        // Generated upper rooms can use any combat index. Ground-level
        // forks on generated floors are resolved by the bounds below.
        return contains(p) ? id : -1;
    }
    for (int i = 0; i < roomCount(); ++i)
        if ((!isCanyonFloor() || rooms[i].center.y<2.85f) && inside(p, rooms[size_t(i)].bounds) && contains(p))
            return i;
    // The small loading apron is part of the room on this bridge. Do not
    // extend the room rectangle across the river or into another opening.
    if(isCanyonFloor()) {
        const auto &mesh=*canyon->basin();
        if(mesh.ford && mesh.ford->onLanding(p) && mesh.insideSurvey(p) && contains(p))
            return mesh.ford->room;
    }
    return -1;
}
bool Arena::contains(Vector3 p) const {
    for(auto pit:secretPits){pit.min.y=-100;pit.max.y=100;if(inside(p,pit))return false;}
    if(rails)for(const auto &pit:rails->pits)if(inside(p,pit))return false;
    if (canyon)
        return !canyon->blocked(p, 0);
    if (floorCells.empty())
        return inside(p, bounds);
    return floorCells.contains({int(std::floor(p.x / FloorTile)), int(std::floor(p.z / FloorTile))});
}
bool Arena::blocked(Vector3 p, float radius) const {
    for(auto pit:secretPits){pit.min.y=-100;pit.max.y=100;if(sphereBox(p,radius,pit))return true;}
    for(const auto &site:rooms)if(site.sourceSecretTemplate==8&&!site.keeper.destroyed&&sphereBox(p,radius,secretKeeperBounds(site)))return true;
    if(bossRewardPedestal&&pedestalGeometry::intersects(p,p,*bossRewardPedestal,radius))return true;
    for(const auto &room:rooms)if(room.kind==RoomKind::Shop&&!room.keeper.destroyed&&sphereBox(p,radius,shopCartGeometry::bounds(room.center)))return true;
    for(const auto &room:rooms)if(room.kind==RoomKind::Power&&
        pedestalGeometry::intersects(p,p,room.objective,radius))return true;
    if(rails)for(auto pit:rails->pits){pit.min.y=-100;pit.max.y=100;if(sphereBox(p,radius,pit))return true;}
    for(const auto &body:movementBodies)if(sphereBox(p,radius,body))return true;
    if (canyon && canyon->blocked(p, radius))
        return true;
    // The survey already tested the player. A second zero-radius mesh
    // check would turn decorative ripples into invisible stops on its rim.
    if (!(isCanyonJunction() && radius==pedestalGeometry::PlayerRadius) && !contains(p))
        return true;
    for (const auto &wall : walls)
        if (sphereBox(p, radius, wall))
            return true;
    return false;
}
bool Arena::clear(Vector3 from, Vector3 to, float radius) const {
    if(radius>.25f)for(auto pit:secretPits){pit.min.y=-100;pit.max.y=100;if(segmentBox(from,to,pit,radius).hit)return false;}
    if(radius>.25f)for(const auto &site:rooms)if(site.sourceSecretTemplate==8&&!site.keeper.destroyed&&segmentBox(from,to,secretKeeperBounds(site),radius).hit)return false;
    if(radius>.25f&&bossRewardPedestal&&pedestalGeometry::intersects(from,to,*bossRewardPedestal,radius))return false;
    if(radius>.25f)for(const auto &room:rooms)if(room.kind==RoomKind::Shop&&!room.keeper.destroyed&&segmentBox(from,to,shopCartGeometry::bounds(room.center),radius).hit)return false;
    // Low treasure pedestals block grounded bodies, like chests, not sight/tears.
    if(radius>.25f)for(const auto &room:rooms)if(room.kind==RoomKind::Power&&
        pedestalGeometry::intersects(from,to,room.objective,radius))return false;
    if(radius>.25f&&rails)for(auto pit:rails->pits){pit.min.y=-100;pit.max.y=100;if(segmentBox(from,to,pit,radius).hit)return false;}
    if(radius>.25f)for(const auto &body:movementBodies)
        if(segmentBox(from,to,body,radius).hit)return false;
    if (canyon) {
        if (radius > .25f) {
            const bool raised=isCanyonCrossing() && (from.y>1.f || to.y>1.f);
            if(isCanyonCrossing() && !canyon->basin()->crossing->traversable(
                    from,to,radius,raised?std::span<const Box>(walls):std::span<const Box>{})) return false;
            if (!canyon->waterClear(from, to, radius))
                return false;
            if (isCanyonJunction() && radius==pedestalGeometry::PlayerRadius) {
                const auto &mesh=*canyon->basin();
                const int steps=std::max(1,int(std::ceil(planarDistance(from,to)/.15f)));
                for(int i=1;i<=steps;++i) {
                    const auto p=add(from,mul(sub(to,from),float(i)/steps));
                    if(!mesh.insideSurvey(p)&&!(mesh.crossing&&mesh.crossing->highRoutes&&mesh.crossing->highRoutes->onDeck(p)))return false;
                }
                if(raised) for(const auto &rise:mesh.crossing->rises)
                    for(auto site:canyonEncounter::obstacles(rise)) {
                        const auto b=rise.site(site.x,0,site.y);
                        const auto v=horizontal(sub(to,from));
                        const auto d=horizontal(sub(b,from));
                        const float t=std::clamp(dot(v,d)/std::max(1e-8f,dot(v,v)),0.f,1.f);
                        if(length(sub(d,mul(v,t)))<canyonEncounter::CoverReach-.002f) return false;
                    }
            } else {
                auto a = from, b = to;
                a.y = b.y = .12f;
                if (canyon->trace(a, b).hit)
                    return false;
                for (int n = 0; n < 8; ++n) {
                    const float angle = float(n) * Pi / 4;
                    const Vector3 offset{radius * std::cos(angle), 0, radius * std::sin(angle)};
                    if (canyon->trace(add(a, offset), add(b, offset)).hit)
                        return false;
                }
            }
            if(raised) return true; // Already tested walls along the walking surface.
        } else if (canyon->trace(from, to, radius).hit ||
                   (isCanyonCrossing() && canyon->basin()->crossing->trace(from,to,radius).hit))
            return false;
    }
    for (const auto &wall : walls)
        if (segmentBox(from, to, wall, radius).hit)
            return false;
    return true;
}
static SegmentHit traceWithWalls(const Arena &arena,const std::vector<Box> &walls,
                                 Vector3 from,Vector3 to,float radius) {
    auto best = arena.canyon ? arena.canyon->trace(from, to, radius) : SegmentHit{};
    if (arena.isCanyonCrossing()) {
        const auto raised=arena.canyon->basin()->crossing->trace(from,to,radius);
        if (raised.hit && (!best.hit || raised.t<best.t)) best=raised;
    }
    for (const auto &wall : walls) {
        const auto hit = segmentBox(from, to, wall, radius);
        if (hit.hit && (!best.hit || hit.t < best.t))
            best = hit;
    }
    return best;
}
SegmentHit Arena::trace(Vector3 from, Vector3 to, float radius) const {
    return traceWithWalls(*this,walls,from,to,radius);
}
SegmentHit traceFlightBoundary(const Arena &arena,Vector3 from,Vector3 to,float radius) {
    return traceWithWalls(arena,arena.flightCollisionPrepared?arena.flightWalls:arena.walls,from,to,radius);
}
bool Arena::sight(Vector3 from, Vector3 to) const {
    return clear(from, to, 0);
}
Vector3 Arena::move(Vector3 from, Vector3 delta, float radius) const {
    if (isCanyonJunction()) {
        // main.js moveGround (ffc1a9f). A clear diagonal may brush an
        // octagonal pedestal even when the axis-first detour hits it.
        const auto *surface = isCanyonCrossing() ? &*canyon->basin()->crossing : nullptr;
        const int steps = std::max(1, int(std::ceil(std::hypot(delta.x, delta.z) / .15f)));
        const float dx = delta.x / steps, dz = delta.z / steps;
        auto attempt = [&](float x, float z) {
            Vector3 p{from.x + x, from.y, from.z + z};
            if (radius==pedestalGeometry::PlayerRadius && !(surface && surface->highRoutes && surface->highRoutes->onDeck(p)))
                canyon->basin()->constrain(p);
            if (surface) {
                const auto floor = surface->floor(p, CanyonCrossing::walkingPad(radius));
                if (!floor || std::abs(*floor + .85f - from.y) > .32f)
                    return false;
                p.y = *floor + .85f;
            }
            if (blocked(p, radius) || !clear(from, p, radius))
                return false;
            from = p;
            return true;
        };
        for (int i = 0; i < steps; ++i) {
            if (attempt(dx, dz))
                continue;
            if (dx) attempt(dx, 0);
            if (dz) attempt(0, dz);
        }
        return from;
    }
    Vector3 x = add(from, {delta.x, 0, 0});
    if (!blocked(x, radius) && clear(from, x, radius))
        from = x;
    Vector3 z = add(from, {0, 0, delta.z});
    if (!blocked(z, radius) && clear(from, z, radius))
        from = z;
    return from;
}
} // namespace dw
