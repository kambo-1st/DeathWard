#pragma once
#include "render/WesternScene.hpp"
#include <algorithm>
#include <cmath>

namespace dw {
// Cosmetic Synty rock groups. Plan both kinds before filtering so switching
// either kind off cannot move the other or change any underlying floor rolls.
class CanyonStoneDeposits {
    using Asset = WesternAsset;
    using Placement = WesternPlacement;
    static Vector3 base(const Placement &p) {
        return horizontal(mul(add(p.bounds.min, p.bounds.max), .5f));
    }
    static constexpr int BankCount = 7;
    struct Site {
        Vector3 p, inland;
        int room;
        bool bank;
    };
    struct Pebble {
        Placement item;
        float radius;
        bool bank;
        int rank;
    };
    std::vector<Site> groups;
    std::vector<Pebble> stones;

    const Arena &arena;
    const CanyonAppearance &view;
    const WesternScene &scene;
    std::vector<Placement> &placements;
    std::span<const GroundDeposit> trails;
    bool clear(Vector3 p, int room, float r) const {
        const auto &where = arena.rooms[room];
        const float gap = r + .23f;
        const auto delta = sub(p, where.center);
        if (std::abs(delta.x) > where.bounds.max.x - where.center.x + 1.6f ||
            std::abs(delta.z) > where.bounds.max.z - where.center.z + 1.6f ||
            planarDistance(p, where.center) < 5.f + gap || planarDistance(p, where.entry) < 1.9f + gap ||
            planarDistance(p, where.exit) < 1.9f + gap || planarDistance(p, where.objective) < 2.f + gap ||
            planarDistance(p, where.reward) < 1.6f + gap)
            return false;
        if (!view.insideSurvey(p) || std::abs(view.height(p.x, p.z)) > .012f)
            return false;
        if (view.ford && view.ford->excludesPlant(p, gap + .35f))
            return false;
        const auto road = view.surface.roadSample(p);
        if (road.distance < road.width + gap + .44f)
            return false;
        for (auto &boat : view.canoes)
            for (auto &stop : boat.stops)
                if (planarDistance(stop.shore, p) < 2.33f + gap)
                    return false;
        if (view.camp && (planarDistance(p, view.camp->ring) < 1.5f + gap ||
                          planarDistance(p, view.camp->wood) < 1.1f + gap))
            return false;
        for (auto &rise : view.crossing->rises)
            if (rise.distanceToRim(p) < CanyonCrossing::Rise::Run + gap)
                return false;
        const Vector3 q{p.x, .58f, p.z};
        for (auto &edge : arena.passages)
            for (auto &box : edge.gates)
                if (sphereBox(q, 1.f + gap, box))
                    return false;
        for (auto &prop : arena.floorProps)
            if (sphereBox(q, gap + .48f, prop.bounds))
                return false;
        for (auto &box : arena.obstacles)
            if (sphereBox(q, .48f + gap, box))
                return false;
        for (auto &box : arena.movementBodies)
            if (sphereBox(q, .48f + gap, box))
                return false;
        for (auto &d : trails)
            if (planarDistance(p, d.centre) < d.radius + gap)
                return false;
        for (auto &k : stones)
            if (planarDistance(p, base(k.item)) < (r + k.radius) * .65f)
                return false;
        const auto level = view.crossing->floor({p.x, .85f, p.z}, r);
        if (!level || std::abs(*level) > .01f)
            return false;
        for (int i = 0; i < 16; ++i) {
            auto e = add(p, rotateY({r, 0, 0}, Pi * i / 8.f));
            if (std::abs(view.height(e.x, e.z)) > .016f)
                return false;
        }
        // Keep the accepted river vegetation and all existing dressing in place.
        for (auto &v : placements) {
            if (v.bounds.min.y > .8f || isCrown(v.asset))
                continue;
            const auto c = base(v);
            float dx = std::abs(p.x - c.x), dz = std::abs(p.z - c.z);
            if (dx > 2 || dz > 2)
                continue;
            const auto half = mul(sub(v.bounds.max, v.bounds.min), .5f);
            const float m = (isVegetation(v.asset) ? .84f : .58f) * (r + std::max(half.x, half.z));
            if (dx * dx + dz * dz < m * m)
                return false;
        }
        return true;
    }
    bool deposit(Site site, Random &rng) {
        const auto [start, normal, room, bank] = site;
        for (auto &g : groups)
            if (planarDistance(start, g.p) < 7.4f)
                return false;
        const Vector3 tangent{normal.z, 0, -normal.x};
        const size_t first = stones.size();
        // Retain the full candidate sequence on both banks. Its rejected and
        // hidden tail contributes to spacing and to subsequent seeded choices.
        const int cap = bank ? 22 : 29;
        const float reach = bank ? rng.real(1.0f, 1.9f) : rng.real(2.2f, 3.8f);
        const float dir = rng.bounded(2) ? 1.f : -1.f;
        const float kick = rng.real(.2f, 1.2f) * dir;
        const float scale = rng.real(.82f, 1.1f);
        for (int attempt = 0; attempt < 96; ++attempt) {
            int n = int(stones.size() - first);
            if (n >= cap)
                break;
            float depth = n ? rng.real(0.f, 1.f) : 0.f;
            const bool small = (n > 8 && n % 5 != 0);
            float across = n ? rng.real(-1.f, 1.f) : 0;
            const float along = bank ? across * (across * dir > 0 ? 3.5f : 1.55f)
                                     : across * (.78f + 1.33f * depth) + kick * depth;
            float run = depth * reach;
            if (bank)
                run += .14f * std::abs(along);
            Vector3 p = add(start, add(mul(tangent, along), mul(normal, run)));
            float span =
                scale * (bank ? .77f : 1.f) *
                (n == 0 ? .97f : (small ? rng.real(.12f, .48f) : rng.real(.31f, .9f)) * (1.f - depth * .55f));
            const Asset id = rng.bounded(4) == 0 ? Asset::RockB : Asset::RockA;
            const auto box = scene.assetBounds(id);
            const auto native = sub(box.max, box.min);
            const float yaw = rng.real(-Pi, Pi), c = std::abs(std::cos(yaw)), sn = std::abs(std::sin(yaw));
            const float k = span / std::max(native.x, native.z);
            const float radius = .5f * k * std::hypot(native.x, native.z);
            if (!clear(p, room, radius)) {
                if (!n)
                    return false;
                continue;
            }
            const float exposure =
                std::min({(bank ? .33f : .45f) * span, rng.real(.55f, .81f) * native.y * k, .51f});
            const Vector3 half{.5f * k * (c * native.x + sn * native.z), 0,
                               .5f * k * (sn * native.x + c * native.z)};
            const auto bottom = add(p, {0, exposure - native.y * k, 0});
            Placement rock{id, {sub(bottom, half), add(add(p, half), {0, exposure, 0})}, yaw, true, room, k};
            if (span > .24f) {
                rock.contact = CanyonContact::scenery(p, span * 1.36f);
                rock.contact.opacity = .61f;
            }
            stones.push_back({rock, radius, bank, n});
        }
        if (stones.size() - first < BankCount) {
            stones.resize(first);
            return false;
        }
        groups.push_back(site);
        return true;
    }

  public:
    CanyonStoneDeposits(const Arena &arena, const CanyonAppearance &view, const WesternScene &scene,
                        std::vector<Placement> &placements, std::span<const GroundDeposit> trails)
        : arena(arena), view(view), scene(scene), placements(placements), trails(trails) {}
    void apply(const CreekStyles &styles) {
        for (int room = 0; room < int(arena.rooms.size()); ++room) {
            const auto &r = arena.rooms[room];
            if (r.secret || r.center.y > 1.5f)
                continue;
            Random rng(arena.visualSeed ^ 0x74616c7573463200ULL ^ (uint64_t(room) << 17));
            const Vector3 centre = horizontal(r.center);
            std::vector<Site> banks, feet;
            if (std::find(view.surface.riverRooms.begin(), view.surface.riverRooms.end(), room) !=
                view.surface.riverRooms.end()) {
                const auto &river = view.surface.river;
                for (size_t i = 1; i + 1 < river.size(); i += 2) {
                    const auto &k = river[i];
                    const auto t = unit(horizontal(sub(river[i + 1].position, river[i - 1].position)));
                    const auto p = horizontal(k.position);
                    if (view.height(p.x, p.z) >= CanyonTerrain::WaterLevel)
                        continue;
                    for (float sign : {-1.f, 1.f}) {
                        const Vector3 normal{-t.z * sign, 0, t.x * sign};
                        for (float d = .25f; d < k.width + 4.f; d += .22f) {
                            auto q = add(p, mul(normal, d));
                            if (view.height(q.x, q.z) < CanyonTerrain::WaterLevel)
                                continue;
                            q = add(q, mul(normal, 1.08f));
                            banks.push_back({q, normal, room, true});
                            break;
                        }
                    }
                }
            }
            // Trace to an exposed face and place the heavier rocks below it.
            for (int ray = 0; ray < 80; ++ray) {
                const Vector3 axis = rotateY({1, 0, 0}, Pi * (ray + rng.real(0.f, .85f)) / 40.f);
                const float end = .61f * length(sub(r.bounds.max, r.bounds.min));
                for (float d = 5.f; d < end; d += .35f) {
                    auto q = add(centre, mul(axis, d));
                    if (view.height(q.x, q.z) < .09f)
                        continue;
                    const auto lip = add(q, mul(axis, 1.6f));
                    if (view.height(lip.x, lip.z) > 1.15f)
                        feet.push_back({sub(q, mul(axis, 1.04f)), mul(axis, -1), room, false});
                    break;
                }
            }
            auto spread = [&](auto &sites, int remaining) {
                for (size_t i = sites.size(); i > 1; --i)
                    std::swap(sites[i - 1], sites[rng.bounded(unsigned(i))]);
                for (const auto &site : sites)
                    if (deposit(site, rng) && !--remaining)
                        break;
            };
            spread(banks, 3);
            spread(feet, 2 + int(rng.bounded(2)));
        }
        for (const auto &stone : stones)
            if (stone.bank ? styles.riverbankStones && stone.rank < BankCount : styles.cliffStones)
                placements.push_back(stone.item);
    }
};
} // namespace dw
