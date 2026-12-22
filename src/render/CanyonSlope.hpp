#pragma once
#include "world/CanyonCrossing.hpp"

namespace dw::canyonSlope {
using Rise=CanyonCrossing::Rise;

// Both kinds of path follow the existing continuous six-unit incline.
// The causeway on the plateau and the last row before the lip share a grid.
inline bool paved(const Rise &r) { return r.kind==9; }
inline int lastRow(const Rise &r,int side) {
    return side ? int(std::floor((r.lip()-1.05f)/1.1f)) : int(std::round(5*r.scale));
}
inline float landingDepth(const Rise &r,int side) {
    return paved(r)?r.lip()-lastRow(r,side)*1.1f-.52f:0.f;
}
// Keep the bases out of the full diagonal slide, including the leading boot.
constexpr float LanternOffset=Rise::HalfWidth+.69f;
constexpr float StoneTop=.015f+.055f*.5f;
inline float stoneLift(float z) {
    // Match the top of the plateau tiles. The last flagstones sink into sand.
    return StoneTop*std::clamp((4.4f-z)/2.2f,0.f,1.f);
}
struct Path {
    CanyonCrossing::Section mesh;
    size_t sandFaces=0;
};

// All vertices are authored downhill from the lip. Only the shoulders
// flare out. The playable strip meets both landings at their exact heights.
inline Path build(const Rise &r,int side,const std::vector<CanyonCrossing::Triangle> &rock={},bool pass=false) {
    Path path;
    const bool road=paved(r);
    const float h=r.profile.height;
    const auto grade=[&](float z){return h*std::clamp(1-z/Rise::Run,0.f,1.f);};
    const auto world=[&](Vector3 p){return r.stairWorld(side,p.x,p.y,r.lip()+p.z);};
    CliffRandom rng{3187U+unsigned(side)+unsigned(r.kind)*0x6c8e9cf5U};
    auto jitter=[&](float a){return (float(rng())*2-1)*a;};
    auto face=[&](Vector3 a,Vector3 b,Vector3 c,unsigned tint,float gain) {
        path.mesh.add(world(a),world(b),world(c),cliffPalette(tint),gain);
    };
    auto quad=[&](Vector3 a,Vector3 b,Vector3 c,Vector3 d,unsigned tint,float gain=1.f,float variation=.026f) {
        face(a,b,c,tint,gain+jitter(variation));
        face(c,d,a,tint,gain+jitter(variation));
    };

    constexpr unsigned sand[]={0xd88144,0xe79e57,0xefaa63,0xefaa63,0xe79e57,0xdc8643};
    constexpr unsigned layers[]={0xd8783c,0xec974b,0xc35331,0x9d3e2e,0xb65434};
    constexpr int rows=12;
    std::array<Vector3,7> previous{};
    std::array<std::array<Vector3,6>,2> walls{};
    std::array<std::array<Vector3,2>,rows+1> edges{};
    for(int i=0;i<=rows;++i) {
        const float t=float(i)/rows,z=t*Rise::Run,y=grade(z);
        const float f=i==rows?0.f:std::sin(Pi*t);
        const float width=Rise::HalfWidth+f*.27f+t*.61f;
        const float left=-width-f*(.17f+jitter(.17f)),right=width+f*(.17f+jitter(.17f));
        const float bend=.16f*std::sin(4.2f*t);
        const float x[]={left,left+.42f+jitter(.13f),bend-.93f+jitter(.22f),bend+jitter(.21f),
                         bend+.92f+jitter(.15f),right-.4f+jitter(.13f),right};
        std::array<Vector3,7> row{};
        for(int j=0;j<7;++j) {
            const float pz=z+f*jitter(.19f);
            row[j]={x[j],grade(pz),pz};
            if(i && j)quad(previous[j-1],row[j-1],row[j],previous[j],sand[j-1],1-.14f*t+jitter(.025f),.018f);
        }
        for(int bank=0;bank<2;++bank) {
            const float sign=bank?1.f:-1.f;
            const auto inner=edges[i][bank]=bank?row.back():row.front();
            // The first cross-section is tucked behind the cliff face.
            // Close the toe under the terrain even on the downhill side.
            const float spread=road?.91f:2.32f;
            const float outer=inner.x+sign*(spread*(.7f+.32f*f)+jitter(.09f));
            const float back=inner.z-(1-t)*(1-t)*.94f;
            std::array<Vector3,6> edge{inner,
                Vector3{inner.x+sign*.28f,y*.91f+f*jitter(.08f),back},
                Vector3{outer-sign*.28f,y*.64f+f*jitter(.09f),back},
                Vector3{outer,y*.52f+f*jitter(.13f),back},
                Vector3{outer+sign*.46f,y*.28f+f*jitter(.06f),back},
                Vector3{outer+sign*.73f,-.24f,back}};
            if (pass && i>0 && i<rows) {
                // Outcrops fall away at different points on opposite banks.
                // Keep the entire inner row and both landings at the survey grade.
                const float ledge=f*(.57f+.38f*std::sin(7*t+bank*3.f+.51f*r.room));
                edge[1].y=inner.y+ledge*.48f;
                edge[2].y=inner.y+ledge*.31f;
                edge[2].x+=sign*ledge*.43f;
                edge[3].x+=sign*ledge*.43f;
                edge[3].y+=ledge*.52f;
                edge[4].x+=sign*ledge*.33f;
            }
            if(i==rows)for(size_t j=1;j<edge.size();++j)edge[j].y=std::min(edge[j].y,-.04f);
            if(i)for(int j=1;j<6;++j) {
                auto a=walls[bank][j-1],b=edge[j-1],c=edge[j],d=walls[bank][j];
                if(!bank){std::swap(a,b);std::swap(c,d);}
                quad(a,b,c,d,layers[j-1],.97f+jitter(.084f),.035f);
            }
            walls[bank]=edge;
        }
        previous=row;
    }
    if (pass) {
        // Tuck the toe under the inset sand plane. Use a separate contour
        // so the paving, cairns and embedded stones keep their random stream.
        auto apron=previous;
        for (size_t j=0;j<apron.size();++j) {
            apron[j].y=-.075f;
            apron[j].z+=1.17f+.47f*std::sin(2.4f*j+r.room+side);
            if (!j) continue;
            face(previous[j-1],apron[j-1],apron[j],sand[j-1],1);
            face(apron[j],previous[j],previous[j-1],sand[j-1],1);
        }
    }
    path.sandFaces=path.mesh.triangles.size();

    // Keep the slab corners on the slope. No tile crosses the change in
    // pitch at the rim. Only the downhill rows break up into a dirt path.
    if(road) {
        auto slab=[&](float x,float a,float b,unsigned tint) {
            const float ya=grade(a)+stoneLift(a),yb=grade(b)+stoneLift(b);
            const Vector3 v[]={{x-.785f,ya,a},{x-.785f,yb,b},{x+.785f,yb,b},{x+.785f,ya,a}};
            quad(v[0],v[1],v[2],v[3],tint,.9f+jitter(.04f),.008f);
            for(int j=0;j<4;++j) {
                const auto p=v[j],q=v[(j+1)%4];
                quad(q,sub(q,{0,.09f,0}),sub(p,{0,.09f,0}),p,0x8c4b35,.9f);
            }
        };
        const float gap=landingDepth(r,side);
        const int count=std::max(1,int(std::round(gap/1.1f)));
        for(int sign:{-1,1}) {
            for(int i=0;i<count;++i)
                slab(sign*.83f,-gap+gap*i/count+.05f,-gap+gap*(i+1)/count-.02f,0xae7e5d);
            for(int i=0;i<(sign==1?3:4);++i)
                slab(sign*.83f+(i>1?jitter(.035f):0.f),i*1.1f+.027f,(i+1)*1.1f-.04f,
                     i%3==1?0x9e6d50:0xb38265);
        }
    }

    // The existing lanterns sit on short stone cairns at the two upper corners.
    for(int sign:{-1,1}) {
        const float x=sign*LanternOffset;
        for(int k=0;k<3;++k) {
            const float half=.374f-.044f*k,top=h+.81f-(2-k)*.289f;
            // Even a narrow landing has solid sandstone below the outer corner.
            const float lo=k?top-.3f:h*.38f;
            Vector3 v[]={{x-half,top,-half},{x-half,top,half},{x+half,top,half},{x+half,top,-half}};
            quad(v[0],v[1],v[2],v[3],0xf2a355,1,.005f);
            for(int j=0;j<4;++j){
                const auto p=v[j],q=v[(j+1)%4];
                quad(q,{q.x,lo,q.z},{p.x,lo,p.z},p,k==1?0x93422d:0xc7693b,1,.006f);
            }
        }
    }
    // Batch the same Synty rock as the ford. The scatter is cosmetic and
    // independent of gameplay RNG, the seed layout and the selected room size.
    if(rock.empty())return path;
    auto boulder=[&](float x,float z,float w,unsigned tint) {
        const float angle=jitter(Pi);
        const Vector3 p{x,grade(z)+.05f*w,z};
        auto local=[&](Vector3 q){return add(p,rotateY({w*q.x,.78f*w*q.y,.93f*w*q.z},angle));};
        for(auto f:rock)face(local(f[0]),local(f[1]),local(f[2]),tint,1.f+jitter(.06f));
    };
    for(int i=1;i<rows;++i)for(int bank=0;bank<2;++bank) {
        const float sign=bank?1.f:-1.f;
        const auto edge=edges[i][bank];
        if(rng()<.54)boulder(edge.x,edge.z,.26f+float(rng())*.45f,i%2?0xa64c31:0xcb6236);
        for(int k=0;k<4;++k) {
            const float z=edge.z+jitter(.28f),w=.045f+float(rng())*.12f;
            const float x=edge.x-sign*(.25f+float(rng())*.83f);
            boulder(x,z,w,k%2?0xb35b38:0xda763c);
        }
    }
    for(int k=0;k<37;++k) {
        const float x=(k%2?1.f:-1.f)*(2.21f+jitter(.6f)),z=Rise::Run+.18f+jitter(.94f);
        boulder(x,z,.12f+jitter(.094f),k%2?0xa64c31:0xcb6236);
    }
    return path;
}
} // namespace dw::canyonSlope
