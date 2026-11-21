#pragma once
#include "core/Types.hpp"
namespace dw {
using PitTriangle=std::array<Vector3,3>;
// Remove a rectangular opening from a triangle, retaining the original plane
// and winding outside it. Used by the visible floor and its sand underlay.
inline std::vector<PitTriangle> cutPit(const PitTriangle &triangle,const Box &pit) {
    float loX=triangle[0].x,hiX=loX,loZ=triangle[0].z,hiZ=loZ;
    for(auto p:triangle){loX=std::min(loX,p.x);hiX=std::max(hiX,p.x);loZ=std::min(loZ,p.z);hiZ=std::max(hiZ,p.z);}
    if(hiX<=pit.min.x||loX>=pit.max.x||hiZ<=pit.min.z||loZ>=pit.max.z)return {triangle};
    std::vector<Vector3> remaining(triangle.begin(),triangle.end());std::vector<PitTriangle> result;
    for(int edge=0;edge<4&&!remaining.empty();++edge) {
        const auto distance=[&](Vector3 p){return edge==0?p.x-pit.min.x:edge==1?pit.max.x-p.x:edge==2?p.z-pit.min.z:pit.max.z-p.z;};
        std::vector<Vector3> inner,outer;
        for(size_t i=0;i<remaining.size();++i) {
            const auto a=remaining[i],b=remaining[(i+1)%remaining.size()];const float da=distance(a),db=distance(b);
            (da>=0?inner:outer).push_back(a);
            if((da>=0)!=(db>=0)){const auto p=add(a,mul(sub(b,a),da/(da-db)));inner.push_back(p);outer.push_back(p);}
        }
        for(size_t i=1;i+1<outer.size();++i)result.push_back({outer[0],outer[i],outer[i+1]});
        remaining=std::move(inner);
    }
    return result;
}
inline std::vector<PitTriangle> cutPits(const PitTriangle &triangle,const std::vector<Box> &pits) {
    std::vector<PitTriangle> result{triangle};
    for(const auto &pit:pits){std::vector<PitTriangle> next;for(const auto &t:result){auto pieces=cutPit(t,pit);next.insert(next.end(),pieces.begin(),pieces.end());}result=std::move(next);}
    return result;
}
inline std::vector<PitTriangle> pitInterior(const Box &pit) {
    const Vector3 a{pit.min.x,0,pit.min.z},b{pit.max.x,0,pit.min.z},c{pit.max.x,0,pit.max.z},d{pit.min.x,0,pit.max.z};
    std::vector<PitTriangle> result;
    const auto bottom=[&](Vector3 p){p.y=pit.min.y;return p;};
    const std::array<Vector3,4> ring{a,b,c,d};
    for(int i=0;i<4;++i){auto p=ring[size_t(i)],q=ring[size_t((i+1)%4)];result.push_back({p,bottom(q),q});result.push_back({p,bottom(p),bottom(q)});}
    result.push_back({bottom(a),bottom(c),bottom(b)});result.push_back({bottom(a),bottom(d),bottom(c)});return result;
}
}
