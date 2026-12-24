#pragma once
#include "render/WesternScene.hpp"
#include <algorithm>
#include <cmath>

namespace dw {
// A single dry clearing with several generations of cactus on one broken
// shelf. Work after the normal decoration pass so every old placement,
// including dormant high-density plants, keeps its position and threshold.
class CanyonCactusValley {
    using Asset = WesternAsset;
    const Arena &arena;
    const CanyonAppearance &view;
    const WesternScene &scene;
    std::span<const GroundDeposit> deposits;
    std::span<const CanyonVista> vistas;
    const CanyonProps &props;
    std::span<const WesternPlacement> original;

    int room = 0;
    std::vector<Box> occupied;
    std::vector<WesternPlacement> plants;
    std::vector<Vector3> groups;

    bool clear(Vector3 p, float radius) const {
        const auto &r = arena.rooms[room];
        const float gap = radius + .35f;
        const auto half = mul(sub(r.bounds.max, r.bounds.min), .5f);
        const auto delta = sub(p, r.center);
        if (std::abs(delta.x) > half.x + 3 || std::abs(delta.z) > half.z + 3 ||
            (std::abs(delta.x) < half.x * .58f && std::abs(delta.z) < half.z * .58f) ||
            planarDistance(p, r.center) < 5 + gap || planarDistance(p, r.entry) < 2 + gap ||
            planarDistance(p, r.exit) < 2 + gap || planarDistance(p, r.objective) < 2 + gap ||
            planarDistance(p, r.reward) < 2 + gap || view.nearWater(p))
            return false;
        auto near = [&](const Box &b, float pad) {
            return planarDistance(p, Vector3Clamp(p, b.min, b.max)) < radius + pad;
        };
        for (const auto &other : arena.rooms)
            if (&other != &r && near(other.bounds, 2)) return false;
        for (const auto &site : vistas)
            if (site.covers(p)) return false;
        for (const auto &rise : view.crossing->rises)
            if (rise.distanceToRim(p) < CanyonCrossing::Rise::Run + gap) return false;
        for (const auto &link : arena.passages)
            for (const auto &gate : link.gates)
                if (near(gate, link.secret ? 4.f : 1.5f)) return false;
        if (view.camp && (planarDistance(p, view.camp->ring) < 3 + gap ||
                          planarDistance(p, view.camp->wood) < 2 + gap)) return false;
        if (view.ford && view.ford->excludesPlant(p, gap + .8f)) return false;
        for (const auto &boat : view.canoes)
            for (const auto &stop : boat.stops)
                if (planarDistance(p, stop.shore) < 3 + gap) return false;
        const auto road = view.surface.roadSample(p);
        if (road.distance < road.width + gap) return false;
        for (const auto &d : deposits)
            if (planarDistance(p, d.centre) < d.radius + gap) return false;
        for (const auto &piece : arena.floorProps) if (near(piece.bounds, .45f)) return false;
        for (const auto &piece : arena.breakables) if (near(piece.bounds, .45f)) return false;
        for (const auto &b : arena.movementBodies) if (near(b, .45f)) return false;
        for (const auto &b : arena.obstacles) if (near(b, .45f)) return false;
        if (props.nearScenery(p, gap)) return false;
        for (const auto &b : occupied) if (near(b, .06f)) return false;
        // Keep roots separate while allowing the arms to overlap in
        // projection, especially for seedlings below the main branches.
        for (const auto &other : plants) {
            const auto v = mul(add(other.bounds.min, other.bounds.max), .5f);
            const float stem = .32f * std::max(other.bounds.max.x - other.bounds.min.x,
                                               other.bounds.max.z - other.bounds.min.z);
            if (planarDistance(v, p) < stem + .68f * radius + .08f) return false;
        }
        return true;
    }

    bool plant(Asset asset, Vector3 p, float height, float yaw, int threshold) {
        const auto box = scene.assetBounds(asset);
        const auto native = sub(box.max, box.min);
        const float scale = height / native.y;
        const float spread = .5f * scale * std::hypot(native.x, native.z);
        p.y = view.height(p.x, p.z);
        const bool ledge = p.y > .38f && p.y < 3.9f;
        // Only knee-high growth can reach the sand. Keep all standing
        // silhouettes on the far side of the actual movement boundary.
        if (ledge) {
            if (view.insideSurvey(p)) return false;
        } else if (height > .78f || std::abs(p.y) > .01f || !view.insideSurvey(p)) {
            return false;
        }
        const float root = std::clamp(spread * .48f, .12f, .34f);
        float low = p.y;
        for (int i = 0; i < 8; ++i) {
            const auto v = add(p, rotateY({root, 0, 0}, i * Pi / 4));
            const float y = view.height(v.x, v.z);
            if (std::abs(y - p.y) > (ledge ? .16f : .012f) ||
                (ledge && view.insideSurvey(v))) return false;
            low = std::min(low, y);
        }
        if (!clear(p, spread)) return false;
        const float c = std::abs(std::cos(yaw)), s = std::abs(std::sin(yaw));
        const auto pad = mul({native.x*c + native.z*s, 0, native.z*c + native.x*s}, .5f*scale);
        p.y = low - .06f;
        plants.push_back({asset, {sub(p, pad), add(add(p, pad), {0, height, 0})},
                          yaw, true, room, scale, threshold});
        if (!ledge) plants.back().contact = CanyonContact::scenery(horizontal(p), spread * 2.7f);
        return true;
    }

    void thicket(Vector3 edge, Vector3 outward, Random &rng) {
        const Vector3 along{-outward.z, 0, outward.x};
        const auto start = plants.size();
        const int threshold = 1 + int(rng.bounded(80));
        const float height = rng.real(3.2f, 4.25f);
        const float yaw = rng.real(-.52f, .52f) - Pi * .25f;
        const auto leader = groups.size()%2 ? Asset::CactusA : Asset::FlowerCactus;
        Vector3 anchor{};
        for (float d : {1.25f, 1.65f, .87f, 2.05f, 2.5f, 3.05f}) {
            anchor = add(edge, mul(outward, d));
            if (plant(leader, anchor, height, yaw, threshold)) break;
        }
        if (plants.size() == start) return;
        // Favour one side of the parent. Young stems and low grasses
        // follow the slope down into the alcove, leaving open gaps between groups.
        const float side = rng.bounded(2) ? 1.f : -1.f;
        const int stems = 4 + int(rng.bounded(3));
        for (int i = 0; i < 108 && int(plants.size() - start) < stems; ++i) {
            const float x = side * rng.real(-1.7f, 3.15f);
            const float z = rng.real(-1.36f, 1.84f);
            const auto q = add(add(anchor, mul(along, x)), mul(outward, z));
            const auto kind = plants.size() == start + 1 ? Asset::CactusA :
                              rng.bounded(3) ? Asset::CactusB : Asset::FlowerCactus;
            const float h = height * rng.real(.38f, .82f);
            const float angle = yaw + rng.real(-.85f, .85f);
            plant(kind, q, h, angle, threshold + int(rng.bounded(148)));
        }
        if (plants.size() == start + 1) {
            plants.pop_back();
            return;
        }
        groups.push_back(anchor);
        for (int i = 0; i < 74 && plants.size() - start < 18; ++i) {
            const float x = side * rng.real(-2.2f, 3.2f);
            const float z = rng.real(-1.85f, 2.25f);
            const auto q = add(add(edge, mul(along, x)), mul(outward, z));
            const auto kind = i%4 == 0 ? Asset::GreenBush : i%4 == 1 ? Asset::FlowerCactus : Asset::DesertGrass;
            const float h = rng.real(.49f, .77f);
            const float angle = rng.real(0, 2*Pi);
            plant(kind, q, h, angle, threshold + int(rng.bounded(285)));
        }
    }

    bool dress(int index) {
        room = index;
        plants.clear();
        groups.clear();
        occupied.clear();
        const auto &r = arena.rooms[room];
        const float reach = planarDistance(r.center, r.bounds.max) + 1;
        for (const auto &p : original) {
            if (isCrown(p.asset) || p.bounds.max.y < -.05f || p.bounds.min.y > 5) continue;
            if (planarDistance(r.center, Vector3Clamp(r.center, p.bounds.min, p.bounds.max)) < reach + 6)
                occupied.push_back(p.bounds);
        }
        Random rng(arena.visualSeed ^ 0xb1475c7319ULL ^ uint64_t(room));
        // Start on the high side of the standard view. Probe the actual rim,
        // never the nominal rectangle, so the thickets survive room resizing.
        const auto centre = horizontal(r.center);
        const float phase = rng.real(-.32f, .32f);
        for (int j = 0; j < 46 && groups.size() < 5; ++j) {
            const float angle = 1.25f*Pi + phase + (j%2 ? -1.f : 1.f)*((j+1)/2)*.084f;
            const Vector3 outward{std::cos(angle), 0, std::sin(angle)};
            float d = 5;
            for (; d < reach && view.insideSurvey(add(centre, mul(outward, d))); d += .26f) {}
            if (d >= reach) continue;
            const auto edge = add(centre, mul(outward, d));
            if (std::any_of(groups.begin(), groups.end(), [&](Vector3 g){return planarDistance(g, edge) < 6.1f;}))
                continue;
            thicket(edge, outward, rng);
        }
        return groups.size() >= 3;
    }

  public:
    CanyonCactusValley(const Arena &a, const CanyonAppearance &v, const WesternScene &s,
                       std::span<const GroundDeposit> trails, std::span<const CanyonVista> openings,
                       const CanyonProps &scenery, std::span<const WesternPlacement> existing)
        : arena(a), view(v), scene(s), deposits(trails), vistas(openings), props(scenery), original(existing) {}

    std::vector<WesternPlacement> plan() {
        if (!scene.loaded() || !view.crossing || arena.roomCount() <= 5) return {};
        std::vector<int> dry;
        for (int i = 1; i < arena.roomCount(); ++i) {
            const auto &r = arena.rooms[i];
            if (r.secret || r.kind == RoomKind::Boss || r.flooded || r.center.y > 1 ||
                std::find(view.surface.riverRooms.begin(), view.surface.riverRooms.end(), i) != view.surface.riverRooms.end() ||
                std::any_of(vistas.begin(), vistas.end(), [i](const auto &v){return v.room == i;})) continue;
            dry.push_back(i);
        }
        Random rng(arena.visualSeed ^ 0x434143545553ULL);
        for (auto n = dry.size(); n; --n) {
            std::swap(dry[n-1], dry[rng.bounded(unsigned(n))]);
            if (dress(dry[n-1])) return std::move(plants);
        }
        return {};
    }
};
} // namespace dw
