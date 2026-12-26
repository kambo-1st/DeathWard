#pragma once
#include "render/CanyonProps.hpp"
#include "render/CanyonVista.hpp"

namespace dw {
// Shared setbacks for small groups on the rim of a clearing. The caller
// checks support against the terrain at the scale of its own model.
struct CanyonRoomEdge {
    const Arena &arena;
    const CanyonAppearance &view;
    std::span<const GroundDeposit> deposits;
    std::span<const CanyonVista> vistas;
    const CanyonProps &props;

    // Search a seeded sequence of dry room edges. Local +Z points into
    // the clearing. Each feature must still prove that its footprint fits.
    template<class Site>
    std::optional<Site> find(std::span<const Box> scenery, std::initializer_list<int> excluded,
                             uint64_t salt) const {
        const auto &a = arena;
        const auto &v = view;
        if (!a.isCanyonFloor() || !v.crossing) return {};
        const auto &water = v.surface.riverRooms;
        std::vector<int> dry;
        for (int i = 1; i < a.roomCount(); ++i) {
            const auto &r = a.rooms[i];
            if (std::find(excluded.begin(),excluded.end(),i) != excluded.end() ||
                r.kind != RoomKind::Combat ||
                r.secret || r.flooded || r.center.y > 1 ||
                std::find(water.begin(),water.end(),i) != water.end() ||
                std::any_of(vistas.begin(),vistas.end(),[i](const auto &s){ return s.room == i; }))
                continue;
            dry.push_back(i);
        }
        Random rng(a.visualSeed ^ salt);
        for (auto n = dry.size(); n; --n) {
            std::swap(dry[n-1],dry[rng.bounded(unsigned(n))]);
            const auto id = dry[n-1];
            const auto &r = a.rooms[id];
            const auto centre = horizontal(r.center);
            const float reach = planarDistance(centre,r.bounds.max) + 2;
            std::vector<Box> occupied;
            for (const auto &b : scenery)
                if (planarDistance(centre,Vector3Clamp(centre,b.min,b.max)) < reach+5)
                    occupied.push_back(b);
            // Try the far half of the rim, fitting the long edge to the
            // actual cliff rather than to the rectangular room bounds.
            const float phase = rng.real(-.2f,.2f);
            for (int j = 0; j < 52; ++j) {
                const float angle = Pi*.25f + phase + (j%2 ? -1 : 1)*((j+1)/2)*.046f;
                const auto back = rotateY({0,0,-1},angle);
                float d = 5;
                while (d < reach && v.insideSurvey(add(centre,mul(back,d)))) d += .2f;
                if (d >= reach) continue;
                for (float turn : {0.f,.2f,-.2f,.4f,-.4f,.6f,-.6f}) {
                    if (std::abs(angle+turn-Pi*.25f) > 1.21f) continue;
                    for (float shelf : {.36f,.61f,.86f,.11f}) {
                        const auto foot = add(centre,mul(back,d+shelf));
                        for (float scale : {1.f,.8f}) {
                            Site site{id,foot,angle+turn,scale};
                            if (site.fits(*this,occupied)) return site;
                        }
                    }
                }
            }
        }
        return {};
    }

    bool clear(int room, Vector3 p, float radius, std::span<const Box> occupied) const {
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
        return true;
    }
};
} // namespace dw
