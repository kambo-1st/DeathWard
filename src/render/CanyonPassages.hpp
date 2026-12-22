#pragma once
#include "core/VisualSettings.hpp"
#include "render/CanyonFootpaths.hpp"
#include "render/CanyonWindArch.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/Dungeon.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace dw {
// A signed field on the render copy of the basin. Positive values steepen
// a gorge, negative values erode the banks into a low sandstone apron.
// Leave the playable survey, walkable width and encounter seals untouched.
class CanyonPassages {
    static float fade(float a, float b, float v) {
        float t = std::clamp((v-a)/(b-a), 0.f, 1.f);
        return t*t*(3-2*t);
    }
    struct Pass {
        Vector3 start, axis;
        float length, bend, width;
        size_t link;
        float offset(float t) const { return 4 * bend * t * (1 - t); }
        float weight(Vector3 p) const {
            auto delta = sub(p, start);
            float along = dot(delta, axis);
            float side = delta.z * axis.x - delta.x * axis.z - offset(std::clamp(along / length, 0.f, 1.f));
            // Follow the bend between the seals and feather both mouths.
            float reach = std::min(along, length - along);
            return fade(-3, std::min(3.f, length * .35f), reach) * (1 - fade(9, 17, std::abs(side)));
        }
    };
    struct Bank {
        float grade = 0;
        float ceiling = 12;
    };
    const CanyonTerrain &grid;
    std::vector<Bank> field;

    // Measure both sides at three sections along each path. The sampled
    // walls account for bends and optional cuts without consuming RNG.
    std::vector<Pass> dryPaths(const Arena &arena, const CanyonAppearance &view) const {
        std::vector<Pass> paths;
        std::vector<bool> hidden(arena.roomCount());
        for (const auto &p : arena.passages)
            if (p.secret) for (int id : p.rooms) hidden[id] = true;
        for (size_t i = CanyonCrossing::Chute + 1; i < arena.passages.size(); ++i) {
            const auto &p = arena.passages[i];
            if (p.secret || hidden[p.rooms[0]] || hidden[p.rooms[1]] ||
                p.from.y > 1 || p.to.y > 1 || grid.trails[i].empty()) continue;
            const auto length = planarDistance(p.from, p.to);
            if (length < 5) continue;
            const auto axis = unit(horizontal(sub(p.to, p.from)));
            const Vector3 normal{-axis.z,0,axis.x};
            Pass pass{p.from,axis,length,0,0,i};
            const auto middle = mul(add(p.from,p.to),.5f);
            float best = length;
            bool wet = false;
            for (auto q : grid.trails[i]) {
                const auto v = sub(q, middle);
                const float along = std::abs(dot(v,axis));
                if (along > length * .5f) continue;
                if (view.nearWater(q)) { wet = true; break; }
                if (along < best) {
                    best = along;
                    pass.bend = dot(v,normal);
                }
            }
            if (wet) continue;
            for (float t : {.25f,.5f,.75f}) {
                auto centre = add(add(p.from,mul(axis,t*length)),mul(normal,pass.offset(t)));
                for (int side : {-1,1}) for (float d = .5f; d <= 9; d += .5f) {
                    auto q = add(centre,mul(normal,d*side));
                    if (view.height(q.x,q.z) > CanyonTerrain::WalkableHeight) break;
                    pass.width += .5f;
                }
            }
            pass.width /= 3;
            paths.push_back(pass);
        }
        std::stable_sort(paths.begin(),paths.end(),[](const auto &a,const auto &b){return a.width < b.width;});
        return paths;
    }

    // Guard both the current room and its neighbours, including side views.
    // The usual camera rises about 0.93 units per unit across the ground.
    float sightLimit(int x,int z) const {
        float limit = 12;
        const int range = int(std::ceil(14 / grid.step));
        for (int dz = -range; dz <= range; ++dz) {
            if (z+dz < 0 || z+dz >= grid.depth) continue;
            for (int dx = -range; dx <= range; ++dx) {
                if (x+dx < 0 || x+dx >= grid.width || std::abs(std::abs(dx)-std::abs(dz)) > 2) continue;
                if (grid.heights[(z+dz)*grid.width+x+dx] > .65f) continue;
                limit = std::min(limit, .90f * grid.step * std::hypot(float(dx),float(dz)) - .85f);
            }
        }
        return limit;
    }

    Bank at(Vector3 p) const {
        if (field.empty()) return {};
        const float u = (p.x-grid.x)/grid.step, v = (p.z-grid.z)/grid.step;
        const int x = int(std::floor(u)), z = int(std::floor(v));
        if (x < 0 || z < 0 || x+1 >= grid.width || z+1 >= grid.depth) return {};
        const int k = z*grid.width+x;
        auto mix = [&](auto member) {
            auto row = [&](int i){return std::lerp(field[i].*member,field[i+1].*member,u-x);};
            return std::lerp(row(k),row(k+grid.width),v-z);
        };
        return {mix(&Bank::grade),mix(&Bank::ceiling)};
    }

  public:
    CanyonTrailDetail detail;
    std::optional<CanyonWindArch> windArch;
    bool mountainPasses=false;
    std::vector<CanyonTrailDetail::Stone> trailStones;

    CanyonPassages(const Arena &arena, const CanyonAppearance &view, PassageScenery mode, CreekStyles styles={})
        : grid(view.surface) {
        if (mode == PassageScenery::Original || !arena.isCanyonFloor() || arena.roomCount() <= 5 ||
            !view.parameters.enabled || !view.crossing) return;
        const auto paths = dryPaths(arena,view);
        if (paths.empty() && mode!=PassageScenery::CreeksAndSlides) return;
        // Choose broad washes first, then place slides on other trails.
        // Neither treatment uses the experimental bank deformation.
        if (mode>=PassageScenery::CreeksAndSlides) {
            const bool mixed=mode==PassageScenery::CreeksAndSlides;
            const auto &t=styles.placement;
            const bool enabled=t.creekLimit!=0 && (styles.erosion || styles.driedMud);
            std::vector<bool> reserved(arena.passages.size());
            if ((mixed && t.slideLimit!=0) || (enabled && mode!=PassageScenery::Landslide)) {
                // Start with a floor-local coin flip. Only a successful creek
                // advances the alternation. Stone placement has its own RNG.
                const bool alternate=styles.erosion && styles.driedMud;
                bool clay=alternate ? Random(arena.visualSeed ^ 0x636c6179ULL).bounded(2)!=0 : styles.driedMud;
                // Leave plain sand between washes, even in the creek-only
                // preview. A room can have at most one creek mouth.
                const size_t candidates=std::count_if(paths.begin(),paths.end(),[&](const Pass &p) {
                    return std::find(grid.roadPassages.begin(),grid.roadPassages.end(),int(p.link))
                           ==grid.roadPassages.end();
                });
                const size_t normal=mixed ? 1 : std::min<size_t>(3,(candidates+2)/3);
                const size_t limit=t.creekLimit==TrailTuning::Automatic ? normal :
                                   size_t(std::max(1,t.creekLimit));
                std::vector<bool> used(arena.roomCount());
                for (auto it=paths.rbegin(); it!=paths.rend() && detail.patches.size()<limit; ++it) {
                    const auto [a,b]=arena.passages[it->link].rooms;
                    if (used[a] || used[b]) continue;
                    if (!detail.addPath(arena,view,it->link,clay ? Sediment::Clay : Sediment::Erosion,styles))
                        continue;
                    used[a]=used[b]=true;
                    reserved[it->link]=true;
                    if (alternate) clay=!clay;
                }
                // Hiding the surfaces must not relocate an approved slide.
                if (!enabled) detail={};
            }
            if (mode!=PassageScenery::DryCreek) {
                size_t remaining=t.slideLimit==TrailTuning::Automatic ? (mixed ? 1 : paths.size()) :
                                 size_t(t.slideLimit);
                for (const auto &path : paths) {
                    if (!remaining) break;
                    if (!reserved[path.link] && detail.addPath(arena,view,path.link,Sediment::Sandstone))
                        --remaining;
                }
            }
            if (mixed && (t.mountainPasses || t.riverbankTrails)) {
                mountainPasses=t.mountainPasses;
                CanyonFootpaths(arena,view,detail,trailStones).build(t);
            }
            if (mixed && t.windArch) {
                // Try narrow wagon cuts first, then the remaining dry links.
                // Existing deposits keep priority and their original RNG.
                for (bool road:{true,false}) for (const auto &path:paths) {
                    if (path.length<10 || path.width>12.5f) continue;
                    const auto &links=grid.roadPassages;
                    if (road!=(std::find(links.begin(),links.end(),int(path.link))!=links.end())) continue;
                    if (std::any_of(detail.patches.begin(),detail.patches.end(),
                                    [&](const auto &p){return p.link==path.link;})) continue;
                    windArch=CanyonWindArch::fit(arena,view,path.link);
                    if (windArch) return;
                }
            }
            return;
        }
        field.resize(grid.heights.size());
        for (size_t i=0; i<paths.size(); ++i) {
            const auto &pass = paths[i];
            const bool narrow = paths.size()==1 ? pass.width < 8 : i < paths.size()/2;
            const bool gorge = mode==PassageScenery::Mixed ? narrow : mode==PassageScenery::Gorge;
            const auto mid = add(pass.start,mul(pass.axis,.5f*pass.length));
            const int cx = int((mid.x-grid.x)/grid.step), cz = int((mid.z-grid.z)/grid.step);
            const int range = int(std::ceil((pass.length*.5f+20+std::abs(pass.bend))/grid.step));
            for (int z=std::max(0,cz-range); z<=std::min(grid.depth-1,cz+range); ++z)
                for (int x=std::max(0,cx-range); x<=std::min(grid.width-1,cx+range); ++x) {
                    const auto p = grid.vertex(x,z);
                    float w = pass.weight(p);
                    if (w <= 0) continue;
                    // Independent landmarks retain their original rock joins.
                    w *= fade(1,6,std::max(std::abs(p.x)-20,std::abs(p.z)-10));
                    for (const auto &rise : view.crossing->rises) {
                        auto q = rise.local(p);
                        w *= fade(0,5,std::max(std::abs(q.x)-rise.foot(),std::abs(q.z)-rise.foot()));
                    }
                    if (w <= 0 || view.nearWater(p)) continue;
                    if (!grid.river.empty()) {
                        const auto water = grid.riverSample(p);
                        w *= fade(3,9,water.distance-water.width);
                    }
                    auto &bank = field[z*grid.width+x];
                    if (w <= std::abs(bank.grade)) continue;
                    bank.grade = gorge ? w : -w;
                }
        }
        // Include the neighbours outside the mask in this limit. Otherwise a
        // vertex near the mouth interpolates towards an unguarded high value.
        for (int z=0; z<grid.depth; ++z) for (int x=0; x<grid.width; ++x) {
            if (field[z*grid.width+x].grade<=0) continue;
            for (int j=std::max(0,z-1); j<=std::min(grid.depth-1,z+1); ++j)
                for (int i=std::max(0,x-1); i<=std::min(grid.width-1,x+1); ++i) {
                    auto &bank=field[j*grid.width+i];
                    if (bank.ceiling==12) bank.ceiling=sightLimit(i,j);
                }
        }
    }

    float plantDensity(Vector3 p) const { return 1 + .68f * std::min(0.f,at(p).grade); }

    void shape(CanyonAppearance &view) const {
        if (field.empty()) return;
        auto adjust = [&](Vector3 &p) {
            if (p.y <= 1.3f) return;
            const auto [grade,ceiling] = at(p);
            if (grade==0 || view.nearWater(p)) return;
            if (grade>0) {
                const float lift = std::min(2.4f*fade(1.3f,4.1f,p.y),std::max(0.f,ceiling-p.y));
                p.y += grade * lift * (1 - fade(6,9.8f,p.y));
            } else {
                p.y += grade * .87f * (p.y-1.3f);
            }
        };
        auto shapeFace = [&](auto &t) {
            // Shade sheltered lower bands and expose the sunlit valley
            // benches using the existing sandstone palette and materials.
            const auto &[a,b,c]=t.vertices;
            const auto centre=mul(add(add(a,b),c),1.f/3);
            const float grade=at(centre).grade;
            if (grade!=0 && !view.nearWater(centre)) {
                const float shelter=1-fade(2,6,centre.y);
                t.gain *= 1-grade*(grade>0 ? .14f+.26f*shelter : .24f);
            }
            for (auto &p : t.vertices) adjust(p);
        };
        // Vertical movement preserves the XZ facet index. Track the actual
        // support under each prop, including faces spanning the mask edge.
        std::vector<std::pair<Vector3 *,float>> anchors;
        for (auto &d : view.decorations) {
            if (d.excluded!=CanyonDecoration::Exclusion::None ||
                (d.zone!=CanyonZone::Terrace && d.zone!=CanyonZone::Plateau)) continue;
            anchors.emplace_back(&d.position,view.height(d.position.x,d.position.z));
        }
        for (auto &t : view.triangles) if (t.rock) shapeFace(t);
        for (auto &t : view.shelves) shapeFace(t);
        for (auto [p,old] : anchors) {
            const float support=view.height(p->x,p->z);
            if (old!=support) p->y=support;
        }
    }
};
} // namespace dw
