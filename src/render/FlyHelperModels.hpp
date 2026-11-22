#pragma once
#include "combat/Simulation.hpp"
#include "render/StaticPropModel.hpp"
#include "render/SkinnedModel.hpp"
namespace dw {
// Stateless presentation of existing friendly actors. Separate material assets
// keep their palette independent from the enemy insect models.
class FlyHelperModels {
 public:
    bool prepare(bool attack){
        auto &a=assets_[attack?1:0];if(a.attempted)return a.ready;a.attempted=true;
        if(!a.model.load(StaticPropModel::path(attack?"familiars/fly-helpers/blue-honeybee.glb":"familiars/fly-helpers/defensive-bumblebee.glb")))return false;
        a.duration=a.model.clipDuration("Fly");if(a.duration<=0)return false;
        float span=0;
        for(int i=0;i<16;++i){const float phase=float(i)/16;if(!a.model.poseBlend("Fly",phase,"Fly",phase,0))return false;
            const auto b=a.model.bounds({}, {0,0,1},1);span=std::max(span,std::max(b.max.x-b.min.x,b.max.z-b.min.z));}
        if(!std::isfinite(span)||span<=0)return false;
        a.scale=(attack?.60f:.80f)/span;
        a.ready=a.model.jointPosition("Root_M",{}, {},{0,0,1},a.scale).has_value();return a.ready;
    }
    bool ready(bool attack)const{return assets_[attack?1:0].ready;}
    void unload(){for(auto &a:assets_){a.model.unload();a.scale=1;a.duration=1;a.attempted=a.ready=false;}}
    bool draw(bool attack,Vector3 position,Vector3 velocity,EntityId id,double clock,Shader shader={},Texture2D shadow={},float size=1){
        if(!prepare(attack))return false;
        auto &a=assets_[attack?1:0];const auto facing=direction(velocity);
        const auto at=pose(a,position,facing,id,clock,size);a.model.draw(at,facing,a.scale*size,shader,shadow);return true;
    }
    std::optional<Box> bounds(bool attack,Vector3 position,Vector3 velocity,EntityId id,double clock,float size=1){
        if(!prepare(attack))return {};
        auto &a=assets_[attack?1:0];const auto facing=direction(velocity);
        const auto at=pose(a,position,facing,id,clock,size);return a.model.bounds(at,facing,a.scale*size);
    }
    void pickup(Vector3 position,double clock,Shader shader={},Texture2D shadow={}){
        for(int i=0;i<2;++i)draw(false,add(position,{i?.30f:-.30f,i?.08f:0,0}),{0,0,1},EntityId(i),clock,shader,shadow,.7f);
    }
 private:
    struct Asset {SkinnedModel model;float scale=1,duration=1;bool attempted=false,ready=false;};
    std::array<Asset,2> assets_;
    static Vector3 direction(Vector3 v){v=unit(horizontal(v));return length(v)>.001f?v:Vector3{0,0,1};}
    static Vector3 pose(Asset &a,Vector3 position,Vector3 facing,EntityId id,double clock,float size){
        const float phase=float(std::fmod((clock+double(id%31)*.071)/a.duration,1.));
        a.model.poseBlend("Fly",phase,"Fly",phase,0);
        return sub(position,*a.model.jointPosition("Root_M",{}, {},facing,a.scale*size));
    }
};
} // namespace dw
