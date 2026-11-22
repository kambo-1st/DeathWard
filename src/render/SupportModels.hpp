#pragma once
#include "combat/Simulation.hpp"
#include "render/StaticPropModel.hpp"
#include "render/SkinnedModel.hpp"
namespace dw {
// Owned static props use authored, grounded coordinates; the actor still owns
// collision, damage, rewards and lifecycle state.
class CoffinKeeperModel {
 public:
    bool prepare(){if(!attempted_){attempted_=true;ready_=intact_.prepare("props/support-models/coffin.glb")&&broken_.prepare("props/support-models/coffin-broken.glb");}return ready_;}
    bool ready()const{return ready_;}
    void unload(){intact_.unload();broken_.unload();attempted_=ready_=false;}
    Box bounds(Vector3 p,bool destroyed)const{return (destroyed?broken_:intact_).bounds(transform(p));}
    void draw(Vector3 p,bool destroyed,Shader shader={},Texture2D shadow={}){
        if(prepare())(destroyed?broken_:intact_).draw(transform(p),shader,shadow,destroyed?Color{135,116,97,255}:WHITE);
    }
 private:
    static Matrix transform(Vector3 p){return MatrixTranslate(p.x,p.y-.85f,p.z);}
    StaticPropModel intact_,broken_;bool attempted_=false,ready_=false;
};
class BloodPumpModel {
 public:
    bool prepare(){if(!attempted_){attempted_=true;ready_=pump_.prepare("props/support-models/blood-pump.glb")&&tank_.prepare("props/support-models/blood-reservoir.glb")&&broken_.prepare("props/support-models/blood-pump-broken.glb");}return ready_;}
    bool ready()const{return ready_;}
    void unload(){pump_.unload();tank_.unload();broken_.unload();attempted_=ready_=false;}
    Box bounds(const BloodMachine &m)const{
        if(m.phase==BloodMachine::Phase::Broken)return broken_.bounds(transform(m));
        const auto a=pump_.bounds(transform(m)),b=tank_.bounds(transform(m));return {Vector3Min(a.min,b.min),Vector3Max(a.max,b.max)};
    }
    void draw(const BloodMachine &m,Shader shader={},Texture2D shadow={}){
        if(!prepare())return;
        if(m.phase==BloodMachine::Phase::Broken){broken_.draw(transform(m),shader,shadow,m.blastDestroyed?Color{90,78,72,255}:Color{165,148,129,255});return;}
        pump_.draw(transform(m),shader,shadow);
        const bool active=m.phase==BloodMachine::Phase::Initiate||m.phase==BloodMachine::Phase::Prize;
        const auto tint=active?ColorLerp(WHITE,{255,150,123,255},.5f+.5f*std::sin(float(m.elapsed)*.65f)):WHITE;
        tank_.draw(transform(m),shader,shadow,tint);
    }
 private:
    static Matrix transform(const BloodMachine &m){
        const bool active=m.phase==BloodMachine::Phase::Initiate||m.phase==BloodMachine::Phase::Prize;
        return MatrixTranslate(m.position.x+(active?.008f*std::sin(float(m.elapsed)*1.3f):0),m.position.y-.85f,m.position.z);
    }
    StaticPropModel pump_,tank_,broken_;bool attempted_=false,ready_=false;
};
class EagleFamiliarModel {
 public:
    bool prepare(){
        if(attempted_)return ready_;
        attempted_=true;if(!model_.load(StaticPropModel::path("animals/eagle.glb")))return false;
        if(!model_.poseBlend("FlyIdle",.25f,"FlyIdle",.25f,0)||model_.clipDuration("Fly")<=0||model_.clipDuration("FlyingAttack")<=0)return false;
        const auto b=model_.bounds({}, {0,0,1},1);scale_=1.6f/std::max(b.max.x-b.min.x,b.max.z-b.min.z);
        ready_=model_.jointPosition("Root_M",{}, {},{0,0,1},scale_).has_value();return ready_;
    }
    bool ready()const{return ready_;}
    void unload(){model_.unload();scale_=1;attempted_=ready_=false;}
    std::optional<Box> bounds(const BrotherBobbyRuntime &f,Vector3 aim,double clock){if(!prepare())return {};const auto at=pose(f,aim,clock);return model_.bounds(at,direction(aim),scale_);}
    bool draw(const BrotherBobbyRuntime &f,Vector3 aim,double clock,Shader shader={},Texture2D shadow={}){
        if(!prepare())return false;
        const auto at=pose(f,aim,clock);model_.draw(at,direction(aim),scale_,shader,shadow);return true;
    }
    void pickup(Vector3 at,double clock,Shader shader={},Texture2D shadow={}){
        if(!prepare())return;
        BrotherBobbyRuntime f;f.position=sub(at,{0,.18f,0});
        const auto p=pose(f,{0,0,1},clock);model_.draw(p,{0,0,1},scale_,shader,shadow);
    }
 private:
    static Vector3 direction(Vector3 aim){aim=unit(horizontal(aim));return length(aim)>.01f?aim:Vector3{0,0,1};}
    Vector3 pose(const BrotherBobbyRuntime &f,Vector3 aim,double clock){
        const char *clip=length(f.nativeVelocity)>.15f?"Fly":"FlyIdle";
        const float cycle=float(std::fmod((clock+double(f.id%31)*.071)/std::max(model_.clipDuration(clip),.001f),1.));
        // Successful shot count plus the saved cooldown gates the pose. Hold
        // it while recovering, then return to flight; no inferred birth time,
        // render clock, current-tuning rescale or extra attack is introduced.
        const float firing=f.shots>0?.85f*std::clamp(f.cooldown/.12f,0.f,1.f):0;
        model_.poseBlend(clip,cycle,"FlyingAttack",.45f,firing,"Root_M");
        const auto root=*model_.jointPosition("Root_M",{}, {},direction(aim),scale_);
        return sub(add(f.position,{0,.18f,0}),root);
    }
    SkinnedModel model_;float scale_=1;bool attempted_=false,ready_=false;
};
} // namespace dw
