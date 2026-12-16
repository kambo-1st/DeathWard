#pragma once
#include "canyon_junction_checks.hpp"
#include <cstring>
#include <vector>

namespace junction {
// A frozen multisampled scene can round an edge differently on consecutive
// draws. For every disputed background pixel demand an identical RGBA pair
// with the setting OFF and ON, matching one of the two original readings.
// A repeatable one-byte change on even one pixel must still fail.
template<class Frame,class Render,class Foreground>
void verifyBackground(const Frame &off,const Frame &on,Render render,Foreground foreground) {
    constexpr size_t stride=4/sizeof(typename Frame::value_type);
    static_assert(sizeof(typename Frame::value_type)==1 || sizeof(typename Frame::value_type)==4);
    require(off.size()==on.size(),"comparison dimensions");
    const auto same=[](const Frame &a,const Frame &b,size_t i) {
        return std::memcmp(&a[i],&b[i],4)==0;
    };
    std::vector<size_t> disputed;
    for(size_t i=0;i<off.size();i+=stride)
        if(!foreground(i) && !same(off,on,i)) disputed.push_back(i);
    // Keep the entire foreground together. At least one pair of control
    // renders must reproduce both original foregrounds byte for byte.
    bool repeated=disputed.empty();
    for(int repeat=0;(!disputed.empty() || !repeated) && repeat<8;++repeat) {
        auto a=render(false,repeat),b=render(true,repeat);
        require(a.size()==off.size() && b.size()==on.size(),"control dimensions");
        bool matches=true;
        for(size_t i=0;i<off.size();i+=stride)
            if(foreground(i) && (!same(off,a,i) || !same(on,b,i))) {matches=false;break;}
        repeated|=matches;
        std::erase_if(disputed,[&](size_t i){
            return same(a,b,i) && (same(a,off,i) || same(a,on,i));
        });
    }
    require(repeated,"unstable foreground pixels");
    if(!disputed.empty()) {
        std::cout<<"Persistent background differences "<<disputed.size()
                 <<", first pixel "<<disputed.front()/stride<<std::endl;
        require(false,"persistent background difference");
    }
}
}
