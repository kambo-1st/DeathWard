#include "world/Dungeon.hpp"
#include "canyon_gate_checks.hpp"
#include <iostream>
#include <stdexcept>
using namespace dw;
namespace {
void check(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
void verify(uint64_t seed, bool river) {
    Arena arena(seed, MissionTheme::Canyon, river);
    const auto &field = *arena.canyon;
    check(field.road.size() > 20 && field.roadRooms.size() == 3 && field.roadPassages.size() == 2,
          "sampled layouts provide one continuous road through three connected rooms");
    check(arena.roomAt(add(field.road.front().position, {0, .85f, 0})) == field.roadRooms.front() &&
              arena.roomAt(add(field.road.back().position, {0, .85f, 0})) == field.roadRooms.back(),
          "the road reaches both declared endpoint rooms without truncating at a bend");
    if (river && (seed == 4 || seed == 59)) {
        const auto kind = seed == 4 ? RoomKind::Shop : RoomKind::Power;
        check(arena.rooms[size_t(field.roadRooms.front())].kind == kind ||
                  arena.rooms[size_t(field.roadRooms.back())].kind == kind,
              "the regression seed exercises the shop or treasure approach");
    }
    const auto heights = field.heights;
    const auto floors = arena.floorCells;
    auto repeat = arena;
    repeat.canyon = std::make_shared<CanyonTerrain>(field);
    planCanyonRoad(repeat);
    check(heights == repeat.canyon->heights && floors == repeat.floorCells,
          "road planning never changes terrain or navigation");
    check(field.road.size() == repeat.canyon->road.size() && field.roadRooms == repeat.canyon->roadRooms &&
              field.roadPassages == repeat.canyon->roadPassages,
          "the same seed repeats its road route");
    for (size_t i = 0; i < field.road.size(); ++i) {
        const auto &p = field.road[i], &other = repeat.canyon->road[i];
        check(distance(p.position, other.position) < .00001f && p.width == other.width &&
                  p.along == other.along,
              "road positions, widths and wheel-rut coordinates repeat");
        const auto water = field.riverSample(p.position);
        check(water.distance > water.width + p.width + .5f,
              "the complete road and its shoulders remain separate from rivers");
        for (size_t j = i + 1; j < field.road.size(); ++j)
            if (field.road[j].along - p.along > 10)
                check(distance(p.position, field.road[j].position) >= 3.8f,
                      "distant stretches of the road never overlap each other");
        if (i == 0)
            continue;
        const auto &a = field.road[i - 1];
        check(p.along > a.along && distance(p.position, a.position) < 3.2f,
              "the road has continuous ordered segments");
        const int steps = std::max(1, int(std::ceil(distance(a.position, p.position) / .2f)));
        for (int n = 0; n <= steps; ++n) {
            const auto q = add(a.position, mul(sub(p.position, a.position), float(n) / steps));
            for (int k = 0; k < 12; ++k) {
                const float angle = k * Pi / 6;
                const auto edge =
                    add(q, {(p.width + .4f) * std::cos(angle), 0, (p.width + .4f) * std::sin(angle)});
                const float h = field.height(edge.x, edge.z);
                check(h >= -.015f && h < .12f, "road shoulders never paint water, cliffs or solid cover");
            }
        }
    }
    // A gate intentionally interrupts a road. Check the shoulders with
    // the gates open and the permanent cart and pedestal collisions intact.
    for (auto &p : arena.passages) {
        p.locked = false;
        p.sealed = {false, false};
    }
    arena.rebuildWalls();
    for (int room : field.roadRooms) {
        if (field.riverKind == CanyonRiverKind::Interior)
            check(std::find(field.riverRooms.begin(), field.riverRooms.end(), room) == field.riverRooms.end(),
                  "interior river and road regions occupy separate rooms");
        const auto &layout = arena.rooms[size_t(room)];
        if (layout.kind == RoomKind::Shop || layout.kind == RoomKind::Power) {
            check(room != field.roadRooms[1], "the road never runs through a cart or pedestal");
            const int end = room == field.roadRooms.front() ? 0 : 1;
            const auto &passage = arena.passages[size_t(field.roadPassages[end])];
            const auto gate = passage.rooms[0] == room ? passage.from : passage.to;
            const auto finish = end ? field.road.back().position : field.road.front().position;
            check(dot(horizontal(sub(finish, layout.center)), horizontal(sub(gate, layout.center))) > 0,
                  "the road finishes on the gate side of the occupied centre");
            for (const auto &point : field.road)
                if (arena.roomAt(add(point.position, {0, .85f, 0})) == room)
                    check(!arena.blocked(add(point.position, {0, .85f, 0}), point.width + .4f),
                          "road shoulders stay clear of the cart or pedestal");
        }
        const auto size = sub(layout.bounds.max, layout.bounds.min);
        check(field.roadSample(layout.center).distance < std::min(size.x, size.z) * .25f,
              "the worn track passes through the interior of each selected room");
    }
    for (int link : field.roadPassages) {
        const auto &p = arena.passages[size_t(link)];
        for (auto gate : {p.from, p.to})
            check(field.roadSample(gate).distance < 1, "roads align with existing passage entrances");
    }
    canyonChecks::checkSeals(arena, field.roadRooms[1]);
    std::cout << "PASS road seed " << seed << " river " << int(field.riverKind) << ": "
              << int(field.road.back().along) << "m, rooms";
    for (int room : field.roadRooms)
        std::cout << ' ' << room + 1;
    std::cout << '\n';
}
} // namespace
int main() {
    try {
        for (uint64_t seed : {0ULL, 1ULL, 2ULL, 3ULL, 4ULL, 5ULL, 6ULL, 7ULL, 42ULL, 59ULL, 1866ULL, 69175541ULL})
            verify(seed, true);
        for (uint64_t seed : {42ULL, 1866ULL})
            verify(seed, false);
    } catch (const std::exception &e) {
        std::cerr << "FAIL " << e.what() << '\n';
        return 1;
    }
}
