#pragma once
#include "core/VisualSettings.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/Dungeon.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace dw {
// A fixed world-space mask for the upper tiers of distant rock. Only the renderer's
// upload buffer uses this height, so rotating the camera never moves the landscape.
class BackgroundCliffs {
    const Arena &arena;
    const CanyonAppearance &view;
    const CanyonTerrain &grid;
    std::vector<float> weights;
    float amount;
    static constexpr float diagonal = .707106781f;

    static float fade(float low, float high, float value) {
        const float t = std::clamp((value - low) / (high - low), 0.f, 1.f);
        return t * t * (3 - 2 * t);
    }

    // Camera direction relative to the closest room and clearance from ALL room bounds.
    struct Position { float behind, clearance; };
    Position position(Vector3 p) const {
        float closest = 1e20f, facing = 0, gap = 1e20f;
        for (const auto &room : arena.rooms) {
            const float dx = p.x - room.center.x, dz = p.z - room.center.z;
            const float d = dx * dx + dz * dz;
            if (d < closest) {
                closest = d;
                facing = -(dx + dz) * diagonal;
            }
            const auto &box = room.bounds;
            const float x = std::max(box.min.x - p.x, p.x - box.max.x);
            const float z = std::max(box.min.z - p.z, p.z - box.max.z);
            gap = std::min(gap, std::max(x, z));
        }
        return {facing / std::sqrt(std::max(.0001f, closest)), gap};
    }

    bool protectedGround(Vector3 p) const {
        if (p.y < .65f || view.nearWater(p) || (std::abs(p.x) < 25 && std::abs(p.z) < 8))
            return true;
        for (const auto &rise : view.crossing->rises) {
            if (rise.distanceToRim(p) < .7f) return true;
            for (int side = 0; side < rise.stairCount(); ++side) {
                const auto q = rise.stairLocal(side, p);
                if (std::abs(q.x) < 2.8f && q.z >= rise.lip() && q.z < rise.foot() + 1)
                    return true;
            }
        }
        return false;
    }

    void protectApproaches() {
        // A ridge behind one room can be in front of its neighbour. Protect both
        // the shelf around each ground sample and its view towards the 45 degree camera.
        struct Offset { int x, z; float limit; };
        std::vector<Offset> offsets;
        const int range = int(std::ceil(37 / grid.step));
        for (int z = -range; z <= range; ++z) {
            for (int x = -range; x <= range; ++x) {
                const float ahead = (x + z) * diagonal * grid.step;
                const float side = std::abs(x - z) * diagonal * grid.step;
                float limit = fade(4.5f, 8.5f, grid.step * std::sqrt(float(x * x + z * z)));
                if (ahead >= -1.6f)
                    limit = std::min(limit, std::max(fade(18.5f, 22.f, side), fade(27.f, 32.f, ahead)));
                if (limit < 1) offsets.push_back({x, z, limit});
            }
        }
        auto protect = [&](int i, int j) {
            for (auto offset : offsets) {
                const int x = i + offset.x, z = j + offset.z;
                if (x < 0 || x >= grid.width || z < 0 || z >= grid.depth) continue;
                auto &w = weights[z * grid.width + x];
                w = std::min(w, offset.limit);
            }
        };
        for (int z = 0; z < grid.depth; ++z)
            for (int x = 0; x < grid.width; ++x)
                if (protectedGround(grid.vertex(x, z))) protect(x, z);
        for (const auto &trail : grid.trails)
            for (auto p : trail) protect(cellX(p), cellZ(p));
        for (const auto &road : grid.road) protect(cellX(road.position), cellZ(road.position));
    }

    int cellX(Vector3 p) const { return int(std::round((p.x - grid.x) / grid.step)); }
    int cellZ(Vector3 p) const { return int(std::round((p.z - grid.z) / grid.step)); }

    void protectDecorations() {
        const int pad = int(std::ceil(6 / grid.step));
        for (const auto &d : view.decorations) {
            if (d.excluded != CanyonDecoration::Exclusion::None || d.position.y < 2) continue;
            const int i = cellX(d.position), j = cellZ(d.position);
            for (int z = std::max(0, j - pad); z <= std::min(grid.depth - 1, j + pad); ++z)
                for (int x = std::max(0, i - pad); x <= std::min(grid.width - 1, i + pad); ++x) {
                    const auto p = grid.vertex(x, z);
                    const float dx = p.x - d.position.x, dz = p.z - d.position.z;
                    auto &w = weights[z * grid.width + x];
                    w = std::min(w, fade(3.7f, 5.7f, std::sqrt(dx * dx + dz * dz)));
                }
        }
    }

  public:
    BackgroundCliffs(const Arena &a, const CanyonAppearance &v, int percent)
        : arena(a), view(v), grid(v.surface),
          amount(float(std::clamp(percent, 0, VisualSettings::MaxBackgroundCliffLift) * .01)) {
        if (!amount || !a.isCanyonFloor() || a.roomCount() <= 5 || !v.parameters.enabled || !v.crossing)
            return;
        weights.assign(grid.heights.size(), 1);
        protectApproaches();
        protectDecorations();
        for (int z = 0; z < grid.depth; ++z)
            for (int x = 0; x < grid.width; ++x) {
                auto &w = weights[z * grid.width + x];
                if (!w) continue;
                const auto [behind, gap] = position(grid.vertex(x, z));
                w *= fade(.08f, .65f, behind) * fade(1.7f, 5.f, gap);
            }
    }

    void apply(Vector3 &p) const {
        if (weights.empty() || p.y <= 4.4f) return;
        const float x = (p.x - grid.x) / grid.step, z = (p.z - grid.z) / grid.step;
        const int i = int(std::floor(x)), j = int(std::floor(z));
        if (i < 0 || j < 0 || i + 1 >= grid.width || j + 1 >= grid.depth) return;
        const int a = j * grid.width + i, b = a + grid.width;
        float w = std::lerp(std::lerp(weights[a], weights[a + 1], x - i),
                            std::lerp(weights[b], weights[b + 1], x - i), z - j);
        if (w <= 0) return;
        // Recheck the displaced vertex so interpolation cannot lift a protected rim.
        const auto [behind, gap] = position(p);
        w *= fade(0, .15f, behind) * fade(1, 2.4f, gap) * fade(4.4f, 6.3f, p.y);
        if (w > 0 && !view.nearWater(p)) p.y *= 1.f + amount * w;
    }
};
} // namespace dw
