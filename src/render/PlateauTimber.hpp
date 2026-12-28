#pragma once
#include "world/plateau/Surface.hpp"
#include "render/CanyonCrossingMesh.hpp"

namespace dw::highRoutes {
using crossingArt::Section;
namespace {
constexpr Color oak{102,52,37,255}, pine{188,112,55,255}, iron{56,34,42,255};
struct Carpenter {
    const crossingArt::Parts& parts;
    const CanyonAppearance& m;
    Section deck;
    CliffRandom rng{72153};
    template<class Fit>void piece(const Section& part,Fit fit,Color tint){
        for(const auto& f:part.triangles)deck.add(fit(f[0]),fit(f[1]),fit(f[2]),tint);
    }
    void beam(Vector3 a,Vector3 b,float w,float d,Color tint){
        auto v=sub(b,a),center=mul(add(a,b),.5f);
        auto u=unit(Vector3CrossProduct(v,std::abs(unit(v).y)>.92f ? Vector3{0,0,1}:Vector3{0,1,0}));
        auto n=unit(Vector3CrossProduct(u,v));
        piece(parts.upright,[&](Vector3 q){
            return add(center,add(mul(v,q.y),add(mul(u,w*q.x),mul(n,d*q.z))));
        },tint);
    }
    Color wood(){
        constexpr Color shades[]={{180,105,53,255},{188,112,55,255},{161,86,42,255},{195,122,67,255},{186,109,53,255}};
        return shades[int(rng()*5)];
    }
    void post(Vector3 v,bool end){
        float w=end?.25f:.185f;
        beam(add(v,{0,-.52f,0}),add(v,{0,end?1.13f:1.04f,0}),w,w,oak);
        beam(add(v,{0,.83f,0}),add(v,{0,.96f,0}),w+.035f,w+.035f,iron);
    }
    // A public approach or low room always wins over a potential pier.
    bool footing(Vector3 p)const{
        for(auto d:{Vector3{0,0,0},Vector3{.7f,0,0},Vector3{-.7f,0,0},Vector3{0,0,.7f},Vector3{0,0,-.7f}}){
            const auto v=add(p,d);
            if(m.nearWater(v)||m.insideSurvey(v)||m.height(v.x,v.z)<.35f)return false;
        }
        return true;
    }
    void span(const Route&r){
        int n=std::lround((r.length+.6f)/.42f);
        float pitch=(r.length+.6f)/n;
        for(int i=0;i<n;++i){
            const float x=-.30f+pitch*(i+.5f),w=3.32f+.21f*rng();
            piece(parts.tread,[&](Vector3 p){
                return add(r.point(x,w*p.x,.19f*p.y-.095f),mul(r.forward,-p.z*pitch*.98f));
            },wood());
            for(int s:{-1,1}){
                const auto bolt=r.point(x,s*1.28f,.012f);
                piece(parts.bolt,[&](Vector3 p){return add(bolt,{p.x*.094f,p.y*.03f,p.z*.094f});},iron);
            }
        }
        const int bays=int(std::round(r.length/2.63f));
        const float spacing=r.length/bays;
        float last=0;
        for(int i=0;i<=bays;++i){
            const float x=i*spacing;
            bool pair=x-last>=6.5f && x+4.5f<r.length &&
                      footing(r.point(x,1.52f))&&footing(r.point(x,-1.52f));
            if(pair){
                last=x;
                beam(r.point(x,-1.96f,-.5f),r.point(x,1.96f,-.5f),.34f,.3f,pine);
            }
            for(float z:{-1.56f,1.56f}){
                auto at=[&](float dx,float y){return r.point(x+dx,z,y);};
                post(at(0,0),i==0||i==bays);
                if(pair){
                    auto foot=at(0,0);
                    foot.y=m.height(foot.x,foot.z)-.48f;
                    beam(foot,at(0,-.4f),.36f,.38f,oak);
                    for(int sign:{-1,1})beam(foot,at(sign*spacing,-.33f),.23f,.25f,oak);
                }
                if(i==bays)continue;
                beam(at(0,.87f),at(spacing,.87f),.185f,.13f,pine);
                beam(at(0,.35f),at(spacing,.35f),.125f,.115f,oak);
                beam(at(0,-.32f),at(spacing,-.32f),.26f,.32f,oak);
                beam(at(0,-.69f),at(spacing,-.69f),.15f,.14f,oak);
                beam(at(0,i%2?-.69f:-.24f),at(spacing,i%2?-.24f:-.69f),.14f,.155f,pine);
                if(r.length>30){
                    beam(at(0,.12f),at(spacing*.5f,.86f),.11f,.12f,pine);
                    beam(at(spacing*.5f,.86f),at(spacing,.12f),.11f,.12f,pine);
                }
            }
        }
    }
    void landing(const Link& route,size_t index){
        const auto v=route.seats[index];
        auto& l=route.parts[index];auto& r=route.parts[index+1];
        const auto normal=unit(add(l.forward,r.forward));
        Vector3 side{-normal.z,0,normal.x};
        auto at=[&](float x,float z,float y){return add(add(v,{0,y,0}),add(mul(normal,x),mul(side,z)));};
        // Clip the plank ends to an octagonal platform.
        for(int i=-7;i<=7;++i){
            float x=i*.4f;
            piece(parts.tread,[&](Vector3 p){
                float along=x-.394f*p.z;
                return at(along,2*p.x*std::min(3.f,4.27f-std::abs(along)),p.y*.225f-.145f);
            },wood());
        }
        for(int i=0;i<8;i++){
            float a=(i-.5f)*Pi*.25f,b=(i+.5f)*Pi*.25f;
            auto edge=[&](float theta,float y){return at(3.24f*std::cos(theta),3.24f*std::sin(theta),y);};
            auto p=edge(a,0),q=edge(b,0);
            beam(edge(a,-.31f),edge(b,-.31f),.25f,.31f,oak);
            const auto foot=at(1.75f*cosf(a),1.75f*sinf(a),0);
            auto low=foot;low.y=m.height(low.x,low.z)-.5f;
            beam(low,add(foot,{0,-.15f,0}),.34f,.34f,oak);
            beam(low,edge(a,-.32f),.25f,.29f,oak);
            if(l.distance(p)<1.86f||l.distance(q)<1.86f||r.distance(p)<1.86f||r.distance(q)<1.86f)continue;
            post(p,false);post(q,false);
            for(float y:{.37f,.87f})beam(edge(a,y),edge(b,y),.16f,.14f,pine);
        }
    }
};
}
inline Section timbers(const crossingArt::Parts& parts,const CanyonAppearance&m,const Link& l){
    Carpenter builder{parts,m,{}};
    for(size_t i=0;i<l.seats.size();++i)builder.landing(l,i);
    for(const auto& r:l.parts)builder.span(r);
    return std::move(builder.deck);
}
}
