#pragma once
#include "combat/Simulation.hpp"
#include "render/StaticPropModel.hpp"

namespace dw {
// Presentation only. Identity is the saved pill colour/card ID, never its
// hidden effect or identified flag. Existing actors own contact and all clocks.
class PillModels {
 public:
    static constexpr int CardSlot=13,Count=14;
    struct Instance {int color;Matrix transform;float alpha=1;};
    static int slot(int color){return color==TemperanceCard?CardSlot:color>=1&&color<=13?color-1:-1;}
    bool prepare(int color){const int i=slot(color);return i>=0&&models_[size_t(i)].prepare(
        std::string("props/medicine-models/")+(i==CardSlot?"temperance-cups":"pill-"+std::to_string(color))+".glb");}
    bool ready(int color)const{const int i=slot(color);return i>=0&&models_[size_t(i)].ready();}
    void unload(){for(auto &m:models_)m.unload();}
    Box bounds(const Instance &i)const{return models_[size_t(slot(i.color))].bounds(i.transform);}
    void draw(const Instance &i,Shader shader={},Texture2D shadow={})const{
        if(ready(i.color))models_[size_t(slot(i.color))].draw(i.transform,shader,shadow,ColorAlpha(WHITE,i.alpha));
    }
    template<class Emit> static void visit(const Simulation &s,Emit emit){
        for(const auto &p:s.pillPickups)if(p.room==s.room&&p.timing.phase!=PillTiming::Phase::Gone&&slot(p.color)>=0){
            auto point=p.position;point.y=.35f;float scale=1;
            if(p.timing.phase==PillTiming::Phase::Appear)point.y+=1.2f*(1-std::min(1.f,float(p.timing.frame)/PillTiming::DropFrame));
            if(p.timing.phase==PillTiming::Phase::Collect){scale=std::max(0.f,1-float(p.timing.frame)/(p.timing.card?16:PillTiming::CollectFrames));point.y+=1-scale;}
            if(scale<=0)continue;
            const bool card=p.color==TemperanceCard;
            // Bottle base retains the old capsule's lower anchor. Card retains
            // its old .75 height and .295 idle base; uniform fitting preserves art.
            point.y+=(card?-.055f:-.17f)*scale;
            const float fit=scale*(card?.75f/.82f:1.f);
            emit(Instance{p.color,MatrixMultiply(MatrixScale(fit,fit,fit),MatrixTranslate(point.x,point.y,point.z)),scale});
        }
    }
 private:
    std::array<StaticPropModel,Count> models_;
};
} // namespace dw
