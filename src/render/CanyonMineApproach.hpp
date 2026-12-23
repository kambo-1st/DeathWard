#pragma once
#include "render/CanyonTrailDetail.hpp"
#include "raymath.h"

namespace dw {
// Walk back from a public mine yard. The nearest stop gets first choice of
// ground. A missing stop ends the sequence so clues never lead to a dead end.
class CanyonMineApproach {
  public:
    enum class Stage { Pan, Timbers };
    struct Stop {
        Stage stage;
        int room, link;
        Vector3 position;
        float yaw;
    };
    static float radius(Stage stage) {
        // Enclose each group including the offsets of the trough and timbers.
        return stage == Stage::Pan ? 1.98f : 1.87f;
    }

  private:
    struct Planner {
        const Arena &arena;
        const CanyonAppearance &view;
        std::span<const GroundDeposit> deposits;
        std::span<const Box> scenery;
        std::vector<Stop> stops;

        int previous(int room, int except) const {
            for (int id : arena.rooms[room].passages) {
                const auto &edge = arena.passages[id];
                if (edge.secret || edge.locked || id == except)
                    continue;
                const auto &r = arena.rooms[edge.rooms[0] + edge.rooms[1] - room];
                if (!r.secret && (r.kind == RoomKind::Combat || r.kind == RoomKind::Empty) &&
                    std::abs(r.center.y - .85f) < .01f)
                    return id;
            }
            return -1;
        }
        bool clear(Vector3 p, int room, float r) const {
            const auto &where = arena.rooms[room];
            if (!view.insideSurvey(p) || !CanyonTrailDetail::clearGround(arena, view, p, r, 0, false) ||
                planarDistance(p, where.center) < 5 + r || planarDistance(p, where.entry) < 2 + r ||
                planarDistance(p, where.exit) < 2 + r || planarDistance(p, where.reward) < 2 + r ||
                planarDistance(p, where.objective) < 2 + r)
                return false;
            if (view.ford && view.ford->excludesPlant(p, r + .7f))
                return false;
            if (view.camp && (planarDistance(p, view.camp->ring) < 3 + r || planarDistance(p, view.camp->wood) < 2 + r))
                return false;
            for (const auto &boat : view.canoes)
                for (const auto &stop : boat.stops)
                    if (planarDistance(p, stop.shore) < 3 + r)
                        return false;
            for (const auto &other : stops)
                if (planarDistance(p, other.position) < 12)
                    return false;
            for (const auto &d : deposits)
                if (planarDistance(p, d.centre) < d.radius + r + .3f)
                    return false;
            Vector3 q{p.x, .58f, p.z};
            for (const auto &link : arena.passages) {
                for (auto &gate : link.gates)
                    if (sphereBox(q, r + 1, gate))
                        return false;
                for (int side = 0; side < 2; ++side) {
                    if (link.rooms[side] != room)
                        continue;
                    auto door = side == 0 ? link.from : link.to;
                    auto axis = horizontal(sub(door, where.center));
                    float t = std::clamp(dot(axis, sub(p, where.center)) / std::max(.01f, dot(axis, axis)), 0.f, 1.f);
                    if (planarDistance(p, add(where.center, mul(axis, t))) < r + (link.secret ? 5.f : 2.6f))
                        return false;
                }
            }
            for (const auto &b : arena.floorProps)
                if (sphereBox(q, r + .45f, b.bounds))
                    return false;
            for (const auto &b : arena.breakables)
                if (sphereBox(q, r + .38f, b.bounds))
                    return false;
            for (const auto &b : arena.movementBodies)
                if (sphereBox(q, r + .35f, b))
                    return false;
            for (const auto &b : arena.obstacles)
                if (sphereBox(q, r + .35f, b))
                    return false;
            const auto floor = view.crossing->floor({p.x, .85f, p.z}, r);
            if (!floor || std::abs(*floor) > .01f)
                return false;
            for (int i = 0; i < 16; ++i) {
                auto sample = add(p, rotateY({r, 0, 0}, Pi * i / 8.f));
                if (std::abs(view.height(sample.x, sample.z)) > .01f || view.nearWater(sample))
                    return false;
            }
            for (const auto &box : scenery)
                if (planarDistance(Vector3Clamp(q, box.min, box.max), p) < r + .08f)
                    return false;
            return true;
        }
        // Look for the foot of an actual rock face behind the site. Room bounds
        // alone can leave a prop out in the open on an irregular floor.
        std::optional<Vector3> rockFace(Vector3 p, Vector3 outward, float r) const {
            for (float gap : {.45f, .9f, 1.35f}) {
                for (int i : {0, 1, -1, 2, -2, 3, -3}) {
                    const auto back = rotateY(outward, i * Pi / 9.f);
                    const auto toe = add(p, mul(back, r + gap));
                    if (view.height(toe.x, toe.z) < .1f)
                        continue;
                    const auto lip = add(toe, mul(back, 1.5f));
                    const Vector3 side{back.z * .65f, 0, -back.x * .65f};
                    if (view.height(lip.x, lip.z) > 1.15f &&
                        view.height(lip.x + side.x, lip.z + side.z) > .6f &&
                        view.height(lip.x - side.x, lip.z - side.z) > .6f)
                        return back;
                }
            }
            return {};
        }
        bool place(Stage stage, int room, int link) {
            const auto &where = arena.rooms[room];
            const auto &edge = arena.passages[link];
            const auto door = horizontal(edge.rooms[0] == room ? edge.from : edge.to);
            const auto center = horizontal(where.center);
            const auto extent = sub(where.bounds.max, center);
            const auto axis = unit(sub(door, center));
            const float reach = planarDistance(center, door), r = radius(stage);
            // Prefer a shoulder a few steps inside the mouth, leaving a clear
            // strip to stand in between the equipment and the travel lane.
            float best = std::numeric_limits<float>::max();
            Stop chosen{};
            for (float into = 0; into <= 12; into += .55f) {
                const float depth = into + 1.6f;
                if (depth > reach - 2)
                    break;
                auto anchor = add(door, mul(axis, -depth));
                for (int side : {-1, 1}) {
                    Vector3 tangent{-axis.z * side, 0, axis.x * side};
                    for (float off = r + 2.75f; off <= 14; off += .48f) {
                        auto p = add(anchor, mul(tangent, off));
                        auto delta = sub(p, center);
                        if (std::abs(delta.x) > extent.x - r + .6f || std::abs(delta.z) > extent.z - r + .6f)
                            continue;
                        const float score = std::abs(depth - 4.1f) * .65f + std::abs(off - (r + 3.26f)) +
                                            .85f * (tangent.x + tangent.z);
                        if (score >= best || !clear(p, room, r))
                            continue;
                        const auto rock = rockFace(p, unit(delta), r);
                        if (!rock)
                            continue;
                        auto step = add(p, mul(tangent, -4.7f));
                        step.y = .85f;
                        if (std::abs(view.height(step.x, step.z)) > .01f || view.nearWater(step) ||
                            arena.blocked(step, 1.f))
                            continue;
                        best = score;
                        // The open side faces the clearing.
                        const float yaw = std::atan2(-rock->x, -rock->z);
                        chosen = {stage, room, link, p, yaw};
                    }
                }
            }
            if (best == std::numeric_limits<float>::max())
                return false;
            stops.push_back(chosen);
            return true;
        }
    };
  public:
    static std::vector<Stop> plan(const Arena &arena, const CanyonAppearance &view,
                                  std::span<const GroundDeposit> deposits, std::span<const Box> scenery) {
        if (!arena.isCanyonFloor() || !view.crossing || !arena.rails || arena.rooms.back().kind != RoomKind::Boss)
            return {};
        Planner planner{arena, view, deposits, scenery, {}};
        const int yard = arena.roomCount() - 1;
        const int last = planner.previous(yard, -1);
        if (last < 0)
            return {};
        const auto &ends = arena.passages[last].rooms;
        const int approach = ends[0] + ends[1] - yard;
        const int earlier = planner.previous(approach, last);
        if (earlier >= 0 && planner.place(Stage::Timbers, approach, earlier)) {
            const auto &prior = arena.passages[earlier].rooms;
            planner.place(Stage::Pan, prior[0] + prior[1] - approach, earlier);
        }
        return planner.stops;
    }
};
} // namespace dw
