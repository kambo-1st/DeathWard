#pragma once
#include "world/CanyonCrossing.hpp"
#include "raymath.h"

namespace dw {
// The collision ramp runs continuously under individual horizontal treads.
// Support the posed boots on the plane through the tread centres so that the
// body doesn't snap up one riser every few frames. Only the draw origin moves.
struct CanyonFooting {
    static constexpr int WestSteps=17, LookoutSteps=16;
    static constexpr float MaxLift=.65f;
    Vector3 downhill{};
    float foot=0,run=1,height=0,centre=0;
    explicit operator bool() const { return height>0; }

    static CanyonFooting at(const CanyonCrossing *c,Vector3 position) {
        if(!c)return {};
        using C=CanyonCrossing;
        const auto near=[&](float x,float z,float w,float lip,float end){
            return std::abs(x)<w && z>lip-.8f && z<end+.8f;
        };
        if(near(position.x+C::Offset,-position.z,1.6f,C::Ledge,C::Foot)) {
            const float h=c->height(C::West);
            return {{0,0,-1},C::Foot,C::Run,h,h/(2*WestSteps)-.005f};
        }
        if(near(position.x-C::Offset,position.z,1.6f,C::Ledge,C::Foot))
            return {{0,0,1},C::Foot,C::Run,c->height(C::East),0};
        for(const auto &rise:c->rises) {
            const auto v=rise.local(position);
            if(!near(v.x,v.z,C::Rise::HalfWidth,C::Rise::Lip,C::Rise::Foot))continue;
            const Vector3 dir=rise.turn()?Vector3{1,0,0}:Vector3{0,0,1};
            return {dir,C::Rise::Foot+dot(rise.origin,dir),C::Rise::Run,
                    rise.profile.height,rise.profile.height/(2*LookoutSteps)};
        }
        return {};
    }
    float lift(const Model &model,Vector3 position,float yaw,float scale) const {
        if(!*this)return 0;
        const auto transform=MatrixMultiply(model.transform,MatrixMultiply(MatrixMultiply(
            MatrixScale(scale,scale,scale),MatrixRotateY(yaw)),MatrixTranslate(position.x,position.y,position.z)));
        // Use the entire sole. Selecting a single lowest point makes the
        // origin jump when the boot rolls from heel to toe.
        float amount=0;
        for(int i=0;i<model.meshCount;++i) {
            const auto &m=model.meshes[i];
            const auto *v=m.animVertices?m.animVertices:m.vertices;
            for(int j=0;j<m.vertexCount;++j,v+=3) {
                const auto p=Vector3Transform({v[0],v[1],v[2]},transform);
                const float y=std::clamp(height*(foot-dot(p,downhill))/run+centre,0.f,height);
                amount=std::max(amount,y-p.y);
            }
        }
        return std::min(amount,MaxLift);
    }
};
} // namespace dw
