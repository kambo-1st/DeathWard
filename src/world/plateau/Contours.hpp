#pragma once
#include "world/plateau/Surface.hpp"

namespace dw::highRoutes {
namespace outline {
using Clearing=CanyonAppearance::Clearing;
inline float ramp(float a,float b,float v){
    float t=std::clamp((v-a)/(b-a),0.f,1.f);
    return t*t*(3-2*t);
}
inline float blend(float a,float b){
    float x=std::max(0.f,1.f-std::abs(a-b));
    return std::min(a,b)-.25f*x*x;
}
struct Lobe{
    float x,z,iw,ih,scale;
    Lobe(Clearing c):x(c.x),z(c.z),iw(1/c.w),ih(1/c.h),scale(std::min(c.w,c.h)){}
    float d(Vector3 p)const{
        float a=(p.x-x)*iw,b=(p.z-z)*ih;
        return (sqrtf(a*a+b*b)-1)*scale;
    }
};
struct Arm {
    Vector3 a,v;
    float inv;
    float dist2(Vector3 p)const{
        float dx=p.x-a.x,dz=p.z-a.z;
        float t=std::clamp((dx*v.x+dz*v.z)*inv,0.f,1.f);
        dx-=v.x*t;dz-=v.z*t;
        return dx*dx+dz*dz;
    }
};
struct Footprint {
    int id;
    Lobe envelope;
    std::vector<Lobe> parts;
    std::vector<Arm> arms;
    float inset;
    std::vector<Vector3> preserve;
    float distance(Vector3 p,float base)const{
        if(parts.empty() || base < -inset-1.1f || base>10)return base;
        // Only erode the margin between actual native pockets. Preserve the
        // surveyed core, original side bay, and the unmodified lane at every exit.
        float d=base+inset;
        for(auto& cut:parts)d=blend(d,cut.d(p));
        float near=10000;
        for(auto& arm:arms)near=std::min(near,arm.dist2(p));
        float mouth=ramp(3.9f,7.2f,sqrtf(near));
        float fade=1.f-ramp(1.5f,10.f,base);
        // An original spawn near a recess gets a wide, feathered shoulder.
        // Never pull an edge beyond the existing playable survey.
        if(d>base)for(auto q:preserve){
            float x=p.x-q.x,z=p.z-q.z;
            if(x*x+z*z<30.25f)fade*=ramp(2.f,5.5f,sqrtf(x*x+z*z));
        }
        return std::lerp(base,d,mouth*fade);
    }
};
}
namespace banks {
// Built from the same three corner samples as the terrain after the bridge
// cut, before the cosmetic rim is applied. No map coordinates in collision.
struct Sample {
    Vector3 p;
    float contour, depth, crown, channel=0;
};
struct Polygon {
    Sample v[9];
    int n=0;
    template<class Plane> void clip(Plane plane){
        Polygon dst;
        for(int i=0;i<n;++i){
            auto a=v[i],b=v[(i+1)%n];
            float da=plane(a),db=plane(b);
            if(da>=0)dst.v[dst.n++]=a;
            if((da<0 && db>0)||(da>0 && db<0)){
                float t=da/(da-db);
                dst.v[dst.n++]={add(a.p,mul(sub(b.p,a.p),t)),std::lerp(a.contour,b.contour,t),
                    std::lerp(a.depth,b.depth,t),std::lerp(a.crown,b.crown,t),std::lerp(a.channel,b.channel,t)};
            }
        }
        *this=dst;
    }
};
inline constexpr float fullFace=1.82f;
template<class Layers> constexpr float lowerCut(const Layers& bed){
    return .39f/(bed[3].h-bed[1].h);
}
template<class Layers> constexpr float upperCut(const Layers& bed){
    return .39f/(bed[7].h-bed[5].h);
}
}
struct Contours {
    std::vector<outline::Footprint> shapes;
    const outline::Footprint& find(int id)const;
    void prepare(const Arena&,const CanyonAppearance&,const Surface&);
    bool clipped(Vector3 p,float radius,Vector3 *normal)const;
    using Polygon=banks::Polygon;
    using Sample=banks::Sample;
    std::vector<Polygon> polygons;
    std::map<std::pair<int,int>,std::vector<int>> buckets;
static int cell(float x){return int(floorf(x/2.f));}
inline void save(Polygon p){
    if(p.n<3)return;
    float loX=p.v[0].p.x,hiX=loX,loZ=p.v[0].p.z,hiZ=loZ;
    double area=0;
    for(int i=0;i<p.n;++i){
        auto a=p.v[i].p,b=p.v[(i+1)%p.n].p;
        loX=std::min(loX,a.x);hiX=std::max(hiX,a.x);
        loZ=std::min(loZ,a.z);hiZ=std::max(hiZ,a.z);
        area+=double(a.x)*b.z-double(a.z)*b.x;
    }
    if(std::abs(area)<1.e-9)return;
    // Half a unit includes the entire player footprint.
    for(int x=cell(loX-.5f);x<=cell(hiX+.5f);x++)
        for(int z=cell(loZ-.5f);z<=cell(hiZ+.5f);z++)
            buckets[{x,z}].push_back(int(polygons.size()));
    polygons.push_back(p);
}
// Use the rise across each steep portion of the *rendered* two-step
// profile. At a road crest the upper and lower ledges die out at different
// places. Their shallow ends support the player right through to the cap.
template<typename Layers> void record(Sample a,Sample b,Sample c,const auto& site,const Layers& bed){
    using namespace banks;
    Polygon bank{{a,b,c},3};
    // The recess exposes patches of the old clearing under the bridge.
    // Include the bottom under the steep faces. Ordinary road cuts still
    // have an open foot, and the deck uses its own height and controls.
    if(a.channel>0||b.channel>0||c.channel>0){
        auto pit=bank;
        pit.clip([](Sample s){return s.channel-.50f;});
        pit.clip([](Sample s){return s.depth-fullFace;});
        pit.clip([](Sample s){return .02f-s.contour;});
        save(pit);
    }
    {
        // Same local step tolerance as the original walkable shoulder.
        // On high faces the foot extends down to the toe of the apron.
        // Keep the entire shelf between two impassable steps closed,
        // including entry from a diagonal or a dodge along the bank.
        const float lower=lowerCut(bed),upper=upperCut(bed);
        auto low=bank;
        low.clip([=](Sample s){return s.depth-lower;});
        low.clip([](Sample s){return s.contour;});
        low.clip([&](Sample s){
            return s.contour-bed[1].distance*(1.f-(s.depth-lower)/(fullFace-lower));
        });
        low.clip([&](Sample s){return bed[5].distance-s.contour;});
        save(low);
        auto high=bank;
        high.clip([=](Sample s){return s.depth-upper;});
        high.clip([&](Sample s){return s.contour-bed[5].distance;});
        high.clip([&](Sample s){return bed[7].distance-s.contour;});
        save(high);
        bank.clip([=](Sample s){return s.depth-upper;});
    }
    bank.clip([&](Sample s){return s.contour-bed[7].distance;});
    // A lower trail can extend underneath the solid cap. Its old survey
    // must not open disconnected pieces of roof. Limit only the crown
    // above a steep face, using the surveyed outline and body clearance.
    if(bank.n>=3){
        auto outside=bank;
        outside.clip([&](Sample s){
            return site.reach(s.p)-.48f;
        });
        save(outside);
    }
    const float roof=site.room.shape.height;
    bank.clip([=](Sample s){return roof-.42f-s.crown;});
    save(bank);
}
bool overlaps(Vector3 p,float radius,Vector3* normal=nullptr)const{
    if(clipped(p,radius,normal))return true;
    auto it=buckets.find({cell(p.x),cell(p.z)});
    if(it==buckets.end())return false;
    bool hit=false;
    float best=radius*radius;
    for(auto id:it->second){
        auto& f=polygons[id];
        bool pos=false,neg=false;
        for(int i=0;i<f.n;++i){
            Vector3 a=f.v[i].p,ab=horizontal(sub(f.v[(i+1)%f.n].p,a)),ap=horizontal(sub(p,a));
            float cross=ab.x*ap.z-ab.z*ap.x;
            pos|=cross>0;neg|=cross<0;
            auto d=sub(ap,mul(ab,std::clamp(dot(ab,ap)/std::max(dot(ab,ab),1.e-12f),0.f,1.f)));
            float dist=dot(d,d);
            if(dist<best){
                if(!normal)return true;
                best=dist;hit=true;
                *normal=mul(d,1.f/std::max(sqrtf(dist),1.e-8f));
            }
        }
        if(!pos||!neg){if(normal)*normal={};return true;}
    }
    return hit;
}
};
void carve(const Arena&,const CanyonAppearance&,const Surface&,CanyonAppearance&,Contours*,std::vector<Boulder>*);
}
