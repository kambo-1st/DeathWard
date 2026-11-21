#pragma once
#include <array>
#include <cstdint>
#include <cstddef>

namespace dw {
// Bounded supported catalog, in the preserved XML order within each pool.
// Source profile eligibility and other producers' pools remain separate.
struct ChestCollectiblePool {
    static constexpr std::array<int,11> Items{32,255,1,4,8,10,45,55,58,196,343};
    std::array<float,11> remaining{1,1,1,1,1,1,1,1,1,1,1};
    uint16_t removed=0,roomSeen=0;
    bool operator==(const ChestCollectiblePool &)const=default;
    void newRoom(){roomSeen=0;}
    void collect(int item){for(size_t i=0;i<Items.size();++i)if(Items[i]==item)removed|=uint16_t(1u<<i);}
    struct Choice {int item=25;uint32_t rngAfter=0;bool fallback=false;};
    // Original ordinary numeric kernel: base weights stay fixed. Reduced
    // weights reject/remap the initial draw; they are not renormalized weights.
    Choice kernel(uint32_t seed,int pool,bool commit,bool hangerAvailable=true,bool squeezyAvailable=false,bool latchKeyAvailable=false) {
        if(!seed)seed=1;
        seed^=seed>>1;seed^=seed<<11;seed^=seed>>6;
        Choice result{25,seed,pool==8};
        // Stable state indices preserve historical evidence; draw order follows XML.
        std::array<size_t,11> order{};size_t end=0;
        if(pool==8){if(hangerAvailable)order[end++]=0;if(squeezyAvailable)order[end++]=9;order[end++]=1;if(latchKeyAvailable)order[end++]=10;}
        else for(size_t i=2;i<9;++i)order[end++]=i;
        constexpr size_t begin=0;
        const float total=float(end);
        float draw=float(seed)*0x1.fffffcp-33f*total;
        const auto eligible=[&](size_t slot){const size_t i=order[slot];return remaining[i]>0&&!(uint16_t(removed|roomSeen)&uint16_t(1u<<i));};
        size_t selected=end;int retries=10;
        for(;;) {
            float cumulative=0;size_t hit=end;
            for(size_t i=begin;i<end;++i){
                const float weight=1.f;
                cumulative+=weight;
                if(cumulative>draw){hit=i;break;}
            }
            if(hit==end)break;
            const float residual=cumulative-draw; // Each supported base weight is1.
            const float offset=1.f-residual;
            if(eligible(hit)&&remaining[order[hit]]>offset){selected=hit;break;}
            if(retries-->0){
                draw=total*residual;
                if(draw==total)draw=total/3.37316989898681640625f; // Pinned native float.
                continue;
            }
            // Native exhausted-retry scan starts after the rejected candidate.
            for(size_t i=hit+1==end?begin:hit+1;i!=hit;i=i+1==end?begin:i+1)
                if(eligible(i)){selected=i;break;}
            break;
        }
        if(selected==end)return result;
        selected=order[selected];
        result.item=Items[selected];result.fallback=false;
        if(commit){
            remaining[selected]-=pool==8?.4f:1.f;
            if(remaining[selected]<.1f){remaining[selected]=0;removed|=uint16_t(1u<<selected);}
            roomSeen|=uint16_t(1u<<selected);
        }
        return result;
    }
    int draw(uint32_t seed,bool commit,bool hangerAvailable=true,bool squeezyAvailable=false,bool latchKeyAvailable=false) {
        const auto gold=kernel(seed,8,commit,hangerAvailable,squeezyAvailable,latchKeyAvailable);
        return gold.fallback?kernel(seed,0,commit).item:gold.item;
    }
};
}
