#pragma once
#include "combat/Simulation.hpp"
#include "render/StaticPropModel.hpp"
namespace dw {
// Original owned gun geometry: the carriage stays put while the receiver aims.
// Only saved Horf frames drive barrel rotation/recoil; this class fires no shots.
class MountedGunModel {
 public:
    void setDisplayScale(float scale){displayScale_=scale;}
    void unload(){carriage_.unload();receiver_.unload();barrel_.unload();attempted_=ready_=false;}
    bool ready()const{return ready_;}
    bool prepare(){
        if(attempted_)return ready_;
        attempted_=true;
        ready_=carriage_.prepare("enemies/mounted-gun/carriage.glb")&&receiver_.prepare("enemies/mounted-gun/receiver.glb")&&barrel_.prepare("enemies/mounted-gun/barrel.glb");
        return ready_;
    }
    static Vector3 facing(const Enemy &e){
        const auto target=horizontal(sub(e.target,e.position));
        return e.headShooter&&e.headShooter->initialized&&length(target)>.01f?unit(target):e.facing;
    }
    static float recoil(const Enemy &e){return e.headShooter&&e.headShooter->fired?std::clamp(1-float(e.headShooter->attackFrame-4)/6,0.f,1.f):0;}
    std::optional<Vector3> muzzle(const Enemy &e){if(!prepare())return {};return Vector3Transform(Muzzle,barrelTransform(e));}
    Box carriageBounds(const Enemy &e)const{return carriage_.bounds(baseTransform(e));}
    Box bounds(const Enemy &e)const{
        auto b=carriageBounds(e),r=receiver_.bounds(receiverTransform(e)),p=barrel_.bounds(barrelTransform(e));
        return {Vector3Min(b.min,Vector3Min(r.min,p.min)),Vector3Max(b.max,Vector3Max(r.max,p.max))};
    }
    void draw(const Enemy &e,Shader shader,Texture2D shadow,Color tint,bool solid)const{
        carriage_.draw(baseTransform(e),shader,shadow,tint,solid);
        receiver_.draw(receiverTransform(e),shader,shadow,tint,solid);
        barrel_.draw(barrelTransform(e),shader,shadow,tint,solid);
    }
    void effects(const Enemy &e){
        if(!ready_||!e.headShooter||!e.headShooter->fired||e.headShooter->attackFrame>5)return;
        const auto at=muzzle(e);if(!at)return;const float r=ratio(e);
        DrawCylinderEx(*at,add(*at,mul(facing(e),.22f*r)),.08f*r,0,6,ColorAlpha({255,214,123,255},e.championVisibility()));
    }
 private:
    // Source prefab coordinates, preserved by export_mounted_gun.py (Y up, +Z muzzle).
    static constexpr Vector3 Pivot{0,.84f,.375f},Axis{0,1.1248518f,.6891908f},Muzzle{0,1.1248518f,1.245051f};
    static constexpr float Scale=(.69f-.025f)/Axis.y;
    float displayScale_=1;
    float ratio(const Enemy &e)const{const float radius=e.statuses&&e.statuses->unshrunkRadius>0?e.statuses->unshrunkRadius:e.radius;return displayScale_*radius/.65f*e.championVisual*(e.statuses?e.statuses->visualScale:1);}
    Matrix baseTransform(const Enemy &e)const{
        const float r=ratio(e),s=Scale*r;
        auto m=MatrixMultiply(MatrixScale(s,s,s),MatrixRotateY(std::atan2(e.facing.x,e.facing.z)));
        return MatrixMultiply(m,MatrixTranslate(e.position.x,e.position.y-.85f+(.025f+e.lift)*r,e.position.z));
    }
    Matrix receiverTransform(const Enemy &e)const{
        const auto f=facing(e);const float yaw=std::atan2(f.x,f.z)-std::atan2(e.facing.x,e.facing.z);
        auto m=MatrixMultiply(MatrixTranslate(-Pivot.x,-Pivot.y,-Pivot.z),MatrixRotateY(yaw));
        return MatrixMultiply(MatrixMultiply(m,MatrixTranslate(Pivot.x,Pivot.y,Pivot.z)),baseTransform(e));
    }
    Matrix barrelTransform(const Enemy &e)const{
        const float frame=e.headShooter?float(e.headShooter->attackFrame):-1;
        const float rotation=frame<0?0:2*Pi*std::clamp(frame/20,0.f,1.f);
        auto m=MatrixMultiply(MatrixTranslate(-Axis.x,-Axis.y,-Axis.z),MatrixRotateZ(rotation));
        m=MatrixMultiply(m,MatrixTranslate(Axis.x,Axis.y,Axis.z-.05f/Scale*recoil(e)));
        return MatrixMultiply(m,receiverTransform(e));
    }
    StaticPropModel carriage_,receiver_,barrel_;bool attempted_=false,ready_=false;
};
}
