#pragma once
#include "render/CanyonPassages.hpp"
#include <span>

namespace dw {
// Connect the first creek to a spare passage after the arch, independent
// creeks, slides and optional footpaths have claimed their sites.
class CanyonCreekBend {
    using Bed = std::vector<GroundDeposit>;
    const Arena &arena;
    const CanyonAppearance &view;
    CanyonPassages &passages;
    const CreekStyles &styles;

    static Vector3 mix(Vector3 p, Vector3 q, float k) {
        return add(p, mul(sub(q, p), k));
    }
    bool clear(Vector3 p, float radius) const {
        if (!view.insideSurvey(p) ||
            !CanyonTrailDetail::clearGround(arena, view, p, radius, float(styles.placement.extraGap), true))
            return false;
        for (const auto &d : passages.detail.deposits)
            if ((d.strength < 0 || d.mask != GroundMask::Soil) &&
                planarDistance(p, d.centre) < radius + d.radius + .65f)
                return false;
        for (const auto &canoe : view.canoes)
            for (const auto &stop : canoe.stops)
                if (planarDistance(stop.shore, p) < 2.54f + radius)
                    return false;
        return true;
    }
    bool supported(Vector3 p, float radius) const {
        if (!clear(p, radius))
            return false;
        for (int k = 0; k < 12; ++k) {
            const auto q = add(p, rotateY({radius * .93f, 0, 0}, k * Pi / 6));
            if (std::abs(view.height(q.x, q.z)) > .05f)
                return false;
        }
        return true;
    }

    // Fit a continuous, narrow course first. It is the fallback where
    // widening the turn would reach the cliffs or the protected room center.
    Bed fit(int room, Vector3 a, Vector3 b, float phase) const {
        const auto c = horizontal(arena.rooms[room].center);
        auto u = sub(a, c), w = sub(b, c);
        bool x = std::abs(u.x) > std::abs(u.z);
        if (x == (std::abs(w.x) > std::abs(w.z)))
            return {};
        Vector3 corner = x ? Vector3{u.x, 0, w.z} : Vector3{w.x, 0, u.z};
        const int count = int((planarDistance(u, corner) + planarDistance(w, corner)) / .53f) + 1;
        for (float extent : {1.f, 1.08f, .96f, 1.14f, 1.2f, 1.25f, 1.32f}) {
            const auto elbow = add(c, mul(corner, extent));
            auto p1 = mix(a, elbow, .91f), p2 = mix(b, elbow, .91f);
            Bed bed;
            bed.reserve(count + 1);
            for (int n = 0; n <= count; ++n) {
                float t = float(n) / count;
                auto l = mix(p1, p2, t);
                auto p = mix(mix(mix(a, p1, t), l, t), mix(l, mix(p2, b, t), t), t);
                float offset =
                    std::sin(Pi * t) * (.44f * std::sin(12 * t + phase) + .17f * std::sin(24 * t + phase));
                p = add(p, mul(unit(corner), offset));
                float r = 1.36f + .25f * std::cos(t * 14.f + phase) + .11f * std::cos(t * 27.f);

                if (!supported(p, r) || (!bed.empty() && planarDistance(bed.back().centre, p) > r))
                    break;
                bed.push_back({p, r, .91f + .058f * std::sin(t * 19 + phase)});
            }
            if (int(bed.size()) == count + 1)
                return bed;
        }
        return {};
    }

    // Smooth by distance along the channel. Blend both ends back into the
    // surveyed passages, trying smaller radii at constricted corners.
    void smooth(Bed &bed, std::span<GroundDeposit> first, bool atEnd, Bed &second, bool reversed,
                float phase) const {
        const auto a = bed.front().centre, b = bed.back().centre;
        struct Mark {
            Vector3 p;
            float s;
        };
        std::vector<Mark> marks;
        auto push = [&](Vector3 q) {
            float dist = marks.empty() ? 0.f : planarDistance(marks.back().p, q);
            if (marks.empty() || dist > .001f)
                marks.push_back({q, marks.empty() ? 0.f : marks.back().s + dist});
        };
        auto side = [&](const auto &path, bool backward, bool arriving) {
            for (size_t n = 0; n < path.size(); ++n) {
                auto &q = path[backward ? path.size() - 1 - n : n];
                if (planarDistance(arriving ? a : b, q.centre) < 7.f)
                    push(q.centre);
            }
        };
        side(first, !atEnd, true);
        for (auto &q : bed)
            push(q.centre);
        side(second, reversed, false);
        float total = marks.back().s;
        auto locate = [&](float x) {
            auto t =
                std::lower_bound(marks.begin(), marks.end(), x, [](auto &m, float s) { return m.s < s; });
            if (t == marks.begin())
                return t->p;
            if (t == marks.end())
                return marks.back().p;
            return mix((t - 1)->p, t->p, (x - (t - 1)->s) / (t->s - (t - 1)->s));
        };
        const int steps = int(std::ceil((total - 4.f) / .44f));
        if (steps <= 0)
            return;
        for (float sigma : {3.6f, 3.15f, 2.7f, 2.25f, 1.8f, 1.35f, .85f}) {
            Bed trial;
            trial.reserve(steps + 1);
            for (int n = 0; n <= steps; ++n) {
                float t = float(n) / steps, x = 2.f + (total - 4.f) * t;
                float alpha = std::clamp(std::min(x - 2.f, total - 2.f - x) / 3.3f, 0.f, 1.f);
                Vector3 p{};
                float sum = 0;
                for (int r = -20; r <= 20; ++r) {
                    float wt = std::exp(-.5f * r * r / 49.f);
                    p = add(p, mul(locate(x + r * sigma / 7.f), wt));
                    sum += wt;
                }
                p = mix(locate(x), mul(p, 1.f / sum), alpha);
                const auto tang = unit(sub(locate(x + 1.6f), locate(x - 1.6f)));
                float r = 1.42f + .28f * std::cos(x * .78f + phase) + .12f * std::sin(x * 1.29f) +
                          .07f * std::sin(x * 2.35f + phase);
                Vector3 dir{-tang.z, 0, tang.x};
                p = add(p,
                        mul(dir, alpha * (.22f * std::sin(x * .87f + phase) + .12f * std::sin(x * 1.44f))));
                while (r >= .91f && !supported(p, r))
                    r -= .1f;
                if (r < .91f || (!trial.empty() && planarDistance(p, trial.back().centre) > r))
                    break;
                trial.push_back({p, r, .91f + .058f * std::sin(x * .86f + phase)});
            }
            if (int(trial.size()) != steps + 1)
                continue;

            // Fade just the two former tips. The lake, if present, follows
            // the first strip in the atlas and must keep its full strength.
            auto taper = [](auto &strip, Vector3 tip) {
                for (auto &q : strip)
                    q.strength *= std::clamp((planarDistance(tip, q.centre) - 2.4f) / 1.8f, 0.f, 1.f);
            };
            taper(first, a);
            taper(second, b);
            bed = std::move(trial);
            return;
        }
    }

    void gravel(const Bed &bed, std::vector<CanyonTrailDetail::Stone> &stones, Random &rng,
                float phase) const {
        for (int n = 1; n < int(bed.size()) - 1; ++n) {
            auto &s = bed[n];
            auto axis = unit(sub(bed[n + 1].centre, bed[n - 1].centre));
            Vector3 side{-axis.z, 0, axis.x};
            float bar = std::sin(phase + n * .27f);
            for (int k = 0; k < 1 + int(4 * std::abs(bar)); ++k) {
                auto q = add(add(s.centre, mul(axis, rng.real(-.33f, .33f))),
                             mul(side, (bar * .71f + rng.real(-.32f, .32f)) * s.radius));
                float r = rng.real(.066f, .25f);
                if (!clear(q, .6f * r))
                    continue;
                bool free = true;
                for (auto &edge : arena.passages)
                    for (auto &gate : edge.gates)
                        if (sphereBox({q.x, .6f, q.z}, r + .52f, gate))
                            free = false;
                for (auto &z : stones)
                    if (planarDistance(q, z.position) < .36f * (r + z.span))
                        free = false;
                if (!free)
                    continue;
                constexpr unsigned colours[]{0xc8804c, 0xe89c57, 0xb87349, 0xebba78, 0xa16342};
                stones.push_back({q, r, rng.real(-Pi, Pi), rng.real(.57f, .96f), colours[rng.bounded(5)]});
            }
        }
    }
    bool available(size_t link, int farRoom) const {
        if (passages.windArch && passages.windArch->link == link)
            return false;
        for (const auto &patch : passages.detail.patches) {
            if (patch.link == link)
                return false;
            if (patch.creek)
                for (int other : arena.passages[patch.link].rooms)
                    if (other == farRoom)
                        return false;
        }
        for (const auto &edge : arena.passages)
            if (edge.secret)
                for (int other : edge.rooms)
                    if (other == farRoom)
                        return false;
        return true;
    }
    bool tryLink(size_t link, int i, int j) const {
        auto &d = passages.detail;
        const auto &right = arena.passages[link];
        if (!available(link, right.rooms[1 - j]))
            return false;
        CanyonTrailDetail ext;
        CreekStyles options = styles;
        options.lakes = false;
        if (!ext.addPath(arena, view, link, d.layers.positive, options))
            return false;
        for (const auto &q : ext.deposits)
            if (!clear(q.centre, q.radius))
                return false;

        // The first creek always owns the positive soil layer. A second
        // independent creek can use the other layer, even on a mixed floor.
        auto first = std::span(d.deposits).first(d.patches.front().channelSamples);
        auto &second = ext.deposits;
        const auto a = (i ? first.back() : first.front()).centre;
        const auto b = (j ? second.back() : second.front()).centre;
        Random rng(arena.visualSeed ^ 0x726976756c6574ULL ^ (uint64_t(link) << 32));
        const float phase = rng.real(0.f, Pi * 2);
        auto bed = fit(right.rooms[j], a, b, phase);
        if (bed.empty())
            return false;
        smooth(bed, first, i != 0, second, j != 0, phase);
        gravel(bed, ext.patches.front().stones, rng, phase);
        ext.patches.front().channelStart = d.deposits.size() + bed.size();
        d.patches.push_back(std::move(ext.patches.front()));
        d.deposits.insert(d.deposits.end(), bed.begin(), bed.end());
        d.deposits.insert(d.deposits.end(), second.begin(), second.end());
        return true;
    }
    CanyonCreekBend(const Arena &arena, const CanyonAppearance &view, CanyonPassages &paths,
                    const CreekStyles &styles)
        : arena(arena), view(view), passages(paths), styles(styles) {}

  public:
    static bool extend(const Arena &arena, const CanyonAppearance &view, CanyonPassages &paths,
                       const CreekStyles &styles) {
        const auto &patches = paths.detail.patches;
        if (!styles.continuousCreeks || patches.empty() || !patches.front().creek || !view.crossing)
            return false;
        const auto &left = arena.passages[patches.front().link];
        const CanyonCreekBend bend(arena, view, paths, styles);
        for (size_t link = CanyonCrossing::Chute + 1; link < arena.passages.size(); ++link) {
            const auto &right = arena.passages[link];
            if (right.secret || right.from.y > 1 || right.to.y > 1 || view.surface.trails[link].empty() ||
                planarDistance(right.from, right.to) < 5)
                continue;
            for (int i = 0; i < 2; ++i)
                for (int j = 0; j < 2; ++j)
                    if (left.rooms[i] == right.rooms[j] && left.rooms[1 - i] != right.rooms[1 - j] &&
                        bend.tryLink(link, i, j))
                        return true;
        }
        return false;
    }
};
} // namespace dw
