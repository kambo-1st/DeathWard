#pragma once
#include "combat/Simulation.hpp"
#include "render/SkinnedModel.hpp"
#include "render/StaticPropModel.hpp"
namespace dw {
// Exact Horf identity retains its controller/projectiles. Only its presentation changes.
class BanditSentryModel {
 public:
    void unload(){body_.unload();gun_.unload();scale_=1;attempted_=ready_=false;}
    bool ready()const{return ready_;}
    bool prepare(){
        if(attempted_)return ready_;
        attempted_=true;
        if(!body_.load(StaticPropModel::path("enemies/western/frontier_bandit.glb"))||!gun_.prepare("props/actor-models/revolver.glb"))return false;
        body_.poseBlend("Idle",.25f,"Idle",.25f,0);const auto box=body_.bounds({}, {0,0,1},1);scale_=1.8f/(box.max.y-box.min.y);
        ready_=true;return true;
    }
    static Vector3 facing(const Enemy &e){const auto target=horizontal(sub(e.target,e.position));return e.headShooter&&e.headShooter->initialized&&length(target)>.01f?unit(target):e.facing;}
    static float recoil(const Enemy &e){return e.headShooter&&e.headShooter->fired?std::clamp(1-float(e.headShooter->attackFrame-4)/6,0.f,1.f):0;}
    std::optional<Vector3> muzzle(const Enemy &e){if(!prepare())return {};const auto p=pose(e);return Vector3Transform({0,.055f,.333f},gunTransform(e,p));}
    Box bounds(const Enemy &e){const auto p=pose(e);auto b=body_.bounds(p.at,facing(e),p.scale),g=gun_.bounds(gunTransform(e,p));return {Vector3Min(b.min,g.min),Vector3Max(b.max,g.max)};}
    void draw(const Enemy &e,Shader shader,Texture2D shadow,Color tint,bool solid){
        const auto p=pose(e);body_.draw(p.at,facing(e),p.scale,shader,shadow,0,tint,solid);gun_.draw(gunTransform(e,p),shader,shadow,tint,solid);
    }
    void effects(const Enemy &e){
        if(!ready_||!e.headShooter||!e.headShooter->fired||e.headShooter->attackFrame>5)return;
        const auto p=muzzle(e);if(!p)return;const float s=ratio(e);const auto forward=facing(e);
        DrawCylinderEx(*p,add(*p,mul(forward,.22f*s)),.08f*s,0,6,ColorAlpha({255,214,123,255},e.championVisibility()));
    }
 private:
    struct Placement{Vector3 at;float scale;};
    static float ratio(const Enemy &e){const float r=e.statuses&&e.statuses->unshrunkRadius>0?e.statuses->unshrunkRadius:e.radius;return r/.65f*e.championVisual*(e.statuses?e.statuses->visualScale:1);}
    Placement pose(const Enemy &e){
        const float kick=recoil(e),r=ratio(e);
        body_.poseSentry(e.animationTime(),scale_,{-.18f,.69f-.095f*1.15f+.035f*kick,.1f-.06f*kick});
        const auto b=body_.bounds({}, {0,0,1},scale_*r);
        return {{e.position.x,e.position.y-.85f-b.min.y+e.lift*r,e.position.z},scale_*r};
    }
    Matrix gunTransform(const Enemy &e,const Placement &p){
        const auto index=body_.jointPosition("IndexFinger_01_1",{},p.at,facing(e),p.scale).value_or(e.position);
        const auto fingers=body_.jointPosition("Finger_01_1",{},p.at,facing(e),p.scale).value_or(e.position);
        const auto hand=mul(add(index,fingers),.5f);
        const float r=ratio(e);const auto f=facing(e);
        // Original prefab grip at (0,-.04,-.025), barrel +Z. Recoil follows the saved Shoot frame.
        auto t=MatrixMultiply(MatrixTranslate(0,.04f,.025f),MatrixScale(1.15f*r,1.15f*r,1.15f*r));
        t=MatrixMultiply(t,MatrixRotateX(-.12f*recoil(e)));t=MatrixMultiply(t,MatrixRotateY(std::atan2(f.x,f.z)));
        return MatrixMultiply(t,MatrixTranslate(hand.x,hand.y,hand.z));
    }
    SkinnedModel body_;StaticPropModel gun_;float scale_=1;bool attempted_=false,ready_=false;
};
}
