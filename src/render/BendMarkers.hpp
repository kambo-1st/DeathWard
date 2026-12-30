#pragma once
#include "world/BlindBend.hpp"

namespace dw {
// Orient the pump to the generated shoulder. All fittings are decorative.
inline void bendMarkers(Vector3 stake,Vector3 step,Vector3 right,float width,float depth) {
    const Color white{255,252,226,255},iron{46,64,65,255},trim{221,153,67,255};
    auto post=add(sub(stake,mul(right,1.05f)),{0,-.85f,0});
    DrawCube(add(post,{0,1.15f,0}),.25f,2.3f,.25f,white);
    DrawCube(add(post,{0,1.85f,0}),.27f,.16f,.27f,iron);
    DrawCylinder(add(stake,{0,-.825f,0}),.55f,.55f,.04f,24,white);
    auto foot=add(step,{0,-.85f,0});
    auto slab=[&](Vector3 p,float w,float h,float d,Color tint) {
        DrawCube(p,right.x?w:d,h,right.x?d:w,tint);
    };
    slab(add(foot,{0,.04f,0}),width,.08f,depth,trim);
    slab(add(foot,{0,.085f,0}),width-.16f,.025f,depth-.16f,iron);
    auto pump=sub(foot,mul(right,1.1f));
    DrawCylinder(pump,.22f,.33f,.21f,10,iron);
    DrawCylinder(add(pump,{0,.21f,0}),.17f,.20f,1.49f,10,iron);
    for(float y:{.23f,1.06f,1.48f})
        DrawCylinder(add(pump,{0,y,0}),.218f,.218f,.061f,10,trim);
    DrawCylinder(add(pump,{0,1.68f,0}),.24f,.24f,.12f,10,trim);
    const auto hinge=add(pump,{0,1.82f,0});
    const auto lever=sub(hinge,mul(right,.53f));
    const auto grip=sub(add(pump,{0,1.23f,0}),mul(right,1.01f));
    DrawCylinderEx(hinge,lever,.081f,.073f,8,iron);
    DrawCylinderEx(lever,grip,.073f,.067f,8,iron);
    DrawCylinderEx(grip,sub(grip,mul(right,.32f)),.089f,.089f,8,trim);
    DrawSphere(hinge,.121f,trim);
    slab(add(add(pump,mul(right,.22f)),{0,1.12f,0}),.64f,.16f,.16f,iron);
    slab(add(add(pump,mul(right,.46f)),{0,1,0}),.16f,.24f,.16f,iron);
}
// Only the two short strips at the marks. This is a body-height sight
// comparison after combat, never an aim assist or an inspection trigger.
inline void drawBendSight(const BlindBend &b,const Arena &arena,Vector3 from) {
    const auto delta=sub(from,b.step);
    const float side=dot(delta,b.right),along=dot(delta,b.forward);
    if(side<-.65f || side>4.65f || std::abs(delta.y)>.15f)return;
    const bool nearStep=std::abs(along)<.65f;
    if(!nearStep && std::abs(along-2*b.reach)>.65f)return;
    const auto target=nearStep?b.stake():b.step;
    const auto wall=segmentBox(from,target,b.shoulder());
    if(!wall.hit && !arena.sight(from,target))return;
    const auto end=add(from,mul(sub(target,from),wall.t));
    const auto axis=unit(sub(end,from));
    const Color ink=wall.hit?Color{255,192,87,255}:Color{145,229,206,255};
    DrawCylinderEx(add(from,mul(axis,.55f)),end,.025f,.025f,5,ink);
    if(wall.hit)DrawSphereEx(end,.095f,4,8,ink);
}
inline void drawBlindBend(const BlindBend &b) {
    // Match the structural bounds exactly, including the edge of a grazing
    // shot. Rounded decorative rock meshes leave a misleading open corner.
    const auto box=b.shoulder();
    const auto center=mul(add(box.min,box.max),.5f);
    const auto span=sub(box.max,box.min);
    float base=box.min.y;
    auto layer=[&](float top,Color tint) {
        DrawCube({center.x,(base+top)*.5f,center.z},span.x,top-base,span.z,tint);
        base=top;
    };
    layer(box.min.y+1.23f,{137,70,44,255});
    layer(box.min.y+1.44f,{178,96,59,255});
    layer(box.min.y+2.55f,{151,78,50,255});
    layer(box.max.y,{192,110,66,255});
    bendMarkers(b.stake(),b.step,b.right,1.36f,1.2f);
}
}
