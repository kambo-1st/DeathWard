#pragma once
#include "core/VisualSettings.hpp"
#include "render/GroundSurface.hpp"
#include "world/CanyonAppearance.hpp"

namespace dw {
// Follow the existing survey without changing terrain, collision or prop rolls.
struct CanyonTrailDetail {
    struct Stone {
        Vector3 position;
        float span, yaw, aspect;
        unsigned colour;
    };
    struct Patch {
        size_t link;
        bool creek;
        std::vector<Stone> stones;
        size_t channelSamples = 0, channelStart = 0; // Excludes any lake lobes added after the channel.
    };
    std::vector<Patch> patches;
    std::vector<GroundDeposit> deposits;
    GroundLayers layers;

    // Test the whole imprint, including its filtered edge. The wet cells
    // include irregular banks and pools away from the river centreline.
    static bool dryMargin(const Arena &arena, const CanyonAppearance &view, Vector3 p, float radius, float gap) {
        float reach=radius+.5f;
        for (const auto &room : arena.rooms) {
            const auto half=mul(sub(room.bounds.max,room.bounds.min),.5f);
            if (std::abs(p.x-room.center.x)<half.x*.5f+reach &&
                std::abs(p.z-room.center.z)<half.z*.5f+reach) return false;
        }
        if (view.waterCells.empty()) return true;
        reach+=gap;
        const auto &grid=view.surface;
        const int x0=int(std::floor((p.x-reach-grid.x)/grid.step));
        const int z0=int(std::floor((p.z-reach-grid.z)/grid.step));
        const int x1=int(std::floor((p.x+reach-grid.x)/grid.step));
        const int z1=int(std::floor((p.z+reach-grid.z)/grid.step));
        for (int z=std::max(0,z0); z<=std::min(grid.depth-2,z1); ++z)
            for (int x=std::max(0,x0); x<=std::min(grid.width-2,x1); ++x)
                if (view.waterCells[z*(grid.width-1)+x]) return false;
        return true;
    }

    // The original two-in-three test accepted buckets 0 and 2. Subdivide
    // these buckets on a copy so raising the percentage only adds sites and
    // never changes which end or shoreline an existing basin uses.
    static bool tryLake(Random &basin,int percent) {
        const int band=(int(basin.bounded(3))+1)%3;
        Random subroll=basin;
        const int cutoff=percent==67 ? 200 : 3*percent;
        return band*100+int(subroll.bounded(100))<cutoff;
    }

    // Use the same setbacks for a creek in a passage and its bend inside the clearing.
    static bool clearGround(const Arena &arena, const CanyonAppearance &view, Vector3 p, float pad,
                            float gap, bool creek) {
        const auto &grid = view.surface;
        if (std::abs(view.height(p.x,p.z)) > .01f) return false;
        if (creek ? !dryMargin(arena,view,p,pad,gap) : view.nearWater(p)) return false;
        if (!grid.river.empty()) {
            const auto water = grid.riverSample(p);
            if (water.distance < water.width+pad+1+gap) return false;
        }
        const auto road = grid.roadSample(p);
        if (road.distance < road.width+pad+(creek ? 1.25f+gap : .25f)) return false;
        if (std::abs(p.x)<21+pad && std::abs(p.z)<12+pad) return false;
        for (const auto &rise : view.crossing->rises) {
            const auto q = rise.local(p);
            if (std::max(std::abs(q.x),std::abs(q.z)) < rise.foot()+pad) return false;
        }
        return true;
    }

    bool addPath(const Arena &arena, const CanyonAppearance &view, size_t link, Sediment material,
                 const CreekStyles &styles={}) {
        const bool creek = material != Sediment::Sandstone;
        const auto &tuning=styles.placement;
        const float gap=creek ? float(tuning.extraGap) : 0.f;
        const auto &grid = view.surface;
        const auto &path = grid.trails[link];
        const auto &passage = arena.passages[link];
        if (creek && std::find(grid.roadPassages.begin(), grid.roadPassages.end(), int(link))
                     != grid.roadPassages.end()) return false;
        // Project samples onto the line between gate centres. The survey
        // extends to both room centres and can include a relocated seal.
        const auto gate = [&](int side) {
            const auto &box = passage.gates[side];
            return horizontal(mul(add(box.min, box.max), .5f));
        };
        const auto from = gate(0), to = gate(1);
        const auto axis = unit(sub(to, from));
        const Vector3 across{-axis.z,0,axis.x};
        const float span = distance(from, to);
        if (span < 6 || dot(axis,sub(passage.to,passage.from)) <= 0) return false;
        const auto along = [&](Vector3 p) { return dot(sub(p, from), axis); };
        auto clear = [&](Vector3 p, float pad, bool sandOnly=false) {
            if (!clearGround(arena,view,p,pad,gap,creek)) return false;
            if (sandOnly) return true;
            if (!creek && (along(p) < pad+.7f || along(p) > span-pad-.7f)) return false;
            for (const auto &edge : arena.passages) for (const auto &g : edge.gates)
                if (p.x>g.min.x-pad-.5f && p.x<g.max.x+pad+.5f &&
                    p.z>g.min.z-pad-.5f && p.z<g.max.z+pad+.5f) return false;
            return true;
        };

        Patch patch{link,creek,{}};
        const auto start = deposits.size();
        Random rng(arena.visualSeed ^ (creek ? 0x637265656bULL : 0x736c696465ULL) ^ (uint64_t(link)<<32));
        const auto stone = [&](Vector3 p, float width) {
            if (!clear(p, width*.6f)) return;
            for (const auto &other : patch.stones)
                if (planarDistance(p,other.position) < (width+other.span)*.36f) return;
            constexpr unsigned gravel[]{0xc8804c,0xe89c57,0xb87349,0xebba78,0xa16342};
            constexpr unsigned rubble[]{0xb54f2c,0xcc6635,0xe78440,0x9c422b,0xd7773b};
            const auto colour = (creek ? gravel : rubble)[rng.bounded(5)];
            patch.stones.push_back({p,width,rng.real(-Pi,Pi),rng.real(.57f,.96f),colour});
        };
        if (creek) {
            // Grow through both room mouths, even when a seal moved to a
            // fork. Trim only the ends. An obstruction in the middle vetoes
            // this link instead of leaving two disconnected strips of mud.
            const auto &a=arena.rooms[passage.rooms[0]], &b=arena.rooms[passage.rooms[1]];
            const auto depth=[](const RoomLayout &r, Vector3 p) {
                return std::min({p.x-r.bounds.min.x,r.bounds.max.x-p.x,
                                 p.z-r.bounds.min.z,r.bounds.max.z-p.z});
            };
            const auto reach=[&](const RoomLayout &r) {
                const float normal=std::clamp(.32f*depth(r,r.center),2.2f,5.5f);
                return .65f+normal*(tuning.reachPercent/100.f);
            };
            const float entry=along(passage.from), exit=along(passage.to);
            const float begin=entry-reach(a), end=exit+reach(b);
            struct Sample { Vector3 centre; float s, width, bend; };
            std::vector<Sample> strip;
            const float phase = rng.real(0,2*Pi);
            for (size_t i=1; i<path.size()*2-1; ++i) {
                const auto p=horizontal(mul(add(path[i/2],path[(i+1)/2]),.5f));
                const float s = along(p);
                if (s<begin || s>end) continue;
                const float bend = std::sin(s*.44f+phase);
                const auto centre = add(p, mul(across, 1.34f*bend+.31f*std::sin(s*.93f)));
                const float width = 1.60f+.38f*std::cos(s*.76f+phase);
                if (!clear(centre,width,true)) {
                    if (s>exit) break;
                    if (s>=entry) return false;
                    strip.clear();
                    continue;
                }
                if (!strip.empty() && planarDistance(centre,strip.back().centre)>.85f*(width+strip.back().width))
                    return false;
                strip.push_back({centre,s,width,bend});
            }
            if (strip.empty() || depth(a,strip.front().centre)<1.25f || depth(b,strip.back().centre)<1.25f)
                return false;
            patch.channelStart = start;
            patch.channelSamples = strip.size();
            for (const auto &[centre,s,width,bend] : strip) {
                const float tip=std::min(s-strip.front().s,strip.back().s-s);
                const float fade=.2f+.8f*std::clamp(tip/2.2f,0.f,1.f);
                deposits.push_back({centre,width,fade*rng.real(.88f,1.f)});
                const float bank=(bend>0 ? 1.f : -1.f)*width*.61f;
                const auto bar = add(centre,mul(across,bank));
                const int count = (s<entry || s>exit) ? 2 : 2+int(6*std::abs(bend));
                for (int j=0; j<count; ++j) {
                    const auto q=add(j ? bar : centre,mul(axis,rng.real(-.43f,.43f)));
                    const auto at=add(q,mul(across,j ? rng.real(-.31f,.31f)*width : rng.real(-1,1)*bank));
                    const float size=rng.real(.07f,.25f)*(j==1 ? 1.31f : 1.f);
                    stone(at,size);
                }
            }
            // Only embellish an already viable creek. The independent roll
            // keeps the path, its gravel and subsequent sites fixed on Apply.
            if (patch.stones.size()<6) {
                deposits.resize(start);
                return false;
            }
            Random basin(arena.visualSeed ^ 0x626173696eULL ^ (uint64_t(link)<<32));
            if (styles.lakes && tryLake(basin,tuning.lakeChance)) {
                const int first=basin.bounded(2);
                for (int side : {first,1-first}) {
                    const auto &room=side ? b : a;
                    const auto tip=side ? strip.back().centre : strip.front().centre;
                    const auto inward=mul(axis,side ? 1.f : -1.f);
                    const auto centre=sub(tip,mul(inward,.85f));
                    const float normal=std::min(2.7f,depth(room,room.center)*.16f);
                    const float radius=normal*(tuning.lakeSizePercent/100.f);
                    if (normal<1.7f || depth(room,centre)<radius+.4f) continue;
                    // Offset overlapping lobes across the channel for a
                    // scalloped shoreline. Keep or omit the basin as a unit.
                    const auto lobe=[&](float sideOffset, float drift, float size) {
                        const auto offset=add(mul(across,sideOffset),mul(inward,drift));
                        return GroundDeposit{add(centre,mul(offset,radius)),radius*size,.96f};
                    };
                    const float flip=basin.bounded(2) ? 1.f : -1.f;
                    const GroundDeposit bed[]{lobe(0,0,1),lobe(-flip*.82f,-.2f,.81f),
                                              lobe(flip*.93f,.13f,.72f),lobe(flip*.52f,-.42f,.69f)};
                    if (!std::all_of(std::begin(bed),std::end(bed),[&](const GroundDeposit &d) {
                        return clear(d.centre,d.radius,true) && view.supports(d.centre,d.radius,.05f);
                    })) continue;
                    deposits.insert(deposits.end(),std::begin(bed),std::end(bed));
                    for (int j=0; j<38; ++j) {
                        const float angle=basin.real(-Pi,Pi);
                        const auto dir=add(mul(across,1.52f*std::cos(angle)),mul(inward,.91f*std::sin(angle)));
                        const auto p=add(centre,mul(dir,radius*basin.real(.88f,1.1f)));
                        stone(p,basin.real(.07f,.23f));
                    }
                    break;
                }
            }
        } else {
            // Pick an exposed rock face with enough space at its base. Use
            // the first rising facet on each side, even on asymmetric paths.
            Vector3 foot{}, inward{};
            float best=0, reach=0;
            for (const auto sample : path) {
                const auto p=horizontal(sample);
                const float s=along(p);
                if (s<2.5f || s>span-2.5f) continue;
                for (float side : {-1.f,1.f}) {
                    const auto outward=mul(across,side);
                    for (float d=.25f; d<=8; d+=.25f) {
                        auto q=add(p,mul(outward,d));
                        if (view.height(q.x,q.z) <= .08f) continue;
                        const auto top=add(q,mul(outward,1.35f));
                        q=sub(q,mul(outward,.48f));
                        const float h=view.height(top.x,top.z);
                        if (d>=3.25f && h>1 && clear(q,.64f)) {
                            const float score=std::min(4.f,h)+.25f*d-.16f*std::abs(s-span*.5f);
                            if (score>best) {
                                best=score;
                                reach=std::min(d-1.9f,3.8f);
                                foot=q;
                                inward=mul(outward,-1.f);
                            }
                        }
                        break;
                    }
                }
            }
            if (!best) return false;
            // A single asymmetric fan. Keep the larger stones against the
            // wall and taper down to chips before reaching the central lane.
            const float drift=rng.real(-.47f,.47f);
            for (int i=0; i<100; ++i) {
                const float t=i==0 ? 0.f : rng.real(0,1);
                const float offset=i==0 ? 0.f : rng.real(-1,1)*(1.2f+t*1.6f)+drift*t;
                auto p=add(add(foot,mul(inward,t*reach)),mul(axis,offset));
                const float scale=1-.71f*t;
                const float size=i==0 ? 1.08f : scale*rng.real(.15f,i<30 ? 1.06f : .47f);
                if (i<24 && clear(p,.92f)) deposits.push_back({p,.92f,-.89f*scale});
                stone(p,size);
            }
        }
        // On very short or obstructed paths prefer the ordinary sand.
        if (patch.stones.size()<6 || deposits.size()-start<2) {
            deposits.resize(start);
            return false;
        }
        // Creeks are placed first. Reuse the second layer for sandstone
        // whenever it isn't already carrying the alternate creek surface.
        if (!creek) {
            if (layers.negative==Sediment::None || layers.negative==material) layers.negative=material;
            else {
                layers.separateSlides=true;
                for (size_t i=start; i<deposits.size(); ++i) deposits[i].mask=GroundMask::Slide;
            }
        } else if (layers.positive==Sediment::None) layers.positive=material;
        else if (material!=layers.positive) {
            layers.negative=material;
            for (size_t i=start; i<deposits.size(); ++i) deposits[i].strength*=-1;
        }
        patches.push_back(std::move(patch));
        return true;
    }
};
} // namespace dw
