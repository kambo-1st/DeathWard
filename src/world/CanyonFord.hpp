#pragma once
#include "core/Types.hpp"

namespace dw {
// A rigid span across a local cross-section of the Roughshod river. The
// spillway has its own frame, upstream or on the adjacent canyon face.
struct CanyonFord {
    Vector3 centre{}, across{}, fall{}, flow{};
    int room=-1;
    float halfSpan=0, fallWidth=1;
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
        return (std::abs(dot(d,tangent()))<2.6f+pad && std::abs(dot(d,across))<halfSpan+pad) ||
               planarDistance(p,fall)<4*fallWidth+pad;
    }
};
} // namespace dw
