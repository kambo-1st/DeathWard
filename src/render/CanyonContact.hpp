#pragma once
#include "raylib.h"

namespace dw {
// main.js shadow() places a horizontal plane 0.012 above its parent.
// Only cowboy() scales the whole parent, including the vertical offset.
struct CanyonContact {
    Vector3 center{};
    float width=0, opacity=1;

    static constexpr float Player=.354f, Enemy=.322f, Boss=.57f;
    static CanyonContact actor(Vector3 feet,float scale,float visibility=1) {
        feet.y+=.012f*scale;
        return {feet,5.4f*scale,visibility};
    }
    static CanyonContact scenery(Vector3 ground,float diameter) {
        ground.y+=.012f;
        return {ground,diameter};
    }
};
}
