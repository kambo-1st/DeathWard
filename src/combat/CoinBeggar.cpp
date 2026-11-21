#include "combat/Simulation.hpp"
namespace dw {
void Simulation::deliverRoomCoinBeggar() {
    auto &progress=rooms.at(size_t(room));if(progress.roomCoinBeggarDelivered||coinBeggars.size()>=64)return;
    const auto &spawn=arena.rooms[size_t(room)].coinBeggarSpawn;if(!spawn)return;
    const auto at=spawn->position;const auto body=coinBeggarBody(at);
    if(arena.blocked(at,1.1f)||sphereBox(player.position,.6f,body))return;
    for(const auto &e:enemies)if(e.alive&&sphereBox(e.position,e.radius+.1f,body))return;
    coinBeggars.push_back({at,room,spawn->initSeed});progress.roomCoinBeggarDelivered=true;
    syncMovementBodies();cancelMove();checkpointNeeded=true;
}
void Simulation::deliverBeggarRewards() {
    std::erase_if(beggarRewards,[&](const BeggarReward &p){
        if(p.room!=room)return false;
        const int variant=p.source.variant;
        if((variant==100||variant==10||variant==20)&&pendingBloodRewards.size()<1024) {
            pendingBloodRewards.push_back({p.origin,p.room,variant==100?p.subtype:0,variant!=100?p.subtype:1,0,p.source.pickupSeed,variant});return true;
        }
        if(variant==10||variant==20||variant==100)return false;
        for(int ring=0;ring<6;++ring)for(int side=0;side<16;++side) {
            const float angle=side*Pi/8;auto at=add(p.origin,{std::cos(angle)*(1.7f+ring*.5f),0,std::sin(angle)*(1.7f+ring*.5f)});
            if(arena.roomAt(at)!=room||arena.blocked(at,.48f)||arena.reservedSupplyCache(at,.6f)||arena.path(player.position,at,.48f).empty())continue;
            // Mixed requests must remain individually readable/collectible, including
            // hearts and coins delivered by the shared reward queue on the next tick.
            bool crowded=false;
            for(const auto &v:machineCollectibles)if(v.room==room&&planarDistance(at,v.position)<1.2f)crowded=true;
            for(const auto &v:moneyPickups)if(v.room==room&&planarDistance(at,v.position)<.9f)crowded=true;
            for(const auto &v:heartPickups)if(v.room==room&&planarDistance(at,v.position)<.9f)crowded=true;
            for(const auto &v:keyPickups)if(v.room==room&&planarDistance(at,v.position)<.9f)crowded=true;
            for(const auto &v:bombPickups)if(v.room==room&&planarDistance(at,v.position)<.9f)crowded=true;
            for(const auto &v:pillPickups)if(v.room==room&&planarDistance(at,v.position)<.9f)crowded=true;
            for(const auto &v:trinketPickups)if(v.room==room&&planarDistance(at,v.position)<.9f)crowded=true;
            if(crowded)continue;
            bool admitted=false;
            if(variant==30)admitted=p.subtype==2?spawnGoldenKey(at,p.source.pickupSeed):spawnOrdinaryKey(at,p.subtype,p.source.pickupSeed);
            else if(variant==40)admitted=(p.subtype==3||p.subtype==5)?spawnBagBomb(at,p.subtype,p.source.pickupSeed):spawnOrdinaryBomb(at,p.subtype,p.source.pickupSeed);
            else if(variant==70)admitted=spawnPill(at,p.subtype,p.source.pickupSeed);
            else if(variant==350)admitted=spawnTrinket(at,{"isaac",ItemKind::Trinket,uint32_t(p.subtype)},p.source.pickupSeed);
            else if(variant==50||variant==60)admitted=spawnChest(at,p.source.pickupSeed,variant==60);
            else if(variant==300)admitted=spawnPill(at,TemperanceCard,p.source.pickupSeed);
            if(admitted){checkpointNeeded=true;return true;}
        }
        return false;
    });
}
void Simulation::updateCoinBeggars(float dt) {
    deliverRoomCoinBeggar();deliverBeggarExplosionDrops();
    for(auto &m:coinBeggars)if(m.room==room&&m.phase!=CoinBeggar::Phase::Gone) {
        if(m.phase==CoinBeggar::Phase::Idle) {
            const auto d=sub(player.position,m.position);
            const bool contact=std::abs(d.x)<1.08f&&std::abs(d.z)<1.08f&&arena.sight(player.position,m.position);
            if(!contact||!coinBeggarTuning.enabled||money()<uint64_t(coinBeggarTuning.cost)||dead||finished||player.totalHealth()<=0||player.dodge>0||rewardOpen||shopOpen||letterOpen||storyOpen!=StoryRoom::None||floorExitRequested||beggarRewards.size()>=1024)continue;
            moneySpent+=uint64_t(coinBeggarTuning.cost);m.cycle=coinBeggarTuning;m.frame=0;m.paid=false;
            bool prize=sourceBeggarDonation(m.rng,m.counter);if(m.cycle.outcome)prize=m.cycle.outcome!=1;
            m.phase=prize?CoinBeggar::Phase::PayPrize:CoinBeggar::Phase::Nothing;
            audioCues.push(AudioCueKind::Pickup,m.position);checkpointNeeded=true;
            announce("DONATED "+std::to_string(m.cycle.cost)+(m.cycle.cost==1?" COIN":" COINS"),1);
            continue;
        }
        const bool solid=m.solid();m.frame+=double(dt)*30*m.cycle.cycleSpeed;
        if(m.phase==CoinBeggar::Phase::Leaving) {
            if(m.frame+1e-6>=22)m.phase=CoinBeggar::Phase::Gone;
            if(solid!=m.solid()){syncMovementBodies();cancelMove();checkpointNeeded=true;}
            continue;
        }
        if(m.phase==CoinBeggar::Phase::Nothing) {
            if(m.frame+1e-6>=28){m.phase=CoinBeggar::Phase::Idle;m.frame=0;}
            continue;
        }
        if(m.frame+1e-6>=28)m.phase=CoinBeggar::Phase::Prize;
        if(m.frame+1e-6>=56&&!m.paid) {
            m.paid=true;auto result=sourceBeggarOutcome(m.rng);
            if(m.cycle.outcome>=2) {
                const int mode=m.cycle.outcome;result.variant=mode==2?10:mode==3?30:mode==4?40:mode==6?300:100;
                result.subtype=mode==5?25:0;result.poolSeed=mode==7?result.pickupSeed:0;result.leaves=result.variant==100;
            }
            int subtype=result.subtype;
            if(result.variant==100&&!subtype)subtype=beggarPool.draw(result.poolSeed);
            else if(result.variant==10||result.variant==30||result.variant==40)subtype=sourceOrdinaryPickup(result.pickupSeed,result.variant).subtype;
            beggarRewards.push_back({m.position,m.room,result,subtype});
            if(result.leaves){m.phase=CoinBeggar::Phase::Leaving;m.frame=0;announce("A GIFT / THE TRAVELER DEPARTS",3);}
            checkpointNeeded=true;
        }
        if(m.phase==CoinBeggar::Phase::Prize&&m.frame+1e-6>=59){m.phase=CoinBeggar::Phase::Idle;m.frame=0;}
    }
    deliverBeggarRewards();
}
std::vector<size_t> Simulation::coinBeggarBlastTargets(const Event &e)const {
    std::vector<size_t> hits;if(!coinBeggarTuning.destructible)return hits;
    for(size_t i=0;i<coinBeggars.size();++i) {
        const auto &m=coinBeggars[i];if(m.room!=room||m.phase==CoinBeggar::Phase::Gone)continue;
        const auto body=coinBeggarBody(m.position);
        const Vector3 surface{std::clamp(e.position.x,body.min.x,body.max.x),std::clamp(e.position.y,body.min.y,body.max.y),std::clamp(e.position.z,body.min.z,body.max.z)};
        const float d=distance(e.position,surface);const auto end=d>.025f?sub(surface,mul(unit(sub(surface,e.position)),.025f)):e.position;
        if(d<e.radius&&(!e.explosionLineCheck||d<.001f||arena.sight(e.position,end)))hits.push_back(i);
    }return hits;
}
void Simulation::destroyCoinBeggar(size_t index) {
    auto &m=coinBeggars.at(index);if(m.phase==CoinBeggar::Phase::Gone)return;
    m.phase=CoinBeggar::Phase::Gone;m.blastDestroyed=true;m.paid=true;floorBeggarDestroyed=true;
    m.blastDrops=sourceBeggarExplosionDrops(m.rng);const auto &t=coinBeggarTuning;
    if(!t.blastRewards||t.blastOutcome==1)m.blastDrops={};
    else if(t.blastOutcome>=2) {
        const int variants[]={0,0,10,20,350,70,50,60,30,40};m.blastDrops={};m.blastDrops.count=t.blastOutcome==3?2:1;
        for(int i=0;i<m.blastDrops.count;++i)m.blastDrops.entries[size_t(i)]={variants[t.blastOutcome],t.blastOutcome==2||t.blastOutcome==3?1:0,bloodRandom(m.rng)};
    }
    // Resolve once at destruction. Later tuning/capacity changes cannot reroll identity.
    for(int i=0;i<m.blastDrops.count;++i) {
        auto &d=m.blastDrops.entries[size_t(i)];
        if(d.variant==350)d.subtype=sourceSupportedTrinket(d.seed);
        else if(d.variant==70)d.subtype=sourceOrdinaryPillColor(d.seed);
        else if(d.variant==50||d.variant==60)d.subtype=1;
        else if(!d.subtype)d.subtype=sourceOrdinaryPickup(d.seed,d.variant).subtype;
    }
    syncMovementBodies();cancelMove();for(auto &e:enemies)e.pathTime=0;
    particleEffect(ParticleEffect::Dirt,m.position,{0,1,0},.9f);checkpointNeeded=true;announce("COIN BEGGAR KILLED",2);
}
void Simulation::deliverBeggarExplosionDrops() {
    for(auto &m:coinBeggars)if(m.room==room&&m.blastDestroyed) {
        while(m.blastDelivered<m.blastDrops.count&&beggarRewards.size()<1024) {
            const auto &d=m.blastDrops.entries[size_t(m.blastDelivered++)];
            beggarRewards.push_back({m.position,m.room,{d.variant,0,d.seed,0,false},d.subtype});checkpointNeeded=true;
        }
    }
}
}
