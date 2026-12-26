#pragma once
#include "render/CanyonRoomEdge.hpp"

namespace dw {
// A fragment of a Sun Temple on the existing, inaccessible rim. Local +Z
// faces the clearing. No extra walkable triangles or passage sockets.
struct CanyonRuins {
    int room;
    Vector3 foot;
    float yaw, scale;
    Vector3 sill{};

    Vector3 local(float x,float z) const {
        return add(foot,rotateY({x*scale,0,z*scale},yaw));
    }

    // The full gate needs a continuous stone seat. Each surviving section
    // of wall can sit a little lower or higher, or be missing entirely.
    std::array<std::optional<float>,4> wall{};

    std::optional<float> support(const CanyonRoomEdge &rim,std::span<const Box> occupied,
                                 float x,float width,float depth) const {
        const auto &v=rim.view;
        const auto centre=add(sill,rotateY({x*scale,0,0},yaw));
        float low=5, high=0;
        const int steps=int(std::ceil(width/.4f));
        for(int j:{2,-2,0,-1,1}) {
            for(int i=-steps;i<=steps;++i) {
                const auto p=add(centre,rotateY({width*i/steps*scale,0,j*.5f*depth*scale},yaw));
                const float h=v.height(p.x,p.z);
                low=std::min(low,h);
                high=std::max(high,h);
                if(low<1.85f || high>4.75f || high-low>.72f*scale ||
                   v.insideSurvey(p) || v.nearWater(p))return {};
                for(const auto &s:rim.vistas)if(s.covers(p))return {};
            }
        }
        for(const auto &b:occupied) {
            if(b.max.y<low+.13f || b.min.y>high+4.4f*scale)continue;
            const auto mid=mul(add(b.min,b.max),.5f);
            const auto offset=rotateY(sub(mid,centre),-yaw);
            const float pad=planarDistance(mid,b.max);
            if(std::abs(offset.x)<width*scale+pad && std::abs(offset.z)<depth*scale+pad)return {};
        }
        return high;
    }

    bool fits(const CanyonRoomEdge &rim,std::span<const Box> occupied) {
        const auto &v=rim.view;
        if(v.insideSurvey(foot) || !v.insideSurvey(local(0,.68f)))return false;
        const auto approach=add(local(0,2.4f),{0,.85f,0});
        if(rim.arena.roomAt(approach)!=room || rim.arena.blocked(approach,.48f))return false;
        for(float x:{0.f,1.1f,-1.1f,2.15f,-2.15f})
            if(!rim.clear(room,local(x,0),.74f*scale,{}))return false;

        for(float depth:{2.1f,2.7f,3.3f,3.9f,4.5f,5.1f,5.7f}) {
            sill=local(0,-depth/scale);
            const auto seat=support(rim,occupied,0,2.25f,.8f);
            if(!seat)continue;
            sill.y=*seat;
            for(int i=0;i<4;++i) {
                const float x=(i<2 ? -1.f : 1.f)*(2.7f+.96f*(i%2));
                if(!rim.clear(room,local(x,0),.75f*scale,{}))continue;
                const auto h=support(rim,occupied,x,.51f,.64f);
                if(h && std::abs(*h-sill.y)<.64f*scale)wall[i]=(*h-sill.y)/scale;
            }
            return true;
        }
        return false;
    }

    using Faces=std::span<const CanyonCrossing::Triangle>;
    CanyonCrossing::Section mesh(const CanyonRoomEdge &rim,Faces stone,Faces rock) const {
        CanyonCrossing::Section out;
        Random rng(rim.arena.visualSeed ^ 0x53554eULL ^ uint64_t(room));
        const float side=rng.bounded(2) ? -1.f : 1.f;
        auto at=[&](Vector3 p) {
            return add(sill,rotateY(mul({side*p.x,p.y,p.z},scale),yaw));
        };
        auto face=[&](Vector3 a,Vector3 b,Vector3 c,Color tint,float gain=1.f) {
            if(side<0)std::swap(b,c);
            a=at(a);
            b=at(b);
            c=at(c);
            // Rock A contains repeated corners. A fine chip can also lose
            // a sliver to rounding when translated far from the origin.
            if(Vector3LengthSqr(Vector3CrossProduct(sub(b,a),sub(c,a)))>1.e-14f)
                out.add(a,b,c,tint,gain);
        };
        constexpr Color sand{210,148,88,255},cream{238,188,119,255},ochre{163,79,43,255};
        constexpr Color dark{89,54,46,255},jade{60,121,113,255},gold{246,174,60,255};
        // Reuse the temple's six-band sandstone mesh. Recess just the top
        // and bottom bands of each block to catch light along the joints.
        auto block=[&](float x,float y,float z,float w,float h,float d,Color tint,float turn=0.f,float tilt=0.f) {
            const float wear=rng.real(.055f,.12f)*std::min({w,h,d});
            const float gain=rng.real(.88f,1.06f);
            auto vertex=[&](Vector3 q) {
                const float bevel=std::abs(q.y)>.49f ? 2*wear : 0;
                const float u=q.x*(w-bevel),v=q.y*h;
                return add({x,y+h*.5f,z},rotateY({u*std::cos(tilt)-v*std::sin(tilt),
                                                  v*std::cos(tilt)+u*std::sin(tilt),q.z*(d-bevel)},turn));
            };
            for(const auto &[a,b,c]:stone)face(vertex(a),vertex(b),vertex(c),tint,gain);
        };
        // The lintel survives, with just part of the stepped cornice above.
        for(float sign:{-1.f,1.f}) {
            const float x=1.48f*sign;
            block(x,-.8f,0,1.42f,1.2f,1.53f,ochre);
            block(x,.4f,0,1.34f,.23f,1.44f,cream);
            for(int j=0;j<4;++j)
                block(x,.63f+.49f*j,0,1.14f-j*.035f,.49f,1.18f-j*.035f,j==2 ? ochre : sand,rng.real(-.045f,.045f));
            block(x,2.59f,0,1.24f,.18f,1.24f,jade);
            block(x,2.77f,0,1.51f,.28f,1.34f,cream);
        }
        block(0,3.05f,0,4.66f,.61f,1.22f,ochre);
        block(-.85f,3.66f,0,2.86f,.22f,1.34f,cream);
        block(-1.62f,3.88f,0,1.13f,.46f,1.14f,sand,-.07f);
        block(-.42f,3.88f,0,1.26f,.39f,1.12f,sand);
        block(-1.28f,4.31f,-.08f,1.04f,.28f,.86f,ochre,.07f,-.06f);
        block(0,-.8f,0,1.53f,.98f,1.33f,cream);
        // The snapped end of the cornice lies across the raised threshold.
        block(.33f,.175f,.03f,.91f,.64f,1.02f,ochre,.07f);
        block(-.45f,.17f,.23f,.58f,.33f,.72f,sand,-.19f);
        block(.035f,.785f,.13f,1.57f,.37f,.87f,cream,-.075f,.38f);
        block(.42f,1.20f,.17f,.57f,.29f,.56f,sand,.18f,.28f);
        for(int i=0;i<4;++i) {
            if(!wall[i])continue;
            const float x=side*(i<2 ? -1.f : 1.f)*(2.7f+.96f*(i%2));
            const float h=*wall[i];
            block(x,h-.8f,0,.94f,1.16f,1.06f,ochre);
            if(i%2==0) {
                block(x,h+.36f,0,.94f,.49f,1.05f,cream);
                if(x<0) {
                    block(x,h+.85f,0,.91f,.42f,1.f,sand,-.045f);
                    block(x,h+1.27f,0,.79f,.38f,.94f,ochre,.08f);
                }
            }
        }

        // Raised sun seal with worn ochre rays and a turquoise surround.
        block(0,2.88f,.59f,1.31f,1.29f,.31f,dark);
        constexpr int rays=12;
        auto ring=[](float radius,float i,float z) {
            const float angle=i*(2*Pi/rays);
            return Vector3{radius*std::cos(angle),3.53f+radius*std::sin(angle),z};
        };
        for(int i=0;i<rays;++i) {
            const auto a=ring(.38f,i,.74f),b=ring(.38f,i+1,.74f);
            const auto c=ring(.27f,i,.84f),d=ring(.27f,i+1,.84f);
            face(a,ring(i==4 ? .45f : .59f,i+.5f,.79f),b,cream);
            face(a,b,c,jade);
            face(b,d,c,jade);
            face(c,d,{0,3.53f,.91f},gold);
        }
        for(float x:{-1.74f,-1.12f,1.12f,1.74f}) {
            const Vector3 left{x-.25f,3.36f,.613f},right{x+.25f,3.36f,.613f};
            face(left,{x,3.16f,.614f},right,cream);
            face(left,right,{x,3.56f,.614f},jade);
        }
        // Scatter chips and fallen blocks only on supporting rock.
        for(int i=0;i<30;++i) {
            const float x=(i%2 ? 1.f : -1.f)*rng.real(1.95f,3.87f),z=rng.real(.54f,1.22f);
            const auto p=at({x,0,z});
            const auto &v=rim.view;
            const float y=(v.height(p.x,p.z)-sill.y)/scale;
            if(std::abs(y)>.8f || v.nearWater(p) || v.insideSurvey(p) ||
               !rim.clear(room,local(side*x,0),.43f*scale,{}))continue;
            if(i<2) {
                // Check the corners of each tumbled block before burying
                // its low edge. Skip the piece near an abrupt shelf drop.
                bool stable=true;
                for(float dx:{-.52f,.52f})for(float dz:{-.46f,.46f}) {
                    const auto q=at({x+dx,0,z+dz});
                    if(v.insideSurvey(q) || std::abs(v.height(q.x,q.z)-p.y-y*scale)>.26f*scale)stable=false;
                }
                if(stable && std::abs(x)>2.57f)
                    block(x,y-.25f,z,.92f,.72f,.67f,cream,.28f,i ? .36f : -.39f);
            }
            const float size=rng.real(.13f,.52f),turn=rng.real(-Pi,Pi);
            auto chip=[&](Vector3 q) {
                return add({x,y,z},rotateY(mul({q.x,q.y*.77f+.12f,q.z},size),turn));
            };
            for(const auto &[a,b,c]:rock)face(chip(a),chip(b),chip(c),i%3 ? ochre : sand);
        }
        return out;
    }
};
} // namespace dw
