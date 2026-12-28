#pragma once
#include "world/CanyonAppearance.hpp"
#include "world/Dungeon.hpp"
#include <algorithm>
#include <map>
#include <memory>

namespace dw { class Simulation; }
namespace dw::highRoutes {
using C=CanyonCrossing;
constexpr float halfDeck=1.8f, pad=2.4f;
enum class Design { Offset, Turn, Trestle, Short, Multi };
struct Route {
    int from, to;
    Vector3 a, b, forward, right;
    float length, lift=0, score=0, rock=0;
    int lower=-1, trail=-1;
    float fraction(float x) const {
        return std::clamp((x-pad)/(length-2*pad),0.f,1.f);
    }
    Vector3 point(float x,float z=0,float dy=0) const {
        const float t=fraction(x);
        auto p=add(a,add(mul(forward,x),mul(right,z)));
        p.y=std::lerp(a.y,b.y,t)+4*lift*t*(1-t)+dy;
        return p;
    }
    float along(Vector3 p) const {return dot(sub(p,a),forward);}
    float across(Vector3 p) const {return dot(sub(p,a),right);}
    float distance(Vector3 p) const {
        return planarDistance(point(std::clamp(along(p),0.f,length)),p);
    }
};
struct Link {
    std::vector<Route> parts;
    Design design=Design::Offset;
    int passage=-1;
    std::vector<Vector3> seats;
    float value;
    float length() const {
        float total=0;
        for(auto& run:parts)total+=run.length;
        return total+float(seats.size())*4.76f;
    }
    const Route& end(int side) const {return side?parts.back():parts.front();}
    Vector3 endpoint(int side) const {return side?parts.back().b:parts.front().a;}
    Vector3 outward(int side) const {return side?mul(parts.back().forward,-1):parts.front().forward;}
    Vector3 landing(int side,float depth=2)const{
        auto p=sub(endpoint(side),mul(outward(side),depth));
        p.y+=.805f;
        return p;
    }
    int from() const {return parts.front().from;}
    int to() const {return parts.front().to;}
};
struct Terrace {
    int id;
    Vector3 origin;
    C::Profile shape;
    std::vector<Vector3> exits;
    static constexpr float run=7.6f;
    float rim(Vector3 p)const{return float(shape.distance(p.x-origin.x,p.z-origin.z));}
    float road(Vector3 p)const{
        float best=100;
        auto v=horizontal(sub(p,origin));
        for(auto dir:exits)
            best=std::min(best,planarDistance(v,mul(dir,std::max(0.f,dot(v,dir)))));
        return best;
    }
    float flare(Vector3 p)const{
        float t=std::clamp((road(p)-2.35f)/3.3f,0.f,1.f);
        return 1-t*t*(3-2*t);
    }
    Vector3 at(size_t i)const{
        auto q=shape.rim[i];
        return add(origin,{float(q.x),shape.height,float(q.y)});
    }
    Vector3 foot(size_t i)const{
        auto p=at(i);
        return add({p.x,0,p.z},mul(unit(horizontal(sub(p,origin))),.85f+(run-.85f)*flare(p)));
    }
};
struct Boulder {Vector3 p;float r,yaw;};
struct Solid {Vector3 p;float radius,height;};
struct SurveyInputs {
    // Restore the original survey after objects have been picked up or destroyed.
    std::vector<Vector3> occupants;
    std::vector<Box> cover;
};
struct Contours;
struct Surface {
    std::vector<Terrace> sites;
    std::vector<Link> links;
    std::vector<Solid> props;
    std::vector<Boulder> talus;
    std::shared_ptr<Contours> contours;
    PlateauOptions options;
    SurveyInputs inputs;
    std::unique_ptr<CanyonAppearance> bare;
    int originalPassages=0;
    bool lifted(int id)const{
        return std::any_of(sites.begin(),sites.end(),[&](auto& t){return t.id==id;});
    }
    const Link* link(int passage)const{
        int i=passage-originalPassages;
        return i>=0&&i<int(links.size())?&links[i]:nullptr;
    }
    // A lower trail and the planks above it have independent walk surfaces.
    std::optional<float> deck(Vector3 p,float margin=0)const;
    bool onDeck(Vector3 p,float margin=0)const;
    float ground(Vector3 p)const;
    bool bank(Vector3 p,float radius,Vector3* normal=nullptr)const;
    bool blocked(Vector3 p,float radius)const;
    SegmentHit trace(Vector3 from,Vector3 to,float radius)const;
    bool nearTimber(Vector3 p,float radius,float top=100)const;
    bool inLanding(int room,Vector3 p,float slack)const;
    bool hasSolid(Vector3 p)const;
    float weathered(const CanyonAppearance&,Vector3 p)const;
    CanyonAppearance paint(const Arena&,const CanyonAppearance&)const;
};
inline const Surface* get(const Arena& a){
    auto* m=a.canyon?a.canyon->basin():nullptr;
    return m&&m->crossing?m->crossing->highRoutes.get():nullptr;
}
void attach(Arena&,std::shared_ptr<const Surface>);
inline float extent(const Arena& a,int id){
    auto d=sub(a.rooms[id].bounds.max,a.rooms[id].center);
    return std::max(d.x,d.z);
}
std::vector<Terrace> select(const Arena&,const PlateauOptions&);
void chooseLinks(const Arena&,Surface&,const PlateauOptions&);
void generate(Simulation&);
void restore(Arena&,const PlateauOptions&,SurveyInputs);
}
