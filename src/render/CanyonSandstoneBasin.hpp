#pragma once
#include "render/CanyonRoomEdge.hpp"
#include "world/CanyonShelves.hpp"

namespace dw {
// A single length of weathered wall. Each column follows the actual
// clearing contour, with +Z pointing inward and X along the wall.
struct CanyonSandstoneBasin {
    int room;
    Vector3 foot;
    float yaw, scale;

    static constexpr int Half = 10;
    static constexpr float Step = .64f;
    struct Column { float edge, height; };
    std::array<Column,2*Half+1> columns{};

    Vector3 local(int i, float z) const {
        return add(foot,rotateY({i*Step*scale,0,z*scale},yaw));
    }

    bool fits(const CanyonRoomEdge &rim,std::span<const Box> occupied) {
        const auto &v=rim.view;
        if (!v.insideSurvey(local(0,.66f)) || v.insideSurvey(local(0,-.12f))) return false;
        // Walk from the middle out to both ends. Reject breaks, abrupt
        // bends, open ground behind the lip and anything across a route.
        for(int k=0;k<=2*Half;++k) {
            const int i=(k%2 ? -1 : 1)*((k+1)/2);
            const float previous=k ? columns[Half+i+(i>0 ? -1 : 1)].edge : .22f;
            float lo=previous-.79f,hi=previous+.79f;
            if(v.insideSurvey(local(i,lo)) || !v.insideSurvey(local(i,hi))) return false;
            for(int j=0;j<7;++j) {
                const float mid=(lo+hi)*.5f;
                if(v.insideSurvey(local(i,mid)))hi=mid;
                else lo=mid;
            }
            const float edge=lo;
            auto height=[&](float dz) {
                const auto p=local(i,edge+dz);
                return v.height(p.x,p.z)/scale;
            };
            const float back=height(-1.65f);
            // The low steps of the native cliff vary in depth. Only the
            // buried spine needs continuous support across all columns.
            if(back<1.25f ||
               !rim.clear(room,local(i,edge-.28f),.92f*scale,occupied))return false;
            columns[Half+i]={edge,back};
        }
        const auto approach=add(local(0,columns[Half].edge+1.6f),{0,.85f,0});
        return rim.arena.roomAt(approach)==room && !rim.arena.blocked(approach,.48f);
    }

    static std::optional<CanyonSandstoneBasin> plan(const CanyonRoomEdge &rim,std::span<const Box> occupied,
                                                     std::initializer_list<int> excluded) {
        return rim.find<CanyonSandstoneBasin>(occupied,excluded,0x535452415441ULL);
    }

    CanyonCrossing::Section mesh(uint64_t seed) const {
        // Soft beds retreat beneath harder lips. Bedding rises and dips
        // continuously along the outcrop while the two ledges wear at
        // different rates. Bury the ends and the last row in the parent wall.
        Random rng(seed ^ uint64_t(room) ^ 0x57494e44ULL);
        const float phase=rng.real(0,2*Pi);
        constexpr int bands[]={0,1,2,7,4,5,1,6,3,4};
        constexpr int N=int(std::size(bands));
        std::array<Vector3,N+1> last{};
        CanyonCrossing::Section out;
        for(int i=-Half;i<=Half;++i) {
            const auto [edge,back]=columns[Half+i];
            const float t=float(i)/Half;
            const float x=i*Step;
            const float wave=std::sin(x*1.27f+phase)+.35f*std::sin(x*2.5f+phase);
            const float swell=std::sin(x*.83f-phase);
            const float taper=std::clamp((1-std::abs(t))*3.6f,0.f,1.f);
            const float h=std::min(back-.13f,1.76f+.21f*swell+.17f*wave);
            const float seam=h*(.41f+.092f*swell-.035f*wave);
            const float lower=.16f*wave-.11f*swell;
            const float upper=.22f*swell+.10f*wave;
            const Vector2 profile[]={
                {.28f+lower,-.18f},{.04f+lower,.34f*seam},{-.24f+lower,.73f*seam},
                {-.07f+lower,.88f*seam},{-.13f+lower,seam},{-.42f+upper*.5f,seam+.07f},
                {-.68f+upper,seam+.24f*(h-seam)},{-.52f+upper,.81f*h},
                {-.57f+upper,.93f*h},{-.78f+upper,h},{-1.65f,h+.065f}};
            static_assert(std::size(profile)==N+1);
            std::array<Vector3,N+1> row;
            for(int j=0;j<=N;++j) {
                const auto [z,y]=profile[j];
                row[j]=local(i,edge+std::lerp(-1.65f,z,taper));
                row[j].y=scale*y;
            }
            if(i!=-Half)for(int j=0;j<N;++j) {
                const auto tint=cliffPalette(canyonRock::shelves[bands[j]].colour);
                const float gain=rng.real(.9f,1.04f);
                out.add(last[j],row[j],last[j+1],tint,gain);
                out.add(last[j+1],row[j],row[j+1],tint,gain);
            }
            last=row;
        }
        return out;
    }
};
} // namespace dw
