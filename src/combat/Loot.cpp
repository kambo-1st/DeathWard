#include "combat/Simulation.hpp"

namespace dw {
void Simulation::deliverRoomCoins(int index) {
    const auto &spawns=arena.rooms[size_t(index)].coinSpawns;
    auto &delivered=rooms[size_t(index)].roomCoinsDelivered;
    delivered.resize(spawns.size(),false);
    if(dead||finished||moneyPickups.size()>=1024)return;
    for(size_t i=0;i<spawns.size()&&moneyPickups.size()<1024;++i) {
        const auto &spawn=spawns[i];
        if(delivered[i]||spawn.subtype<1||spawn.subtype>3||arena.roomAt(spawn.preferred)!=index||
           arena.blocked(spawn.preferred,.48f))continue;
        // Keep the original cell and resolved identity on blocked/capacity
        // retries. Preplaced coins start idle, without a clear-reward birth gate.
        MoneyPickup coin{spawn.preferred,sourceOrdinaryCoinValue(spawn.subtype)};
        coin.sourceSubtype=spawn.subtype;coin.room=index;coin.placedInLayout=true;
        moneyPickups.push_back(coin);delivered[i]=true;checkpointNeeded=true;
    }
}
void Simulation::prepareMoney() {
    // A separate stream keeps loot from changing room layouts, groups or attacks.
    Random rng(seed_ ^ 0x4d4f4e4559475244ULL);
    for (int index = 0; index < arena.roomCount(); ++index) {
        const auto &layout = arena.rooms[size_t(index)];
        if(coinClearRewards&&floor==0&&!surveyTutorial&&arena.profile.active()&&arena.theme==MissionTheme::Canyon&&
           layout.kind==RoomKind::Combat&&layout.story==StoryRoom::None)continue;
        if(layout.secret)continue;
        if(layout.wholeSourceContents||layout.sourceCombatTemplate>=0||layout.sourceObstacleTemplate>=0||layout.sourceTreasureTemplate>=0)continue;
        const int maximum = std::clamp(int(layout.usableArea() / 260), 1, 4);
        const int count = index == 0 ? 1 + int(rng.bounded(2)) : int(rng.bounded(maximum + 1));
        for (int pile = 0; pile < count; ++pile)
            for (int attempt = 0; attempt < 120; ++attempt) {
                const Vector3 point{rng.real(layout.bounds.min.x + 1, layout.bounds.max.x - 1), .85f,
                                    rng.real(layout.bounds.min.z + 1, layout.bounds.max.z - 1)};
                if (arena.roomAt(point) != index || arena.blocked(point, .65f) ||
                    (arena.supplyCache.room >= 0 && sphereBox(point,.65f,arena.supplyCache.bounds)) ||
                    distance(point, arena.entrance) < 2.5f || distance(point, layout.objective) < 2.5f ||
                    distance(point, layout.entry) < 2.5f || distance(point, layout.exit) < 2.5f)
                    continue;
                if (std::any_of(moneyPickups.begin(), moneyPickups.end(),
                                [&](const auto &coin) { return distance(point, coin.position) < 2; }) ||
                    std::any_of(arena.keys.begin(), arena.keys.end(),
                                [&](const auto &key) { return distance(point, key.position) < 2; }))
                    continue;
                Vector3 start = layout.center;
                start.y = .85f;
                if (arena.blocked(start, .48f))
                    start = layout.entry;
                if (arena.path(start, point, .48f).empty())
                    continue;
                moneyPickups.push_back({point, 1 + int(rng.bounded(5)), 1, false});
                break;
            }
    }
    if(hasSourceShop(arena.shopRoom))std::erase_if(moneyPickups,[&](const auto &coin){return arena.roomAt(coin.position)==arena.shopRoom;});
}
void Simulation::dropMoney(const Enemy &enemy) {
    const auto &layout=arena.rooms[size_t(room)];
    if(coinClearRewards&&floor==0&&!surveyTutorial&&arena.profile.active()&&arena.theme==MissionTheme::Canyon&&
       layout.kind==RoomKind::Combat&&layout.story==StoryRoom::None&&!debugScenario) return; // Source ordinary kills have no generic money roll.
    if(canyonBoss(enemy.bossKind)&&arena.profile.active())return; // Dedicated Canyon payout; legacy Mine retains ordinary drops.
    const auto *definition = content->monster(enemy.monster);
    // Summoned offspring and permanent hazards must not become an infinite farm.
    if (enemy.friendly || enemy.generation > 0 || (definition && definition->roomHazard))
        return;
    Random rng(seed_ ^ 0x4d4f4e455944524fULL ^ (enemy.id * 0x9e3779b97f4a7c15ULL));
    if (rng.bounded(100) >= 35)
        return;
    const int value = 1 + int(rng.bounded(5));
    const Vector3 origin{enemy.position.x, .85f, enemy.position.z};
    // Flying enemies can die above rock: find nearby walkable ground for the drop.
    for (int ring = 0; ring <= 12; ++ring)
        for (int direction = 0; direction < (ring ? 16 : 1); ++direction) {
            const auto point =
                add(origin, rotateY({float(ring) * .5f, 0, 0}, float(direction) * 2 * Pi / 16));
            if (arena.blocked(point, .55f))
                continue;
            // Bound long cheat/stress sessions by stacking nearby drops when full.
            if (moneyPickups.size() >= 1024) {
                auto nearest=moneyPickups.end();
                for(auto it=moneyPickups.begin();it!=moneyPickups.end();++it)
                    if(!it->sourceSubtype&&(nearest==moneyPickups.end()||distance(it->position,point)<distance(nearest->position,point)))nearest=it;
                if(nearest!=moneyPickups.end())nearest->value=std::min(1000000,nearest->value+value);
            } else
                moneyPickups.push_back({point, value, 0, true});
            return;
        }
}
void Simulation::updateMoney(float dt) {
    uint64_t collected = 0;
    for (auto &coin : moneyPickups) {
        if(coin.sourceSubtype) {
            if(coin.room!=room)continue;
            coin.age+=dt;coin.timing.advance(dt);
            if(!coin.timing.collectible()||player.totalHealth()<=0||money()>=99||
               distance(player.position,coin.position)>1.25f||!arena.clear(player.position,coin.position,.1f))continue;
            const auto amount=std::min({uint64_t(coin.value),uint64_t(99)-money(),MaxMoney-moneyCollected});
            if(!amount)continue;
            moneyCollected+=amount;collected+=amount;coin.timing.collect();
            audioCues.push(AudioCueKind::Pickup,coin.position);effectVisual(coin.position,.45f,0,.3f);
            continue; // Entire source coin is consumed, including value clipped at 99.
        }
        coin.age += dt;
        if (player.totalHealth() <= 0 || (coin.dropped && coin.age < .45f) ||
            distance(player.position, coin.position) > 1.25f ||
            !arena.clear(player.position, coin.position, .1f))
            continue;
        const auto amount = std::min({uint64_t(coin.value), MaxMoney - money(), MaxMoney - moneyCollected});
        if (!amount)
            continue;
        moneyCollected += amount;
        collected += amount;
        coin.value -= int(amount);
        audioCues.push(AudioCueKind::Pickup, coin.position);
        effectVisual(coin.position, .45f, 0, .3f);
    }
    std::erase_if(moneyPickups, [](const auto &coin) { return coin.sourceSubtype?coin.timing.phase==CoinTiming::Phase::Gone:coin.value==0; });
    // Keep encounter instructions visible; the wallet itself updates immediately.
    if (collected)
        checkpointNeeded = true;
    deliverRoomCoins(room); // Deferred admission cannot collect retroactively.
}
} // namespace dw
