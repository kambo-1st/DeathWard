#pragma once
#include "render/CanyonFooting.hpp"
#include "world/CanyonCrossing.hpp"
#include "world/CanyonCliff.hpp"
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace dw::crossingArt {
using C=CanyonCrossing;
using Triangle=C::Triangle;
using Section=C::Section;
inline bool underTrestle(Vector3 feet) {
    return feet.y<1.6f && std::abs(feet.x)<7 && feet.z> -6 && feet.z<2;
}
inline bool referenceAngle(const Camera3D &camera) {
    const auto offset=unit(sub(camera.position,camera.target));
    return offset.x>0 && std::abs(offset.x-offset.z)<.0001f &&
           std::abs(offset.y-std::sin(43*DEG2RAD))<.0001f;
}

// Reassemble the Synty stair timbers at the source's tread pitch, height
// and rail spacing. The unmodified prefab includes an extra platform and
// close-set spindles that hide the player in the diagonal camera.
struct Parts {
    Section deck,stairs,chute,tread,post,upright,bolt;
};
// main.js buildTrestle(), ffc1a9f. Only the board lengths use cosmetic
// randomness. No encounter stream or simulation geometry is involved.
enum class Member { Plank, Bolt, Post, Collar, Rail, Brace };
template<class Emit>
inline void layoutDeck(const C &crossing,uint64_t seed,Emit emit) {
    const Color oak{102,52,37,255},pine{188,112,55,255},iron{56,34,42,255};
    CliffRandom random{uint32_t(seed)^0x4445434bU};
    const auto y=[&](float x){return crossing.deck(x);};
    for(int i=0;i<30;++i) {
        const float u=float(-6.3+(i+.5)*.42);
        const float angle=std::atan2(y(u+.19f)-y(u-.19f),.38f);
        emit(Member::Plank,i%4?pine:Color{155,83,39,255},Vector3{u,y(u)-.095f,0},
             Vector3{.409f,.19f,float(3.28+random()*.26)},angle);
        for(int side:{-1,1})
            emit(Member::Bolt,iron,Vector3{u,y(u)+.013f,side*1.28f},Vector3{.094f,.03f,.094f},0.f);
    }
    for(int side:{-1,1})for(int j=0;j<=6;++j) {
        const float u=float(-6+j*2), z=side*1.56f;
        emit(Member::Post,oak,Vector3{u,y(u)-.09f,z},Vector3{.19f,2.44f,.19f},0.f);
        emit(Member::Collar,iron,Vector3{u,y(u)+.9f,z},Vector3{.22f,.14f,.22f},0.f);
        if(j==6)continue;
        const float slope=std::atan2(y(u+2)-y(u),2.f);
        for(float h:{-.35f,.43f,.89f})
            emit(Member::Rail,h<0?oak:pine,Vector3{u+1,(y(u+2)+y(u))*.5f+h,z},
                 Vector3{2.06f,h<0?.36f:.12f,.16f},slope);
        emit(Member::Brace,oak,Vector3{u+1,y(u+1)-.79f,z},Vector3{2.18f,.16f,.17f},
             slope+(j%2?.41f:-.41f));
    }
}

inline Section trestle(const Parts &parts,const C &crossing,uint64_t seed) {
    Section deck;
    layoutDeck(crossing,seed,[&](Member kind,Color color,Vector3 centre,Vector3 size,float angle) {
        const float s=std::sin(angle),c=std::cos(angle);
        const auto &piece=kind==Member::Bolt?parts.bolt:kind==Member::Plank?parts.tread:parts.upright;
        auto fit=[&](Vector3 q) {
            if(kind==Member::Plank)q={-q.z,q.y,q.x};
            if(kind==Member::Rail||kind==Member::Brace)q={q.y,-q.x,q.z};
            const float x=q.x*size.x,y=q.y*size.y;
            return add(centre,{x*c-y*s,x*s+y*c,q.z*size.z});
        };
        for(const auto &f:piece.triangles)
            deck.add(fit(f[0]),fit(f[1]),fit(f[2]),color);
    });
    return deck;
}

inline Parts loadPieces(const std::filesystem::path &file,const C &crossing) {
    std::ifstream input(file);
    Parts parts;
    int index=0;
    for (const char *name:{"SM_Env_Bridge_01","SM_Bld_Stairs_01","SM_Prop_Quarry_Planks_02"}) {
        std::string label;
        int count=0;
        if (!(input>>label>>count) || name!=label || count<1 || count>10000)
            throw std::runtime_error("Missing or invalid Synty crossing model "+file.string());
        for(int i=0;i<count;++i) {
            int r,g,b;
            if(!(input>>r>>g>>b))throw std::runtime_error("Truncated crossing palette");
            Triangle triangle;
            for (auto &p:triangle)
                if (!(input>>p.x>>p.y>>p.z)) throw std::runtime_error("Truncated crossing model");
            const auto channel=[](float c){return static_cast<unsigned char>(std::clamp(c,0.f,255.f));};
            const Color tint{channel(1.7f*r),channel(1.28f*g),channel(1.06f*b),255};
            Section *part=nullptr;
            if(index==1) {
                // Two contiguous components of SM_Bld_Stairs_01 in crossing.mesh.
                // Keep their end cuts and facets. Straighten the tread faces
                // to mate with the next board, including on the long slide.
                if(i>=174 && i<194) {
                    part=&parts.tread;
                    for(auto &p:triangle) {
                        if(p.z<1.65f || p.z>2.03f || p.y<3.49f || p.y>3.59f)
                            throw std::runtime_error("Unexpected Synty tread geometry");
                        p={(p.x+.00671f)/2.1618f,p.y>3.54f?.5f:-.5f,p.z<1.84f?-.5f:.5f};
                    }
                } else if(i>=1280 && i<1320) {
                    part=&parts.post;
                    for(auto &p:triangle) {
                        p={(p.x-.9371865f)/.186267f,(p.y-4.15744f)/.93802f,(p.z-3.52151f)/.16986f};
                        if(std::max({std::abs(p.x),std::abs(p.y),std::abs(p.z)})>.501f)
                            throw std::runtime_error("Unexpected Synty post geometry");
                    }
                } else continue;
            } else if(index==0) {
                // Reuse a complete fastener and upright from SM_Env_Bridge_01.
                // The prefab's single broad platform hides the gaps between
                // boards and the fixed piers do not follow the sagging deck.
                if(i>=420 && i<433) {
                    part=&parts.bolt;
                    for(auto &p:triangle) {
                        // Point the capped end up and centre the shank.
                        p={(p.y-.35757f)/.085604f,-(p.x+3.3769f)/.0267f,(p.z+1.86157f)/.08446f};
                        if(std::max({std::abs(p.x),std::abs(p.y),std::abs(p.z)})>.501f)
                            throw std::runtime_error("Unexpected Synty bridge fastener");
                    }
                } else if(i>=673 && i<685) {
                    part=&parts.upright;
                    for(auto &p:triangle) {
                        if(p.y<.47f || p.y>1.82f)
                            throw std::runtime_error("Unexpected Synty bridge timber");
                        // Level the cut end so the endpoint lamps sit flush.
                        p={(p.x+3.22206f)/.13686f,p.y>1.f?.5f:-.5f,(p.z-1.98902f)/.10744f};
                        if(std::max(std::abs(p.x),std::abs(p.z))>.501f)
                            throw std::runtime_error("Unexpected Synty bridge timber");
                    }
                } else continue;
            } else {
                part=&parts.chute;
                for(auto &p:triangle) {
                    const float t=(p.y+1.45f)/2.9f;
                    p={C::Offset+p.x*1.66f,crossing.height(C::East)*(1-t)-p.z-.25f,C::Ledge+C::Run*t};
                }
            }
            part->add(triangle[0],triangle[1],triangle[2],tint);
        }
        ++index;
    }
    if(parts.tread.triangles.size()!=20 || parts.post.triangles.size()!=40)
        throw std::runtime_error("Incomplete Synty staircase");
    if(parts.bolt.triangles.size()!=13 || parts.upright.triangles.size()!=12)
        throw std::runtime_error("Incomplete Synty bridge");
    return parts;
}

// main.js buildTrestle() and lookout(). All sections point downhill in
// local +Z, then rotate onto the actual stair approach in the survey.
inline Section approach(const Parts &parts,const C &crossing,const C::Rise *rise,bool slide=false) {
    const bool temple=rise && rise->kind==9;
    const float h=rise?rise->profile.height:crossing.height(slide?C::East:C::West);
    const float lip=rise?C::Rise::Lip:C::Ledge,run=rise?C::Rise::Run:C::Run;
    const float half=rise?C::Rise::HalfWidth:1.62f;
    const float length=std::hypot(h,run),s=h/length,c=run/length;
    auto world=[&](Vector3 p){
        if(rise)return rise->world(p.x,p.y,p.z);
        return slide ? Vector3{C::Offset+p.x,p.y,p.z}:Vector3{-C::Offset-p.x,p.y,-p.z};
    };
    Section result;
    auto timber=[&](const Section &piece,Color color,Vector3 centre,Vector3 size,bool incline=false) {
        auto fit=[&](Vector3 q) {
            Vector3 p{q.x*size.x,q.y*size.y,q.z*size.z};
            if(incline) {
                // Rotate a long board onto the slope, preserving winding.
                p={-q.z*size.x,c*p.y-s*q.x*size.z,s*p.y+c*q.x*size.z};
            }
            return world(add(centre,p));
        };
        for(const auto &f:piece.triangles)
            result.add(fit(f[0]),fit(f[1]),fit(f[2]),color);
    };
    const Color oak{102,52,37,255},pine=rise?Color{191,118,63,255}:Color{188,112,55,255};
    if(slide) {
        for(int k=-3;k<=3;++k)
            timber(parts.tread,k%2?pine:Color{176,99,48,255},{k*.45f,h*.5f-.09f,lip+run*.5f},
                   {.44f,.17f,length+.12f},true);
        for(int j=0;j<3;++j)for(int side:{-1,1}) {
            // Centre each raised chevron on the inclined boards.
            auto mark=[&](Vector3 q){
                const float ca=std::cos(.6f),sa=side*std::sin(.6f);
                const float u=q.x*.86f,v=q.y*.04f,w=q.z*.16f;
                const float z=w*ca-u*sa;
                return world({side*.34f+u*ca+w*sa,h*(.78f-.24f*j)+.05f+c*v-s*z,
                              lip+run*(.22f+.24f*j)+s*v+c*z});
            };
            for(const auto &f:parts.tread.triangles)
                result.add(mark(f[0]),mark(f[1]),mark(f[2]),{255,207,110,255});
        }
    } else {
        const int steps=rise?CanyonFooting::LookoutSteps:CanyonFooting::WestSteps;
        if(rise)timber(parts.tread,oak,{0,h-.045f,7.88f},{half*2,.15f,.68f});
        for(int j=0;j<steps;++j) {
            const float top=h*(1-float(j)/steps);
            const Color paint=temple?(j%2?Color{228,158,98,255}:Color{208,139,83,255}):
                rise?(j%2?pine:Color{169,88,50,255}):(j%3?pine:Color{159,84,42,255});
            timber(parts.tread,paint,{0,temple?top*.5f:top-(rise?.09f:.11f),lip+(j+.5f)*run/steps},
                   {rise?half*2:3.22f,temple?top:rise?.18f:.21f,rise?run/steps-.005f:.33f});
        }
    }
    for(int side:{-1,1}) {
        const float x=side*half;
        const int intervals=rise?2:3;
        for(int i=0;i<=intervals;++i) {
            const float t=float(i)/intervals,y=h*(1-t),z=lip+t*run;
            if(rise)timber(parts.post,oak,{x,y+.36f,z},{.2f,1.33f,.2f});
            else {
                timber(parts.post,oak,{x,(y+.93f)*.5f,z},{.18f,y+1.12f,.18f});
                timber(parts.tread,{56,34,42,255},{x,y+.82f,z},{.21f,.11f,.21f});
            }
        }
        for(float offset:{rise?-.22f:-.23f,rise?.84f:.8f})
            timber(parts.tread,rise&&offset>0?pine:oak,{x,h*.5f+offset,lip+run*.5f},
                   {.17f,offset<0?.34f:rise?.14f:.15f,length+(rise?0:.11f)},true);
    }
    return result;
}
inline Parts load(const std::filesystem::path &file,const C &crossing,uint64_t seed) {
    auto parts=loadPieces(file,crossing);
    parts.deck=trestle(parts,crossing,seed);
    parts.stairs=approach(parts,crossing,nullptr);
    auto slide=approach(parts,crossing,nullptr,true);
    for(size_t i=0;i<slide.triangles.size();++i) {
        const auto &f=slide.triangles[i];
        parts.chute.add(f[0],f[1],f[2],slide.colors[i]);
    }
    return parts;
}
} // namespace dw::crossingArt
