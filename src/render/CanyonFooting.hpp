#pragma once
#include "world/CanyonCrossing.hpp"
#include "world/CanyonFord.hpp"
#include "raymath.h"

namespace dw {
// The collision ramp runs continuously under individual horizontal treads.
// Support the posed boots on the plane through the tread centres so that the
// body doesn't snap up one riser every few frames. Only the draw origin moves.
struct CanyonFooting {
    static constexpr int WestSteps=17, LookoutSteps=16;
    static constexpr float WestDepth=.33f,LookoutGap=.005f;
    static constexpr float LandingCentre=7.88f,LandingDepth=.68f;
    static constexpr float MaxLift=.65f;
    Vector3 downhill{};
    float foot=0,run=1,height=0,centre=0;
    const CanyonFord *ford=nullptr;
    float lateralCentre=0,halfWidth=0;
    int treads=0;
    explicit operator bool() const { return height>0; }

    // main.js landmark(12) at ffc1a9f. The fitted river span changes the
    // plank spacing along the channel crossing, never its vertical profile.
    static constexpr float BoardCentre=.058f,BoardThickness=.13f;
    static constexpr float BoardTop=BoardCentre+BoardThickness*.5f;
    static float boardWeight(const CanyonFord &f,Vector3 p,float pad=0,float reach=.4f) {
        const auto d=sub(p,f.centre);
        const float gap=std::max(std::abs(dot(d,f.across))-f.halfSpan,
                                 std::abs(dot(d,f.tangent()))-2.35f);
        // Ease the step from sand over one foot length. The small gaps
        // between planks must not make the sole dip on every stride.
        return std::clamp((reach-gap)/(reach-pad),0.f,1.f);
    }
    // The slide stretches a leg farther from the root than a walking stride.
    static constexpr float SlideReach=1.3f;
    static CanyonFooting at(const CanyonCrossing *c,Vector3 position,const CanyonFord *bridge=nullptr,
                            bool slide=false) {
        if(!c)return {};
        using C=CanyonCrossing;
        const auto near=[](float x,float z,float w,float lip,float end,float reach){
            return std::abs(x)<w && z>lip-reach && z<end+reach;
        };
        const float reach=slide?SlideReach:.8f;
        // A trailing leg can still be on the bottom board after the root
        // has passed around the corner. Only extend onto the lower flat.
        const auto touches=[&](float x,float z,float w,float lip,float end){
            return near(x,z,w,lip,end,reach) ||
                (slide && z>=end && z<end+reach && std::abs(x)<w+reach && std::abs(position.y-.85f)<.01f);
        };
        if(touches(position.x+C::Offset,-position.z,1.6f,C::Ledge,C::Foot)) {
            const float h=c->height(C::West);
            return {{0,0,-1},C::Foot,C::Run,h,h/(2*WestSteps)-.005f,nullptr,-C::Offset,1.61f,WestSteps};
        }
        if(near(position.x-C::Offset,position.z,1.6f,C::Ledge,C::Foot,.8f))
            return {{0,0,1},C::Foot,C::Run,c->height(C::East),0};
        for(const auto &rise:c->rises) {
            const auto v=rise.local(position);
            // A lookout has a separate board across the top. Measure the
            // reach of an approaching boot from its far edge.
            if(!touches(v.x,v.z,C::Rise::HalfWidth,LandingCentre-LandingDepth*.5f,C::Rise::Foot))continue;
            const Vector3 dir=rise.turn()?Vector3{1,0,0}:Vector3{0,0,1};
            return {dir,C::Rise::Foot+dot(rise.origin,dir),C::Rise::Run,
                    rise.profile.height,rise.profile.height/(2*LookoutSteps),nullptr,
                    rise.turn()?rise.origin.z:rise.origin.x,C::Rise::HalfWidth,LookoutSteps};
        }
        if(bridge && std::abs(position.y-.85f)<.01f) {
            const auto v=sub(position,bridge->centre);
            if(std::abs(dot(v,bridge->across))<bridge->halfSpan+1.4f &&
               std::abs(dot(v,bridge->tangent()))<3.75f)
                return {{},0,1,BoardTop,0,bridge};
        }
        return {};
    }
    float lateral(Vector3 p) const {
        return (downhill.x!=0?p.z:p.x)-lateralCentre;
    }
    // Surface of the fitted boards in crossingArt::approach. Only the
    // rendering rig uses this height. Movement follows the continuous ramp.
    float treadSurface(Vector3 p) const {
        constexpr float edge=.02f;
        if(!treads || std::abs(lateral(p))>halfWidth+edge)return 0;
        const float x=foot-dot(p,downhill);
        const bool west=treads==WestSteps;
        const float pitch=run/treads,step=height/treads;
        const float inset=west?.005f:0;
        if(std::abs(x)<edge)return step-inset;
        if(!west) {
            const float z=CanyonCrossing::Rise::Foot-x;
            if(z>=LandingCentre-LandingDepth*.5f-edge && z<=LandingCentre+LandingDepth*.5f)
                return height+.03f;
        }
        // The narrow gaps belong to the neighbouring board. Local +Z
        // points in opposite directions on the west and lookout stairs.
        const float seam=west?(WestDepth-pitch)*.5f:LookoutGap*.5f;
        const float level=std::clamp(std::floor((x+seam)/pitch)+1.f,0.f,float(treads));
        return std::max(0.f,level*step-inset);
    }
    bool reachesTread(const Model &model,const Matrix &transform) const {
        // Test the uncorrected pose so a slide past the foot cannot
        // manufacture its own contact by turning or leaning into a rail.
        for(int i=0;i<model.meshCount;++i) {
            const auto &m=model.meshes[i];
            const auto *v=m.animVertices?m.animVertices:m.vertices;
            for(int j=0;j<m.vertexCount;++j,v+=3) {
                const auto p=Vector3Transform({v[0],v[1],v[2]},transform);
                if(p.y<.54f && dot(p,downhill)<=foot && std::abs(lateral(p))<=halfWidth)return true;
            }
        }
        return false;
    }
    std::optional<Matrix> slideTilt(Vector3 position,float phase,Vector3 direction,float yaw) const {
        // Only the two tread profiles have a raised centre. Share the pitch
        // between the level torso and the stair to keep the extended boot
        // above the next riser without hoisting the entire actor.
        if(centre<=0)return {};
        const auto smooth=[](float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);};
        const float u=foot-dot(position,downhill);
        // The leading boot reaches the landing a full stride before the
        // origin. Finish easing the pitch by the time the hips get there,
        // then carry it down the whole flight, including the last board.
        const float side=lateral(position);
        const float overlap=halfWidth-std::abs(side);
        const float contact=smooth(1.f+std::min({u,run-u,overlap})/SlideReach);
        const float slide=smooth(phase*4)*smooth((1-phase)*3);
        const float angle=.55f*std::atan2(height,run)*contact*slide;
        if(angle<=0)return {};
        auto pose=MatrixRotate({downhill.z,0,-downhill.x},angle);
        const float travel=dot(downhill,direction);
        // The diagonal inputs are the only ones with a component along
        // and across the flight. The slide clip leads with the left leg.
        // Line up that leg during extension and relax as the torso rises.
        if(std::abs(travel)>.4f && std::abs(travel)<.95f) {
            const float turn=std::atan2(downhill.x*travel,downhill.z*travel);
            const float reach=smooth((1.45f-overlap)/.96f)*smooth(1+std::min(u,run-u)/SlideReach);
            const float weight=reach*smooth((1-phase)*4);
            const float align=turn-.68f*smooth((.7f-phase)*6);
            pose=MatrixMultiply(MatrixRotateY(weight*std::remainder(align-yaw,2*Pi)),pose);
            // The posed leg needs more space than the opposite shoulder.
            // Release the extra clearance before losing the last tread.
            const bool left=side*(downhill.x!=0?-downhill.x:downhill.z)*travel<0;
            const float tuck=left?.55f*smooth(1+u/.85f):.30f;
            (downhill.x!=0?pose.m14:pose.m12)=-std::copysign(tuck*weight,side);
        }
        return pose;
    }
    float lift(const Model &model,Vector3 position,float yaw,float scale) const {
        if(!*this)return 0;
        const auto transform=MatrixMultiply(model.transform,MatrixMultiply(MatrixMultiply(
            MatrixScale(scale,scale,scale),MatrixRotateY(yaw)),MatrixTranslate(position.x,position.y,position.z)));
        return lift(model,position,transform,false);
    }
    float lift(const Model &model,Vector3 position,const Matrix &transform,bool dodge) const {
        if(!*this)return 0;
        // Use the entire sole. Selecting a single lowest point makes the
        // origin jump when the boot rolls from heel to toe.
        // Ease the centre of the stance over the last stride on the bank.
        // A toe reaching the wood before the body takes precedence below.
        const float stance=ford?boardWeight(*ford,position,.15f,1.f):0;
        // The standing dodge lifts the whole rig clear of the boards.
        // Carry the animation relative to the deck even without contact.
        const bool outside=dodge && halfWidth>0 && std::abs(lateral(position))>halfWidth;
        float amount=dodge?height*stance:0;
        if(dodge && centre>0) {
            // While the legs tuck up, keep the same reference height as
            // the tread centres under the hips. Both planes meet the flat
            // ground beyond the first and last board.
            const float ramp=height*(foot-dot(position,downhill))/run;
            amount=std::clamp(ramp+centre,0.f,height)-std::clamp(ramp,0.f,height);
        }
        for(int i=0;i<model.meshCount;++i) {
            const auto &m=model.meshes[i];
            const auto *v=m.animVertices?m.animVertices:m.vertices;
            for(int j=0;j<m.vertexCount;++j,v+=3) {
                const auto p=Vector3Transform({v[0],v[1],v[2]},transform);
                if(ford) {
                    // Cover the end of the last fitted tread, including
                    // the offset from its nominal centreline endpoint.
                    if(p.y<height)amount=std::max(amount,(height-p.y)*std::max(stance,boardWeight(*ford,p,.03f)));
                    continue;
                }
                if(outside && std::abs(lateral(p))>halfWidth+.005f)continue;
                const float y=std::clamp(height*(foot-dot(p,downhill))/run+centre,0.f,height);
                amount=std::max(amount,y-p.y);
            }
        }
        return std::min(amount,MaxLift);
    }
};
} // namespace dw
