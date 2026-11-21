#include "combat/Simulation.hpp"
namespace dw {
namespace {
bool admitKey(Simulation &run,Vector3 at,int subtype,uint32_t seed,bool preplaced) {
    if(run.dead||run.finished||!seed||run.keyPickups.size()>=1024||
       !std::isfinite(at.x)||!std::isfinite(at.y)||!std::isfinite(at.z)||run.arena.blocked(at,.35f))return false;
    const int owner=run.arena.roomAt(at);if(owner<0)return false;
    OrdinaryKeyPickup pickup;pickup.position=at;pickup.room=owner;pickup.sourceSubtype=subtype;
    pickup.seed=seed;pickup.placedInLayout=preplaced;
    if(!preplaced)pickup.timing.appear(1);
    run.keyPickups.push_back(pickup);run.checkpointNeeded=true;return true;
}
}
bool Simulation::spawnOrdinaryKey(Vector3 at,int subtype,uint32_t seed,bool preplaced) {
    return sourceOrdinaryKeyValue(subtype)&&admitKey(*this,at,subtype,seed,preplaced);
}
bool Simulation::spawnGoldenKey(Vector3 at,uint32_t seed) {
    // Each selected producer owns its admission policy.
    return admitKey(*this,at,2,seed,false);
}
void Simulation::deliverRoomKeys(int index) {
    const auto &spawns=arena.rooms[size_t(index)].keySpawns;
    auto &delivered=rooms[size_t(index)].roomKeysDelivered;delivered.resize(spawns.size(),false);
    for(size_t i=0;i<spawns.size();++i) {
        const auto &s=spawns[i];
        if(!delivered[i]&&arena.roomAt(s.preferred)==index&&spawnOrdinaryKey(s.preferred,s.subtype,s.pickupSeed,true))delivered[i]=true;
    }
}
void Simulation::queueLatchKeys() {
    // Dedicated DW seed adapter; original per-item xorshift and ordered requests.
    // Count/timing snapshot on fresh acquisition, never when restoring an owned build.
    for(int i=0;i<latchKey.keys;++i){
        latchKeyRng_=latchKeyRng_?latchKeyRng_:1;
        latchKeyRng_^=latchKeyRng_>>1;latchKeyRng_^=latchKeyRng_<<11;latchKeyRng_^=latchKeyRng_>>6;
        pendingLatchKeys.push_back({player.position,room,i,latchKeyRng_});
    }
}
void Simulation::deliverLatchKeys() {
    std::erase_if(pendingLatchKeys,[&](const PendingLatchKey &p){
        if(p.room!=room||keyPickups.size()>=1024)return false;
        const auto safe=[&](Vector3 at){
            if(arena.roomAt(at)!=room||arena.blocked(at,.48f)||arena.reservedSupplyCache(at,.5f)||arena.path(player.position,at,.48f).empty())return false;
            for(int id:arena.rooms[size_t(room)].passages)for(const auto &gate:arena.passages[size_t(id)].gates)if(sphereBox(at,.5f,gate))return false;
            for(const auto &other:keyPickups)if(other.room==room&&other.timing.phase!=KeyTiming::Phase::Gone&&planarDistance(other.position,at)<1.2f)return false;
            return true;
        };
        for(int ring=0;ring<5;++ring)for(int step=0;step<16;++step){
            const float angle=p.ordinal*Pi+step*Pi/8;auto at=add(p.origin,{std::cos(angle)*(1.8f+ring*.7f),0,std::sin(angle)*(1.8f+ring*.7f)});at.y=.85f;
            if(!safe(at))continue;
            // Source requests subtype0: resolve with the existing ordinary profile.
            // Charged-key unlock remains off; golden results use the enabled actor.
            const int subtype=sourceOrdinaryPickup(p.seed,30).subtype;
            const bool born=subtype==2?spawnGoldenKey(at,p.seed):spawnOrdinaryKey(at,subtype,p.seed,false);
            if(!born)continue;
            return true;
        }
        return false;
    });
}
void Simulation::updateOrdinaryKeys(float dt) {
    std::erase_if(keyPickups,[&](auto &p) {
        if(p.room!=room)return false;
        p.timing.advance(dt);
        if(p.timing.phase==KeyTiming::Phase::Gone)return true;
        const bool golden=p.sourceSubtype==2;
        if(!p.timing.collectible()||dead||player.totalHealth()<=0||(!golden&&keys>=99)||
           planarDistance(player.position,p.position)>=1||!arena.clear(player.position,p.position,.1f))return false;
        if(p.upgradedShopSlot>=0&&!canBuyUpgradedShop(p.upgradedShopSlot))return false;
        if(p.shopStock&&(!hasSourceShop(room)||!shopKeyOffered()||!sourceShopKey||shopKeySold||!roomClear||roomThreats()||
           shopKeyPrice<0||shopKeyPrice>15||money()<uint64_t(shopPrice(shopKeyPrice,shopKeySlot))))return false;
        if(p.upgradedShopSlot>=0&&!payUpgradedShop(p.upgradedShopSlot))return false;
        if(p.shopStock) {
            moneySpent+=uint64_t(shopPrice(shopKeyPrice,shopKeySlot));shopKeySold=true;
            announce("KEY / "+std::to_string(shopPrice(shopKeyPrice,shopKeySlot))+" COINS",2);
        }
        if(golden){goldenKey=true;announce("GOLDEN KEY / FREE LOCKS THIS FLOOR",3);}
        else keys=std::min(99,keys+sourceOrdinaryKeyValue(p.sourceSubtype));
        p.timing.collect();audioCues.push(AudioCueKind::Pickup,p.position);
        checkpointNeeded=true;return false;
    });
    deliverLatchKeys();
    deliverRoomKeys(room); // Deferred births never consume elapsed time retroactively.
    deliverShopKey();
}
} // namespace dw
