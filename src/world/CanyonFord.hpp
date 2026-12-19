#pragma once
#include "core/Types.hpp"

namespace dw {
// A rigid span across a local cross-section of the Roughshod river. The
// spillway has its own frame, upstream or on the adjacent canyon face.
struct CanyonFord {
    Vector3 centre{}, across{}, fall{}, flow{};
    int room=-1;
    float halfSpan=0, fallWidth=1;
    // On a boundary river the outer bank belongs to the bridge room.
    // A landing may serve boats upstream, downstream or on both sides.
    bool leftPier=false,rightPier=false;
    bool landing() const { return leftPier || rightPier; }
    bool pier(int side) const { return side<0?leftPier:rightPier; }
    static constexpr float PierEnd=6.9f;
    struct Cargo {
        enum Kind { Crate, Barrel, Sacks } kind;
        float x,z,yaw,height,halfWidth;
        bool lantern=false;
    };
    static constexpr Cargo cargo[]={
        {Cargo::Crate,-.52f,4.36f,.09f,1.12f,.56f,true},
        {Cargo::Barrel,-1.81f,4.07f,-.2f,1.29f,.53f,false},
        {Cargo::Crate,.6f,4.8f,-.14f,.83f,.42f,false},
        {Cargo::Sacks,1.2f,3.8f,.3f,.62f,.57f,false}
    };
    Vector3 berth(int side) const { return add(at(side*5.65f,halfSpan+.82f),{0,.85f,0}); }
    bool onLanding(Vector3 p,float pad=0) const {
        if(!landing())return false;
        const auto d=sub(p,centre);
        const float u=dot(d,tangent()),v=dot(d,across)-halfSpan;
        return (std::abs(u)<=3.7f+pad && v>=-pad && v<=6.5f+pad) ||
               (pier(u<0?-1:1) && std::abs(u)<=PierEnd+pad && v>=-pad && v<=2.9f+pad);
    }
    static constexpr float HalfRoad=2.08f;
    static constexpr float HalfLength=17,HalfWidth=4.7f; // source art coordinates
    Vector3 tangent() const { return {across.z,0,-across.x}; }
    Vector3 at(float x,float z) const { return add(centre,add(mul(tangent(),x),mul(across,z))); }
    bool onDeck(Vector3 p) const {
        auto d=sub(p,centre);
        return std::abs(dot(d,tangent()))<=HalfRoad && std::abs(dot(d,across))<=halfSpan+.25f;
    }
    bool excludesPlant(Vector3 p,float pad) const {
        auto d=sub(p,centre);
        return onLanding(p,pad) ||
               (std::abs(dot(d,tangent()))<2.6f+pad && std::abs(dot(d,across))<halfSpan+pad) ||
               planarDistance(p,fall)<4*fallWidth+pad;
    }
};
} // namespace dw
