#pragma once
#include "render/CanyonRoomEdge.hpp"
#include "world/CanyonShelves.hpp"

namespace dw {
// Local +Z points into the clearing. Only the small, loose fragments can
// run out onto the sand. The tall end of each split slab leans on the rim.
struct CanyonCollapse {
    int room;
    Vector3 foot;
    float yaw, scale;

    Vector3 local(float x, float z) const {
        return add(foot, rotateY({x*scale,0,z*scale},yaw));
    }

    bool fits(const CanyonRoomEdge &rim, std::span<const Box> occupied) const {
        const auto &v = rim.view;
        for (float x : {0.f,-1.f,1.f,-2.f,2.f}) {
            auto height = [&](float z) {
                const auto p = local(x,z);
                return v.height(p.x,p.z);
            };
            // Require a continuous ledge immediately behind the break,
            // with dry, flat ground in front and no gap under the blocks.
            if (v.insideSurvey(local(x,-.25f)) || height(-1.3f) < 1.65f*scale ||
                height(-.6f) < .56f*scale || height(.48f) > .72f*scale ||
                std::abs(height(1.25f)) > .04f) return false;
        }
        for (float x : {0.f,-1.65f,1.65f,-2.8f,2.8f})
            if (!rim.clear(room,local(x,.18f),1.35f*scale,occupied)) return false;
        return true;
    }

    static std::optional<CanyonCollapse> plan(const CanyonRoomEdge &rim, std::span<const Box> scenery,
                                              int cactusRoom, int basinRoom) {
        return rim.find<CanyonCollapse>(scenery, {cactusRoom,basinRoom}, 0x534c414253ULL);
    }

    CanyonCrossing::Section mesh(const CanyonRoomEdge &rim, std::span<const Box> occupied,
                                 std::span<const CanyonCrossing::Triangle> rock, float sandHeight) const {
        CanyonCrossing::Section out;
        Random rng(rim.arena.visualSeed ^ 0x54414c5553ULL ^ uint64_t(room));
        const float side = rng.bounded(2) ? 1.f : -1.f;
        // Mirror the winding with the profile. The shadow lookup offsets
        // along the geometric normal even when the colour pass is two-sided.
        auto face = [&](Vector3 a,Vector3 b,Vector3 c,Color tint,float gain) {
            if (side < 0) std::swap(b,c);
            out.add(a,b,c,tint,gain);
        };
        // A broken cap has the cliff's warm bevel, dark middle stratum
        // and a sheared face. Tilt the strata with the block as it falls.
        auto slab = [&](float x,float z,float w,float depth,float h,float roll,float fall,float turn) {
            constexpr Vector2 outline[] = {{-1,-.45f},{-.68f,-.97f},{.5f,-1},{1,-.52f},
                                           {.91f,.64f},{.38f,1},{-.72f,.91f},{-1,.38f}};
            constexpr int N = int(std::size(outline));
            Vector3 ring[4][N];
            constexpr float levels[]{0,.39f,.83f,1};
            constexpr float radii[]{1.04f,1,.95f,.77f};
            constexpr int strata[]{0,1,2,4};
            auto at = [&](float u,float v,float y) {
                const auto q = rotateY({u*w,0,v*depth},turn);
                auto p = local(side*(x+q.x),z+q.z);
                p.y = y*scale;
                return p;
            };
            for (int i=0;i<N;++i) {
                const float u=outline[i].x*rng.real(.88f,1.05f);
                const float v=outline[i].y*rng.real(.89f,1.05f);
                const float top=h*(1+u*roll-v*fall+rng.real(-.042f,.042f));
                for (int j=0;j<4;++j) {
                    const float t=levels[j], k=radii[j];
                    ring[j][i]=at(k*u,k*v-.21f*t,t*top-(1-t)*.18f);
                }
            }
            const auto crown=at(0,-.21f,h*1.04f);
            for (int i=0;i<N;++i) {
                const int next=(i+1)%N;
                for (int j=0;j<3;++j) {
                    const auto a=ring[j][i],b=ring[j][next],c=ring[j+1][i],d=ring[j+1][next];
                    const Color tint=cliffPalette(canyonRock::shelves[strata[j]].colour);
                    const float gain=rng.real(.87f,1.04f);
                    face(a,c,b,tint,gain);
                    face(b,c,d,tint,gain);
                }
                face(ring[3][next],ring[3][i],crown,cliffPalette(canyonRock::shelves[strata[3]].colour),
                        rng.real(.85f,1.03f));
            }
        };
        slab(-.78f,-.02f,1.38f,1.06f,1.86f,-.26f,.34f,.08f);
        slab(1.34f,.06f,.94f,.84f,1.42f,.29f,.42f,-.19f);
        slab(-2.61f,.14f,.79f,.76f,1.05f,.24f,.27f,.27f);
        slab(.34f,.89f,1.03f,.63f,.73f,-.42f,.33f,-.18f);
        slab(2.63f,.38f,.76f,.67f,.66f,-.31f,.18f,.31f);

        // Small fans of loose Synty fragments run out from cracks.
        // Test each fragment independently so the fan can taper around plants.
        for (float seam : {-2.05f,.74f,2.17f}) {
            const float drift=rng.real(-.68f,.68f);
            for (int i=0;i<16;++i) {
                const float t=rng.real(0,1);
                const float spread=.38f+.74f*t;
                const float x=seam+drift*t+rng.real(-spread,spread);
                const float z=.72f+2.6f*t*t;
                auto p=local(side*x,z);
                const float span=scale*rng.real(.29f,.88f)*(1-.83f*t);
                if (!rim.clear(room,p,span*.7f,occupied) || !rim.view.supports(p,span*.45f,.04f)) continue;
                const auto tint=cliffPalette(canyonRock::shelves[rng.bounded(3)].colour);
                const float turn=rng.real(0,2*Pi);
                // fordRock normalizes Y to [-.5,.5]. Seat the base just
                // inside the visible sand, leaving deeper fragments alone.
                constexpr float scaleY=.68f, lift=.06f, embed=.002f;
                const float bottom=span*(lift-.5f*scaleY);
                const float sand=sandHeight+rim.view.crossing->reliefHeight(p);
                p.y=std::min(p.y,sand-embed-bottom);
                auto at=[&](Vector3 q) {
                    return add(p,rotateY(mul({q.x,scaleY*q.y+lift,.81f*q.z},span),turn));
                };
                for (const auto &[a,b,c] : rock) out.add(at(a),at(b),at(c),tint);
            }
        }
        return out;
    }
};
} // namespace dw
