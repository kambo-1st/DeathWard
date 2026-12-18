#pragma once
#include "core/Types.hpp"
#include <numbers>
#include <optional>
#include <utility>

namespace dw {
// Dust Devils 4437289, dust.js. The seed belongs to the terrain; only
// the visible-world clock needs to survive a save or a repeated draw.
struct CanyonDust {
    std::optional<double> visible, checkpoint;
    void advance(float seconds, bool paused) {
        if (!(seconds > 0)) return;
        visible = visible.value_or(0.) + std::min(double(seconds), .05);
        // Pause animates the air without rewriting the last playable frame.
        if (!paused) checkpoint = visible;
    }
    void restore(std::optional<double> saved) { visible = checkpoint = saved; }

    static constexpr double Width = 36, Depth = 22;
    struct Mote {
        double x, z, height, phase, speed, opacity;
    };
    using Patch = std::array<Mote, 140>;
    static Patch patch(uint64_t seed) {
        Random random(seed ^ 0x464c45434b53ULL);
        auto draw = [&] { return double(random.next() >> 11) * 0x1p-53; };
        Patch result;
        for (auto &m : result)
            m = {draw() * Width, draw() * Depth, .4 + draw() * 7.4, draw() * 2 * std::numbers::pi,
                 .85 + draw() * .5, .7 + draw() * .3};
        return result;
    }

    // Orthographic canyon camera. Bound the ground footprint at any yaw,
    // including the projection of elevated terrain at the shallowest tilt.
    // The camera only selects copies. It never contributes to a coordinate.
    template<class Floor>
    static void collect(const Patch &patch, double time, const Camera3D &camera, float aspect,
                        Floor floor, std::vector<Vector4> &out) {
        out.clear();
        const auto eye = unit(sub(camera.position, camera.target));
        const double incline = std::max(.4, double(eye.y));
        const double span = .5 * camera.fovy * std::hypot(double(aspect), 1. / incline);
        const double radius = span + 12.;
        const auto &focus = camera.target;
        // Project both the basin and the highest shelf plus airborne height.
        auto limits = [&](double center, double slope) {
            const double a = (-1. - focus.y) * slope, b = (28. - focus.y) * slope;
            return std::pair{center - radius + std::min(a,b), center + radius + std::max(a,b)};
        };
        const auto [left, right] = limits(focus.x, eye.x / incline);
        const auto [back, front] = limits(focus.z, eye.z / incline);
        for (const auto &m : patch) {
            const double drift = time * m.speed;
            const double wind = std::fmod(m.x + drift, Width);
            const double lift = m.height + .19 * std::sin(m.phase + drift);
            const double x0 = wind + std::ceil((left - wind) / Width) * Width;
            const double z0 = m.z + std::ceil((back - m.z) / Depth) * Depth;
            for (double z = z0; z < front; z += Depth)
                for (double x = x0; x < right; x += Width)
                    out.push_back({float(x), float(floor(float(x), float(z)) + lift), float(z), float(m.opacity)});
        }
    }
};
} // namespace dw
