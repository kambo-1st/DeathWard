#include "world/CanyonCanoe.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/Dungeon.hpp"
#include <algorithm>

namespace dw {
namespace {
template<class Point, class Distance>
Vector3 sample(const std::vector<Point> &points,float metres,Distance along) {
    auto next=std::lower_bound(points.begin(),points.end(),metres,[&](const Point &p,float d){return along(p)<d;});
    if(next==points.begin())return points.front().position;
    if(next==points.end())return points.back().position;
    const auto &a=next[-1],&b=*next;
    return add(a.position,mul(sub(b.position,a.position),(metres-along(a))/(along(b)-along(a))));
}

struct Dock {
    Vector3 shore, boat;
    float along, score;
};

// A pier can relocate an existing stop, but cannot create a new route.
std::vector<Dock> pierDocks(const Arena &arena,int room,int sign) {
    const auto &t=*arena.canyon;
    const auto &f=*t.basin()->ford;
    std::vector<Dock> result;
    if(f.room==room && f.pier(-sign)) {
        // The channel is sampled in the opposite direction to f.tangent().
        const auto shore=f.berth(-sign);
        auto turn=f.at(0,f.halfSpan+1.3f);
        turn.y=.85f;
        if(arena.roomAt(shore)==room && !arena.blocked(shore,.48f) &&
           arena.clear(turn,shore,.48f) && arena.clear(turn,add(f.at(0,-f.halfSpan),{0,.85f,0}),.48f)) {
            for(float x:{5.8f,5.3f,6.35f}) {
                auto boat=f.at(-sign*x,f.halfSpan-1.6f);
                boat.y=CanyonTerrain::WaterLevel;
                if(planarDistance(boat,f.fall)<4*f.fallWidth)continue;
                bool wet=true;
                for(float dx:{-2.25f,0.f,2.25f}) {
                    const auto p=add(boat,mul(f.tangent(),dx));
                    if(t.height(p.x,p.z)>=CanyonTerrain::WaterLevel)wet=false;
                }
                if(wet)result.push_back({shore,boat,t.riverSample(boat).along,0});
            }
        }
    }
    return result;
}

std::vector<Dock> docks(const Arena &arena,int room,float at,float toward) {
    const auto &t=*arena.canyon;
    const auto &f=*t.basin()->ford;
    const auto &site=arena.rooms[room];
    const bool boundary=t.riverKind==CanyonRiverKind::Boundary;
    const int sign=toward>at ? 1 : -1;
    std::vector<Dock> result;
    for(size_t i=1;i+1<t.river.size();++i) {
        const auto &p=t.river[i];
        const float u=sign*(p.along-at);
        // On a hairpin the closest sample to the room centre can be on
        // the far side of the bridge. Search up to the middle of the reach.
        if(u < (boundary?-2.f:-4.f) || u>std::min(24.f,std::abs(toward-at)*.48f))continue;
        const auto tangent=unit(sub(t.river[i+1].position,t.river[i-1].position));
        for(float side:{1.f,-1.f}) {
            if(boundary && side<0)break;
            auto normal=boundary?mul(t.riverOutward,-1.f):Vector3{-side*tangent.z,0,side*tangent.x};
            // Take the last wet point and the first place with full foot clearance.
            float bank=0;
            for(float d=.25f;d<p.width+4.f;d+=.25f) {
                auto q=add(p.position,mul(normal,d));
                q.y=.85f;
                if(t.height(q.x,q.z)<CanyonTerrain::WaterLevel) {bank=d;continue;}
                if(d-bank>2.25f)break;
                if(arena.roomAt(q)!=room || arena.blocked(q,.48f))continue;
                auto boat=add(p.position,mul(normal,std::max(0.f,bank-1.1f)));
                boat.y=CanyonTerrain::WaterLevel;
                if(planarDistance(boat,f.fall)<4.f*f.fallWidth || (
                   std::abs(dot(sub(boat,f.centre),f.tangent()))<4.7f &&
                   std::abs(dot(sub(boat,f.centre),f.across))<f.halfSpan+2.5f))break;
                if(planarDistance(q,site.objective)<3)break;
                const float ideal=boundary ? (f.room==room?5.7f:2.f) : 8.f;
                const float score=std::abs(u-ideal)+planarDistance(boat,q)*2+planarDistance(site.center,q)*.1f;
                result.push_back({q,boat,p.along,score});
                break;
            }
        }
    }
    std::stable_sort(result.begin(),result.end(),[](auto &a,auto &b){return a.score<b.score;});
    return result;
}

bool trace(CanoeRoute &route,const CanyonTerrain &t,const Dock &a,const Dock &b) {
    const float span=b.along-a.along;
    if(span<7)return false;
    const auto &f=*t.basin()->ford;
    const auto river=[&](float d) {
        auto p=sample(t.river,d,[](const RiverPoint &k){return k.along;});
        p.y=CanyonTerrain::WaterLevel;
        return p;
    };
    // Ease away from the shore, follow the original river, then ease back
    // alongside the receiving bank. Never sail over dry ground or a bridge.
    const auto start=sub(a.boat,river(a.along)),finish=sub(b.boat,river(b.along));
    const auto ease=[&](float d) {
        const float u=std::clamp(1-d/std::min(span*.48f,11.f),0.f,1.f);
        return u*u*(3-2*u);
    };
    route.course.clear();
    float metres=0;
    const int steps=int(std::ceil(span/.38f));
    for(int i=0;i<=steps;++i) {
        const float d=span*float(i)/steps;
        auto p=add(river(a.along+d),add(mul(start,ease(d)),mul(finish,ease(span-d))));
        if(t.height(p.x,p.z)>=CanyonTerrain::WaterLevel ||
           planarDistance(p,f.fall)<2.6f*f.fallWidth || f.onDeck(p))return false;
        if(i)metres+=planarDistance(route.course.back().position,p);
        route.course.push_back({p,metres});
    }
    return true;
}
}

Vector3 CanoeRoute::point(float metres) const {
    return sample(course,metres,[](const Sample &p){return p.distance;});
}
CanoeRoute::Pose CanoeRoute::pose(int from,float elapsed) const {
    const float travelled=std::clamp((elapsed-BoardTime)*Speed,0.f,length());
    const float d=from?length()-travelled:travelled;
    const auto forward=unit(sub(point(d+1.6f),point(d-1.6f)));
    return {point(d),from?mul(forward,-1):forward};
}

std::vector<CanoeRoute> planCanoes(const Arena &arena) {
    std::vector<CanoeRoute> routes;
    if(!arena.isCanyonFloor() || !arena.canyon->basin()->ford)return routes;
    const auto &t=*arena.canyon;
    std::vector<std::pair<float,int>> banks;
    for(int room:t.riverRooms) {
        const auto &site=arena.rooms[room];
        if(!site.secret && site.center.y<1.1f)
            banks.emplace_back(t.riverSample(site.center).along,room);
    }
    std::sort(banks.begin(),banks.end());
    for(size_t i=1;i<banks.size();++i) {
        const auto [low,first]=banks[i-1];
        const auto [high,last]=banks[i];
        CanoeRoute route;
        for(int link:arena.rooms[first].passages) {
            const auto &p=arena.passages[link];
            if(!p.secret && (p.rooms[0]==last || p.rooms[1]==last))route.passage=link;
        }
        const auto left=docks(arena,first,low,high),right=docks(arena,last,high,low);
        for(const auto &a:left) {
            for(const auto &b:right) {
                if(!trace(route,t,a,b))continue;
                route.stops={CanoeRoute::Landing{first,a.shore},CanoeRoute::Landing{last,b.shore}};
                // Keep the other shore, destination and passage exactly as
                // surveyed. If the pier turn is blocked, retain the beach.
                const bool depart=t.basin()->ford->room==first;
                for(const auto &pier:pierDocks(arena,depart?first:last,depart?1:-1)) {
                    CanoeRoute alternative;
                    if(!trace(alternative,t,depart?pier:a,depart?b:pier))continue;
                    route.course=std::move(alternative.course);
                    route.stops[depart?0:1].shore=pier.shore;
                    break;
                }
                routes.push_back(std::move(route));
                break;
            }
            if(!routes.empty() && routes.back().stops[1].room==last)break;
        }
    }
    return routes;
}
}
