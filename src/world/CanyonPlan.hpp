#pragma once
#include "world/CanyonSurveyGraph.hpp"
#include "world/CanyonFord.hpp"
#include "world/Expedition.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <vector>

namespace dw::canyonPlan {
// trail.js plan() and survey() at ffc1a9f. The number of ground sites is
// the Roughshod floor budget less the independent elevated encounters.
// Roles are assigned after the topology, without consuming reward RNG.
struct Trail {
    int from,to;
    double bend;
    bool horizontal;
};
struct Layout {
    std::vector<Site> sites;
    std::vector<Trail> links;
    struct Rise { int room=-1,parent=-1; };
    std::vector<Rise> rises;
    std::optional<CanyonFord> ford;
    int north=-1,south=-1,shop=-1;
};
inline Layout generate(uint64_t seed,int total,const FloorDimensions &dimensions,bool rivers=true) {
    if(total<9 || total>15) throw std::invalid_argument("Canyon floors require 9 to 15 rooms");
    const int riseCount=std::max(0,total-12);
    const int count=total-2-riseCount, powers=total<12?1:2;
    Graph graph(seed);
    auto &nodes=graph.nodes;
    auto &leaves=graph.leaves;
    auto &random=graph.random;
    // Continue the same source random stream through rejected layouts.
    // Seed 879 needs more than 4096 attempts to fit all three lookouts.
    // Keep a finite guard for an impossible reservation after future edits.
    for(int attempt=0;attempt<65536;++attempt) {
        if(!graph.grow(count,false)) continue;
        if(int(leaves.size())<powers+2) continue;
        graph.shuffle(leaves);
        std::stable_sort(leaves.begin(),leaves.end(),[&](int a,int b){return nodes[a].depth>nodes[b].depth;});
        if(nodes[leaves[0]].depth<(count>=10?4:3)) continue;
        // The boss stays last, shop and treasure stay leaves. Two and three
        // are always the high rooms, so the existing combat IDs remain usable.
        Layout result;
        result.sites.resize(total);
        result.shop=total-2-powers;
        std::vector<int> index(count,-1);
        index[0]=0;
        index[leaves.front()]=total-1;
        leaves.erase(leaves.begin());
        for(int role=result.shop;role<total-1;++role) {
            auto slot=leaves.begin()+int(random()*leaves.size());
            index[*slot]=role;
            leaves.erase(slot);
        }
        for(int i=1,next=1;i<count;++i) if(index[i]<0) {
            if(next==2) next=4;
            index[i]=next++;
        }
        auto &sites=result.sites;
        for(int i=0;i<count;++i) {
            auto &site=sites[index[i]];
            site=nodes[i];
            for(int &j:site.neighbors) j=index[j];
        }
        // Enlarge a whole row/column by the change in half-extents on each
        // side. This preserves the surveyed edge gaps, including the jitter,
        // at every room scale and avoids distorted diagonal grid connections.
        struct Band { double source,span,shift; };
        std::map<int,Band> columns,rows;
        int lo=dimensions.smallerRooms?dimensions.minHalfTiles:6;
        int hi=dimensions.smallerRooms?dimensions.maxHalfTiles:10;
        auto band=[&](auto &axis,int coord,double base,double range) {
            const double roll=random();
            const auto nominal=lo+int(roll*(hi-lo+1));
            const double extent=2*std::max(5.f,dimensions.roomSizeScale*nominal);
            axis.try_emplace(coord,Band{base+range*roll,extent,0});
        };
        for(auto &site:sites) if(site.depth>=0) {
            band(columns,site.col,10,2.9);
            band(rows,site.row,8.5,1.8);
            site.angle=random()*2*std::numbers::pi;
        }
        double best=1.e6;
        for(int i=0;i<result.shop;++i) if(sites[i].neighbors.size()>1) {
            const auto &n=sites[i];
            for(int j:n.neighbors) {
                const auto &s=sites[j];
                if(j>=result.shop || s.neighbors.size()<2 || s.col!=n.col || s.row<=n.row) continue;
                // Both landings must clear the trestle and the combat gates.
                const double gap=s.z-n.z-rows.at(n.row).source-rows.at(s.row).source;
                if(gap<12.5) continue;
                const double d=std::hypot(s.x+n.x,s.z+n.z);
                if(d<best) { best=d;result.north=i;result.south=j; }
            }
        }
        if(result.north<0) continue;
        // Decide reservations once at the smallest legal envelope. Otherwise
        // a slider edit could reject a different attempt, rerolling every room,
        // lock and encounter. Only apply the requested sizes after selection.
        const auto unscaled=sites;
        const double bw=16+2*int(random()*3),bh=16+2*int(random()*3);
        auto position=[&](bool minimum) {
            auto expand=[&](auto &axis) {
                double shift=0;
                for(auto &[coordinate,b]:axis) {
                    const double delta=(minimum?10.:b.span)-b.source;
                    shift+=delta;
                    b.shift=shift;
                    shift+=delta;
                }
            };
            expand(columns); expand(rows);
            sites=unscaled;
            for(auto &s:sites) if(s.depth>=0) {
                const auto &col=columns.at(s.col),&row=rows.at(s.row);
                s.x+=col.shift; s.z+=row.shift;
                s.width=minimum?10:col.span; s.height=minimum?10:row.span;
            }
            // The native boss envelope is independent of the size slider.
            auto &boss=sites.back();
            const auto &parent=sites[boss.neighbors.front()];
            boss.x+=(boss.col-parent.col)*(bw-boss.width);
            boss.z+=(boss.row-parent.row)*(bh-boss.height);
            boss.width=bw;boss.height=bh;
            const auto &n=sites[result.north],&s=sites[result.south];
            const double originX=(n.x+s.x)*.5,originZ=(n.z+n.height+s.z-s.height)*.5;
            for(auto &site:sites) if(site.depth>=0) {
                site.x-=originX;
                site.z-=originZ;
            }
        };
        position(true);
        bool overlaps=false;
        for(auto &site:sites) if(site.depth>=0) {
            if(std::abs(site.z)<site.height+6.15 && std::abs(site.x)<site.width+24) overlaps=true;
        }
        for(int i=0;i<total;++i) for(int j=i+1;j<total;++j) {
            const auto &a=sites[i],&b=sites[j];
            if(a.depth<0 || b.depth<0) continue;
            if(std::abs(a.x-b.x)<a.width+b.width+4 && std::abs(a.z-b.z)<a.height+b.height+4)
                overlaps=true;
        }
        if(overlaps) continue;
        // Reserve unused north/west cells in the same order as trail.js.
        // Consume one ordinary encounter slot for each additional lookout.
        // The parent side extends by its change in radius, so a resize never
        // swallows the stairs or stretches the playable stair run.
        result.rises.resize(riseCount);
        auto lookout=[&](int parent,bool turn) {
            const auto &base=sites[parent];
            return Site{base.col-int(turn),base.row-int(!turn),
                        base.x-(turn?base.width+14:0),base.z-(turn?0:base.height+14),
                        {},base.depth+1,12,14};
        };
        bool missing=false;
        for(int profile:{1,0,2}) {
            if(profile>=riseCount) continue;
            const bool turn=profile==1;
            std::vector<int> order;
            for(int i=0;i<result.shop-riseCount;++i)
                if(sites[i].depth>=0) order.push_back(i);
            graph.shuffle(order);
            bool placed=false;
            for(int parent:order) {
                const auto &base=sites[parent];
                const auto candidate=lookout(parent,turn);
                if(std::any_of(sites.begin(),sites.end(),[&](const auto &s) {
                    return s.depth>=0 && s.col==candidate.col && s.row==candidate.row;
                })) continue;
                if(std::any_of(result.rises.begin(),result.rises.end(),
                               [&](const auto &r){return r.parent==parent;})) continue;
                const double x=candidate.x,z=candidate.z;
                if(std::abs(x)<38 && std::abs(z)<23) continue;
                if(std::any_of(sites.begin(),sites.end(),[&](const Site &other){
                    if(other.depth<0 || &other==&base) return false;
                    return std::abs(other.x-x)<other.width+15 && std::abs(other.z-z)<other.height+15;
                })) continue;
                const int id=result.shop-riseCount+profile;
                sites[id]=candidate;
                result.rises[profile]={id,parent};
                placed=true;
                break;
            }
            if(!placed) {missing=true;break;}
        }
        if(missing) continue;
        // trail.js gives room 12 a southern leaf (14) with the same X and
        // a straight 26-unit connection. Reuse an existing terminal link
        // in our smaller graph. Preserve the roles, boss, trestle, stairs,
        // and every random draw for the other trails. Select this pair on
        // the minimum envelope so 1% edits never create or remove a ford.
        auto reserved=[&](int i) {
            return !i || i==total-1 || i==result.north || i==result.south ||
                   std::any_of(result.rises.begin(),result.rises.end(),
                               [&](const auto &rise){return rise.parent==i;});
        };
        auto riverPosition=[&](int parent,int bank) {
            const auto &p=sites[parent];
            // Preserve each source bank's distance from the facing edge.
            const double z=p.z+p.height+13-rows.at(p.row).source;
            return CanyonFord{parent,bank,p.x,z};
        };
        auto bankPosition=[&](const CanyonFord &river) {
            const auto &b=sites[river.bank];
            return river.z+13+b.height-rows.at(b.row).source;
        };
        for(int bank=1;rivers && bank<total-1;++bank) {
            const auto &b=sites[bank];
            if(reserved(bank) || b.neighbors.size()!=1)continue;
            const int parent=b.neighbors.front();
            const auto &p=sites[parent];
            if(reserved(parent) || p.row<0 || p.col!=b.col || b.row!=p.row+1)continue;
            if(std::any_of(sites.begin(),sites.end(),[&](const Site &other){
                return other.depth>=0 && other.col==p.col && other.row>b.row;
            }))continue;
            // Recheck the shifted leaf and the whole spillway here. The
            // original reservations only considered the old leaf position.
            const auto river=riverPosition(parent,bank);
            const double farBank=bankPosition(river);
            auto overlapsRiver=[&](double x,double z,double w,double h) {
                const double across=std::abs(river.x-x)-w;
                return (across<19.5 && std::abs(river.z-z)<h+5.75) ||
                       (across<b.width+4 && std::abs(farBank-z)<b.height+h+4);
            };
            if(overlapsRiver(0,0,24,6.15))continue;
            if(std::any_of(sites.begin(),sites.end(),[&](const Site &other){
                return &other!=&b && &other!=&p && other.depth>=0 &&
                       overlapsRiver(other.x,other.z,other.width,other.height);
            }))continue;
            result.ford=river;
            break;
        }
        position(false);
        if(result.ford) {
            auto &river=*result.ford;
            river=riverPosition(river.north,river.bank);
            auto &b=sites[river.bank];
            // Moving this leaf cannot move any other route.
            b.x=river.x;
            b.z=bankPosition(river);
        }
        for(int profile=0;profile<riseCount;++profile) {
            const auto [room,parent]=result.rises[profile];
            sites[room]=lookout(parent,profile==1);
        }
        auto crossingEnd=[&](int i){return i==result.south || i==result.north;};
        for(int i=0;i<total;++i) for(int j:sites[i].neighbors) if(i<j) {
            const bool span=crossingEnd(i)&&crossingEnd(j);
            const bool horizontal=sites[i].row==sites[j].row;
            double bend=random()<.5?-1:1;
            bend*=2.2+random()*2.5;
            bend*=span?.18:horizontal&&(crossingEnd(i)||crossingEnd(j))?.37:1.;
            if(result.ford && result.ford->connects(i,j))bend=0;
            result.links.push_back({i,j,bend,horizontal});
        }
        return result;
    }
    throw std::runtime_error("No canyon layout with accessible leaf rooms and a clear trestle");
}
} // namespace dw::canyonPlan
