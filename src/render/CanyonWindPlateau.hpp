#pragma once
#include "render/WesternScene.hpp"
#include "world/CanyonEncounter.hpp"
#include "world/CanyonMesaDressing.hpp"

namespace dw::windPlateau {
// Rock bands follow the cliff rather than the camera. The two sand scales
// share the +X wind of CanyonDust. Only the finer layer moves.
inline constexpr const char *material=R"GLSL(
#define WIND_PLATEAU
uniform float plateauTime;
vec3 weatherPlateau(vec3 base, vec3 p, bool top) {
    vec2 q=p.xz;
    if(!top) {
        float seam=p.y+.14*groundNoise(q*.63)+.036*groundNoise(q*3.1);
        float layer=groundNoise(vec2(seam*5.2,dot(q,vec2(.31,.17))));
        float groove=smoothstep(.57,.82,layer);
        return base*mix(vec3(1.05,1.04,1.02),vec3(.69,.61,.58),groove);
    }
    float warp=groundNoise(q*.42);
    float streak=groundNoise(vec2(q.x*.28,q.y*2.7+.66*warp));
    float bed=groundNoise(q*vec2(.19,.56)+warp*.51);
    float bare=smoothstep(.34,.79,bed*.75+streak*.25);
    base*=mix(vec3(1.03,1.01,.98),vec3(.76,.64,.59),bare);
    if(groundEnabled!=0) {
        float fine=1.-smoothstep(.028,.095,max(length(dFdx(p.xz)),length(dFdy(p.xz))));
        base*=1.+(streak-.5)*.11+fine*(groundNoise(q*23.)-.5)*.105;
    }
    // A passing veil of dust skims the rock, below the actors and paving.
    vec2 moving=q-vec2(plateauTime*3.7,0.);
    float gust=smoothstep(.58,.87,groundNoise(moving*vec2(.12,.58)));
    float ribbon=groundNoise(moving*vec2(.37,5.3)+vec2(0.,warp*.84));
    return mix(base,vec3(1.15,.77,.39),.34*gust*smoothstep(.36,.86,ribbon));
}
)GLSL";

using Rise=CanyonCrossing::Rise;

// Keep the landing, a continuous lane to each exit, and the landmarks
// clear. Use the actual scaled profile, including the rotated perch.
inline bool clear(const Rise &r,Vector3 p,float pad) {
    if(r.distanceToRim(p)>-pad)return false;
    for(int i=0;i<r.stairCount();++i) {
        const auto v=r.stairLocal(i,p);
        if(std::abs(v.x)<Rise::HalfWidth+.38f+pad && v.z>-pad)return false;
    }
    const auto q=r.local(p);
    if(r.kind==9 && std::abs(q.x)<1.76f+pad)return false;
    for(auto site:canyonEncounter::cover(r.kind,true))
        if(planarDistance(p,r.site(site.x,0,site.y))<1.09f+pad)return false;
    if(r.kind==0 && planarDistance(p,r.site(-3,0,-4.94f))<2.34f+pad)return false;
    if(r.kind==13 && std::abs(q.z+4.5f*r.scale)<2.05f+pad && std::abs(q.x)<6*r.scale+pad)return false;
    return true;
}

// Start in the lee of actual rim boulders. Keep the donor's full random
// sequence isolated from both the ordinary props and the extra dressing.
inline CanyonCrossing::Section build(const Rise &r,uint64_t seed,const WesternScene &scene,
                                     std::vector<WesternPlacement> &extra) {
    CanyonCrossing::Section sand;
    Random rng(seed ^ 0x57494e4452494dULL ^ uint64_t(r.room));
    std::vector<Vector3> banks;
    auto place=[&](WesternAsset asset,Vector3 p,float span,float yaw,int tier) {
        const auto bounds=scene.assetBounds(asset);
        const auto size=sub(bounds.max,bounds.min);
        const float k=span/std::max(size.x,size.z);
        const float c=std::abs(std::cos(yaw)),s=std::abs(std::sin(yaw));
        const Vector3 pad{(size.x*c+size.z*s)*k*.5f,0,(size.z*c+size.x*s)*k*.5f};
        p.y-=std::min(.055f,size.y*k*.22f);
        extra.push_back({asset,{sub(p,pad),add(add(p,pad),{0,size.y*k,0})},yaw,true,r.room,k,tier});
    };
    dressLookout(r,seed,[&](MesaAnchor a) {
        if(a.kind!=MesaDetail::RimRock || a.radius<.29f)return;
        const auto rock=r.world(a.local.x,r.profile.height,a.local.z);
        const float reach=rng.real(1.5f,2.95f)*std::min(1.18f,r.scale);
        const float width=rng.real(.44f,.83f)*std::min(1.f,r.scale);
        const float drift=rng.real(-.28f,.28f);
        auto at=[&](float t,float side,float up=0.f) {
            return add(rock,{.24f+t*reach,up,drift*t+side*width});
        };
        if(!clear(r,at(0,0),.04f) || !clear(r,at(.4f,0),width) ||
           !clear(r,at(.76f,0),width*.65f) || !clear(r,at(1,0),.12f))return;
        for(auto p:banks)if(planarDistance(p,rock)<2.25f)return;

        // A low asymmetric drift tapers downwind. Bury its outer ring
        // just below the cap so the edge meets the same flat surface.
        constexpr Vector2 outline[]={{0,0},{.17f,.61f},{.4f,1},{.69f,.38f},{1,0},
                                     {.65f,-.41f},{.36f,-.83f},{.13f,-.58f}};
        std::array<Vector3,std::size(outline)> ring;
        for(size_t i=0;i<ring.size();++i) {
            ring[i]=at(outline[i].x,outline[i].y,-.018f);
            if(!clear(r,ring[i],.02f))return;
        }
        banks.push_back(rock);
        const auto crest=at(.26f,.04f,std::min(.15f,.47f*a.height));
        for(size_t i=0;i<ring.size();++i)
            sand.add(crest,ring[i],ring[(i+1)%ring.size()],{247,178,98,255},rng.real(.93f,1.04f));
        for(int i=0;i<12;++i) {
            const float t=rng.real(.13f,.91f),side=rng.real(-1,1);
            const auto p=at(t,side*(1.4f-t));
            const float size=rng.real(.14f,.5f)*(1.13f-t);
            if(clear(r,p,size*.7f))
                place(i%2 ? WesternAsset::RockA : WesternAsset::RockB,p,size,rng.real(0,2*Pi),0);
        }
        // Sparse tufts grow behind the stone, never out on the bare crest.
        const float sign=rng.bounded(2) ? 1.f : -1.f;
        for(int i=0;i<3;++i) {
            const auto p=at(.27f+i*.145f,sign*(1.05f-.08f*i));
            const float span=rng.real(.61f,.93f)-.15f*i;
            if(clear(r,p,span*.64f))
                place(i ? WesternAsset::GrassB : WesternAsset::DesertGrass,p,span,rng.real(0,2*Pi),
                      45+int(rng.bounded(55))+i*105);
        }
    },[](float,float,float,float){});
    return sand;
}
} // namespace dw::windPlateau
