#include "world/plateau/Surface.hpp"
#pragma once
#include "world/CanyonAppearance.hpp"
#include "world/Dungeon.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <vector>

// Move the existing stratified canyon hillside toward a raised site. All
// elevations, source facets, material assignments and mesa geometry survive.
namespace dw::cliffReach {
using C=CanyonCrossing;
inline float ease(float a,float b,float x) {
    const float t=std::clamp((x-a)/(b-a),0.f,1.f);
    return t*t*(3-2*t);
}
struct Site {
    const C::Profile &profile;
    const C::Rise *rise;
    Vector3 origin,center;
    float halfX,halfZ;
    std::vector<CanyonAppearance::Clearing> openings;
    Site(const C::Profile &p,const C::Rise *r,Vector3 root,const CanyonAppearance &ground)
        :profile(p),rise(r),origin(root) {
        float l=100,t=l,b=-l,h=b;
        for(auto v:p.rim){
            auto q=r?r->world(float(v.x),0,float(v.y)):add(root,{float(v.x),0,float(v.y)});
            l=std::min(l,q.x);t=std::min(t,q.z);
            b=std::max(b,q.x);h=std::max(h,q.z);
        }
        center={(l+b)*.5f,0,(t+h)*.5f};
        halfX=.5f*(b-l);halfZ=.5f*(h-t);
        for(auto s:ground.clearings)
            if(std::abs(s.x-center.x)<s.w+halfX+12 && std::abs(s.z-center.z)<s.h+halfZ+12)
                openings.push_back(s);
    }
    bool near(Vector3 p)const {
        return std::abs(p.x-center.x)<halfX+9 && std::abs(p.z-center.z)<halfZ+9;
    }
    float distance(Vector3 p)const {
        const auto q=rise?rise->local(p):sub(p,origin);
        return float(profile.distance(q.x,q.z));
    }
    float clearance(Vector3 p)const {
        double nearest=6;
        for(const auto &s:openings) {
            double x=p.x-s.x,z=p.z-s.z;
            if(std::abs(x)>s.w+6 || std::abs(z)>s.h+6)continue;
            nearest=std::min(nearest,s.w==s.h?std::sqrt(x*x+z*z)-s.w:
                (std::sqrt(x*x/(s.w*s.w)+z*z/(s.h*s.h))-1)*std::min(s.w,s.h));
        }
        return float(nearest);
    }
    Vector3 inward(Vector3 p)const {
        const float x=(center.x-p.x)/halfX,z=(center.z-p.z)/halfZ;
        return unit({x*(.2f+x*x),0,z*(.2f+z*z)});
    }
    Vector3 drag(Vector3 p,float d,const CanyonAppearance &ground)const {
        if(d>8.5f || d<=-1.6f || ground.nearWater(p))return p;
        // A whole river cell stays fixed, plus a dry margin for relaxed
        // neighbouring faces. Gradually restore movement away from the bank.
        float bank=1;
        if(!ground.waterCells.empty()) {
            const auto &g=ground.surface;
            const int cx=int(std::floor((p.x-g.x)/g.step)),cz=int(std::floor((p.z-g.z)/g.step));
            float dry=7;
            for(int j=std::max(0,cz-6);j<=std::min(cz+6,g.depth-2);++j)
                for(int i=std::max(0,cx-6);i<=std::min(cx+6,g.width-2);++i){
                    if(!ground.waterCells[j*(g.width-1)+i])continue;
                    float x=std::max(0.f,std::abs(g.x+(i+.5f)*g.step-p.x)-g.step*.5f);
                    float z=std::max(0.f,std::abs(g.z+(j+.5f)*g.step-p.z)-g.step*.5f);
                    dry=std::min(dry,std::hypot(x,z));
                }
            bank=ease(1.05f,6.85f,dry);
            if(bank==0)return p;
        }
        // Preserve the toes of exposed cliffs beside low clearings and
        // through roads. Only pull stone from continuous backing ridges.
        auto inwardAxis=inward(p);
        const auto outer=sub(p,mul(inwardAxis,std::max(0.f,3.8f-d)));
        const float support=ease(.45f,4.6f,clearance(outer));
        if(support==0)return p;
        Vector3 q=p;
        // Limit the toe and the high wall on one continuous slope. This keeps
        // interpolated cliff edges away from the playable top.
        const float limit=std::clamp(.405f+.71f*(p.y-profile.height),-1.6f,.72f);
        const float reach=bank*support*(3.64f-1.25f*ease(profile.height+.2f,profile.height+1.75f,p.y));
        const float span=reach*(1-ease(3.35f,8.5f,d));
        for(int i=0;i<10;++i){
            const float stride=.1f*span*ease(limit,limit+.84f,d)*ease(.2f,2.55f,clearance(q));
            if(stride<.0001f) break;
            auto next=add(q,mul(inward(q),stride));
            if(ground.nearWater(next))break;
            if(ground.crossing->highRoutes&&ground.crossing->highRoutes->nearTimber(next,1.05f))break;
            float after=distance(next);
            if(after>=d)break;
            d=after;q=next;
        }
        return q;
    }
};
inline void extend(const Arena &arena,CanyonAppearance &out) {
    if(!arena.isCanyonFloor() || arena.roomCount()<=5 || !out.crossing)return;
    const auto &crossing=*out.crossing;
    std::vector<Site> sites;
    for(int j=0;j<2;++j)sites.emplace_back(crossing.sides[j],nullptr,Vector3{j?C::Offset:-C::Offset,0,0},out);
    for(const auto &r:crossing.rises)sites.emplace_back(r.profile,&r,r.origin,out);
    auto transform=[&](Vector3 p){
        const Site *best=nullptr;
        float nearest=100;
        for(const auto &s:sites) {
            if(!s.near(p))continue;
            auto d=s.distance(p);
            if(d<nearest){nearest=d;best=&s;}
        }
        if(!best)return p;
        if(crossing.highRoutes&&crossing.highRoutes->nearTimber(p,.9f))return p;
        return best->drag(p,nearest,out);
    };
    // Work on shared nodes. The existing faces include very thin strata and
    // must keep their orientation when a buttress bends around a corner.
    struct Node { Vector3 p; bool active; std::vector<size_t> incident; };
    struct Face {
        Node *a,*b,*c;
        float minArea;
        bool queued=false;
        bool unfold()const {
            const auto v=sub(b->p,a->p),w=sub(c->p,a->p);
            const float area=v.z*w.x-v.x*w.z;
            if(area>=minArea-.000012f)return false;
            Vector3 gb{-w.z,0,w.x},gc{v.z,0,-v.x},ga=mul(add(gb,gc),-1.f);
            if(!a->active)ga={};
            if(!b->active)gb={};
            if(!c->active)gc={};
            const float k=(minArea-area)/std::max(1.e-10f,dot(ga,ga)+dot(gb,gb)+dot(gc,gc));
            a->p=add(a->p,mul(ga,k)); b->p=add(b->p,mul(gb,k)); c->p=add(c->p,mul(gc,k));
            return true;
        }
    };
    using Key=std::array<float,3>;
    std::map<Key,Node> nodes;
    std::vector<Face> constraints;
    std::vector<std::pair<Vector3*,Node*>> corners;
    auto node=[&](Vector3 &p) {
        auto [it,inserted]=nodes.try_emplace(Key{p.x,p.z,p.y});
        auto &n=it->second;
        if(inserted){
            n.p=transform(p);
            n.active=n.p.x!=p.x || n.p.z!=p.z;
        }
        corners.emplace_back(&p,&n);
        return &n;
    };
    auto bind=[&](auto &v) {
        bool local=false;
        for(const auto &site:sites)if(site.near(v[0])||site.near(v[1])||site.near(v[2])){local=true;break;}
        if(!local)return;
        auto a=node(v[0]),b=node(v[1]),c=node(v[2]);
        if(!a->active&&!b->active&&!c->active)return;
        const auto u=sub(v[1],v[0]),w=sub(v[2],v[0]);
        float area=u.z*w.x-u.x*w.z;
        if(area<=1.e-8f)return;
        for(auto n:{a,b,c})if(n->active)n->incident.push_back(constraints.size());
        constraints.push_back({a,b,c,.18f*area});
    };
    for(auto &f:out.triangles)bind(f.vertices);
    for(auto &s:out.shelves)bind(s.vertices);
    // Revisit only adjoining faces of nodes that actually moved.
    std::vector<size_t> todo,next;
    for(size_t i=0;i<constraints.size();++i)todo.push_back(i);
    // Bound the work on nearly collinear facets at large world coordinates.
    constexpr int maxPasses=7200;
    for(int pass=0;!todo.empty() && pass<maxPasses;++pass) {
        next.clear();
        for(size_t i:todo) {
            auto &f=constraints[i];
            if(!f.unfold())continue;
            for(auto n:{f.a,f.b,f.c})for(auto j:n->incident)if(!constraints[j].queued) {
                next.push_back(j);
                constraints[j].queued=true;
            }
        }
        todo.swap(next);
        for(auto j:todo)constraints[j].queued=false;
    }
    for(auto [p,n]:corners)*p=n->p;
    out.indexFacets();
    for(auto &d:out.decorations) {
        if(d.excluded!=CanyonDecoration::Exclusion::None || d.zone==CanyonZone::Floor)continue;
        auto p=transform(d.position);
        if(p.x==d.position.x&&p.z==d.position.z)continue;
        p.y=out.height(p.x,p.z);
        d.position=p;
    }
}
} // namespace dw::cliffReach
