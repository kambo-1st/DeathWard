#pragma once
#include "core/Types.hpp"
namespace dw::minePortalGeometry {
inline std::array<Box,3> frame(Vector3 at,Vector3 facing) {
    const Vector3 right{facing.z,0,-facing.x};
    auto box=[&](float center,float halfWidth,float low,float high) {
        auto p=add(at,mul(right,center));
        const float hx=std::abs(right.x)*halfWidth+std::abs(facing.x)*.26f;
        const float hz=std::abs(right.z)*halfWidth+std::abs(facing.z)*.26f;
        return Box{{p.x-hx,low,p.z-hz},{p.x+hx,high,p.z+hz}};
    };
    return {box(-1.14f,.17f,0,2.06f),box(1.14f,.17f,0,2.06f),box(0,1.4f,1.95f,2.25f)};
}
inline Box pickBounds(Vector3 at,Vector3 facing) {
    const auto boxes=frame(at,facing);Box result=boxes[0];
    for(auto b:boxes){result.min.x=std::min(result.min.x,b.min.x);result.min.z=std::min(result.min.z,b.min.z);result.max.x=std::max(result.max.x,b.max.x);result.max.z=std::max(result.max.z,b.max.z);result.max.y=std::max(result.max.y,b.max.y);}
    return result;
}
}
