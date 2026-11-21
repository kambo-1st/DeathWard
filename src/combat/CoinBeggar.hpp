#pragma once
#include "combat/Temperance.hpp"
namespace dw {
struct CoinBeggarTuning {
    bool enabled=true;
    int cost=1;
    float cycleSpeed=1;
    int outcome=0; // Source, nothing, heart, key, dynamite, food, supported card, supported pool.
    bool operator==(const CoinBeggarTuning&)const=default;
    bool custom()const{return *this!=CoinBeggarTuning{};}
    void validate()const {
        if(cost<0||cost>10||!std::isfinite(cycleSpeed)||cycleSpeed<.25f||cycleSpeed>4||outcome<0||outcome>7)
            throw std::runtime_error("Invalid coin beggar settings");
    }
};
inline bool sourceBeggarDonation(uint32_t &rng,int &counter) {
    ++counter;
    const int a=int(bloodRandom(rng)%4),b=int(bloodRandom(rng)%4),c=int(bloodRandom(rng)%2);
    if(counter<=a+b+c)return false;
    counter=2+int(bloodRandom(rng)%2);return true;
}
struct BeggarOutcome {int variant=0,subtype=0;uint32_t pickupSeed=0,poolSeed=0;bool leaves=false;};
inline BeggarOutcome sourceBeggarOutcome(uint32_t &rng) {
    BeggarOutcome r;
    if(bloodRandom(rng)%2==0) {
        if(bloodRandom(rng)%3==0)r.variant=10;
        else r.variant=bloodRandom(rng)%2==0?30:40;
        r.pickupSeed=bloodRandom(rng);return r;
    }
    if(bloodRandom(rng)%2==0) {
        if(bloodRandom(rng)%2==0){r.variant=100;r.subtype=22+int(bloodRandom(rng)%5);r.leaves=true;}
        else r.variant=300;
        r.pickupSeed=bloodRandom(rng);return r;
    }
    r.variant=100;r.leaves=true;r.pickupSeed=bloodRandom(rng);r.poolSeed=bloodRandom(rng);return r;
}
// Supported subset of source pool10, in XML order. Source weights1/.5/.1.
// Other native catalog entries and the native global pool/profile wrapper remain open.
struct BeggarPool {
    static constexpr std::array<int,6> Items{22,23,24,25,26,195};
    std::array<float,6> remaining{1,1,1,1,1,1};uint8_t removed=0,seen=0;
    bool operator==(const BeggarPool&)const=default;
    void collect(int item){for(size_t i=0;i<Items.size();++i)if(Items[i]==item)removed|=uint8_t(1u<<i);}
    int draw(uint32_t seed) {
        float draw=float(bloodRandom(seed))*0x1.fffffcp-33f*6;
        const auto eligible=[&](int i){return remaining[size_t(i)]>0&&!((removed|seen)&(1<<i));};
        int selected=-1,retries=10;
        for(;;) {
            const int hit=int(draw);if(hit<0||hit>=6)break;
            const float residual=float(hit+1)-draw;
            if(eligible(hit)&&remaining[size_t(hit)]>1-residual){selected=hit;break;}
            if(retries-->0){draw=6*residual;if(draw==6)draw=6/3.37316989898681640625f;continue;}
            for(int i=(hit+1)%6;i!=hit;i=(i+1)%6)if(eligible(i)){selected=i;break;}
            break;
        }
        if(selected<0)return 25;
        remaining[size_t(selected)]-=.5f;seen|=uint8_t(1u<<selected);
        if(remaining[size_t(selected)]<.1f){remaining[size_t(selected)]=0;removed|=uint8_t(1u<<selected);}
        return Items[size_t(selected)];
    }
};
struct CoinBeggar {
    Vector3 position{};int room=-1;uint32_t rng=1;int counter=0;
    enum class Phase{Idle,Nothing,PayPrize,Prize,Leaving,Gone};Phase phase=Phase::Idle;
    double frame=0;CoinBeggarTuning cycle{};bool paid=false;
    bool solid()const{return phase!=Phase::Gone&&(phase!=Phase::Leaving||frame<13);}
};
inline Box coinBeggarBody(Vector3 at){return {{at.x-.48f,0,at.z-.48f},{at.x+.48f,1.6f,at.z+.48f}};}
struct BeggarReward {Vector3 origin{};int room=-1;BeggarOutcome source;int subtype=0;};
}
