#pragma once
#include "render/CanyonCrossingMesh.hpp"
namespace dw::bridgeStudy {
using namespace crossingArt;
inline int choice=0;
struct Trial { float extra,skew; };
inline Trial trials[]={{0,0},{2.5f,-3.5f},{6.25f,0},{6,1.35f},{-1.6f,1.3f},{6.85f,0}};
inline Vector3 shift(int side) {
    auto t=trials[choice];
    return {side*t.extra,0,side*t.skew};
}
inline void move(Section& s,int side){
    if(choice)for(auto &f:s.triangles)for(auto &p:f)p=add(p,shift(side));
}
struct Geometry{Section rock,deck;};
Geometry build(const Parts&,const C&,const std::vector<Triangle>&);
Vector3 lamp(float,float,float);
}
