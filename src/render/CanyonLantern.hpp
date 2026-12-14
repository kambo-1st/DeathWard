#pragma once
#include "core/Types.hpp"
#include <array>

namespace dw {
// main.js lantern() and freezeLights(). Both offsets are local to the
// parent, including the turned lookout and the wagon's own rotation.
struct CanyonLantern {
    Vector3 center;
    float size, yaw = 0;
    std::array<Vector4,2> sprites() const {
        auto sprite=[&](Vector3 local,float diameter) {
            const auto v=add(center,mul(rotateY(local,yaw),size));
            return Vector4{v.x,v.y,v.z,diameter*size};
        };
        return {sprite({.1f,.18f,.12f},2.4f),sprite({.1f,.2f,.17f},1)};
    }
};
} // namespace dw
