#pragma once
#include "combat/Simulation.hpp"
#include "world/CanyonAppearance.hpp"
#include "render/StaticPropModel.hpp"

namespace dw {
// Presentation only: all producers retain their original actors, contact
// geometry, quantities and clocks. The same immutable instances feed both passes.
class PickupModels {
 public:
    enum Slot {Heart,HalfHeart,Penny,Nickel,Dime,Dynamite,Count};
    static float floorY(const Simulation &s,Vector3 anchor) {
        if(s.arena.isCanyonFloor()) {
            const auto &grade=s.arena.canyon->basin()->crossing->relief;
            if(grade && grade->contains(anchor))return grade->height(anchor);
        }
        return s.arena.isCanyonCrossing() ? anchor.y-.85f : 0.f;
    }
    struct Instance {Slot slot;Matrix transform;Color tint=WHITE;bool solid=false;};
    bool prepare(Slot slot){return models_[slot].prepare(std::string("props/pickup-models/")+Names[slot]+".glb");}
    bool ready(Slot slot)const{return models_[slot].ready();}
    void unload(){for(auto &m:models_)m.unload();}
    Box bounds(const Instance &i)const{return models_[i.slot].bounds(i.transform);}
    void draw(const Instance &i,Shader shader={},Texture2D shadow={})const{models_[i.slot].draw(i.transform,shader,shadow,i.tint,i.solid);}
    static Matrix at(Vector3 p,Vector3 scale,float yaw=0){
        return MatrixMultiply(MatrixMultiply(MatrixScale(scale.x,scale.y,scale.z),MatrixRotateY(yaw)),MatrixTranslate(p.x,p.y,p.z));
    }
    template<class Emit> static void visit(const Simulation &s,Emit emit){
        for(const auto &p:s.heartPickups)if(p.room==s.room&&p.timing.phase!=RedHeartTiming::Phase::Gone){
            Color color{203,86,63,255};
            switch(p.kind){
            case HeartKind::Soul:color={112,164,220,255};break;
            case HeartKind::Black:color={73,52,87,255};break;
            case HeartKind::Eternal:color={236,226,201,255};break;
            case HeartKind::Golden:color={224,168,86,255};break;
            case HeartKind::Bone:color={215,197,163,255};break;
            case HeartKind::Rotten:color={116,153,66,255};break;
            default:break;
            }
            auto point=p.position;point.y=floorY(s,p.position)+.55f+.08f*std::sin(float(s.stats.duration)*3);float scale=1;
            if(p.timing.phase==RedHeartTiming::Phase::Appear)point.y+=1.2f*(1-std::min(1.f,p.timing.frame/RedHeartTiming::DropFrame));
            else if(p.timing.phase==RedHeartTiming::Phase::Collect){const float progress=p.timing.frame/RedHeartTiming::CollectFrames;point.y+=progress*.6f;scale=std::max(0.f,1-progress);color=ColorAlpha(color,scale);}
            if(scale<=0)continue;
            const auto heart=[&](Vector3 position,bool half){const float fit=.82f*scale;emit(Instance{half?HalfHeart:Heart,at(position,{fit,fit,fit}),color,true});};
            if(p.kind==HeartKind::Red&&p.amount==4){heart(add(point,{-.28f,0,0}),false);heart(add(point,{.28f,0,.22f}),false);}
            else heart(point,p.kind==HeartKind::Red&&p.amount==1);
        }
        for(const auto &p:s.moneyPickups){
            if((p.sourceSubtype&&p.room!=s.room)||distance(s.player.position,p.position)>60||(p.sourceSubtype&&p.timing.phase==CoinTiming::Phase::Gone))continue;
            const float phase=float(s.stats.duration)*2+p.position.x+p.position.z;
            const float bounce=p.dropped&&p.age<.45f?std::abs(std::sin(p.age/.45f*2*Pi))*(1-p.age/.45f)*1.1f:0;
            const bool collecting=p.sourceSubtype&&p.timing.phase==CoinTiming::Phase::Collect;
            const float alpha=collecting?std::max(0.f,1-p.timing.frame/CoinTiming::CollectFrames):1;
            if(alpha<=0)continue;
            for(int i=0;i<(p.sourceSubtype?1:std::min(p.value,3));++i){
                auto center=add(p.position,{float(i-1)*.18f,0,float(i%2)*.12f});
                center.y=floorY(s,p.position)+.4f+bounce+.05f*std::sin(phase+float(i))+(collecting?p.timing.frame*.06f:0);
                // Keep the numeral upright, the existing rotating normal, and ~0.5 diameter.
                auto matrix=MatrixMultiply(MatrixScale(.88f,1,.88f),MatrixRotateX(Pi/2));
                matrix=MatrixMultiply(matrix,at(center,{1,1,1},Pi/2-phase));
                emit(Instance{p.sourceSubtype==2?Nickel:p.sourceSubtype==3?Dime:Penny,matrix,ColorAlpha(WHITE,alpha)});
            }
        }
        const auto stick=[&](Vector3 point,float scale){if(scale>0)emit(Instance{Dynamite,at(point,{scale,scale,scale}),ColorAlpha(WHITE,scale)});};
        for(const auto &p:s.bombPickups)if(p.room==s.room&&p.timing.phase!=BombTiming::Phase::Gone){
            auto point=p.position;point.y=floorY(s,p.position)+.42f;float scale=1;
            if(p.timing.phase==BombTiming::Phase::Appear)point.y+=.6f*(1-std::clamp(p.timing.frame/BombTiming::DropFrame,0.f,1.f));
            else if(p.timing.phase==BombTiming::Phase::Collect){scale=std::max(0.f,1-p.timing.frame/p.timing.collectFrames);point.y+=(1-scale)*.6f;}
            for(int n=0;n<(p.sourceSubtype==2?2:1);++n)stick(add(point,{0,0,n*.35f*scale}),scale);
        }
        for(const auto &p:s.chestSupplies)if(p.bomb&&p.room==s.room&&p.timing.phase!=CoinTiming::Phase::Gone){
            auto point=p.position;point.y=floorY(s,p.position)+.5f;const bool collecting=p.timing.phase==CoinTiming::Phase::Collect;
            const float scale=collecting?std::max(0.f,1-p.timing.frame/CoinTiming::CollectFrames):1;
            if(collecting)point.y+=(1-scale)*.6f;
            stick(point,scale);
        }
        for(const auto &p:s.hazards)if(p.kind==HazardKind::PlayerDynamite&&p.alive){
            const float scale=p.secondary?.7f:1;
            emit(Instance{Dynamite,at(p.position,{scale,scale,scale},(p.settled?25:p.age*210)*DEG2RAD)});
        }
    }
 private:
    std::array<StaticPropModel,Count> models_;
    static constexpr std::array<const char *,Count> Names{{"heart-faceted","heart-faceted-half","coin-1","coin-5","coin-10","dynamite-stick"}};
};
} // namespace dw
