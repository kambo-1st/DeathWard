#pragma once
#include "world/CanyonCrossing.hpp"
#include "world/CanyonFord.hpp"
#include "raymath.h"
#include <cstring>

namespace dw {
// main.js buildTrestle(), ffc1a9f. The renderer and the soles use the same
// plank centres, slopes and fittings. The continuous collision floor stays
// separate so a fast actor can cross a gap between timbers.
namespace canyonBoards {
constexpr int Count=30;
constexpr float HalfThickness=.095f,BoltZ=1.28f,BoltHeight=.013f,BoltRadius=.047f;
constexpr float ChuteThickness=.17f,ChuteInset=.09f;
constexpr float MarkHeight=.05f,MarkX=.34f,MarkAngle=.6f;
constexpr Vector3 MarkSize{.86f,.04f,.16f};
struct Board {float x,y,angle;};
inline Board plank(const CanyonCrossing &crossing,int i) {
    const float x=float(-6.3+(i+.5)*.42);
    return {x,crossing.deck(x),std::atan2(crossing.deck(x+.19f)-crossing.deck(x-.19f),.38f)};
}
inline float markZ(int j) {
    return CanyonCrossing::Ledge+CanyonCrossing::Run*(.22f+.24f*j);
}
// Compute each slope only once for the posed mesh. Ease off small fittings
// over the sole instead of lifting and dropping the boot at a single pixel.
struct DeckSurface {
    struct Face {float x,y,s,c;};
    std::array<Face,Count> boards;
    explicit DeckSurface(const CanyonCrossing &crossing) {
        for(int i=0;i<Count;++i) {
            const auto [x,y,a]=plank(crossing,i);
            boards[i]={x,y,std::sin(a),std::cos(a)};
        }
    }
    float topAt(Vector3 p) const {
        if(p.x< -6.34f)return boards.front().y;
        if(p.x>6.34f)return boards.back().y;
        const int nearest=std::clamp(int((p.x+6.3f)/.42f),0,Count-1);
        float top=0;
        for(int i=std::max(nearest-1,0);i<=std::min(nearest+1,Count-1);++i) {
            const auto [x,y,s,c]=boards[i];
            const float dx=p.x-x;
            const float along=(dx+s*HalfThickness)/c;
            if(i==nearest || std::abs(along)<=.225f)
                top=std::max(top,y+along*s+(c-1)*HalfThickness);
            const float gap=std::max(std::abs(dx),std::abs(std::abs(p.z)-BoltZ))-BoltRadius;
            if(gap<.1f)top=std::max(top,y+BoltHeight+.015f-.5f*std::max(gap,0.f));
        }
        return top;
    }
};
inline float chuteTop(Vector3 p,float height) {
    using C=CanyonCrossing;
    const float length=std::hypot(height,C::Run),s=height/length,c=C::Run/length;
    const float slope=height*(C::Foot-p.z)/C::Run;
    float top=std::clamp(slope,0.f,height);
    if(p.z<C::Ledge-.1f || p.z>C::Foot+.12f)return top;
    top=std::max(top,slope-ChuteInset+ChuteThickness*.5f/c);
    const float lateral=std::abs(p.x-C::Offset);
    if(lateral>.95f)return top;
    for(int j=0;j<3;++j) {
        // Undo the chute pitch, then the yaw of either arm of the V.
        const float dz=p.z-markZ(j);
        if(std::abs(dz)>.55f)continue;
        const float z=(dz-s*MarkSize.y*.5f)/c;
        const float ca=std::cos(MarkAngle),sa=std::sin(MarkAngle);
        for(float x:{lateral-MarkX,-lateral-MarkX}) {
            const float gap=std::max(std::abs(x*ca-z*sa)-MarkSize.x*.5f,
                                     std::abs(x*sa+z*ca)-MarkSize.z*.5f);
            top=std::max(top,slope+MarkHeight+MarkSize.y*.5f/c-.6f*std::max(gap,0.f));
        }
    }
    return top;
}
} // namespace canyonBoards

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
    const CanyonCrossing *span=nullptr;
    bool chute=false;
    bool fitsLegs() const { return treads || chute; }
    explicit operator bool() const { return height>0; }

    // main.js landmark(12) at ffc1a9f. The fitted river span changes the
    // plank spacing along the channel crossing, never its vertical profile.
    static constexpr float BoardCentre=.058f,BoardThickness=.13f;
    static constexpr float BoardTop=BoardCentre+BoardThickness*.5f;
    static float boardWeight(const CanyonFord &f,Vector3 p,float pad=0,float reach=.4f) {
        const auto d=sub(p,f.centre);
        const float x=dot(d,f.tangent()),z=dot(d,f.across);
        float gap=std::max(std::abs(z)-f.halfSpan,std::abs(x)-2.35f);
        if(f.landing() && z>0) {
            gap=std::max(z-f.halfSpan-2.7f,std::abs(x)-2.35f);
            if(f.pier(x<0?-1:1))
                gap=std::min(gap,std::max(std::abs(z-f.halfSpan-1.35f)-1.35f,std::abs(x)-f.PierEnd));
        }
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
        if(near(position.x-C::Offset,position.z,1.6f,C::Ledge,C::Foot,reach)) {
            CanyonFooting ramp{{0,0,1},C::Foot,C::Run,c->height(C::East)};
            ramp.lateralCentre=C::Offset;
            ramp.halfWidth=1.57f;
            ramp.chute=true;
            return ramp;
        }
        // Match floor()'s upper layer gate. Never snap an actor walking
        // underneath to boards directly over its head.
        if(position.y>2.85f && std::abs(position.x)<6.3f+reach && std::abs(position.z)<1.64f) {
            CanyonFooting deck;
            deck.height=std::max(c->height(C::West),c->height(C::East));
            deck.span=c;
            return deck;
        }
        for(const auto &rise:c->rises) for(int stair=0;stair<rise.stairCount();++stair) {
            const auto v=rise.stairLocal(stair,position);
            // A lookout has a separate board across the top. Measure the
            // reach of an approaching boot from its far edge.
            if(!touches(v.x,v.z,C::Rise::HalfWidth,LandingCentre+(rise.lip()-C::Rise::Lip)-LandingDepth*.5f,rise.foot()))continue;
            const Vector3 dir=rise.downhill(stair);
            const auto anchor=rise.stairWorld(stair,0,0,0);
            return {dir,rise.foot()+dot(rise.origin,dir),C::Rise::Run,
                    rise.profile.height,rise.profile.height/(2*LookoutSteps),nullptr,
                    dir.x?anchor.z:anchor.x,C::Rise::HalfWidth,LookoutSteps};
        }
        if(bridge && std::abs(position.y-.85f)<.01f) {
            const auto v=sub(position,bridge->centre);
            if((std::abs(dot(v,bridge->across))<bridge->halfSpan+1.4f &&
                std::abs(dot(v,bridge->tangent()))<3.75f) || bridge->onLanding(position,1.4f))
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
        if(chute)return canyonBoards::chuteTop(p,height);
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
        if(!fitsLegs())return {};
        const auto smooth=[](float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);};
        const float u=foot-dot(position,downhill);
        // The leading boot reaches the landing a full stride before the
        // origin. Finish easing the pitch by the time the hips get there,
        // then carry it down the whole flight, including the last board.
        const float side=lateral(position);
        const float overlap=halfWidth-std::abs(side);
        const float contact=smooth(1.f+std::min({u,run-u,overlap})/SlideReach);
        const float slide=smooth(phase*4)*smooth((1-phase)*3);
        const float angle=(chute?.85f:.55f)*std::atan2(height,run)*contact*slide;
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
        std::optional<canyonBoards::DeckSurface> deck;
        if(span)deck.emplace(*span);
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
                if(deck) {
                    if(p.y<position.y+.54f && std::abs(p.z)<1.77f)
                        amount=std::max(amount,deck->topAt(p)-p.y);
                    continue;
                }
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

namespace canyonRig {
// Keep the authored hip, knee bend direction and boot orientation. Solve
// the triangle from hip to ankle using the lengths in this animation frame.
struct Leg {
    int thigh,shin,ankle,ball,toes;
    static Leg find(const Model &model,const char *name) {
        int toe=-1;
        for(int i=0;i<model.boneCount;++i)
            if(std::strcmp(model.bones[i].name,name)==0) {toe=i;break;}
        auto parent=[&](int i){return i>=0?model.bones[i].parent:-1;};
        const int ball=parent(toe),ankle=parent(ball),shin=parent(ankle);
        return {parent(shin),shin,ankle,ball,toe};
    }
    bool supports(int bone) const {
        return bone==shin || bone==ankle || bone==ball || bone==toes;
    }
    void raise(std::vector<Transform> &pose,Vector3 lift) const {
        const auto hip=pose[thigh].translation,knee=pose[shin].translation,foot=pose[ankle].translation;
        const auto upper=sub(knee,hip),lower=sub(foot,knee);
        const float a=length(upper),b=length(lower);
        const auto target=sub(add(foot,lift),hip);
        if(std::min(a,b)<.0001f || length(target)<.0001f)return;
        const auto original=unit(sub(foot,hip)),axis=unit(target);
        const auto bend=sub(upper,mul(original,dot(upper,original)));
        const auto pole=sub(bend,mul(axis,dot(bend,axis)));
        if(length(pole)<.0001f)return;
        const float span=std::clamp(length(target),std::abs(a-b)+.0001f,a+b-.0001f);
        const float along=(a*a-b*b+span*span)/(2*span);
        const float depth=std::sqrt(std::max(0.f,a*a-along*along));
        const auto newKnee=add(hip,add(mul(axis,along),mul(unit(pole),depth)));
        const auto end=add(hip,mul(axis,span));
        auto swing=[](Vector3 from,Vector3 to,Transform &joint) {
            const auto rotation=QuaternionFromVector3ToVector3(unit(from),unit(to));
            joint.rotation=QuaternionMultiply(rotation,joint.rotation);
        };
        swing(upper,sub(newKnee,hip),pose[thigh]);
        swing(lower,sub(end,newKnee),pose[shin]);
        pose[shin].translation=newKnee;
        for(int i:{ankle,ball,toes})pose[i].translation=add(pose[i].translation,sub(end,foot));
    }
};

// Both Western rigs have the same joint chain. Each renderer supplies its
// own CPU skinning function after mixing its original animation.
template<class Skin>
float plantFeet(Model &model,std::vector<Transform> &pose,const CanyonFooting &stairs,Matrix transform,Skin skin) {
    const Leg legs[]={Leg::find(model,"Toes_L"),Leg::find(model,"Toes_R")};
    if(legs[0].thigh<0 || legs[1].thigh<0)return 0;
    float lift[2]{};
    auto contact=[&](bool fit) {
        float remaining=0;
        for(int i=0;i<model.meshCount;++i) {
            const auto &m=model.meshes[i];
            for(int j=0;j<m.vertexCount;++j) {
                const auto *v=m.animVertices+j*3;
                const auto p=Vector3Transform({v[0],v[1],v[2]},transform);
                if(p.y>stairs.height+.04f)continue;
                const float need=stairs.treadSurface(p)-p.y;
                if(need<=0)continue;
                remaining=std::max(remaining,need);
                if(!fit)continue;
                const auto *weights=m.boneWeights+4*j;
                const int bone=m.boneIds[4*j+(std::max_element(weights,weights+4)-weights)];
                for(int side:{0,1})if(legs[side].supports(bone))lift[side]=std::max(lift[side],need);
            }
        }
        return remaining;
    };
    const float initial=contact(true);
    if(lift[0]==0 && lift[1]==0)return initial;
    auto linear=transform;
    linear.m12=linear.m13=linear.m14=0;
    const auto up=Vector3Transform({0,1,0},MatrixInvert(linear));
    for(int side:{0,1})if(lift[side]>0)legs[side].raise(pose,mul(up,lift[side]));
    skin(model,pose);
    // A sliding knee or hand can still touch a higher tread. Only the
    // remaining overlap after the leg moves needs a whole-body correction.
    return contact(false);
}
} // namespace canyonRig
} // namespace dw
