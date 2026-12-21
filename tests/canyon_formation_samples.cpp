#include "world/CanyonFormations.hpp"
#include "world/CanyonPlan.hpp"
#include <string_view>
#include <iostream>
#include <iomanip>

namespace {
using dw::canyonPlan::Layout;
bool unchanged(const Layout &a,const Layout &b) {
    if(a.north!=b.north || a.south!=b.south || a.shop!=b.shop ||
       a.sites.size()!=b.sites.size() || a.links.size()!=b.links.size() || a.rises.size()!=b.rises.size()) return false;
    for(size_t i=0;i<a.sites.size();++i) {
        const auto &p=a.sites[i], &q=b.sites[i];
        if(p.col!=q.col || p.row!=q.row || p.neighbors!=q.neighbors ||
           p.depth!=q.depth || p.angle!=q.angle) return false;
    }
    for(size_t i=0;i<a.rises.size();++i)
        if(a.rises[i].room!=b.rises[i].room || a.rises[i].parent!=b.rises[i].parent ||
           a.rises[i].west!=b.rises[i].west) return false;
    for(size_t i=0;i<a.links.size();++i) {
        const auto &p=a.links[i],&q=b.links[i];
        if(p.from!=q.from || p.to!=q.to || p.bend!=q.bend || p.horizontal!=q.horizontal) return false;
        auto gap=[&](const Layout &plan) {
            const auto &u=plan.sites[p.from],&v=plan.sites[p.to];
            return p.horizontal?std::abs(v.x-u.x)-u.width-v.width:std::abs(v.z-u.z)-u.height-v.height;
        };
        if(std::abs(gap(a)-gap(b))>1.e-6) return false;
    }
    return true;
}
int checkResize() {
    for(int count=9;count<=15;++count) {
        for(int sample=0;sample<=400;++sample) {
            const int seed=sample==400?879:sample;
            dw::FloorDimensions d;
            d.smallerRooms=true;
            d.minHalfTiles=7; d.maxHalfTiles=9; d.roomSizeScale=1.1f;
            const auto base=dw::canyonPlan::generate(seed,count,d);
            for(int percent:{111,75,150}) {
                d.roomSizeScale=percent*.01f;
                if(percent==75) d.minHalfTiles=d.maxHalfTiles=5;
                if(percent==150) d.minHalfTiles=d.maxHalfTiles=10;
                if(!unchanged(base,dw::canyonPlan::generate(seed,count,d))) {
                    std::cerr<<"FAIL seed="<<seed<<" rooms="<<count<<" percent="<<percent<<'\n';
                    return 1;
                }
            }
        }
        std::cout<<"PASS "<<count<<" rooms, 401 seeds at 110%, 111%, minimum and maximum size\n";
    }
    return 0;
}
}

// Deliberately independent of the renderer. The reference runner imports
// trail.js from an unmodified Dust Devils checkout and compares every sample.
int main(int argc,char **argv) {
    if(argc==2 && std::string_view(argv[1])=="--resize") return checkResize();
    std::cout<<std::setprecision(17);
    uint32_t seed;
    while(std::cin>>seed) {
        const auto sites=dw::canyonPlan::formations(seed);
        auto emit=[&](const auto &s) {
            std::cout<<seed<<' '<<s.kind<<' '<<s.height<<' '<<s.lateral;
            for(auto p:s.rim) std::cout<<' '<<p.x<<' '<<p.y;
            std::cout<<'\n';
        };
        for(auto &s:sites.rises) emit(s);
        for(auto &s:sites.mesas) emit(s);
    }
}
