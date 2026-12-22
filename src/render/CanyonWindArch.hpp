#pragma once
#include "render/CanyonTrailDetail.hpp"
#include "world/Dungeon.hpp"

namespace dw {
// A single visual span between existing banks. The walkable survey, collision
// mesh and map graph stay with the original passage.
struct CanyonWindArch {
    size_t link;
    Vector3 centre, along, across;
    float left=1, right=1;

    Vector3 point(float side,float depth) const {
        return add(centre,add(mul(across,side),mul(along,depth)));
    }

    // Fit each leg independently. Preserve the selected silhouette where it
    // fits. Keep the low parts of the soffit outside the walkable survey.
    static std::optional<CanyonWindArch> fit(const Arena &arena,const CanyonAppearance &view,size_t link) {
        const auto &p=arena.passages[link];
        const auto &trail=view.surface.trails[link];
        if (trail.empty() || planarDistance(p.from,p.to)<10) return {};
        const auto mid=mul(add(p.from,p.to),.5f);
        auto axis=unit(horizontal(sub(p.to,p.from)));
        // Suppress sub-degree skew on nearly cardinal roads.
        if (std::abs(axis.x)<.01f) axis={0,0,std::copysign(1.f,axis.z)};
        if (std::abs(axis.z)<.01f) axis={std::copysign(1.f,axis.x),0,0};
        auto centre=horizontal(*std::min_element(trail.begin(),trail.end(),[&](Vector3 a,Vector3 b){
            return planarDistance(a,mid)<planarDistance(b,mid);
        }));
        centre.x=std::round(centre.x*100)/100.f;
        centre.z=std::round(centre.z*100)/100.f;
        CanyonWindArch site{link,centre,axis,{axis.z,0,-axis.x}};
        if (!view.insideSurvey(centre)) return {};
        for (int sign:{-1,1}) {
            float &scale=sign<0 ? site.left : site.right;
            // Measure across the inner edges of the feet. Beyond these
            // stations the rock flares out into the surrounding shelves.
            for (float z=-2.5f;z<=2.75f;z+=.25f) {
                for (float x=4.125f;x<=6;x+=.125f) {
                    if (view.insideSurvey(site.point(sign*x,z)))
                        scale=std::max(scale,(x+.125f)/4.25f);
                }
            }
            if (scale>1.36f) return {};
            // Both feet need actual sandstone under the wide part of the
            // base. A nearby peak alone can leave a leg hanging in mid-air.
            for (int z=-1;z<=1;++z) {
                float peak=0;
                for (float x=5.75f;x<=7.75f;x+=.25f) {
                    auto q=site.point(sign*x*scale,float(z));
                    const float h=view.height(q.x,q.z);
                    if (h<1.6f || view.insideSurvey(q)) return {};
                    peak=std::max(h,peak);
                }
                if (peak<2.25f) return {};
            }
        }
        // Cover the complete oriented footprint with overlapping probes.
        // Leave gates, water, landings and elevated approaches untouched.
        for (float x=-std::ceil(9.6f*site.left);x<=std::ceil(8.47f*site.right);x+=1) {
            for (int z=-4;z<=4;++z) {
                auto q=site.point(x,float(z));
                if (!CanyonTrailDetail::dryMargin(arena,view,q,.8f,.5f) ||
                    (view.ford && view.ford->excludesPlant(q,1))) return {};
                if ((x < -4.25f*site.left || x > 4.25f*site.right) && view.insideSurvey(q)) return {};
                for (const auto &rise:view.crossing->rises) {
                    auto r=rise.local(q);
                    if (std::max(std::abs(r.x),std::abs(r.z))<rise.foot()+1) return {};
                }
                for (const auto &boat:view.canoes) for (const auto &stop:boat.stops)
                    if (planarDistance(q,stop.shore)<2.5f) return {};
                q.y=.85f;
                for (const auto &edge:arena.passages) for (const auto &gate:edge.gates)
                    if (sphereBox(q,1.f,gate)) return {};
            }
        }
        return site;
    }

    CanyonCrossing::Section mesh() const;
};

inline CanyonCrossing::Section CanyonWindArch::mesh() const {
    // Cross sections of the approved A design, from left to right in
    // passage coordinates. The two rims follow different erosion lines.
    struct Cut { float across, soffit, crown, nearEdge, farEdge; };

    constexpr Cut cuts[] = {
        {-9.6f,2.1f,4.4f,-2.0f,2.8f}, {-8.2f,1.3f,4.58f,-3.3f,3.8f},
        {-7.1f,1.3f,4.91f,-3.74f,3.27f}, {-5.6f,1.13f,5.75f,-3.2f,2.11f},
        {-4.72f,1.89f,5.98f,-2.65f,1.64f}, {-4.22f,3.07f,6.11f,-2.1f,1.32f},
        {-3.5f,3.68f,6.25f,-2.13f,.64f}, {-2.6f,4.71f,6.27f,-1.84f,.72f},
        {-1.24f,5.26f,6.76f,-1.4f,.65f}, {.21f,5.37f,6.84f,-1.07f,.88f},
        {1.17f,5.26f,6.51f,-.95f,1.32f}, {2.26f,4.88f,6.18f,-.66f,1.63f},
        {3.43f,4.13f,5.52f,-.8f,1.95f}, {4.36f,2.63f,5.31f,-1.4f,2.78f},
        {4.92f,1.57f,4.85f,-1.32f,3.23f}, {5.9f,1.34f,4.45f,-1.91f,3.95f},
        {7.04f,1.34f,3.76f,-1.4f,3.32f}, {8.47f,1.52f,3.13f,-.55f,2.5f}
    };
    auto world=[&](float x,float y,float z) {
        auto p=point(x*(x<0 ? left : right),z);
        p.y=y;
        return p;
    };
    CanyonCrossing::Section section;
    CliffRandom rng{3215};
    auto jitter=[&](float a){return (float(rng())*2-1)*a;};
    using Ring=std::array<Vector3,14>;
    Ring previous{};
    constexpr unsigned tint[]={0x9b402b,0xbb4e2c,0xe3733c,0xffae5c,0xfc9544,0xfa994a,0xffae5c,
                                0xe3733c,0xbb4e2c,0x9b402b,0x973b27,0xa84026,0xa84026,0x983925};
    auto face=[&](Vector3 a,Vector3 b,Vector3 c,unsigned rgb,float gain){
        section.add(a,b,c,cliffPalette(rgb),gain+jitter(.021f));
    };
    for(size_t i=0;i<std::size(cuts);++i) {
        const auto [x,low,top,front,back]=cuts[i];
        const float h=top-low,w=back-front;
        const float skew=jitter(.11f);
        const float lt=low+.26f+jitter(.085f),rt=low+.22f+jitter(.09f);
        const float bevel=std::min(w*.16f,.32f);
        const float lip=std::min(.34f,h*.23f);
        const float t0=top+skew,t1=top-skew;
        const float ledge=std::min(.84f,h*.51f);
        Ring ring{{
            world(x,lt,front+bevel*.66f),
            world(x,lt+(t0-ledge-lt)*.44f,front+jitter(.10f)),
            world(x,t0-ledge,front+.16f+jitter(.09f)),
            world(x,t0-lip,front+.26f+jitter(.09f)),
            world(x,t0,front+bevel+.24f),
            world(x,top+.07f+jitter(.09f),std::lerp(front,back,.51f)),
            world(x,t1,back-bevel-.23f),
            world(x,t1-lip,back-.16f+jitter(.09f)),
            world(x,t1-ledge,back-.14f+jitter(.08f)),
            world(x,rt+(t1-ledge-rt)*.47f,back+jitter(.1f)),
            world(x,rt,back-bevel*.7f),
            world(x,low+.09f,back-.32f*w),
            world(x,low,std::lerp(front,back,.46f)),
            world(x,low+.08f,front+.32f*w)
        }};
        if(i)for(size_t j=0;j<ring.size();++j){
            const auto k=(j+1)%ring.size();
            const auto a=previous[j],b=previous[k],c=ring[k],d=ring[j];
            const float gain=(j>=10?.85f:1.f)+jitter(.049f);
            if(distance(b,d)<distance(a,c)){
                face(a,b,d,tint[j],gain);face(b,c,d,tint[j],gain);
            }else{
                face(a,b,c,tint[j],gain);face(a,c,d,tint[j],gain);
            }
        }
        if(!i || i+1==std::size(cuts)){
            const auto p=world(x,(low+top)*.5f,(front+back)*.5f);
            for(size_t j=0;j<ring.size();++j){
                auto a=ring[j],b=ring[(j+1)%ring.size()];
                if(!i)std::swap(a,b);
                face(p,a,b,0xa84026,.88f);
            }
        }
        previous=ring;
    }
    return section;
}
} // namespace dw
