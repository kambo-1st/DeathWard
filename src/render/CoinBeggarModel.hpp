#pragma once
#include "combat/CoinBeggar.hpp"
#include "render/SkinnedModel.hpp"
#include "render/StaticPropModel.hpp"
namespace dw {
// Presentation consumes the saved interaction frame; no new animation clock or RNG.
class CoinBeggarModel {
 public:
    void unload(){miner_.unload();crate_.unload();cup_.unload();token_.unload();hat_.unload();scale_=1;ready_=false;attempted_=false;}
    bool ready()const{return ready_;}
    bool remnantReady()const{return hat_.ready();}
    bool prepare() {
        if(attempted_)return ready_;
        attempted_=true;
        cup_.prepare("props/support-models/beggar-cup.glb");
        token_.prepare("props/support-models/beggar-cue-token.glb");
        if(!miner_.load(StaticPropModel::path("npcs/coin-beggar/miner_01.glb"))||!crate_.prepare("props/actor-models/crate.glb"))return false;
        miner_.poseBlend("Idle",.25f,"Idle",.25f,0);auto b=miner_.bounds({},facing(),1);scale_=2/(b.max.y-b.min.y);
        miner_.poseCinematic(.4,true,false,false);b=miner_.bounds({},facing(),scale_);
        center_={(b.max.x+b.min.x)*.5f,0,(b.max.z+b.min.z)*.5f};
        const auto at=Vector3{-center_.x,.025f-b.min.y,-center_.z};
        const auto hip=miner_.jointPosition("Hips",{},at,facing(),scale_);if(!hip)return false;
        auto c=crate_.bounds();const auto d=sub(c.max,c.min);
        seat_=MatrixMultiply(MatrixMultiply(MatrixScale(.62f/d.x,(hip->y-.13f)/d.y,.58f/d.z),MatrixRotateY(Pi/4)),MatrixTranslate(hip->x,0,hip->z));
        ready_=true;return true;
    }
    static float opacity(const CoinBeggar &m){return m.phase==CoinBeggar::Phase::Leaving?std::clamp(float(22-m.frame)/9,0.f,1.f):1.f;}
    std::optional<Box> bounds(const CoinBeggar &m) {
        if(!prepare()||m.phase==CoinBeggar::Phase::Gone)return {};
        const auto at=pose(m);auto b=miner_.bounds(at,facing(),scale_);auto c=crate_.bounds(seatTransform(m));
        return Box{Vector3Min(b.min,c.min),Vector3Max(b.max,c.max)};
    }
    bool draw(const CoinBeggar &m,Shader shader={},Texture2D shadow={}) {
        if(m.blastDestroyed&&hat_.prepare("props/support-models/miner-hat.glb"))
            hat_.draw(MatrixTranslate(m.position.x,0,m.position.z),shader,shadow);
        if(m.phase==CoinBeggar::Phase::Gone)return true;
        if(!prepare())return false;
        const auto at=pose(m);const Color tint=ColorAlpha(WHITE,opacity(m));
        crate_.draw(seatTransform(m),shader,shadow,tint);miner_.draw(at,facing(),scale_,shader,shadow,0,tint);
        if(const auto palm=miner_.jointPosition("Hand_R",{0,.065f,0},at,facing(),scale_)) {
            // Grip at the palm, not the wrist: the smaller owned cup otherwise
            // sits visibly above the open hand during the payment pose.
            const auto p=add(*palm,add(mul(facing(),.065f),{0,-.08f,0}));
            // Selected source glass geometry has an explicit opaque tin finish.
            cup_.draw(MatrixTranslate(p.x,p.y,p.z),shader,shadow,ColorAlpha({145,148,132,255},opacity(m)),true);
            if(m.phase==CoinBeggar::Phase::PayPrize||m.phase==CoinBeggar::Phase::Nothing)
                token_.draw(MatrixTranslate(p.x,p.y+.22f,p.z),shader,shadow,tint);
        }
        return true;
    }
    // Retain only the unavailable subpart's primitive, in the same solid passes.
    void cupFallback(const CoinBeggar &m) {
        if(!ready()||m.phase==CoinBeggar::Phase::Gone)return;
        if(cup_.ready()&&token_.ready())return;
        const auto at=pose(m);const auto hand=miner_.jointPosition("Hand_R",{},at,facing(),scale_);if(!hand)return;
        const auto p=add(*hand,{0,.025f,0});const float alpha=opacity(m);
        if(!cup_.ready()) {
            DrawCylinderEx(p,add(p,{0,.16f,0}),.105f,.14f,8,ColorAlpha({145,148,132,255},alpha));
            DrawCylinderEx(add(p,{0,.16f,0}),add(p,{0,.165f,0}),.115f,.115f,8,ColorAlpha({31,37,38,255},alpha));
        }
        if(!token_.ready()&&(m.phase==CoinBeggar::Phase::PayPrize||m.phase==CoinBeggar::Phase::Nothing))
            DrawSphereEx(add(p,{0,.22f,0}),.065f,5,6,ColorAlpha({239,190,83,255},alpha));
    }
 private:
    static Vector3 facing(){return {.7071068f,0,.7071068f};}
    Matrix seatTransform(const CoinBeggar &m)const{return MatrixMultiply(seat_,MatrixTranslate(m.position.x,m.position.y-.85f,m.position.z));}
    Vector3 pose(const CoinBeggar &m) {
        const bool leaving=m.phase==CoinBeggar::Phase::Leaving;
        const float rise=leaving?std::clamp(float(m.frame)/13,0.f,1.f):0.f;
        const float smooth=rise*rise*(3-2*rise);
        const double time=m.phase==CoinBeggar::Phase::Idle?.4:m.frame/30;
        miner_.poseCinematic(time,true,leaving&&m.frame>=13,m.phase!=CoinBeggar::Phase::Idle&&!leaving,1-smooth);
        auto b=miner_.bounds({},facing(),scale_);auto at=sub(m.position,{center_.x,.85f+b.min.y-.025f,center_.z});
        if(leaving&&m.frame>13)at=add(at,mul(facing(),float(m.frame-13)*.025f));
        return at;
    }
    SkinnedModel miner_;StaticPropModel crate_,cup_,token_,hat_;float scale_=1;Vector3 center_{};Matrix seat_=MatrixIdentity();bool ready_=false,attempted_=false;
};
}
