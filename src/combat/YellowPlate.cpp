#include "combat/Simulation.hpp"
#include "world/SourceSacrificeRoom.hpp"
#include "world/DungGeometry.hpp"

namespace dw {
void Simulation::updateYellowPlate(float dt) {
    if(room<0||room!=arena.sacrificeRoom||dead||finished||player.totalHealth()<=0)return;
    auto &site=arena.rooms[size_t(room)];auto &plate=site.yellowPlate;
    using Phase=YellowPlateState::Phase;
    if(plate.phase==Phase::Absent||plate.phase==Phase::Spent||plate.phase==Phase::Combat)return;
    const auto origin=secretCell(site,0,0);
    if(plate.phase==Phase::Idle) {
        // Native player-centre radius30, adapted through this room's content cell.
        // Walking contact only; the retained universal dodge does not disable it.
        if(player.launch||rewardOpen||shopOpen||letterOpen||storyOpen!=StoryRoom::None||floorExitRequested||
           planarDistance(player.position,origin)>=secretCellSize(site)*.75f||!arena.clear(player.position,origin,.1f))return;
        plate.phase=Phase::Pressing;plate.elapsed=0;checkpointNeeded=true;return;
    }
    if(plate.phase==Phase::Pressing) {
        // Source Switched is five nonlooping frames at30Hz; animation advances
        // before the completion dispatcher. Leaving contact does not cancel it.
        plate.elapsed+=dt;if(plate.elapsed+1e-7<5.0/30)return;
        plate.phase=Phase::Pending;checkpointNeeded=true;
        if(plate.outcome.combat) {
            if(arena.isCanyonJunction()){roomEnteredAt=stats.duration;roomClearedAt=-10;}
            roomClear=false;arena.sealRoom(room);announce("YELLOW PLATE / AMBUSH",3);
        }
        else announce("YELLOW PLATE / TRIGGERED",3);
    }
    while(plate.delivered<plate.outcome.count) {
        const auto &request=plate.outcome.entries[size_t(plate.delivered)];
        const bool solid=request.grid||request.type==6||(request.type==5&&(request.variant==50||request.variant==60));
        const float clearance=request.grid?dungClearanceRadius(secretCellSize(site)):solid?1.25f:.6f;
        // Deterministic physical canyon adapter. Keep every identity/child seed,
        // wait under capacity or blocked placement; never substitute an outcome.
        std::optional<Vector3> position;
        for(int attempt=0;attempt<160&&!position;++attempt) {
            const float angle=float(attempt+plate.delivered*17)*2.399963f;
            const auto anchor=plate.outcome.combat?site.center:origin;
            const float radius=plate.outcome.combat?3.f+float(attempt/24)*.8f:1.8f+float(attempt/24)*.7f;
            auto p=add(anchor,{std::cos(angle)*radius,0,std::sin(angle)*radius});p.y=.85f;
            if(arena.roomAt(p)!=room||arena.blocked(p,clearance)||planarDistance(p,player.position)<(plate.outcome.combat?4.f:clearance+.8f)||
               planarDistance(p,site.center)<2.3f+clearance||arena.path(origin,p,.48f).empty())continue;
            const auto near=[&](const auto &pickup){return planarDistance(p,pickup.position)<clearance+.65f;};
            if(std::any_of(enemies.begin(),enemies.end(),[&](const auto&e){return e.alive&&planarDistance(p,e.position)<clearance+e.radius+.2f;})||
               std::any_of(moneyPickups.begin(),moneyPickups.end(),near)||std::any_of(heartPickups.begin(),heartPickups.end(),near)||
               std::any_of(bombPickups.begin(),bombPickups.end(),near)||std::any_of(keyPickups.begin(),keyPickups.end(),near))continue;
            bool gate=false;
            for(int link:site.passages)for(const auto &box:arena.passages[size_t(link)].gates)if(sphereBox(p,clearance+1.5f,box))gate=true;
            if(gate)continue;
            if(solid) {
                Box body=coinDonationBody(p);
                if(request.grid){const float h=secretCellSize(site)*.5f;body=dungBounds({{p.x-h,0,p.z-h},{p.x+h,1.1f,p.z+h}});}
                if(request.type==5)body={{p.x-1.1f,0,p.z-1.1f},{p.x+1.1f,2,p.z+1.1f}};
                arena.walls.push_back(body);bool safe=!arena.path(player.position,site.center,.48f).empty();
                for(int link:site.passages){const int side=arena.passages[size_t(link)].rooms[0]==room?0:1;
                    if(arena.path(player.position,arena.doorApproach(link,side),.48f).empty())safe=false;}
                arena.walls.pop_back();if(!safe)continue;
            }
            position=p;
        }
        if(!position)return;
        const auto at=*position;
        if(plate.outcome.combat) {
            if(livingEnemies()>=limits.enemies)return;
            const auto id=spawnMonster(monsterId(request.type,request.variant),at);if(!id)return;
            findEnemy(id)->keeperSpawn=true; // Retain neutral-room residents across DW revisits.
        } else if(request.grid) {
            if(arena.breakables.size()>=4096)return;
            Breakable p;p.id=0x59454c4c000000ULL+uint64_t(room);p.kind=BreakableKind::Dung;p.room=room;
            const float h=secretCellSize(site)*.5f;p.bounds=dungBounds({{at.x-h,0,at.z-h},{at.x+h,1.1f,at.z+h}});
            p.rewardPosition=at;p.lootSeed=request.seed;p.paid=true;
            p.health=p.initialHealth=content->dung()->hits;
            arena.breakables.push_back(p);arena.rebuildWalls();
            cancelMove();
        } else if(request.type==6) {
            if(coinDonationMachines.size()>=128)return;
            // Existing expedition-wide jam/bank state also applies to a newly born machine.
            CoinDonationMachine machine;machine.position=at;machine.room=room;machine.rng=request.seed;
            if(donation.jammed)machine.phase=CoinDonationMachine::Phase::Jammed;
            if(donation.excluded)machine.phase=CoinDonationMachine::Phase::Destroyed;
            coinDonationMachines.push_back(machine);syncMovementBodies();cancelMove();
        } else if(request.type==4) {
            if(!spawnBagBomb(at,3,request.seed))return;
        } else if(request.variant==50||request.variant==60) {
            if(!spawnChest(at,request.seed,request.variant==60))return;
        } else {
            const auto choice=sourceOrdinaryPickup(request.seed,request.variant);
            if(request.variant==20) {
                if(moneyPickups.size()>=1024)return;
                MoneyPickup coin{at,sourceOrdinaryCoinValue(choice.subtype),0,true};coin.sourceSubtype=choice.subtype;
                coin.room=room;coin.timing.appear(1);moneyPickups.push_back(coin);
            } else if(request.variant==10) {
                HeartKind kind=HeartKind::Red;int amount=2;
                switch(choice.subtype){case 2:amount=1;break;case 5:amount=4;break;case 3:kind=HeartKind::Soul;break;
                    case 4:kind=HeartKind::Eternal;amount=1;break;case 6:kind=HeartKind::Black;break;case 10:kind=HeartKind::Blended;break;default:break;}
                if(!spawnHeartPickup(kind,at,amount))return;
                heartPickups.back().sourceSubtype=choice.subtype;heartPickups.back().timing.appear(redHeartAppearanceSpeed);
            } else if(choice.subtype==3||choice.subtype==5) {
                if(!spawnBagBomb(at,choice.subtype,request.seed))return;
            } else if(!spawnOrdinaryBomb(at,choice.subtype,request.seed))return;
        }
        ++plate.delivered;checkpointNeeded=true;
    }
    plate.phase=plate.outcome.combat?Phase::Combat:Phase::Spent;
}
}
