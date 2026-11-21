#pragma once
#include "world/RoomProps.hpp"
#include "world/ShopKeeper.hpp"
namespace dw {
// Installed Basement alternate-rock kernel, with unsupported Quarter/Swallowed
// Penny availability off and no held drop modifiers. Original gates still draw.
inline KeeperDrops sourceBasementAltDrops(uint32_t &seed) {
    const auto next=[&]{return propRandom(seed,5,9,7);};
    next(); // 1/200 collectible gate; Quarter is not in the supported catalog.
    next(); // 1/40 trinket gate; Swallowed Penny is not in the supported catalog.
    const auto roll=next()%10;
    KeeperDrops result;
    if(roll!=1&&roll!=2&&roll!=3)return result;
    result.count=1+int(next()%2);
    const bool spiders=roll!=2;
    for(int i=0;i<result.count;++i)
        result.entries[size_t(i)]={spiders?85:5,spiders?0:20,0,spiders?seed:next()};
    return result;
}
inline int sourceTntHitState(int state,int gridDamage,uint32_t draw) {
    if(draw%3==0)gridDamage=std::min(4,gridDamage+1);
    return state>=4||gridDamage<=0?state:std::min(4,state+gridDamage);
}
inline constexpr float SourceTntDelay=3.f/30;
}
