#pragma once
#include "render/CanyonRoomEdge.hpp"
#include "render/CanyonRiverPlants.hpp"

namespace dw {
// A shallow, walkable spring. Local +Z follows the water into the clearing.
// The pool is drawn over the flat floor and has no simulation depth field.
struct CanyonOasis {
    int room;
    Vector3 foot;
    float yaw, scale;

    Vector3 local(float x,float z) const {
        return add(foot,rotateY({x*scale,0,z*scale},yaw));
    }

    bool fits(const CanyonRoomEdge &rim,std::span<const Box> occupied) const {
        const auto &v=rim.view;
        for(float x:{0.f,-.8f,.8f,-1.7f,1.7f}) {
            auto height=[&](float z) {
                const auto p=local(x,z);
                return v.height(p.x,p.z);
            };
            // Bury the lip in stone and keep the splash clear of the slope.
            if (v.insideSurvey(local(x,-.25f)) || height(-1.25f)<1.9f*scale ||
                height(-.6f)<.55f*scale || height(.64f)>.5f*scale ||
                std::abs(height(1.15f))>.04f) return false;
        }
        for(float z:{.05f,1.55f,3.05f}) for(float x:{0.f,-1.55f,1.55f,-2.95f,2.95f}) {
            if (z>3 && std::abs(x)>2) continue;
            const auto p=local(x,z);
            if (!rim.clear(room,p,1.24f*scale,occupied)) return false;
            if (z>1 && (std::abs(v.height(p.x,p.z))>.04f || !v.insideSurvey(p))) return false;
        }
        // Ground outside the encounter rectangle can be sandy too. Check
        // the actual player footprint on the walk in from the dry bank.
        for(float z:{1.35f,1.95f,2.55f,3.15f,3.75f}) {
            const auto p=add(local(0,z),{0,.85f,0});
            if (rim.arena.roomAt(p)!=room || rim.arena.blocked(p,.48f)) return false;
        }
        return true;
    }

    static std::optional<CanyonOasis> plan(const CanyonRoomEdge &rim,std::span<const Box> occupied,
                                           int cactusRoom,int basinRoom,int collapseRoom) {
        return rim.find<CanyonOasis>(occupied,{cactusRoom,basinRoom,collapseRoom},0x535052494e47ULL);
    }

    // Radial coordinates feed the existing shallow-water and damp sand shader.
    // The asymmetric bank and the planting groups follow the same contour.
    Vector3 bank(float angle,float radius=1) const {
        const float k=radius*(1+.085f*std::sin(3*angle+.4f)+.065f*std::sin(5*angle-1.6f)
                              +.032f*std::sin(9*angle));
        return local(3.12f*k*std::cos(angle),1.57f+2.01f*k*std::sin(angle));
    }

    void pool(CanyonCrossing::Section &water,std::vector<RiverPoint> &path) const {
        constexpr int edges=32;
        // The sand sits at -0.05. Set the surface just above it to
        // prevent the edge of the damp sand casting a visible outline.
        const Vector3 surface{0,-.045f,0};
        const auto centre=add(local(0,1.57f),surface);
        auto edge=[&](int i){return add(bank(2*Pi*(i%edges)/edges,1.23f),surface);};
        for(int i=0;i<edges;++i) water.add(centre,edge(i+1),edge(i),WHITE);
        // Keep the entire swept highlight, including its half length, inside the pool.
        for(auto row:{Vector2{.31f,1.f},Vector2{1.35f,2.39f},Vector2{2.15f,2.19f},
                      Vector2{2.7f,1.57f},Vector2{3.08f,.48f}})
            path.push_back({add(local(0,row.x),surface),row.y*scale,(row.x-.31f)*scale});
    }

    static bool replaceable(const WesternPlacement &p) {
        return p.decorationRoom>=0 && p.bounds.min.y<.3f &&
               (isVegetation(p.asset) || p.asset==WesternAsset::RockA || p.asset==WesternAsset::RockB);
    }

    // Only dry ground cover in the water gives way. Keep its threshold
    // and position and mask the branches belonging to each scrub root.
    void clearPool(std::span<WesternPlacement> placements) const {
        bool hidden=false;
        int parent=-1;
        for(auto &p:placements) {
            if(!isCrown(p.asset)) {
                hidden=false;
                parent=p.decorationRoom;
                if(!replaceable(p)) continue;
                const auto centre=mul(add(p.bounds.min,p.bounds.max),.5f);
                const auto q=rotateY(sub(centre,foot),-yaw);
                const float x=q.x/scale,z=q.z/scale;
                hidden=std::hypot(x/3.12f,(z-1.57f)/2.01f)<1.22f ||
                       (std::abs(x)<2.65f && z> -1.5f && z<1.6f);
            }
            if(hidden && p.decorationRoom==parent) p.hiddenByTerrain=true;
        }
    }

    void grow(const CanyonRoomEdge &rim,const WesternScene &scene,std::span<const Box> occupied,
              std::vector<WesternPlacement> &plants) const {
        Random rng(rim.arena.visualSeed ^ 0x5245454453ULL ^ uint64_t(room));
        CanyonRiverPlants vegetation(rim.arena,rim.view,scene,plants);
        using Asset=WesternAsset;
        for(float a:{-.16f,.16f,.62f,2.18f,2.78f,3.11f}) {
            const auto root=bank(a,1.07f);
            bool shrub=false;
            for (int i=0;i<10;++i) {
                const auto p=add(root,rotateY({rng.real(-.68f,.68f)*scale,0,rng.real(-.35f,.48f)*scale},yaw));
                const bool leader=!shrub && i<4;
                const auto asset=leader ? Asset::Bush : i%3 ? Asset::DesertGrass : Asset::GrassB;
                const auto box=scene.assetBounds(asset);
                const auto size=sub(box.max,box.min);
                const float height=(leader ? .73f : rng.real(.26f,.63f))*scale;
                const float factor=height/size.y;
                const float r=leader ? .95f*scale : .5f*factor*std::hypot(size.x,size.z);
                if (std::abs(rim.view.height(p.x,p.z))>.04f || !rim.view.supports(p,.14f,.04f) ||
                    !rim.clear(room,p,r,occupied)) continue;
                const float turn=rng.real(0,2*Pi);
                const float c=std::abs(std::cos(turn)),s=std::abs(std::sin(turn));
                const auto pad=mul({size.x*c+size.z*s,0,size.z*c+size.x*s},.5f*factor);
                const auto base=add(p,{0,-.06f,0});
                const int threshold=1+int(rng.bounded(i<4 ? 90 : 320));
                plants.push_back({asset,{sub(base,pad),add(add(base,pad),{0,height,0})},
                                  turn,true,room,factor,threshold});
                if (leader) {
                    plants.back().contact=CanyonContact::scenery(p,2.1f*r);
                    vegetation.foliage(room,p,height/1.35f,uint32_t(rng.next()),threshold);
                    shrub=true;
                }
            }
        }
    }
};
} // namespace dw
