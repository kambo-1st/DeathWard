#pragma once
#include "raylib.h"

namespace dw::expeditionHud {
// Logical screen coordinates shared by drawing and input. Empty HUD space stays playable.
inline Rectangle categoryReview(bool choices) {return {340,24,600,choices?116.0f:56.0f};}
inline constexpr Rectangle ReviewFight{354,96,260,32}, ReviewBoss{630,96,294,32};
inline constexpr Rectangle PillUse{452,630,380,34}, PillDrop{846,630,148,34};
inline constexpr Rectangle Trinket{708,674,286,34};
inline constexpr Rectangle Active{452,674,242,34};
inline constexpr Rectangle Dodge{592,716,100,40};
inline constexpr float ItemSize=36, ItemStride=40;
inline Rectangle items(int count,bool canyon=false) {
    // Keep the canyon build below the boss meter, on the inventory side
    // of the screen. Reserve the right corner for the map even at 640px.
    const float width=count*ItemStride;
    if(canyon)return {38,756,width>800?800:width,40};
    return {1256-width,736,width,40};
}
inline Rectangle exit(Vector2 marker) {return {marker.x-120,marker.y-30,240,56};}
}
