#pragma once
#include "render/CanyonHomestead.hpp"
#include "render/CanyonRoomEdge.hpp"

namespace dw {
// A boarded shop and the last section of fence beside a dry well. Both
// live on the existing shelf outside the movement boundary. No cut or fill.
struct CanyonSettlement {
    int room;
    Vector3 foot;
    float yaw, scale;
    Vector3 shop{}, well{};

    Vector3 local(float x, float z) const {
        return add(foot,rotateY({x*scale,0,z*scale},yaw));
    }

    bool fits(const CanyonRoomEdge &rim,std::span<const Box> occupied) {
        const auto &v=rim.view;
        if(!v.insideSurvey(local(0,.68f)) || v.insideSurvey(foot))return false;
        const auto approach=add(local(0,2.4f),{0,.85f,0});
        if(rim.arena.roomAt(approach)!=room || rim.arena.blocked(approach,.48f)) return false;
        scale*=.86f;
        for(float x:{0.f,2.f,-2.f,4.f,-4.f})
            if(!rim.clear(room,local(x,0),1.08f*scale,{}))return false;

        // A little scree can sit between the old footings. Keep trees,
        // standing rock and dormant tall vegetation out of the structures.
        auto clear=[&](Vector3 p,float height,float width,float depth) {
            for(const auto &b:occupied) {
                if(b.max.y<height+.28f)continue;
                const auto centre=mul(add(b.min,b.max),.5f);
                const auto delta=rotateY(sub(centre,p),-yaw);
                const auto pad=planarDistance(centre,b.max)+.05f;
                if(std::abs(delta.x)<width*scale+pad && std::abs(delta.z)<depth*scale+pad)return false;
            }
            return true;
        };
        auto ground=[&](Vector3 p) {
            const float h=v.height(p.x,p.z);
            if(h<1.6f || h>4.95f || v.nearWater(p) || v.insideSurvey(p))return -1.f;
            for(const auto &site:rim.vistas)if(site.covers(p))return -1.f;
            return h;
        };
        // Include both ends of every porch joist and the rear sill.
        // Leave the lowest ends of the 0.67 m posts buried in the rock.
        for(float depth:{4.8f,5.4f,6.f,6.6f,7.2f,2.f}) {
            const float z=-depth/scale;
            shop=local(2.5f,z);
            const float floor=ground(shop);
            if(floor<0 || !clear(shop,floor,2.6f,2.f))continue;
            float low=floor, high=floor;
            bool flat=true;
            for(int j:{4,-4,0,2,-2,3,-3,1,-1}) {
                for(int i=-5;i<=5;++i) {
                    const float h=ground(local(2.5f+.52f*i,z+.49f*j));
                    low=std::min(low,h);
                    high=std::max(high,h);
                    if(high-low>.53f*scale) {flat=false;break;}
                }
                if(!flat)break;
            }
            if(!flat)continue;
            shop.y=high+.025f*scale;

            // The shallower well needs a separate, level stone seat.
            for(float forward:{.42f,1.f,-.35f,1.55f,-1.f}) {
                const float front=z+forward;
                well=local(-1.85f,front);
                low=high=ground(well);
                if(low<0 || std::abs(low-floor)>.53f*scale || !clear(well,low,1.06f,1.06f))continue;
                for(int i=0;i<12;++i) {
                    const auto p=add(well,rotateY({scale,0,0},i*Pi/6));
                    const float h=ground(p);
                    low=std::min(low,h);
                    high=std::max(high,h);
                }
                if(high-low>.22f*scale)continue;
                well.y=low-.035f*scale;
                bool fence=true;
                for(int i=0;i<=7;++i) {
                    const auto p=local(-2.97f-.44f*i,front-.58f-.07f*i);
                    const float h=ground(p);
                    if(h<well.y-.12f*scale || h>well.y+.41f*scale || !clear(p,h,.17f,.17f)) {
                        fence=false;
                        break;
                    }
                }
                if(fence)return true;
            }
        }
        return false;
    }

    using Library=std::array<CanyonCrossing::Section,2>;
    static Library load(const std::filesystem::path &path) {
        Library library;
        constexpr const char *names[]={"storefront","well"};
        CanyonHomestead::readParts(path,library,names);
        return library;
    }

    CanyonCrossing::Section mesh(const Library &library) const {
        CanyonCrossing::Section out;
        for (size_t j=0;j<library.size();++j) {
            const auto &part=library[j];
            auto at=[&](Vector3 p){return add(j==0 ? shop : well,rotateY(mul(p,scale),yaw));};
            for(size_t i=0;i<part.triangles.size();++i) {
                const auto &[a,b,c]=part.triangles[i];
                out.add(at(a),at(b),at(c),part.colors[i],1.22f);
            }
        }
        return out;
    }
};
} // namespace dw
