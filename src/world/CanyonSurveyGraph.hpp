#pragma once
#include "world/CanyonCliff.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace dw::canyonPlan {
struct Site {
    int col, row;
    double x,z;
    std::vector<int> neighbors;
    int depth=-1;
    double width=0, height=0, angle=0;
};

// Shared trail.js plan() growth. The original survey includes the river
// bank. A smaller Roughshod floor has its own budget and room roles.
struct Graph {
    static constexpr std::array<std::pair<int,int>,4> directions{{{1,0},{0,1},{-1,0},{0,-1}}};
    CliffRandom random;
    std::vector<Site> nodes;
    std::vector<int> leaves;
    explicit Graph(uint64_t seed):random{uint32_t(seed)} {}
    void shuffle(auto &a) {
        for(size_t i=a.size();i>1;--i) std::swap(a[i-1],a[size_t(random()*i)]);
    }
    bool grow(int count,bool river) {
        nodes.clear();
        leaves.clear();
        auto at=[&](int x,int z) {
            for(int i=0;i<int(nodes.size());++i)
                if(nodes[i].col==x && nodes[i].row==z) return i;
            return -1;
        };
        auto connect=[&](int a,int b) {
            nodes[a].neighbors.push_back(b);
            nodes[b].neighbors.push_back(a);
        };
        auto add=[&](int x,int z,int parent) {
            int id=int(nodes.size());
            nodes.push_back({x,z,36*x+(id?random()*4-2:0),31*z+(id?random()*4-2:0),{}});
            if(id) connect(parent,id);
        };
        add(0,0,-1);
        auto initial=directions;
        int exits=2+int(random()*3);
        shuffle(initial);
        for(int i=0;i<exits;++i) add(initial[i].first,initial[i].second,0);
        while(int(nodes.size())<count) {
            std::vector<std::array<int,3>> frontier;
            for(int i=1;i<int(nodes.size());++i)
                for(auto [dx,dz]:directions) {
                    const int x=nodes[i].col+dx,z=nodes[i].row+dz;
                    if(std::abs(x)<=2 && std::abs(z)<=2 && at(x,z)<0) frontier.push_back({x,z,i});
                }
            if(frontier.empty()) break;
            shuffle(frontier);
            auto [x,z,parent]=frontier.front();
            add(x,z,parent);
        }
        if(int(nodes.size())!=count) return false;
        std::vector<std::pair<int,int>> spare;
        for(int i=1;i<count;++i) for(int d:{0,1}) {
            const auto &n=nodes[i];
            int b=at(n.col+directions[d].first,n.row+directions[d].second);
            if(b>0 && std::find(n.neighbors.begin(),n.neighbors.end(),b)==n.neighbors.end())
                spare.emplace_back(i,b);
        }
        if(spare.empty() && !river) return false;
        shuffle(spare);
        const int loops=std::min(int(spare.size()),1+int(random()*3));
        for(int i=0;i<loops;++i) connect(spare[i].first,spare[i].second);
        if(river) {
            std::vector<int> candidates;
            for(int i=1;i<count;++i) candidates.push_back(i);
            shuffle(candidates);
            const auto south=std::find_if(candidates.begin(),candidates.end(),[&](int i) {
                const auto &s=nodes[i];
                return s.row>=0 && std::none_of(nodes.begin(),nodes.end(),[&](const Site &other){
                    return other.col==s.col && other.row>s.row;
                });
            });
            if(south==candidates.end()) return false;
            const int parent=*south;
            add(nodes[parent].col,nodes[parent].row+1,parent);
            nodes.back().x=nodes[parent].x;
            nodes.back().z=nodes[parent].z+26;
        }
        std::vector<int> queue{0};
        nodes[0].depth=0;
        for(size_t i=0;i<queue.size();++i) {
            const auto &n=nodes[queue[i]];
            for(int j:n.neighbors) if(nodes[j].depth<0) {
                nodes[j].depth=n.depth+1;
                queue.push_back(j);
            }
        }
        for(int i=1;i<count;++i) if(nodes[i].neighbors.size()==1) leaves.push_back(i);
        return true;
    }
};
} // namespace dw::canyonPlan
