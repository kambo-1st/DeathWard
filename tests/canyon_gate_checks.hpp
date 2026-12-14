#pragma once
#include "world/Dungeon.hpp"
#include <stdexcept>

namespace dw::canyonChecks {
// A blocked start also gives an empty path. Prove the same two positions
// work in both directions before testing the seal, including in shops.
inline void checkSeals(Arena &arena, int room) {
    auto verify = [&](bool sealed) {
        for (int link : arena.rooms[size_t(room)].passages) {
            for (int side : {0, 1}) {
                const auto a = arena.doorApproach(link, side);
                const auto b = arena.doorApproach(link, 1 - side);
                if (arena.blocked(a, .48f) || arena.blocked(b, .48f))
                    throw std::runtime_error("canyon passage approach is obstructed");
                const auto route = arena.path(a, b, .48f);
                if (sealed && !route.empty())
                    throw std::runtime_error("canyon feature bypasses a sealed exit");
                if (!sealed && (route.empty() || distance(route.back(), b) > .01f))
                    throw std::runtime_error("open canyon passage does not connect its two approaches");
            }
        }
    };
    verify(false);
    arena.sealRoom(room);
    verify(true);
    arena.sealRoom(-1);
}
} // namespace dw::canyonChecks
