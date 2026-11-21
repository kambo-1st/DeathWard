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
        if((variant==100||variant==10)&&pendingBloodRewards.size()<1024) {
            pendingBloodRewards.push_back({p.origin,p.room,variant==100?p.subtype:0,variant==10?p.subtype:1,0,p.source.pickupSeed,variant});return true;
        }
        if(variant==10||variant==100)return false;
        for(int ring=0;ring<6;++ring)for(int side=0;side<16;++side) {
            const float angle=side*Pi/8;auto at=add(p.origin,{std::cos(angle)*(1.7f+ring*.5f),0,std::sin(angle)*(1.7f+ring*.5f)});
            if(arena.roomAt(at)!=room||arena.blocked(at,.48f)||arena.reservedSupplyCache(at,.6f)||arena.path(player.position,at,.48f).empty())continue;
            bool admitted=false;
            if(variant==30)admitted=spawnOrdinaryKey(at,p.subtype,p.source.pickupSeed);
            else if(variant==40)admitted=spawnOrdinaryBomb(at,p.subtype,p.source.pickupSeed);
            else if(variant==300)admitted=spawnPill(at,TemperanceCard,p.source.pickupSeed);
            if(admitted){checkpointNeeded=true;return true;}
        }
        return false;
    });
}
void Simulation::updateCoinBeggars(float dt) {
    deliverRoomCoinBeggar();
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
}
