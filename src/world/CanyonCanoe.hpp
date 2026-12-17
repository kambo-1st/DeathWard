#pragma once
#include "core/Types.hpp"
#include <array>
#include <vector>

namespace dw {
struct Arena;

// Stored with the generated survey. Only the rider's progress goes into a save.
struct CanoeRoute {
    struct Landing {
        int room;
        Vector3 shore; // Safe standing position, including the player's body offset.
    };
    struct Sample { Vector3 position; float distance; };
    struct Pose { Vector3 position, forward; };

    static constexpr float Speed = 10.5f, BoardTime = .32f;
    static constexpr float Scale = .76f; // 4.58 by 1.20 world units
    std::array<Landing,2> stops;
    int passage = -1;
    std::vector<Sample> course;

    float length() const { return course.back().distance; }
    float duration() const { return 2*BoardTime + length()/Speed; }
    int side(int room) const { return stops[0].room==room ? 0 : stops[1].room==room ? 1 : -1; }
    Vector3 point(float metres) const;
    Pose pose(int from, float elapsed) const;
};
std::vector<CanoeRoute> planCanoes(const Arena &arena);
}
