#pragma once
#include "render/WesternScene.hpp"
#include "world/CanyonCliff.hpp"
#include <algorithm>
#include <cmath>

namespace dw {
// A temporary, seeded pass over the scenery of a generated floor. Only the
// rendering placements change. Never consume a simulation or layout roll.
class CanyonRiverPlants {
    using Asset = WesternAsset;
    using Plant = WesternPlacement;
    struct Root {
        size_t index;
        Vector3 position;
        float radius, shrub;
        uint32_t seed;
    };
    static Vector3 base(const Plant &p) {
        return horizontal(mul(add(p.bounds.min, p.bounds.max), .5f));
    }

    std::vector<Root> movedRoots;
    const Arena &arena;
    const CanyonAppearance &view;
    const WesternScene &scene;
    std::vector<Plant> &plants;
    struct Site {
        Vector3 p, tangent, inland;
    };
    std::vector<Site> spots;
    std::vector<Vector3> roots;

    // Sample both actual margins. Crossing a nominal river width is not
    // sufficient on the shallows, cut banks or the bent upper reaches.
    void sample() {
        const auto &path = view.surface.river;
        for (size_t i = 1; i + 1 < path.size(); ++i) {
            const auto &r = path[i];
            const auto dir = unit(horizontal(sub(path[i + 1].position, path[i - 1].position)));
            const auto at = horizontal(r.position);
            if (view.height(at.x, at.z) >= CanyonTerrain::WaterLevel)
                continue;
            for (int sign : {-1, 1}) {
                const Vector3 inward{-dir.z * sign, 0, dir.x * sign};
                float d = 0;
                for (; d <= r.width + 4; d += .22f) {
                    const auto q = add(at, mul(inward, d));
                    if (view.height(q.x, q.z) >= CanyonTerrain::WaterLevel)
                        break;
                }
                if (d > r.width + 4)
                    continue;
                spots.push_back({add(at, mul(inward, d)), dir, inward});
            }
        }
    }

    bool safe(Vector3 p, int room, float radius) const {
        const auto &r = arena.rooms[room];
        const float gap = radius + .24f;
        const auto away = sub(p, r.center);
        if (std::abs(away.x) > r.bounds.max.x - r.center.x + 1 ||
            std::abs(away.z) > r.bounds.max.z - r.center.z + 1 || planarDistance(p, r.center) < 4.0f + gap ||
            planarDistance(p, r.entry) < 1.9f + gap || planarDistance(p, r.exit) < 1.9f + gap ||
            planarDistance(p, r.objective) < 2.1f + gap || planarDistance(p, r.reward) < 1.7f + gap)
            return false;
        if (!view.insideSurvey(p) || std::abs(view.height(p.x, p.z)) > .012f ||
            view.ford->excludesPlant(p, gap + .42f))
            return false;
        const auto wet = view.surface.riverSample(p);
        if (wet.distance - wet.width < .28f + radius || wet.distance - wet.width > 6.9f)
            return false;
        const auto road = view.surface.roadSample(p);
        if (road.distance < road.width + gap + .4f)
            return false;
        for (const auto &boat : view.canoes)
            for (const auto &stop : boat.stops)
                if (planarDistance(stop.shore, p) < 2.25f + gap)
                    return false;
        if (view.camp && (planarDistance(p, view.camp->ring) < 1.45f + gap ||
                          planarDistance(p, view.camp->wood) < 1.05f + gap))
            return false;
        for (const auto &rise : view.crossing->rises)
            if (rise.distanceToRim(p) < CanyonCrossing::Rise::Run + gap)
                return false;
        const Vector3 q{p.x, .58f, p.z};
        for (const auto &edge : arena.passages)
            for (const auto &box : edge.gates)
                if (sphereBox(q, 1.f + gap, box))
                    return false;
        for (const auto &prop : arena.floorProps)
            if (sphereBox(q, gap + .48f, prop.bounds))
                return false;
        for (const auto &box : arena.obstacles)
            if (sphereBox(q, .48f + gap, box))
                return false;
        for (const auto &box : arena.movementBodies)
            if (sphereBox(q, .48f + gap, box))
                return false;
        const auto level = view.crossing->floor({p.x, .85f, p.z}, radius);
        if (!level || std::abs(*level) > .01f)
            return false;
        for (int i = 0; i < 10; ++i) {
            const auto edge = add(p, rotateY({radius, 0, 0}, Pi * .2f * i));
            if (std::abs(view.height(edge.x, edge.z)) > .018f)
                return false;
        }
        for (const auto &m : movedRoots)
            if (planarDistance(p, m.position) < .65f * (m.radius + radius))
                return false;
        for (const auto &v : plants) {
            if (v.bounds.min.y > .8f || v.bounds.max.y < .10f || isCrown(v.asset))
                continue;
            auto at = base(v);
            float dx = std::abs(p.x - at.x), dz = std::abs(p.z - at.z);
            if (dx > 2 || dz > 2)
                continue;
            const auto half = mul(sub(v.bounds.max, v.bounds.min), .5f);
            const float sum = .52f * radius + .52f * std::max(half.x, half.z);
            if (dx * dx + dz * dz < sum * sum)
                return false;
        }
        return true;
    }

    // Use the ordinary Synty shrub and Frontier crowns. Each branch
    // inherits the single root's density threshold, including at 0%.
    void foliage(int room, Vector3 p, float scale, uint32_t seed, int threshold) {
        const auto crown = seed % 4 == 0 ? Asset::ScrubGold : Asset::Scrub;
        const auto box = scene.assetBounds(crown);
        const auto shape = sub(box.max, box.min);
        CliffRandom random{seed};
        scrubProfile(
            random, double(p.x) - arena.rooms[room].center.x, false,
            [&](double u, double v, double w, double r, double angle) {
                const float sc = 1.84f * scale * float(r) / std::max(shape.x, shape.z);
                const auto leaf = add(p, mul({float(u), float(v), float(w)}, scale));
                const auto pad = mul(shape, .5f * sc);
                plants.push_back(
                    {crown, {sub(leaf, pad), add(leaf, pad)}, float(angle), true, room, sc, threshold});
            });
    }

    // Only reassign existing grass slots. Their own visibility thresholds
    // are retained, so even fractional changes on the density slider agree.
    void dress(int room, int tier) {
        const auto &r = arena.rooms[room];
        if (r.secret || r.center.y > 1.5f)
            return;
        Random rng(arena.visualSeed ^ 0x526970617269616eULL ^ (uint64_t(room) << 17) ^ uint64_t(tier));
        std::vector<size_t> pool;
        for (size_t i = 0; i < plants.size(); ++i) {
            const auto &p = plants[i];
            if (p.decorationRoom != room || p.asset != Asset::GrassB || int(p.vegetationLevel > 250) != tier)
                continue;
            const auto d = view.surface.riverSample(base(p));
            if (d.distance > d.width + 5.8f)
                pool.push_back(i);
        }
        const int cap = std::min(24, int(std::round(pool.size() * .69f)));
        if (cap < 2)
            return;
        std::vector<Site> sites;
        for (auto s : spots)
            if (planarDistance(s.p, r.center) < length(sub(r.bounds.max, r.bounds.min)) * .55f)
                sites.push_back(s);
        for (size_t n = sites.size(); n > 1; --n)
            std::swap(sites[n - 1], sites[rng.bounded(unsigned(n))]);
        for (size_t n = pool.size(); n > 1; --n)
            std::swap(pool[n - 1], pool[rng.bounded(unsigned(n))]);
        int moved = 0;
        for (auto s : sites) {
            if (moved >= cap)
                break;
            if (std::any_of(roots.begin(), roots.end(),
                            [&](Vector3 q) { return planarDistance(q, s.p) < (tier ? 2.45f : 4.7f); }))
                continue;
            const int count = 3 + int(rng.bounded(4));
            const float drift = rng.bounded(2) ? 1.f : -1.f;
            const float anchor = rng.real(1.05f, 2.1f);
            int size = 0;
            for (int attempt = 0; attempt < 14 && size < count && moved < cap; ++attempt) {
                const bool tail = size >= count - 1;
                float along = size ? rng.real(-1.9f, 2.15f) * drift : 0;
                float inset = size ? rng.real(.6f, tail ? 4.5f : 2.64f) : anchor;
                if (tail)
                    inset = std::max(2.6f, inset);
                const auto p = add(s.p, add(mul(s.inland, inset), mul(s.tangent, along)));
                // A taller centre surrounded by low, irregular blades.
                const float t = rng.real(0, 1);
                const bool thicket = !size || (!tail && t < .36f);
                const Asset asset = thicket ? Asset::Bush
                                    : tail  ? Asset::GrassB
                                            : (t < .64f   ? Asset::DesertGrass
                                               : t < .86f ? Asset::GrassB
                                                          : Asset::GreenBush);
                const float shrub = !size ? rng.real(.46f, .62f) : rng.real(.31f, .45f);
                const float height = thicket ? shrub * 1.35f
                                     : tail  ? rng.real(.45f, .69f)
                                             : rng.real(.54f, .91f);
                const auto bounds = scene.assetBounds(asset);
                const auto native = sub(bounds.max, bounds.min);
                float scale = height / native.y;
                float rad = thicket ? 1.73f * shrub : .5f * std::hypot(native.x, native.z) * scale;
                if (!safe(p, room, rad)) {
                    if (!size)
                        break;
                    continue;
                }
                if (!size)
                    roots.push_back(s.p);
                auto &slot = plants[pool[moved]];
                movedRoots.push_back({pool[moved], p, rad, thicket ? shrub : 0.f, 0});
                const float yaw = rng.real(-Pi, Pi), c = std::abs(std::cos(yaw)),
                            sn = std::abs(std::sin(yaw));
                const Vector3 half{.5f * scale * (native.x * c + native.z * sn), 0,
                                   .5f * scale * (native.z * c + native.x * sn)};
                const auto ground = add(p, {0, -std::min(.06f, .08f * height), 0});
                slot = {asset,
                        {sub(ground, half), add(add(ground, half), {0, height, 0})},
                        yaw,
                        true,
                        room,
                        scale,
                        slot.vegetationLevel};
                slot.contact = CanyonContact::scenery(p, 2.1f * rad);
                if (thicket)
                    movedRoots.back().seed = uint32_t(rng.next());
                ++moved;
                ++size;
            }
        }
    }

  public:
    CanyonRiverPlants(const Arena &arena, const CanyonAppearance &view, const WesternScene &scene,
                      std::vector<Plant> &plants)
        : arena(arena), view(view), scene(scene), plants(plants) {}

    void apply() {
        sample();
        // Keep extra-density slots from changing the default bank layout.
        for (int tier : {0, 1})
            for (int room : view.surface.riverRooms)
                dress(room, tier);
        // Append leaves last so that assigning slots never invalidates a root.
        for (const auto &m : movedRoots) {
            if (m.shrub <= 0)
                continue;
            const auto &p = plants[m.index];
            foliage(p.decorationRoom, m.position, m.shrub, m.seed, p.vegetationLevel);
        }
    }
};
} // namespace dw
