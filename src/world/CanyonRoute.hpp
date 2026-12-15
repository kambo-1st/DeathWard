#pragma once
#include "world/CanyonAppearance.hpp"
#include "world/CanyonEncounter.hpp"
#include <queue>
#include <unordered_map>

namespace dw {
// Dust Devils ffc1a9f, trail.js route(). Work on the actual fitted survey.
// Positions in Roughshod include a body offset of .85 above the surface.
// The caller checks the resulting segments against physical room contents,
// locks and river depth before handing them to the player controller.
inline std::vector<Vector3> canyonRoute(const CanyonAppearance &mesh,Vector3 start,Vector3 end) {
    constexpr float body=.85f;
    const auto *map=mesh.crossing?&*mesh.crossing:nullptr;
    const bool deck=map && end.y>body+2 && std::abs(end.x)<=6.7f && std::abs(end.z)<=1.24f;
    end.y=body+(deck?map->deck(end.x):0);
    mesh.constrain(end);
    if(map && !deck) {
        if(!map->floor(end,.4f) || !mesh.insideSurvey(end))
            for(const auto &r:map->rises)
                if(r.distanceToRim(end)<.5f) {end=r.world(0,body,0);break;}
        end.y=body+map->floor(end,0).value_or(0);
    }

    std::vector<Vector3> blocks;
    if(map)for(const auto &r:map->rises)for(auto site:canyonEncounter::cover(r.kind)) {
        auto b=r.world(site.x,0,site.y);
        if(std::abs(b.x-start.x)<40)blocks.push_back(b);
    }
    // The survey and circular cover depend only on XZ. A grid point may
    // be considered from eight neighbours, above and below the bridge.
    // Cache that part alone. Recheck the directed step on every approach.
    std::unordered_map<int,bool> open;
    auto inside=[&](Vector3 p) {
        for(auto b:blocks) {
            const double x=double(b.x)-p.x,z=double(b.z)-p.z;
            if(x*x+z*z<=2.24)return false;
        }
        return mesh.insideSurvey(p);
    };
    auto free=[&](Vector3 &p,Vector3 from,std::optional<int> offset={}) {
        p.y=from.y;
        if(map) {
            if(std::abs(p.x-CanyonCrossing::Offset)<2 && p.z>CanyonCrossing::Ledge &&
               p.z<=CanyonCrossing::Foot && p.z<from.z-.000001f)return false;
            auto y=map->floor(p,.56f);
            if(!y || std::abs(*y+body-from.y)>.54f)return false;
            p.y=*y+body;
        } else p.y=body;
        if(!offset)return inside(p);
        auto [found,fresh]=open.try_emplace(*offset,false);
        if(fresh)found->second=inside(p);
        return found->second;
    };
    auto length3=[](Vector3 a,Vector3 b) {
        const double x=double(a.x)-b.x,y=double(a.y)-b.y,z=double(a.z)-b.z;
        return std::sqrt(x*x+y*y+z*z);
    };
    struct Node { Vector3 p; int offset,id,previous; double cost; };
    std::vector<Node> nodes{{start,0,0,-1,0}};
    // The source stably sorts descending and pops the last entry. Newer
    // candidates win ties. Integer offsets distinguish the deck from the road.
    std::priority_queue<std::pair<double,int>> queue;
    queue.emplace(0,0);
    std::unordered_map<int,double> seen{{0,0}};
    int best=0;
    double nearest=length3(start,end);
    for(int n=0;!queue.empty() && n<4000;++n) {
        const int index=queue.top().second;
        queue.pop();
        const auto node=nodes[index];
        if(node.cost>seen.at(node.id))continue;
        const auto d=length3(node.p,end);
        if(d<nearest) {nearest=d;best=index;}
        if(d<.39)break;
        for(int x=-1;x<=1;++x)for(int z=-1;z<=1;++z) {
            if(!x && !z)continue;
            const auto offset=node.offset+x*1000+z;
            const auto cost=node.cost+.5*std::hypot(x,z);
            auto p=add(node.p,{x*.5f,0,z*.5f});
            if(!free(p,node.p,offset))continue;
            const int id=offset+(p.y>body+2?10000000:0);
            auto [entry,fresh]=seen.try_emplace(id,cost);
            if(!fresh && entry->second<=cost)continue;
            entry->second=cost;
            queue.emplace(-(cost+length3(p,end)*1.12),int(nodes.size()));
            nodes.push_back({p,offset,id,index,cost});
        }
    }

    std::vector<Vector3> path,result;
    if(nearest<.45)path.push_back(end);
    for(;nodes[best].previous>=0;best=nodes[best].previous)path.push_back(nodes[best].p);
    Vector3 from=start;
    for(int i=int(path.size())-1;i>=0;) {
        int next=i;
        for(int j=0;j<i;++j) {
            const int steps=int(std::ceil(length3(from,path[j])/.18));
            auto prev=from;
            bool clear=true;
            for(int t=1;t<=steps;++t) {
                auto p=add(from,mul(sub(path[j],from),float(t)/steps));
                if(!free(p,prev) || (t==steps && std::abs(p.y-path[j].y)>.1f)) {
                    clear=false;
                    break;
                }
                prev=p;
            }
            if(clear) {next=j;break;}
        }
        from=path[next];
        result.push_back(from);
        i=next-1;
    }
    return result;
}
} // namespace dw
