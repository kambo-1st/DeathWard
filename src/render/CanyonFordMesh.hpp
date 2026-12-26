#pragma once
#include "render/CanyonCrossingMesh.hpp"
#include "render/CanyonRiverMotion.hpp"
#include "world/CanyonAppearance.hpp"

namespace dw::crossingArt {
enum class FordPiece { Water, Rock, Plank, Bolt, Post, Collar, Rail, Lamp, Cascade, Foam, Glint };

// main.js landmark(12) and rock(), ffc1a9f. Keep the original argument and
// draw order, including the two draws inside rock(). Only these cosmetic
// draws are seeded independently, just as on the elevated crossing.
template<class Emit>
void layoutFord(uint64_t seed,Emit emit) {
    using P=FordPiece;
    CliffRandom random{uint32_t(seed)^0x464f5244u};
    auto range=[&](double lo,double hi){return lo+(hi-lo)*random();};
    auto piece=[&](P kind,unsigned color,double x,double y,double z,double w,double h,double d,
                   double yaw=0,double roll=0) {
        emit(kind,cliffPalette(color),Vector3{float(x),float(y),float(z)},
             Vector3{float(w),float(h),float(d)},float(yaw),float(roll));
    };
    auto rock=[&](unsigned color,double x,double y,double z,double s,P kind=P::Rock) {
        const double h=s*range(.55,1.1);
        piece(kind,color,x,y,z,2*s,2*h,1.8*s,random()*6);
    };
    piece(P::Water,0x08777e,0,-.015,0,2*CanyonFord::HalfLength,.04,2*CanyonFord::HalfWidth);
    for(int i=-4;i<=4;++i) {
        rock(i%2?0xbf582b:0xe37c3a,-17.35,2.1,i*.81,2.12);
        if(std::abs(i)>1)rock(0xcd6533,-15.9,2.65,i,1.4);
    }
    for(int i=-5;i<=5;++i) {
        const double z=i*.31,h=3.45+.13*std::cos(double(i));
        piece(P::Cascade,i%3?0x39bab8:0x98e7d4,-14.5,h*.5,z,.62,h,.33,0,.15);
        piece(P::Water,0x33b8b8,-15.58,h-.09,z,1.8,.18,.33);
        for(int j=0;j<4;++j) {
            const double x=-14+range(-.36,.66);
            const double p=z+range(-.35,.35);
            rock(j%2?0xa9ffff:0xd9fff1,x,.08,p,range(.12,.38),P::Foam);
        }
    }
    for(int i=0;i<36;++i) {
        const double z=range(1.7,4.1)*(i%2?1:-1);
        const double x=range(-16,-14.4);
        const double y=range(0,2.5);
        rock(i%3?0xa24c2e:0xd07943,x,y,z,range(.7,1.43));
    }
    for(int i=0;i<320;++i) {
        const double x=range(-16,16);
        const double z=range(-4.2,4.2);
        const double w=range(.12,1.9);
        const double d=range(.02,.2);
        piece(P::Glint,i%5?0x169697:0x9beed4,x,.013,z,w,.012,d,range(-.16,.16));
    }
    constexpr unsigned oak=0x77412b,pine=0xbd733a,iron=0x34232a;
    for(int side:{-1,1}) {
        for(int i=0;i<38;++i) {
            const double x=range(3,16)*(i%2?1:-1);
            const double z=side*range(3.8,4.5);
            rock(i%3?0xb45532:0xe98e46,x,0,z,range(.3,1.25));
        }
        const double x=side*2.35;
        for(int j=-4;j<=4;j+=2) {
            piece(P::Post,oak,x,.65,j,.34,1.55,.34);
            piece(P::Collar,iron,x,1.25,j,.36,.12,.36);
            if(std::abs(j)==4)piece(P::Lamp,0xffcf68,x,1.46,j,.8,.8,.8);
        }
        for(double h:{.48,1.})piece(P::Rail,pine,x,h,0,.15,.17,8.25);
    }
    for(int i=-10;i<=10;++i) {
        piece(P::Plank,i%3?pine:0x9e5731,0,CanyonFooting::BoardCentre,i*.46,
              range(4.7,5),CanyonFooting::BoardThickness,.435);
        for(int x:{-2,2})piece(P::Bolt,iron,x,.13,i*.46,.11,.024,.11);
    }
}

// Use the existing Synty rock's facets for both bank stones and foam.
// The source rock scales are radii. Fit the full bounds before rotating.
inline std::vector<Triangle> fordRock(const Model &model,int first,int count,Box bounds) {
    std::vector<Triangle> faces;
    const auto centre=mul(add(bounds.min,bounds.max),.5f);
    const auto size=sub(bounds.max,bounds.min);
    for(int i=first;i<first+count;++i) {
        const auto &m=model.meshes[i];
        for(int t=0;t<m.triangleCount;++t) {
            Triangle f;
            for(int j=0;j<3;++j) {
                const int k=3*t+j;
                const auto p=m.vertices+3*(m.indices?m.indices[k]:k);
                f[j]={(p[0]-centre.x)/size.x,(p[1]-centre.y)/size.y,(p[2]-centre.z)/size.z};
            }
            faces.push_back(f);
        }
    }
    return faces;
}
template<class Lantern>
Section fordMesh(const Parts &parts,const std::vector<Triangle> &rock,const CanyonAppearance &mesh,
                 uint64_t seed,Lantern lamp,RiverMotion *motion=nullptr) {
    using P=FordPiece;
    Section result;
    const auto &ford=*mesh.ford;
    const auto &course=mesh.surface.river;
    if(motion)motion->prepare(mesh);
    bool downstream=false;
    int index=0;
    layoutFord(seed,[&](P kind,Color color,Vector3 centre,Vector3 size,float yaw,float roll){
        if(kind==P::Water && size.z>8)return;
        if(kind==P::Cascade && motion)motion->streaks.push_back({size.y,centre.z});
        if(kind==P::Glint) {
            downstream=true;
            // Keep the 320 seeded samples per 32 units, but wrap only at
            // the actual ends of the river, never in the middle of a room.
            if(motion)motion->addGlints(centre,size,yaw,index,color,course.back().along);
            ++index;
            return;
        }
        if(downstream && kind==P::Rock) {
            for(float along=centre.x+16;along<course.back().along;along+=32) {
                auto k=std::lower_bound(course.begin()+1,course.end(),along,
                                        [](const RiverPoint &a,float d){return a.along<d;});
                const auto &a=k[-1],&b=*k;
                const auto dir=unit(sub(b.position,a.position));
                const auto normal=Vector3{-dir.z,0,dir.x};
                const float t=(along-a.along)/(b.along-a.along);
                const auto mid=add(a.position,mul(dir,along-a.along));
                const float width=std::lerp(a.width,b.width,t);
                const auto p=add(mid,mul(normal,centre.z*width/4.2f));
                if(ford.excludesPlant(p,.5f))continue;
                const float ground=mesh.height(p.x,p.z);
                if(ground>1.3f || (mesh.insideSurvey(p) && ground>-.12f))continue;
                // Decorative bank stones have no collision. Keep the
                // hull clear at both moorings and along each bend.
                const float radius=.9f+.5f*std::hypot(size.x,size.z);
                if(std::any_of(mesh.canoes.begin(),mesh.canoes.end(),[&](const CanoeRoute &route){
                    for(const auto &k:route.course)
                        if(planarDistance(k.position,p)<radius)return true;
                    for(int side:{0,1}) {
                        const auto pose=route.pose(side,0);
                        if(planarDistance(sub(pose.position,mul(pose.forward,1.65f)),p)<radius)return true;
                    }
                    return false;
                }))continue;
                auto location=p;location.y=std::max(ground,-.16f);
                auto fit=[&](Vector3 q) {
                    return add(location,rotateY({q.x*size.x,q.y*size.y,q.z*size.z},yaw));
                };
                for(const auto &face:rock)result.add(fit(face[0]),fit(face[1]),fit(face[2]),color);
            }
            return;
        }
        if(!downstream) {
            // The source falls sit 14.5 units upstream of the straight
            // bridge. Keep their local arrangement on the selected cliff.
            const auto v=ford.flow;
            const Vector3 side{-v.z,0,v.x};
            auto at=add(ford.fall,add(mul(v,centre.x+14.5f),mul(side,centre.z*ford.fallWidth)));
            at.y=centre.y+CanyonTerrain::WaterLevel;
            centre=at;
            size.z*=ford.fallWidth;
            yaw+=std::atan2(-v.z,v.x);
        } else {
            // Stretch along the crossing only. Preserve every board,
            // fastener, post and lamp, including the spacing across it.
            float scale=ford.halfSpan/4.82f;
            auto at=ford.at(centre.x,centre.z*scale);
            at.y=centre.y;centre=at;
            yaw+=std::atan2(ford.across.x,ford.across.z);
            if(kind==P::Plank || kind==P::Rail)size.z*=scale;
        }
        if(kind==P::Lamp) {lamp(centre,size.y);return;}
        const auto &faces=(kind==P::Rock || kind==P::Foam)?rock:kind==P::Plank?parts.tread.triangles:
                          kind==P::Bolt?parts.bolt.triangles:parts.upright.triangles;
        const float c=std::cos(roll),s=std::sin(roll),u=std::cos(yaw),v=std::sin(yaw);
        auto fit=[&](Vector3 q) {
            if(kind==P::Rail)q={q.x,-q.z,q.y};
            const float x=q.x*size.x,y=q.y*size.y,z=q.z*size.z;
            const float dx=x*c-y*s;
            return add(centre,{dx*u+z*v,x*s+y*c,z*u-dx*v});
        };
        if(kind==P::Foam) {
            if(!motion)return;
            auto &part=motion->foam.emplace_back();
            part.centre=centre;
            part.color=color;
            centre={}; // Preserve the local Synty facets for vertical scaling.
            for(const auto &f:faces)part.faces.push_back({fit(f[0]),fit(f[1]),fit(f[2])});
        } else for(const auto &f:faces)result.add(fit(f[0]),fit(f[1]),fit(f[2]),color);
    });
    if(ford.landing()) {
        // Continue the fitted Synty planks into the loading platform. Keep
        // the rope posts outside the walking line and the boarding point.
        auto timber=[&](const Section &source,float x,float y,float z,Vector3 scale,unsigned tint) {
            auto fit=[&](Vector3 q) {
                auto p=ford.at(x+q.x*scale.x,ford.halfSpan+z+q.z*scale.z);
                p.y=y+q.y*scale.y;
                return p;
            };
            for(const auto &f:source.triangles)
                result.add(fit(f[0]),fit(f[1]),fit(f[2]),cliffPalette(tint));
        };
        for(int side:{-1,0,1}) {
            if(side && !ford.pier(side))continue;
            const float length=side?ford.PierEnd-2.35f:4.7f;
            for(int j=0;j<6;++j) {
                const float z=.225f+j*.45f;
                timber(parts.tread,side*(2.35f+length*.5f),CanyonFooting::BoardCentre,z,
                       {length-.025f,CanyonFooting::BoardThickness,.428f},(j+side)%3?0xbd733a:0x9e5731);
                for(int end:{-1,1})
                    timber(parts.bolt,side*(2.35f+length*.5f)+end*(length*.5f-.25f),.13f,z,
                           {.11f,.024f,.11f},0x34232a);
            }
            if(!side)continue;
            for(float z:{.05f,2.65f}) {
                timber(parts.upright,side*ford.PierEnd,.15f,z,{.29f,1.56f,.29f},0x77412b);
                timber(parts.upright,side*ford.PierEnd,.72f,z,{.32f,.11f,.32f},0x34232a);
            }
        }
    }
    return result;
}
// Waterfalls feeding either a distant stream or a shallow spring in a clearing.
inline void springMesh(const RiverMotion::Falls &fall,const Section &block,const std::vector<Triangle> &rock,
                       uint64_t seed,Section &bank,Section &water,RiverMotion &motion,
                       const std::vector<RiverPoint> &path,float glintScale) {
    const auto flow=fall.flow;
    const Vector3 across{-flow.z,0,flow.x};
    motion.prepare(path);
    using P=crossingArt::FordPiece;
    int index=0;
    crossingArt::layoutFord(seed,[&](P kind,Color color,Vector3 centre,Vector3 size,float yaw,float roll) {
        if(kind==P::Glint) {
            // Narrower channel than the ford. Keep the same colour mix,
            // speed and angular shapes at the scale of the banks.
            motion.addGlints(centre,mul(size,glintScale),yaw,index++,color,path.back().along);
            return;
        }
        if(index || (kind==P::Water && size.z>8))return;
        if(kind==P::Cascade)motion.streaks.push_back({size.y,centre.z});
        const bool stone=kind==P::Rock;
        const bool spray=kind==P::Foam;
        if(stone)size.y*=1.14f;
        else if(!spray)size.z*=1.15f;
        auto origin=add(fall.origin,add(mul(flow,fall.run*(centre.x+14.5f)),
                                        mul(across,fall.width*centre.z)));
        origin.y+=centre.y*fall.rise-(stone?.22f:0);
        auto offset=[&](Vector3 q) {
            Vector3 p{q.x*size.x,q.y*size.y,q.z*size.z};
            p=rotateY({p.x*std::cos(roll)-p.y*std::sin(roll),
                       p.x*std::sin(roll)+p.y*std::cos(roll),p.z},yaw);
            return add(add(mul(flow,fall.run*p.x),mul(across,fall.width*p.z)),{0,p.y*fall.rise,0});
        };
        if(spray) {
            auto &part=motion.foam.emplace_back();
            part.centre=origin;
            part.color=color;
            for(const auto &[a,b,c]:rock)part.faces.push_back({offset(a),offset(b),offset(c)});
            return;
        }
        const auto &faces=stone ? rock : block.triangles;
        auto &dst=stone ? bank : water;
        for(const auto &[a,b,c]:faces)dst.add(add(origin,offset(a)),add(origin,offset(b)),add(origin,offset(c)),color);
    });
}

} // namespace dw::crossingArt
