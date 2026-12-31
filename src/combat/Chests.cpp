#include "combat/Navigation.hpp"
#include "combat/Simulation.hpp"
#include "combat/ChestGeometry.hpp"
#include "world/SourceShopStock.hpp"

namespace dw {
namespace {
bool chestPlacementClear(const Simulation &s,Vector3 position) {
    if(s.dead||s.finished||s.chests.size()>=128||!std::isfinite(position.x)||
       !std::isfinite(position.y)||!std::isfinite(position.z)||s.arena.blocked(position,chestGeometry::PlacementRadius))return false;
    const int owner=s.arena.roomAt(position);if(owner<0)return false;
    const auto body=chestGeometry::body(position);
    // A new solid must never materialize around a character or another pickup.
    if(sphereBox(s.player.position,chestGeometry::PlayerRadius+.05f,body))return false;
    for(const auto &enemy:s.roomEnemies(owner))if(enemy.alive&&sphereBox(enemy.position,enemy.radius+.05f,body))return false;
    for(const auto &pickup:s.moneyPickups)if(sphereBox(pickup.position,.4f,body))return false;
    for(const auto &pickup:s.heartPickups)if(sphereBox(pickup.position,.4f,body))return false;
    for(const auto &pickup:s.chestSupplies)if(sphereBox(pickup.position,.4f,body))return false;
    for(const auto &pickup:s.bombPickups)if(sphereBox(pickup.position,.4f,body))return false;
    for(const auto &pickup:s.keyPickups)if(sphereBox(pickup.position,.4f,body))return false;
    for(const auto &key:s.arena.keys)if(!key.collected&&sphereBox(key.position,.6f,body))return false;
    for(const auto &pickup:s.trinketPickups)if(sphereBox(pickup.position,.4f,body))return false;
    for(const auto &pickup:s.pillPickups)if(sphereBox(pickup.position,.4f,body))return false;
    for(const auto &pickup:s.machineCollectibles)if(sphereBox(pickup.position,.4f,body))return false;
    return true;
}
}
void Simulation::deliverRoomChests(int index) {
    const auto &spawns=arena.rooms[size_t(index)].chestSpawns;
    auto &delivered=rooms[size_t(index)].roomChestsDelivered;
    delivered.resize(spawns.size(),false);
    for(size_t i=0;i<spawns.size();++i) {
        if(delivered[i]||!spawnChest(spawns[i].preferred,spawns[i].pickupSeed,spawns[i].golden))continue;
        // Already present on entry: no clear-reward birth wait. Keep the source
        // cell even when enclosed by rocks; never move it onto reachable floor.
        auto &chest=chests.back();chest.age=.8f;chest.placedInLayout=true;
        delivered[i]=true;
    }
}
bool Simulation::spawnChest(Vector3 position,uint32_t seed,bool golden) {
    if(!seed||!chestPlacementClear(*this,position))return false;
    const int owner=arena.roomAt(position);
    ChestPickup chest;chest.position=position;chest.room=owner;chest.seed=seed;
    chest.heartAppearanceSpeed=redHeartAppearanceSpeed;
    chest.golden=golden;chest.nativeLoot=golden||sourceWoodenChestLoot;
    uint32_t poolSeed=0;
    chest.contents=golden?goldenChestContents(seed,nullptr,nullptr,&poolSeed):chest.nativeLoot?woodenChestContents(seed):chestPickupBatches(seed);
    if(chest.nativeLoot)for(auto &d:chest.contents) {
        // Category/seed/policy snapshot at birth. Native pool previews are non-consuming;
        // their item commits against current history only when opening succeeds.
        if(d.variant==100&&golden) {
            chest.collectiblePoolSeed=poolSeed;chest.poolHangerAvailable=wireCoatHanger.available;chest.poolSqueezyAvailable=squeezy.available;chest.poolLatchKeyAvailable=latchKey.available;
            chest.poolPending=sourceChestPoolHistory;
            d.subtype=chest.poolPending?chestCollectiblePool.draw(poolSeed,false,chest.poolHangerAvailable,chest.poolSqueezyAvailable,chest.poolLatchKeyAvailable):
                (chest.poolSqueezyAvailable||chest.poolLatchKeyAvailable)?ChestCollectiblePool{}.draw(poolSeed,false,chest.poolHangerAvailable,chest.poolSqueezyAvailable,chest.poolLatchKeyAvailable):
                wireCoatHanger.available?sourceTwoCollectibleChoice(poolSeed,32,255):255;
        }
        else if(d.variant==350)d.subtype=sourceSupportedTrinket(d.seed); // Existing bounded pool.
        else if(d.variant==70)d.subtype=sourceOrdinaryPillColor(d.seed);
        else if(d.variant==300)d.subtype=TemperanceCard; // Existing bounded card producer.
        else if(d.variant==50||d.variant==60)d.subtype=1;
        else if(d.variant!=100)d.subtype=sourceOrdinaryPickup(d.seed,d.variant).subtype;
    }
    chests.push_back(std::move(chest));
    syncMovementBodies();
    // Paths chosen before this birth must respect the newly occupied floor.
    if(!movePath_.empty()) {
        auto route=playerWalkPath(arena,room,player.position,movePath_.back());
        movePath_=std::move(route);waypoint_=0;
        if(movePath_.empty())cancelMove();
    }
    checkpointNeeded=true;return true;
}

void Simulation::updateChests(float dt) {
    struct Nested {size_t chest,drop;Vector3 at;};std::vector<Nested> nested;
    for(size_t index=0;index<chests.size();++index) {
        auto &chest=chests[index];
        if(chest.room!=room)continue;
        chest.age+=dt;
        // Arena movement/navigation owns the solid body in both states. This
        // local check only admits touch opening, never repairs penetration.
        const auto delta=sub(player.position,chest.position);
        const float stopX=chestGeometry::StopX,stopZ=chestGeometry::StopZ;
        const bool touching=std::abs(delta.x)<=stopX+chestGeometry::ContactMargin&&
                            std::abs(delta.z)<=stopZ+chestGeometry::ContactMargin;
        if(!chest.opened) {
            if(chest.age<.8f||dead||player.totalHealth()<=0||!touching||
               !arena.clear(player.position,chest.position,.15f))continue;
            if(chest.golden) {
                if(!goldenChests.enabled||goldenChests.keyCost<0||goldenChests.keyCost>5)continue;
                if(!goldenKey&&keys<goldenChests.keyCost)continue;
                if(!goldenKey)keys-=goldenChests.keyCost;
                announce(goldenKey?"GOLDEN CHEST / GOLD KEY USED":"GOLDEN CHEST / UNLOCKED",2);
            }
            if(chest.poolPending){
                for(auto &drop:chest.contents)if(drop.variant==100)
                    drop.subtype=chestCollectiblePool.draw(chest.collectiblePoolSeed,true,chest.poolHangerAvailable,chest.poolSqueezyAvailable,chest.poolLatchKeyAvailable);
                chest.poolPending=false;
            }
            chest.opened=true;chest.openAge=0;checkpointNeeded=true;
            continue; // Opening starts now, without retroactive time.
        }
        chest.openAge+=dt;
        if(chest.openAge<.4f)continue;
        for(size_t i=0;i<chest.contents.size();++i) {
            auto &drop=chest.contents[i];if(drop.delivered)continue;
            if((drop.variant==20&&moneyPickups.size()>=1024)||
               (drop.variant==10&&heartPickups.size()>=1024)||
               (drop.variant==30&&keyPickups.size()>=1024)||(drop.variant==40&&bombPickups.size()>=1024)||
               (drop.variant==100&&machineCollectibles.size()>=256)||(drop.variant==350&&trinketPickups.size()>=1024)||
               ((drop.variant==70||drop.variant==300)&&pillPickups.size()>=1024)||((drop.variant==50||drop.variant==60)&&chests.size()>=128))continue;
            // Deterministic reachable scatter; do not lose or reroll a blocked
            // drop. Capacity/terrain failures retry this same drop later.
            std::optional<Vector3> position;
            for(int attempt=0;attempt<96&&!position;++attempt) {
                const float angle=float(i)*2.399963f+float(attempt%24)*2*Pi/24;
                const float radius=1.9f+float(attempt/24)*.8f;
                const Vector3 at{chest.position.x+std::cos(angle)*radius,.85f,chest.position.z+std::sin(angle)*radius};
                if(arena.roomAt(at)!=room||arena.blocked(at,.48f)||arena.reservedSupplyCache(at,.5f)||
                   !arena.clear(chest.position,at,.25f)||arena.path(player.position,at,.48f).empty())continue;
                const auto near=[&](const auto &p){return planarDistance(p.position,at)<.75f;};
                if(std::any_of(moneyPickups.begin(),moneyPickups.end(),near)||
                   std::any_of(heartPickups.begin(),heartPickups.end(),near)||
                   std::any_of(chestSupplies.begin(),chestSupplies.end(),near)||
                   std::any_of(bombPickups.begin(),bombPickups.end(),near)||
                   std::any_of(keyPickups.begin(),keyPickups.end(),near)||
                   std::any_of(trinketPickups.begin(),trinketPickups.end(),near)||
                   std::any_of(pillPickups.begin(),pillPickups.end(),near)||
                   std::any_of(machineCollectibles.begin(),machineCollectibles.end(),near))continue;
                // Nested solids must pass their full admission footprint here.
                // Otherwise the first pickup-sized candidate could fail forever.
                if((drop.variant==50||drop.variant==60)&&!chestPlacementClear(*this,at))continue;
                bool gate=false;
                for(int p:arena.rooms[size_t(room)].passages)for(auto box:arena.passages[size_t(p)].gates)
                    gate|=sphereBox(at,.5f,box);
                if(!gate)position=at;
            }
            if(!position)continue;
            if(drop.variant==20) {
                MoneyPickup coin{*position,sourceOrdinaryCoinValue(drop.subtype),0,true};
                coin.sourceSubtype=drop.subtype;coin.room=room;coin.timing.appear(1);moneyPickups.push_back(coin);
            } else if(drop.variant==10) {
                HeartKind kind=HeartKind::Red;int amount=2;
                switch(drop.subtype) {
                case 2:amount=1;break;case 5:amount=4;break;
                case 3:kind=HeartKind::Soul;break;case 4:kind=HeartKind::Eternal;amount=1;break;
                case 6:kind=HeartKind::Black;break;case 10:kind=HeartKind::Blended;break;
                default:break;
                }
                if(!spawnHeartPickup(kind,*position,amount))continue;
                heartPickups.back().sourceSubtype=drop.subtype;
                heartPickups.back().timing.appear(chest.heartAppearanceSpeed);
            } else if(drop.variant==30) {
                if(chest.nativeLoot&&drop.subtype==2){if(!spawnGoldenKey(*position,drop.seed))continue;}
                else if(!spawnOrdinaryKey(*position,drop.subtype,chest.nativeLoot?drop.seed:chest.seed))continue;
            } else if(drop.variant==40) {
                if(chest.nativeLoot&&(drop.subtype==3||drop.subtype==5)){if(!spawnBagBomb(*position,drop.subtype,drop.seed))continue;}
                else if(!spawnOrdinaryBomb(*position,drop.subtype,chest.nativeLoot?drop.seed:chest.seed))continue;
            } else if(chest.nativeLoot&&drop.variant==350) {
                if(!spawnTrinket(*position,{"isaac",ItemKind::Trinket,uint32_t(drop.subtype)},drop.seed))continue;
            } else if(chest.nativeLoot&&(drop.variant==70||drop.variant==300)) {
                if(!spawnPill(*position,drop.subtype,drop.seed))continue;
            } else if(chest.nativeLoot&&drop.variant==100) {
                if(!content->item({"isaac",ItemKind::Collectible,uint32_t(drop.subtype)}))continue;
                const ItemKey item{"isaac",ItemKind::Collectible,uint32_t(drop.subtype)};
                machineCollectibles.push_back({*position,room,drop.subtype,supportedActive(item)?activeCapacity(item):0});
            } else if(chest.nativeLoot&&(drop.variant==50||drop.variant==60)) {
                nested.push_back({index,i,*position});continue; // Admit after iteration; vector may grow.
            } else continue;
            drop.delivered=true;checkpointNeeded=true;
        }
    }
    for(const auto &pending:nested) {
        const auto drop=chests[pending.chest].contents[pending.drop];
        if(spawnChest(pending.at,drop.seed,drop.variant==60)) {
            chests[pending.chest].contents[pending.drop].delivered=true;
            checkpointNeeded=true;
        }
    }
    deliverRoomChests(room); // Deferred admission gets no retroactive update.
}

void Simulation::updateChestSupplies(float dt) {
    std::erase_if(chestSupplies,[&](auto &pickup) {
        if(pickup.room!=room)return false;
        pickup.timing.advance(dt);
        if(pickup.timing.phase==CoinTiming::Phase::Gone)return true;
        // Legacy explicit fixture actors; normal chest births use shared key/bomb actors.
        // Coin timing is an explicit presentation adapter, not key/bomb parity.
        int &amount=pickup.bomb?dynamite:keys;
        if(!pickup.timing.collectible()||amount>=(pickup.bomb?MaxDynamite:99)||player.totalHealth()<=0||
           planarDistance(player.position,pickup.position)>=1||!arena.clear(player.position,pickup.position,.1f))return false;
        ++amount;pickup.timing.collect();checkpointNeeded=true;return false;
    });
}
} // namespace dw
