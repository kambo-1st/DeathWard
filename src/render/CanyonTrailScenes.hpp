#pragma once
#include "render/CanyonTrailDetail.hpp"
#include "raymath.h"

namespace dw {
// Follow painted paths and surveyed riverbanks. A rejected bend never falls back to
// scattering loose props in the clearing. Positions use the Synty asset pivots.
struct CanyonTrailScenes {
    struct Piece {
        Vector3 position;
        float yaw, scale;
    };
    struct Site {
        Vector3 bend;
        Piece main, cargo;
    };
    struct Station {
        int room;
        Vector3 shore;
        Piece table, box, pan;
    };
    struct Camp {
        int room;
        Piece bed, seat;
        float side;
    };
    struct WateringStop {
        int room;
        Vector3 road, bank;
        Piece trough, post;
    };
    std::optional<Site> wreck, snag;
    std::optional<Station> station;
    std::optional<Camp> camp;
    std::optional<WateringStop> watering;

    static CanyonTrailScenes plan(const Arena &arena, const CanyonAppearance &view,
                                  const CanyonTrailDetail &trails, std::span<const Box> scenery) {
        if (!arena.isCanyonFloor() || !view.parameters.enabled || !view.crossing)
            return {};
        Planner planner{arena, view, trails, scenery};
        CanyonTrailScenes sites{planner.roadside(), planner.creekBank(), {}, {}, {}};
        sites.station = planner.riverbank(sites);
        sites.camp = planner.shelteredCamp(sites);
        sites.watering = planner.wateringStop(sites);
        return sites;
    }

  private:
    struct Planner {
        const Arena &arena;
        const CanyonAppearance &view;
        const CanyonTrailDetail &trails;
        std::span<const Box> scenery;

        // Test a chain of short footprints along the actual prop, so the wagon
        // shafts and forked branches need support even beyond the body.
        enum class Ground { Road, Creek, Bank, Camp };
        bool clear(Vector3 p, float r, Ground ground) const {
            auto near = [&](const Box &b, float space) {
                return planarDistance(p, Vector3Clamp(p, b.min, b.max)) < r + space;
            };
            // nearWater includes two extra grid cells for movement queries.
            // A station must use the actual dry shelf within that margin.
            if (!view.insideSurvey(p) || (ground != Ground::Bank && view.nearWater(p)) || std::abs(view.height(p.x,p.z)) > .01f)
                return false;
            const auto road = view.surface.roadSample(p);
            if (road.distance < road.width + r + .18f)
                return false;
            for (const auto &room : arena.rooms) {
                if (room.kind == RoomKind::Boss || room.secret || room.kind == RoomKind::Shop ||
                    room.kind == RoomKind::Power || room.kind == RoomKind::Service) {
                    if (near(room.bounds, 1)) return false;
                } else if (planarDistance(p,room.center) < 3.2f+r || planarDistance(p,room.reward) < 1.8f+r ||
                           planarDistance(p,room.objective) < 1.8f+r || planarDistance(p,room.entry) < 1.6f+r ||
                           planarDistance(p,room.exit) < 1.6f+r)
                    return false;
            }
            if (view.camp && (planarDistance(p,view.camp->ring) < 3+r || planarDistance(p,view.camp->wood) < 2+r))
                return false;
            if (view.ford && view.ford->excludesPlant(p, r+.75f))
                return false;
            for (const auto &boat : view.canoes)
                for (const auto &stop : boat.stops)
                    if (planarDistance(p, stop.shore) < 3+r)
                        return false;
            for (const auto &rise : view.crossing->rises) {
                const auto q = rise.local(p);
                if (std::max(std::abs(q.x),std::abs(q.z)) < rise.foot()+r) return false;
            }
            for (const auto &link : arena.passages)
                for (const auto &g : link.gates)
                    if (near(g, link.secret ? 4.f : .85f)) return false;
            for (const auto &b : arena.floorProps) if (near(b.bounds,.35f)) return false;
            for (const auto &b : arena.breakables) if (near(b.bounds,.35f)) return false;
            for (const auto &b : arena.movementBodies) if (near(b,.35f)) return false;
            for (const auto &b : arena.obstacles) if (near(b,.35f)) return false;
            for (const auto &b : scenery) if (near(b,.04f)) return false;
            for (const auto &d : trails.deposits) {
                const auto material = d.strength > 0 ? trails.layers.positive : trails.layers.negative;
                const bool creek = d.mask == GroundMask::Soil && material != Sediment::Sandstone;
                const float gap = ground == Ground::Creek && creek ? .56f : d.radius + .18f;
                if (planarDistance(p,d.centre) < r+gap) return false;
            }
            return view.supports(p,r,.04f);
        }

        // Follow the ground from the trough to the actual bank. A nominal
        // river width alone can include a cliff, a bridge or a dry channel.
        std::optional<Vector3> waterAccess(Vector3 p) const {
            const auto &river = view.surface.river;
            auto near = std::min_element(river.begin(), river.end(), [&](const auto &a, const auto &b) {
                return planarDistance(a.position,p) < planarDistance(b.position,p);
            });
            const auto direction = unit(horizontal(sub(near->position,p)));
            for (float d = .25f; d <= 8.f; d += .25f) {
                const auto q = add(p, mul(direction,d));
                const float h = view.height(q.x,q.z);
                if (h > CanyonTerrain::WalkableHeight || !view.insideSurvey(q) ||
                    view.ford->excludesPlant(q,.3f)) return {};
                if (h < CanyonTerrain::WaterLevel) {
                    if (d < 1.f) return {};
                    return q;
                }
            }
            return {};
        }

        // Local +Z points from the water trough out along the hitching rail.
        // Leave a horse-length strip on the open side of the rail.
        bool stopFits(const WateringStop &stop) const {
            auto local = [&](float x,float z) {
                return add(stop.trough.position, rotateY({x,0,z},stop.trough.yaw));
            };
            auto dry = [&](Vector3 p,float r) {
                return clear(p,r,Ground::Bank) && view.supports(p,r,.003f) &&
                       std::abs(view.height(p.x,p.z)) < .001f;
            };
            for (float x : {0.f,-.72f,.72f})
                if (!dry(local(x,0),.55f)) return false;
            for (float z : {0.f,-.83f,.83f})
                if (!dry(add(stop.post.position,rotateY({z,0,0},stop.post.yaw)),.47f)) return false;
            for (float z : {1.f,1.8f,2.6f}) {
                const auto p = local(0,z);
                const auto step = add(p,{0,.85f,0});
                if (arena.roomAt(step)!=stop.room || arena.blocked(step,.56f) || !clear(p,.56f,Ground::Bank))
                    return false;
            }
            // A horse must be able to turn off the track without walking
            // through the hitching rail or crossing a gate.
            const auto back = local(0,2.6f);
            const auto side = rotateY({1,0,0},stop.trough.yaw);
            if (dot(side,sub(stop.road,back)) * dot(side,sub(stop.post.position,back)) > .1f) return false;
            return arena.clear(add(back,{0,.85f,0}), add(stop.road,{0,.85f,0}), .5f);
        }

        std::optional<WateringStop> wateringStop(const CanyonTrailScenes &earlier) const {
            const auto &surface = view.surface;
            if (!view.ford || surface.riverKind==CanyonRiverKind::None || surface.river.empty()) return {};
            std::optional<WateringStop> best;
            float bestScore = std::numeric_limits<float>::max();
            for (size_t i = 1; i+1 < surface.road.size(); ++i) {
                const auto &at = surface.road[i];
                const auto water = surface.riverSample(at.position);
                if (water.distance > water.width + 15.f) continue;
                if (at.along == 0 || surface.road[i+1].along == 0) continue;
                const auto tangent = unit(horizontal(sub(surface.road[i+1].position,surface.road[i-1].position)));
                for (float side : {-1.f,1.f}) {
                    const Vector3 towardRoad{tangent.z*side,0,-tangent.x*side};
                    const float yaw = std::atan2(towardRoad.x,towardRoad.z);
                    for (float gap : {3.8f,4.4f,3.3f}) {
                        const auto trough = sub(at.position,mul(towardRoad,at.width+gap));
                        const int room = arena.roomAt(add(trough,{0,.85f,0}));
                        if (room < 0 || arena.rooms[room].center.y > 1.f) continue;
                        if ((earlier.wreck && planarDistance(trough,earlier.wreck->main.position)<9) ||
                            (earlier.snag && planarDistance(trough,earlier.snag->main.position)<9) ||
                            (earlier.station && planarDistance(trough,earlier.station->table.position)<9) ||
                            (earlier.camp && planarDistance(trough,earlier.camp->bed.position)<9))
                            continue;
                        const auto bank = waterAccess(trough);
                        if (!bank || dot(sub(*bank,trough),towardRoad) > .5f) continue;
                        for (float turn : {0.f, -.52f, .52f, -Pi*.5f, Pi*.5f}) {
                            const float angle = yaw + turn;
                            for (float hand : {-1.f,1.f}) {
                                const auto post = add(trough,rotateY({1.27f*hand,0,1.65f},angle));
                                const float score = planarDistance(*bank,trough) + .4f*std::abs(turn) +
                                                    .35f*gap + .18f*dot(sub(post,trough),{1,0,1});
                                if (score >= bestScore) continue;
                                const WateringStop site{room,at.position,*bank,{trough,angle,1.03f},{post,angle-Pi*.5f,1.f}};
                                if (!stopFits(site)) continue;
                                best = site;
                                bestScore = score;
                            }
                        }
                    }
                }
            }
            return best;
        }

        // Check the whole cot and log using overlapping footprints. The
        // open end opposite the side wall must lead back to the clearing.
        bool campFits(const Camp &camp, float yaw) const {
            auto dry = [&](Vector3 p, float radius) {
                return clear(p, radius, Ground::Camp) && view.supports(p, radius, .002f) &&
                       std::abs(view.height(p.x,p.z)) < .001f;
            };
            for (float x : {0.f, -.87f, .87f})
                if (!dry(add(camp.bed.position, rotateY({x,0,0}, yaw)), .7f) ||
                    !dry(add(camp.seat.position, rotateY({x,0,0}, camp.seat.yaw)), .53f))
                    return false;
            for (float z : {1.f, 2.f, 3.f}) {
                const auto p = add(camp.bed.position, rotateY({-1.36f*camp.side,0,z}, yaw));
                const auto step = add(p, {0,.85f,0});
                if (arena.roomAt(step) != camp.room || arena.blocked(step,.52f) || !clear(p,.52f,Ground::Camp))
                    return false;
            }
            return true;
        }

        // A sleeper needs a windbreak behind the cot and a return on
        // one side. The cliff tangent can differ from the room perimeter.
        void considerCamp(int room, Vector3 bed, float yaw, float setback,
                          float &bestScore, std::optional<Camp> &best) const {
            auto local = [&](float x, float z) { return add(bed, rotateY({x,0,z}, yaw)); };
            auto height = [&](float x, float z) {
                const auto p = local(x,z);
                return view.height(p.x,p.z);
            };
            const float back = height(0,-3.3f);
            if (back < 1.65f || height(-1.25f,-3.3f) < .85f || height(1.25f,-3.3f) < .85f) return;
            for (float side : {-1.f, 1.f}) {
                const float wing = height(3.8f*side,-.2f);
                if (wing < .85f || height(3.8f*side,-1.7f) < .85f) continue;
                // Prefer a close, sheltered spot visible from the usual camera.
                const float score = std::min(back,3.f) + std::min(wing,2.f) +
                                    dot(rotateY({0,0,1}, yaw), {1,0,1}) - .35f*setback;
                if (score <= bestScore) continue;
                const Camp candidate{room, {bed, yaw + Pi*.5f, .84f},
                                     {local(.5f*side,1.76f), yaw + .32f*side, .94f}, side};
                if (campFits(candidate, yaw)) {
                    bestScore = score;
                    best = candidate;
                }
            }
        }

        std::optional<Camp> shelteredCamp(const CanyonTrailScenes &earlier) const {
            std::optional<Camp> best;
            float bestScore = -std::numeric_limits<float>::max();
            constexpr int samples = 128;
            for (int room = 1; room < arena.roomCount(); ++room) {
                const auto &where = arena.rooms[room];
                if (where.secret || (where.kind != RoomKind::Combat && where.kind != RoomKind::Empty) ||
                    where.center.y > 1.f || (view.camp && arena.roomAt(view.camp->contact()) == room))
                    continue;
                const auto center = horizontal(where.center);
                const float reach = planarDistance(where.bounds.max, center) + 2;
                for (int i = 0; i < samples; ++i) {
                    const float ray = i * (2 * Pi / samples);
                    const auto inward = rotateY({0,0,1}, ray);
                    float radius = 6.f;
                    for (; radius <= reach; radius += .5f) {
                        auto p = sub(center, mul(inward,radius));
                        if (view.height(p.x,p.z) > .15f) break;
                    }
                    if (radius > reach) continue;
                    for (float setback : {1.6f, 2.15f, 2.7f}) {
                        const auto bed = sub(center, mul(inward,radius-setback));
                        if (std::abs(view.height(bed.x,bed.z)) > .001f || arena.roomAt(add(bed,{0,.85f,0})) != room)
                            continue;
                        if ((earlier.wreck && planarDistance(bed,earlier.wreck->main.position) < 10) ||
                            (earlier.snag && planarDistance(bed,earlier.snag->main.position) < 10) ||
                            (earlier.station && planarDistance(bed,earlier.station->table.position) < 10))
                            continue;
                        for (float turn : {0.f, -.35f, .35f, -.6f, .6f})
                            considerCamp(room, bed, ray+turn, setback, bestScore, best);
                    }
                }
            }
            return best;
        }

        // Find the actual edge of the carved water. River width is only an
        // estimate near fords, bends and the transition to the loading apron.
        std::optional<Vector3> shore(Vector3 centre, Vector3 inland, float width) const {
            auto at = [&](float d) { return add(centre, mul(inland, d)); };
            auto wet = [&](float d) {
                const auto p = at(d);
                return view.height(p.x, p.z) < CanyonTerrain::WaterLevel;
            };
            if (!wet(0)) return {};
            for (float d = .25f; d <= width + 4; d += .25f) {
                if (wet(d)) continue;
                float lo = d - .25f, hi = d;
                for (int n = 0; n < 6; ++n) {
                    const float mid = (lo + hi) * .5f;
                    if (wet(mid)) lo = mid;
                    else hi = mid;
                }
                return at(hi);
            }
            return {};
        }

        // A thin line of shallow pixels at the base of a cliff cannot support
        // a washing station. Require wadeable water across the outlet and a
        // low, continuous strip from there to the table.
        bool shallow(Vector3 edge, Vector3 inland, Vector3 along) const {
            for (float side : {-.32f, 0.f, .32f}) {
                const auto q = add(edge, mul(along, side));
                for (float step : {-.26f, -.13f, 0.f, .25f, .5f, .75f, 1.f}) {
                    const auto p = add(q, mul(inland, step));
                    const float h = view.height(p.x, p.z);
                    if (h < CanyonTerrain::WaterLevel - CanyonTerrain::WadeDepth || h > .01f ||
                        (step < 0 && h >= CanyonTerrain::WaterLevel))
                        return false;
                }
            }
            return true;
        }

        std::optional<Station> riverbank(const CanyonTrailScenes &earlier) const {
            if (!view.ford || view.surface.riverKind == CanyonRiverKind::None) return {};
            const auto &river = view.surface.river;
            std::optional<Station> best;
            float bestScore = std::numeric_limits<float>::max();
            for (size_t i = 1; i + 1 < river.size(); ++i) {
                const auto along = unit(horizontal(sub(river[i+1].position, river[i-1].position)));
                for (float sign : {-1.f, 1.f}) {
                    const Vector3 inland{-along.z * sign, 0, along.x * sign};
                    const auto edge = shore(horizontal(river[i].position), inland, river[i].width);
                    if (!edge || !view.insideSurvey(*edge) || view.ford->excludesPlant(*edge, 2.f) ||
                        !shallow(*edge, inland, along)) continue;
                    // Local +X is the low end of the original Frontier table.
                    const float yaw = std::atan2(inland.z, -inland.x);
                    for (float setback : {1.65f, 1.95f, 2.25f}) {
                        const auto table = add(*edge, mul(inland, setback));
                        if ((earlier.wreck && planarDistance(table, earlier.wreck->main.position) < 8) ||
                            (earlier.snag && planarDistance(table, earlier.snag->main.position) < 8)) continue;
                        const int room = arena.roomAt(add(table, {0, .85f, 0}));
                        if (room < 0 || arena.rooms[room].center.y > 1.f) continue;
                        auto local = [&](float x, float z) { return add(table, rotateY({x,0,z}, yaw)); };
                        auto dry = [&](Vector3 p, float radius) {
                            return clear(p, radius, Ground::Bank) && view.supports(p, radius, .008f) &&
                                   std::abs(view.height(p.x,p.z)) < .004f;
                        };
                        // Two overlapping footprints cover the rails and all four feet.
                        if (!dry(local(.4f, 0), .66f) || !dry(local(-.4f, 0), .66f)) continue;
                        for (float side : {-1.f, 1.f}) {
                            const auto box = local(-1.34f, -.39f * side);
                            const auto pan = local(.5f, .97f * side);
                            const auto work = local(-.25f, 1.28f * side);
                            const auto stand = add(work, {0,.85f,0});
                            if (arena.roomAt(stand) != room || arena.blocked(stand, .53f) ||
                                !dry(box, .69f) || !dry(pan, .34f) || !clear(work, .5f, Ground::Bank)) continue;
                            // Prefer a short carry to the water and an open view of the pan.
                            const float score = setback + .42f * std::abs(dot(inland, {1,0,1})) -
                                                .22f * dot(sub(pan,table), {1,0,1});
                            if (score >= bestScore) continue;
                            bestScore = score;
                            best = Station{room, *edge, {table,yaw,1.32f}, {box,yaw+side*1.41f,.72f},
                                           {pan,yaw+.33f,1.46f}};
                        }
                    }
                }
            }
            return best;
        }

        // Measure the change in heading across several metres on either side.
        // Using adjacent vertices alone would favour coarse sampling over bends.
        std::optional<Site> roadside() const {
            std::optional<Site> result;
            float best = .16f;
            const auto &road = view.surface.road;
            for (size_t i=1; i+1<road.size(); ++i) {
                const auto &at=road[i];
                size_t a=i, b=i;
                while (a && at.along-road[a].along<5) --a;
                while (b+1<road.size() && road[b].along-at.along<5) ++b;
                if (at.along-road[a].along<4 || road[b].along-at.along<4) continue;
                const auto in=unit(sub(at.position,road[a].position)), out=unit(sub(road[b].position,at.position));
                const float turn=1-dot(in,out);
                if (turn<=best) continue;
                const auto outside=unit(sub(in,out));
                const auto tangent=unit(add(in,out));
                if (dot(in,out)<-.8f) continue;
                // +X is the torn side of the wagon. The sacks rest immediately
                // beyond the collapsed bows. The tongue points along the road.
                for (float along : {0.f, 2.f, -2.f, 4.f, -4.f, 5.5f, -5.5f}) {
                    for (float side : {1.f,-1.f}) {
                        const float score=turn-.022f*std::abs(along);
                        if (score<=best) continue;
                        const float yaw=std::atan2(-outside.z*side,outside.x*side)+.18f;
                        constexpr float scale=.82f;
                        const float gap=at.width+(side>0 ? 2.15f : 2.97f);
                        auto p=add(add(at.position,mul(outside,gap)),mul(tangent,along));
                        auto local=[&](float x,float z){return add(p,rotateY({x*scale,0,z*scale},yaw));};
                        auto sacks=local(2.36f,-.41f);
                        // Do not drift out into a clearing just to clear an obstacle.
                        if (view.surface.roadSample(p).distance > at.width+5.f ||
                            !clear(p,1.3f,Ground::Road) || !clear(sacks,.85f,Ground::Road)) continue;
                        bool safe=true;
                        for (float z : {-1.58f,0.f,1.58f})
                            for (float x : {-.68f,1.2f})
                                safe &= clear(local(x,z),1.12f,Ground::Road);
                        if (!safe || !clear(local(-1.11f,3.04f),.65f,Ground::Road) ||
                            !clear(local(-.21f,-2.61f),.52f,Ground::Road)) continue;
                        best=score;
                        result=Site{at.position,{p,yaw,scale},{sacks,yaw+1.05f,.82f}};
                    }
                }
            }
            return result;
        }

        std::optional<Site> creekBank() const {
            std::optional<Site> result;
            float best=.1f;
            for (const auto &patch : trails.patches) {
                if (!patch.creek) continue;
                const auto bed=std::span(trails.deposits).subspan(patch.channelStart,patch.channelSamples);
                for (size_t i=1;i+1<bed.size();++i) {
                    const auto &at=bed[i];
                    size_t a=i, b=i;
                    while (a && planarDistance(at.centre,bed[a].centre)<2.8f) --a;
                    while (b+1<bed.size() && planarDistance(bed[b].centre,at.centre)<2.8f) ++b;
                    if (a==0 || b+1==bed.size() || at.radius<1.46f) continue;
                    const auto in=unit(sub(at.centre,bed[a].centre)), out=unit(sub(bed[b].centre,at.centre));
                    const float turn=1-dot(in,out);
                    if (turn<=best) continue;
                    const auto bank=unit(sub(in,out));
                    // The trunk lies along the outer bank. Its +Z fork catches
                    // the stave end of the broken barrel on the creek side.
                    for (float angle : {-.18f,.12f,-.37f}) {
                        const float yaw=std::atan2(-bank.x,-bank.z)+angle;
                        constexpr float scale=.72f;
                        auto p=add(at.centre,mul(bank,at.radius+.56f));
                        auto local=[&](float x,float z){return add(p,rotateY({(x-3.5f)*scale,0,z*scale},yaw));};
                        auto barrel=local(4.41f,1.17f);
                        if (!clear(barrel,.84f,Ground::Creek) || !clear(p,.56f,Ground::Creek)) continue;
                        bool safe=true;
                        for (float x : {.2f,1.35f,2.5f,3.65f,4.8f,5.95f})
                            safe &= clear(local(x,0),.55f,Ground::Creek);
                        if (!safe || !clear(local(4.f,1.85f),.38f,Ground::Creek) ||
                            !clear(local(4.1f,-1.05f),.45f,Ground::Creek)) continue;
                        best=turn;
                        result=Site{at.centre,{local(0,0),yaw,scale},{barrel,yaw+.21f,.91f}};
                        break;
                    }
                }
            }
            return result;
        }
    };
};
} // namespace dw
