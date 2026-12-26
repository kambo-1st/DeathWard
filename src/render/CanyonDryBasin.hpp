#pragma once
#include "render/CanyonTrailDetail.hpp"
#include "render/CanyonVista.hpp"
#include "raymath.h"

namespace dw {
// A creek that loses its flow at the edge of a clearing spreads sideways.
// Fit the whole deposit before emitting any sand or stones. The original
// trail samples, lakes and through-going bends always have priority.
struct CanyonDryBasin {
    int room;
    size_t link;
    std::vector<GroundDeposit> bed;
    std::vector<CanyonTrailDetail::Stone> gravel;

    static std::optional<CanyonDryBasin> plan(const Arena &arena, const CanyonAppearance &view,
                                               const CanyonTrailDetail &trails, const CreekStyles &styles,
                                               std::span<const CanyonVista> vistas = {}) {
        if (!styles.dryRiverBasin || !view.crossing || !arena.isCanyonFloor()) return {};
        for (const auto &patch : trails.patches) {
            if (!patch.creek || !patch.channelSamples) continue;
            const auto &edge = arena.passages[patch.link];
            for (int end : {0, 1}) {
                int id = edge.rooms[end];
                const auto &r = arena.rooms[id];
                const auto &water = view.surface.riverRooms;
                if (!id || r.kind != RoomKind::Combat || r.secret || r.flooded || r.center.y > 1 ||
                    std::find(water.begin(), water.end(), id) != water.end() ||
                    std::any_of(vistas.begin(), vistas.end(), [id](const auto &site){ return site.room == id; }))
                    continue;
                // Two channel ends in one room are the F3 bend.
                if (std::any_of(trails.patches.begin(), trails.patches.end(), [&](const auto &other) {
                    const auto &rooms = arena.passages[other.link].rooms;
                    return other.creek && other.link != patch.link && (rooms[0] == id || rooms[1] == id);
                })) continue;
                const auto &tip = trails.deposits[patch.channelStart + (end ? patch.channelSamples - 1 : 0)];
                const auto into = unit(horizontal(end ? sub(edge.to, edge.from) : sub(edge.from, edge.to)));
                Random rng(arena.visualSeed ^ 0x64727966616eULL ^ (uint64_t(patch.link) << 32) ^ uint64_t(id));
                const float flip = rng.bounded(2) ? 1.f : -1.f;
                const float phase = rng.real(-Pi, Pi);
                for (float scale : {1.f, .82f, .68f}) for (float sign : {flip, -flip}) {
                    const auto along = mul({-into.z, 0, into.x}, sign);
                    CanyonDryBasin basin{id, patch.link, {}, {}};
                    if (basin.fit(arena, view, trails, styles, tip, into, along, scale, phase, rng))
                        return basin;
                }
            }
        }
        return {};
    }

  private:
    bool fit(const Arena &arena, const CanyonAppearance &view, const CanyonTrailDetail &trails,
             const CreekStyles &styles, const GroundDeposit &tip, Vector3 into, Vector3 along,
             float scale, float phase, Random rng) {
        const auto &r = arena.rooms[room];
        const auto clear = [&](Vector3 p, float radius) {
            const auto &b = r.bounds;
            if (std::min({p.x-b.min.x,b.max.x-p.x,p.z-b.min.z,b.max.z-p.z}) < radius ||
                !view.insideSurvey(p) || view.nearWater(p) ||
                !CanyonTrailDetail::clearGround(arena,view,p,radius,float(styles.placement.extraGap),true))
                return false;
            for (auto q : {r.objective, r.reward, r.entry, r.exit})
                if (planarDistance(p,q) < radius+1.f) return false;
            for (const auto &edge : arena.passages) for (const auto &gate : edge.gates)
                if (planarDistance(p, Vector3Clamp(p,gate.min,gate.max)) < radius+(edge.secret ? 4.f : .85f))
                    return false;
            for (const auto &d : trails.deposits)
                if ((d.mask != GroundMask::Soil || d.strength*tip.strength < 0) &&
                    planarDistance(d.centre,p) < radius+d.radius+.5f) return false;
            return view.supports(p,radius,.045f);
        };
        // A narrow neck overlaps the last channel sample, widens into a
        // low silt bar, then splits into fingers around a tongue of sand.
        auto at = [&](float x, float y) {
            return add(tip.centre, mul(add(mul(along,x),mul(into,y)),scale));
        };
        auto stamp = [&](float x, float y, float width, float strength) {
            auto p = at(x,y);
            float radius = scale*width;
            if (!clear(p,radius)) return false;
            bed.push_back({p,radius,std::copysign(strength,tip.strength)});
            return true;
        };
        const float bow = .42f*std::sin(phase);
        for (int i=0; i<=14; ++i) {
            float t = float(i)/14;
            float y = -.4f - .8f*t + bow*std::sin(t*Pi);
            float width = 1.24f + 1.53f*std::sin(t*Pi*.8f) + .21f*std::sin(phase+12*t);
            if (!stamp(6.6f*t,y,width,.91f+.08f*std::cos(phase+10*t))) return false;
        }
        for (int i=1; i<=7; ++i) {
            float t = float(i)/7;
            if (!stamp(6.6f+3.45f*t,-1.2f+.95f*t*t,1.94f-.95f*t,.94f-.33f*t)) return false;
            if (!stamp(6.6f+2.55f*t,-1.2f-1.6f*t,1.68f-.93f*t,.88f-.28f*t)) return false;
        }
        // Gravel sorts into short bars on the outside of each bend. Leave
        // the mud visible between clusters and keep the approach open.
        constexpr unsigned colours[]{0xc8804c,0xe89c57,0xb87349,0xebba78,0xa16342};
        for (int i=0; i<10; ++i) {
            const auto &d = bed[3+rng.bounded(unsigned(bed.size()-3))];
            const float side = rng.bounded(2) ? 1.f : -1.f;
            const float offset = rng.real(.48f,.91f)*d.radius;
            const float grade = rng.real(.14f,.38f);
            for (int j=0; j<15; ++j) {
                float t = rng.real(-1,1);
                auto q = add(d.centre, mul(along,t*d.radius*.74f));
                q = add(q,mul(into,side*(offset-.29f*t*t+rng.real(-.33f,.33f))));
                float size = grade*rng.real(.35f,1.f);
                if (dot(sub(q,tip.centre),along)<1.9f || !clear(q,size*.6f)) continue;
                auto crowded = [&](const auto &s) {
                    return planarDistance(s.position,q)<(size+s.span)*.42f;
                };
                if (std::any_of(gravel.begin(),gravel.end(),crowded) ||
                    std::any_of(trails.patches.begin(),trails.patches.end(),[&](const auto &patch){
                        return std::any_of(patch.stones.begin(),patch.stones.end(),crowded);
                    })) continue;
                gravel.push_back({q,size,rng.real(-Pi,Pi),rng.real(.57f,.96f),colours[rng.bounded(5)]});
            }
        }
        return gravel.size() >= 12;
    }
};
} // namespace dw
