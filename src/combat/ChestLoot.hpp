#pragma once
#include "combat/SourceRoomRewards.hpp"
#include <vector>

namespace dw {
struct ChestDrop {
    int variant=0, subtype=1;
    uint32_t seed=0;
    bool delivered=false;
};
struct GoldenChestTuning {
    bool enabled=true; // Live permission to open; born loot is never revoked.
    int keyCost=1;
    bool operator==(const GoldenChestTuning &)const=default;
    bool custom()const{return *this!=GoldenChestTuning{};}
    void validate()const{if(keyCost<0||keyCost>5)throw std::runtime_error("Golden chest cost must be 0-5 keys");}
};
// Native ordinary variant50/60 outcome and ordered requests. Pool consumers are
// separately bounded. The capture hook returns Screw255; production resolves
// its recorded pool seed through the supported collectible/history adapter.
inline std::vector<ChestDrop> sourceChestContents(uint32_t seed,bool golden,uint32_t *after=nullptr,int *category=nullptr,uint32_t *poolSeed=nullptr) {
    if(!seed)throw std::invalid_argument("Chest requires a nonzero seed");
    const auto next=[&]{seed^=seed>>4;seed^=seed<<3;seed^=seed>>17;return seed;};
    SourceAwardRng choose{next()};const auto roll=choose.bounded(100);
    const int kind=roll<10?0:roll<11?1:roll<12?2:roll<22?(golden?5:4):golden&&roll<42?6:3;
    if(category)*category=kind;
    if(poolSeed)*poolSeed=0;
    std::vector<ChestDrop> out;
    if(kind!=3) {
        const int variant=kind==0?350:kind==1?50:kind==2?60:kind==4?70:kind==5?300:100;
        out.push_back({variant,kind==6?255:0,next(),false});
        if(kind==6){const auto p=next();if(poolSeed)*poolSeed=p;}
    } else {
        const int batches=std::max(2,int(next()%(golden?7:4)));next(); // Ordinary modifier gate draw.
        for(int i=0;i<batches;++i) {
            SourceAwardRng batch{next()};const auto pick=batch.bounded(100);
            const int variant=pick<35?20:pick<55?10:pick<70?30:40;
            const int count=variant==20?1+int(next()%3):1;
            for(int n=0;n<count;++n)out.push_back({variant,0,next(),false});
        }
    }
    if(after)*after=seed;
    return out;
}
inline std::vector<ChestDrop> goldenChestContents(uint32_t seed,uint32_t *after=nullptr,int *category=nullptr,uint32_t *poolSeed=nullptr) {
    return sourceChestContents(seed,true,after,category,poolSeed);
}
inline std::vector<ChestDrop> woodenChestContents(uint32_t seed,uint32_t *after=nullptr,int *category=nullptr) {
    return sourceChestContents(seed,false,after,category);
}
// First playable chest: pickup batches only. This is an explicit adaptation,
// NOT the complete native chest selector (pills/trinkets/nested chests missing).
// Public ordinary-batch weights: coins35 / hearts20 / keys15 / bombs30.
// DW seed stream, equal 2/3 batch choice and ordinary key/bomb subtypes are
// adaptations until the installed native chest wrapper has been captured.
inline std::vector<ChestDrop> chestPickupBatches(uint32_t seed) {
    SourceAwardRng rng{seed};std::vector<ChestDrop> drops;
    const int packs=2+int(rng.bounded(2));
    for(int i=0;i<packs;++i) {
        const auto roll=rng.bounded(100);
        const int variant=roll<35?20:roll<55?10:roll<70?30:40;
        const int count=variant==20?1+int(rng.bounded(3)):1;
        for(int n=0;n<count;++n) {
            const auto init=rng.next();
            const int subtype=variant==10||variant==20?sourceOrdinaryPickup(init,variant).subtype:1;
            drops.push_back({variant,subtype,init,false});
        }
    }
    return drops;
}
} // namespace dw
