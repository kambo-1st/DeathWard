#pragma once
#include "world/CanyonAppearance.hpp"
#include "world/CanyonCliff.hpp"

namespace dw::crossingArt {
// Dust Devils 89e8fa1, river.js. Distances use the native channel's arc
// length. All animated vertices are evaluated from the same scene clock.
struct RiverMotion {
    struct Glint {
        float start, z, length, width, yaw;
        int index;
        Color color;
        float speed() const { return 2.1f-.065f*z*z+1.5f*yaw; }
        float offset(double time,float span) const {
            return float(std::fmod(start+speed()*time,span));
        }
        float extent(double time,float along,float span) const {
            return length*std::min({1.f,along,span-along})*float(.9+.15*std::sin(time*3+index));
        }
    };
    struct Foam {
        Vector3 centre;
        Color color;
        std::vector<CanyonCrossing::Triangle> faces;
    };
    struct Streak { float height,z; };
    struct Frame { Vector3 centre,forward; float width; };
    struct Reach { Box bounds; bool visible=true; };
    static constexpr float ReachLength=8;
    std::vector<Reach> reaches;
    std::vector<Glint> glints;
    std::vector<Foam> foam;
    std::vector<Streak> streaks;
    std::vector<Vector3> tangents;
    bool reverse=false;

    void prepare(const CanyonAppearance &mesh) {
        *this={};
        const auto &field=mesh.surface;
        const auto &course=field.river;
        const auto &ford=*mesh.ford;
        const float source=field.riverSample(ford.fall).along;
        // A side inlet feeds the reach towards the bridge. Interior falls
        // can be at either end of the generated three-room channel.
        reverse=source>field.riverSample(ford.centre).along;
        float maxWidth=0;
        for(size_t i=0;i<course.size();++i) {
            const auto &a=course[i?i-1:0],&b=course[std::min(i+1,course.size()-1)];
            tangents.push_back(unit(sub(b.position,a.position)));
            maxWidth=std::max(maxWidth,course[i].width);
        }
        // Half a reach along the path bounds its chord, even on a hairpin.
        // Include both banks and the longest possible corner of a highlight.
        const float radius=ReachLength*.5f+maxWidth+1.2f;
        const Vector3 pad{radius,.1f,radius};
        for(float d=0;d<course.back().along;d+=ReachLength) {
            const auto p=frame(course,std::min(d+ReachLength*.5f,course.back().along)).centre;
            reaches.push_back({{sub(p,pad),add(p,pad)}});
        }
    }
    template<class Visible>
    bool select(Visible visible) {
        bool changed=false;
        for(auto &reach:reaches) {
            const bool show=visible(reach.bounds);
            changed|=show!=reach.visible;
            reach.visible=show;
        }
        return changed;
    }
    Frame frame(const std::vector<RiverPoint> &course,float along) const {
        auto b=std::lower_bound(course.begin()+1,course.end(),along,
                                [](const RiverPoint &a,float d){return a.along<d;});
        const auto &a=b[-1];
        const float t=(along-a.along)/(b->along-a.along);
        const size_t k=size_t(b-course.begin());
        // Interpolate the bank direction too, so glints never jump sideways
        // at a polyline joint on the outside of a bend.
        auto lerp=[t](Vector3 x,Vector3 y){return add(x,mul(sub(y,x),t));};
        return {lerp(a.position,b->position),unit(lerp(tangents[k-1],tangents[k])),
                std::lerp(a.width,b->width,t)};
    }
    template<class Emit>
    void pose(const CanyonAppearance &mesh,double time,Emit emit) const {
        const auto &ford=*mesh.ford;
        const auto &course=mesh.surface.river;
        const float span=course.back().along;
        const auto quad=[&](Vector3 p,Vector3 dx,Vector3 dz,Color color) {
            auto a=sub(p,dx),b=add(p,dx);
            emit(sub(a,dz),add(a,dz),add(b,dz),color);
            emit(sub(a,dz),add(b,dz),sub(b,dz),color);
        };
        for(const auto &g:glints) {
            const float along=g.offset(time,span);
            const float arc=reverse?span-along:along;
            const size_t k=std::min(size_t(arc/ReachLength),reaches.size()-1);
            if(!reaches[k].visible) {
                // Leave two degenerate triangles in this glint's fixed colour slots.
                quad({},{},{},g.color);
                continue;
            }
            const auto [centre,dir,width]=frame(course,arc);
            const Vector3 side{-dir.z,0,dir.x};
            auto p=add(centre,mul(side,g.z*width/4.2f));
            p.y=CanyonTerrain::WaterLevel+.012f;
            float size=g.extent(time,along,span);
            const auto local=sub(p,ford.centre);
            if(std::abs(dot(local,ford.across))<ford.halfSpan+.5f)
                size*=std::clamp(std::abs(dot(local,ford.tangent()))-2.45f,0.f,1.f);
            size*=std::clamp(planarDistance(p,ford.fall)-1.9f*ford.fallWidth,0.f,1.f);
            size*=std::clamp((CanyonTerrain::WaterLevel-mesh.height(p.x,p.z))/.09f,0.f,1.f);
            const float c=std::cos(g.yaw),s=std::sin(g.yaw);
            quad(p,mul(sub(mul(dir,c),mul(side,s)),size*.5f),
                   mul(add(mul(dir,s),mul(side,c)),g.width*.5f),g.color);
        }
        const Vector3 side{-ford.flow.z,0,ford.flow.x};
        const float slope=std::tan(.15f);
        for(size_t i=0;i<streaks.size();++i) {
            const auto &strip=streaks[i];
            const float phase=float(std::fmod(time*1.65+i*.618,1.));
            const float y=strip.height*(1-phase);
            auto centre=add(ford.fall,mul(side,strip.z*ford.fallWidth));
            centre=add(centre,mul(ford.flow,.32f+(strip.height*.5f-y)*slope));
            centre.y=CanyonTerrain::WaterLevel+y;
            const auto up=add(Vector3{0,1,0},mul(ford.flow,-slope));
            quad(centre,mul(side,.065f*ford.fallWidth),mul(up,.43f*std::sin(Pi*phase)),cliffPalette(0xcaffef));
        }
        for(size_t k=0;k<foam.size();++k) {
            const auto &part=foam[k];
            const int j=int(k%4),i=int(k/4)-5;
            const float lift=float(std::sin(time*(6+j)+i*4+j));
            auto at=[&](Vector3 offset) {
                offset.y=offset.y*(1+.22f*lift)+.07f*lift;
                return add(part.centre,offset);
            };
            for(const auto &f:part.faces)emit(at(f[0]),at(f[1]),at(f[2]),part.color);
        }
    }
};
} // namespace dw::crossingArt
