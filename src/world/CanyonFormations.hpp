#pragma once
#include "world/CanyonSurveyGraph.hpp"
#include <stdexcept>

namespace dw::canyonPlan {
// Replay the donor survey independently of Roughshod's configurable layout.
// Its rejected maps, shuffled roles and river all affect the RNG position at
// buildRises()/buildCrossing(). No combat, reward or decoration draws enter it.
inline CliffRandom formationStream(uint64_t seed) {
    Graph graph(seed);
    auto &nodes=graph.nodes;
    auto &leaves=graph.leaves;
    auto &random=graph.random;
    for(int attempt=0;attempt<4096;++attempt) {
        if(!graph.grow(15,true)) continue;
        graph.shuffle(leaves);
        std::stable_sort(leaves.begin(),leaves.end(),[&](int a,int b){return nodes[a].depth>nodes[b].depth;});
        if(leaves.size()<4 || nodes[leaves[0]].depth<4) continue;
        std::array<int,16> ids;
        ids.fill(-1);
        ids[0]=0;
        ids[nodes.back().neighbors.front()]=12;
        ids[15]=14;
        ids[leaves.front()]=15;
        leaves.erase(leaves.begin());
        for(int role:{3,5,9}) {
            auto slot=leaves.begin()+int(random()*leaves.size());
            ids[*slot]=role;
            leaves.erase(slot);
        }
        std::vector<int> remaining;
        for(int i=0;i<16;++i) if(ids[i]<0) remaining.push_back(i);
        graph.shuffle(remaining);
        auto mine=std::find_if(remaining.begin(),remaining.end(),[&](int i) {
            const auto &s=nodes[i];
            return std::none_of(s.neighbors.begin(),s.neighbors.end(),[&](int j){return nodes[j].row<s.row;});
        });
        if(mine==remaining.end()) continue;
        ids[*mine]=7;
        remaining.erase(mine);
        for(int i:{1,2,4,6,8,10,11,13}) {
            ids[remaining.back()]=i;
            remaining.pop_back();
        }
        std::array<int,16> sites;
        for(int i=0;i<16;++i) sites[ids[i]]=i;
        std::vector<std::pair<int,int>> reserved;
        std::vector<std::pair<double,double>> rises;
        std::array<bool,16> occupied{};
        for(int kind:{13,0,9}) {
            const auto prior=reserved.size();
            const bool turn=kind==13;
            auto order=sites;
            graph.shuffle(order);
            for(int i:order) {
                if(ids[i]==7 || ids[i]==12 || ids[i]>=14 || occupied[i]) continue;
                const auto &s=nodes[i];
                const std::pair<int,int> cell{s.col-int(turn),s.row-int(!turn)};
                if(std::any_of(nodes.begin(),nodes.end(),[&](const Site &other){
                    return cell.first==other.col && cell.second==other.row;
                }) || std::find(reserved.begin(),reserved.end(),cell)!=reserved.end()) continue;
                occupied[i]=true;
                reserved.push_back(cell);
                rises.emplace_back(s.x-(turn?24:0),s.z-(turn?0:22));
                break;
            }
            if(reserved.size()==prior) break;
        }
        if(rises.size()!=3) continue;
        bool span=false;
        for(int i:sites) for(int j:nodes[i].neighbors) {
            const auto &n=nodes[i],&s=nodes[j];
            if(n.col!=s.col || s.row<=n.row || ids[j]==14 ||
               ids[i]==7 || ids[j]==7 || ids[i]==15 || ids[j]==15) continue;
            const double x=(n.x+s.x)*.5,z=(n.z+s.z)*.5;
            if(std::none_of(rises.begin(),rises.end(),[&](const auto &p){
                return std::abs(p.first-x)<38 && std::abs(p.second-z)<23;
            })) span=true;
        }
        if(!span) continue;
        // survey() consumes width, depth and lobe angle for every room
        // plus two bend draws per undirected non-river trail.
        for(int i:sites) {
            random(); random(); random();
            for(int j:nodes[i].neighbors)
                if(ids[i]<ids[j] && !(ids[i]==12 && ids[j]==14)) { random(); random(); }
        }
        return random;
    }
    throw std::runtime_error("No Dust Devils survey with three rises and a crossing");
}

struct Formation {
    int kind;
    double height,lateral;
    std::vector<Vector2> rim;
};
struct Formations {
    std::array<Formation,3> rises;
    std::array<Formation,2> mesas;
};
// trail.js, ffc1a9f. Lateral offset and rim perturbations are independent.
// The fixed edges at each stair lip and the two deck endpoints never drift.
inline Formations formations(uint64_t seed) {
    auto random=formationStream(seed);
    auto rise=[&](int kind,double height,std::initializer_list<std::pair<double,double>> rim) {
        Formation result{kind,height,random()*5-2.5,{}};
        for(auto [u,v]:rim) {
            u+=(random()-.5)*.45;
            if(v!=8) v+=(random()-.5)*.45;
            result.rim.push_back({float(u),float(v)});
        }
        return result;
    };
    Formations result;
    result.rises[0]=rise(0,3.8,{
        {-2.8,8},{-3.4,6},{-3.1,3.8},{-5.7,2.4},{-6.2,-2.6},{-5.4,-3.3},{-5.7,-6.2},
        {-3.9,-8.6},{.6,-8.3},{1.5,-6.8},{5.3,-7.3},{6.3,-5.7},{10.6,-5.2},{11.7,-3.4},
        {10.5,-.4},{7.3,.3},{7,2.3},{4,2.6},{3.3,4.4},{3.6,6.8},{2.5,8}});
    result.rises[1]=rise(13,3.5,{
        {-9.6,8.5},{-10.8,6.2},{-10.5,3.7},{-8.9,3.3},{-8.7,-6.6},{-7,-8.5},{-2.8,-8.2},
        {-2,-7.1},{5.6,-7.6},{7.8,-6.4},{7.9,-2.1},{6.4,-.9},{6.2,1.3},{2.8,1.6},
        {2.8,8},{-3,8},{-4.5,9.3}});
    result.rises[2]=rise(9,3.1,{
        {-3.2,8},{-3.7,4.6},{-6.4,4.2},{-6.9,1.5},{-6.5,-3},{-5.4,-3.7},{-5.9,-8.4},
        {-4,-9.6},{-3.9,-12.5},{-2.6,-13.7},{3.6,-13.3},{4.3,-10.1},{6.3,-9.2},
        {6,-4},{7.3,-2.8},{7.1,2.7},{6.1,3.9},{3.4,4.1},{3.1,8}});
    constexpr std::array<std::pair<double,double>,16> outline{{
        {-9,-2},{-8.1,-3.6},{-5,-4.2},{-3.6,-6},{3,-6},{5,-5.4},{5.4,-4.3},{7.6,-3.6},
        {8,0},{7.3,1.8},{7,4.4},{3,6},{-3,6},{-4.6,4.7},{-7.8,4},{-9,2}}};
    const double west=3.55+random()*.42;
    for(int side:{-1,1}) {
        auto &m=result.mesas[side>0];
        for(auto [u,v]:outline) {
            if(u>4) u+=random()*1.3;
            m.rim.push_back({float(side*u),float(v)});
        }
        if(side<0) std::reverse(m.rim.begin(),m.rim.end());
        m.kind=side;
        m.height=side<0?west:west-.48-random()*.26;
        m.lateral=0;
    }
    return result;
}
} // namespace dw::canyonPlan
