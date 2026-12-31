#include "world/plateau/Surface.hpp"
#include "autoplay/Session.hpp"
#include "combat/CanyonCampfire.hpp"
#include "combat/PlayerShooting.hpp"
#include "combat/HeartPickup.hpp"
#include "combat/LobFlight.hpp"
#include "combat/Navigation.hpp"
#include "combat/CanoeBoarding.hpp"
#include "core/CanyonMap.hpp"
#include "items/Items.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/PedestalGeometry.hpp"
#include <chrono>
#include <iomanip>
#include <set>

namespace dw::autoplay {
namespace {
constexpr float RoomLimitSeconds=120.f;
bool sameTarget(const Objective &a,const Objective &b) {
    return a.goal==b.goal && distance(a.position,b.position)<.01f;
}
bool optionalPickup(Goal goal) {
    return goal==Goal::Heal || goal==Goal::Key || goal==Goal::Supply || goal==Goal::Coin ||
           goal==Goal::Buy || goal==Goal::Browse || goal==Goal::Survey;
}
bool onScreenAt(Vector3 p,const Camera3D &camera,int width,int height) {
    const auto xy=GetWorldToScreenEx(p,camera,width,height);
    return xy.x>=0 && xy.x<width && xy.y>=0 && xy.y<height &&
           !CheckCollisionPointRec(xy,CanyonMap::mini(width,height));
}
int locks(const Simulation &s) {
    return int(std::count_if(s.arena.passages.begin(),s.arena.passages.end(),[](const auto &p){return p.locked;}));
}
int sold(const Simulation &s) {
    return s.shopUpgradeSold+s.shopHeartSold+s.shopKeySold+s.shopBombSold+s.shopCardSold+
           int(std::count_if(s.upgradedShop.begin(),s.upgradedShop.end(),[](const auto &offer){return offer.sold;}));
}
template<class Timing> bool present(const Timing &t) {
    return t.collectible() || t.phase==Timing::Phase::Appear;
}

// Use the shop's displayed prices. Ignore random bag contents, unidentified
// pills and the identity of future drops when choosing what to buy.
template<class Visible> void shop(const Simulation &s,View &v,Visible visible) {
    if(!s.hasSourceShop(s.room))return;
    auto offer=[&](Vector3 at,int price,Stock kind,int id=0) {
        if(!visible(at))return;
        if(price>0 && uint64_t(price)<=v.coins)v.paidContacts.push_back({at,1.1f});
        int value=0;
        if(kind==Stock::Power) {
            const auto copies=s.itemStacks({"isaac",ItemKind::Collectible,uint32_t(id)});
            if(id==64)value=s.steamSaleDiscounts?3:-1;
            if(id==250)value=copies?-1:v.dynamite?1:4;
            // Unidentified pills are not usable by the current policy.
            if(id==195)value=-1;
        }
        if(kind!=Stock::None)v.objectives.push_back({Goal::Buy,at,false,kind,price,-1,value});
    };
    auto heart=[&](HeartKind kind) {
        auto health=s.player.sourceHealth();
        if(!applyHeartPickup(health,kind,2))return Stock::None;
        return kind==HeartKind::Soul?Stock::Armor:Stock::Heart;
    };
    const Stock power=s.items.size()<256?Stock::Power:Stock::None;
    const Stock key=s.keys<99&&!s.goldenKey?Stock::Key:Stock::None;
    const Stock bomb=s.dynamite<MaxDynamite?Stock::Dynamite:Stock::None;
    if(s.shopVariationActive()&&!s.shopUpgradeSold)
        offer(s.shopUpgradePosition(),s.shopPrice(s.shopUpgradePrice,s.shopUpgradeSlot),power,s.shopUpgradeItem);
    if(s.shopHeartDelivered&&!s.shopHeartSold)
        offer(s.shopHeartPosition(),s.shopPrice(s.shopHeartBasePrice(),s.shopHeartSlot),heart(s.shopHeartKind));
    if(s.shopKeyDelivered&&!s.shopKeySold)
        offer(s.shopKeyPosition(),s.shopPrice(s.shopKeyPrice,s.shopKeySlot),key);
    if(s.shopBombDelivered&&!s.shopBombSold)
        offer(s.shopBombPosition(),s.shopPrice(s.shopBombPrice,s.shopBombSlot),bomb);
    if(s.shopCardDelivered&&!s.shopCardSold)
        offer(s.shopCardPosition(),s.shopPrice(s.bloodMachineTuning.cardPrice,s.shopCardSlot),Stock::None);
    for(const auto &item:s.upgradedShop)if(item.delivered && !item.sold && item.supported()) {
        Stock kind=Stock::None;
        switch(item.category) {
        case 0:kind=heart(HeartKind::Red);break;
        case 1:kind=bomb;break;
        case 3:kind=key;break;
        case 4:kind=heart(HeartKind::Soul);break;
        case 5:
            if(s.batteryTuning.enabled && s.activeItem && s.activeItem->charge<activeCapacity(s.activeItem->item))
                kind=Stock::Battery;
            break;
        case 7:if(s.grabBagTuning.enabled)kind=Stock::Bag;break;
        case 8:kind=power;break;
        }
        offer(item.position,s.upgradedShopPrice(item.slot),kind,item.item);
    }
    if(v.coins && s.coinDonationTuning.enabled)
        for(const auto &m:s.coinDonationMachines)
            if(m.room==s.room && visible(m.position) && m.phase!=CoinDonationMachine::Phase::Destroyed &&
               m.phase!=CoinDonationMachine::Phase::Jammed)v.paidContacts.push_back({m.position,1.6f});
}
// A trail through a cleared room is useful only if it leads somewhere new.
// The atlas routes through known, cleared sites. Look just one visible exit
// beyond them, without looking up what's inside an undiscovered room.
void explore(const Simulation &s,Observation &o,const std::vector<Berth> &berths={},int shop=-1) {
    const auto &arena=s.arena;
    struct Path {int legs=-1,link=-1,side=-1,boat=-1; Vector3 approach{}; bool locked=false;};
    std::vector<Path> paths(arena.roomCount());
    paths[s.room].legs=0;
    std::vector<int> pending{s.room};
    auto trail=[&](int room,int link) {
        const auto &door=arena.passages[link];
        const int side=door.rooms[0]==room?0:1;
        return Path{1,link,side,-1,arena.doorApproach(link,side),door.locked};
    };
    auto boat=[](const Berth &b){return Path{1,-1,-1,b.route,b.shore};};
    auto extend=[&](int room,Path next) {
        if(room!=s.room)next=paths[room];
        next.legs=paths[room].legs+1;
        return next;
    };
    // Same visibility and traversal restrictions as the atlas, extended
    // with canoe destinations learned at a boarding prompt.
    for(size_t i=0;i<pending.size();++i) {
        const int room=pending[i];
        auto visit=[&](int next,Path leg) {
            if(paths[next].legs>=0 || !CanyonMap::seen(s,next) || !CanyonMap::cleared(s,next))return;
            paths[next]=extend(room,leg);
            pending.push_back(next);
        };
        for(int link:arena.rooms[room].passages) {
            const auto &door=arena.passages[link];
            if(!CanyonMap::linkShown(s,door) || !door.open() ||
               (arena.isCanyonCrossing()&&!CanyonCrossing::permits(link,room)))continue;
            visit(door.rooms[door.rooms[0]==room?1:0],trail(room,link));
        }
        for(const auto &b:berths)if(b.room==room && b.destination>=0 && !b.blocked)
            visit(b.destination,boat(b));
    }
    o.view.exits.clear();
    o.passages.clear();
    auto addExit=[&](const Path &p) {
        o.view.exits.push_back({p.approach,p.legs,p.locked,p.boat});
        o.passages.emplace_back(p.link,p.side);
    };
    if(shop>=0 && paths[shop].legs>0){addExit(paths[shop]);return;}
    for(int room=0;room<arena.roomCount();++room) {
        if(paths[room].legs<0)continue;
        for(int link:arena.rooms[room].passages) {
            const auto &door=arena.passages[link];
            if(!CanyonMap::linkShown(s,door) || door.sealed[0] || door.sealed[1] ||
               (door.locked && !s.goldenKey && s.keys<s.keyedDoorCost) ||
               (arena.isCanyonCrossing()&&!CanyonCrossing::permits(link,room)))continue;
            const int next=door.rooms[door.rooms[0]==room?1:0];
            if(CanyonMap::seen(s,next) && CanyonMap::cleared(s,next))continue;
            addExit(extend(room,trail(room,link)));
        }
        for(const auto &b:berths)if(b.room==room && !b.blocked &&
             (b.destination<0 || !CanyonMap::seen(s,b.destination) || !CanyonMap::cleared(s,b.destination)))
            addExit(extend(room,boat(b)));
    }
}
}
Observation observe(const Simulation &s,const Camera3D &camera,int width,int height,int combatTicks) {
    Observation o;
    auto &v=o.view;
    v.position=s.player.position;
    v.testimony=s.testimony();
    v.fighting=!s.roomClear;
    v.dodgeReady=s.player.dodgeCooldown<=0;
    v.coins=s.money();
    v.keys=s.keys;
    v.health=s.player.totalHealth();
    v.dynamite=s.dynamite;
    if(s.activeItem && s.activeItem->charge==activeCapacity(s.activeItem->item) && !s.canoeTrip) {
        const auto hp=s.player.sourceHealth();
        v.missingRed=hp.redCapacity()-hp.red;
        v.healing=s.yumHeart.healing;
        const auto &held=s.activeItem->item;
        if(held==YumHeartKey)v.ready=Tool::Heal;
        if(held==BookOfShadowsKey && s.bookProtectionRemaining<=0 && s.player.hurt<=0)v.ready=Tool::Shield;
        if(held==IvBagKey && !v.fighting && s.ivBagCooldown<=0 && s.player.dodge<=0 &&
           !hp.rotten && !hp.bone && hp.red-s.bloodMachineTuning.healthCost>=4 &&
           s.bloodMachineTuning.payoutScale>0)v.ready=Tool::Trade;
    }
    v.blastRadius=s.dynamiteBlastRadius();
    v.fuse=s.inventoryBombTuning?s.inventoryBombTuning->fuseSeconds():DynamiteFuse;
    // The multi-stage item and carried enemy explosives are different tools.
    v.canPlace=v.fighting && v.dynamite>0 && s.dynamiteCooldown<=0 && s.player.dodge<=0 &&
               !s.player.launch && !s.carriedBomb() && !s.itemStacks(ItemId::Braid);
    const auto stats=s.effectivePlayerStats();
    v.pace=WalkingPace(Player::AcceptedWalkingPace).worldSpeed(stats);
    const auto gun=AcceptedPlayerShooting.resolve(stats);
    v.reach=gun.enabled()?gun.reach:0;
    v.interval=gun.intervalSeconds;
    const auto forward=unit(horizontal(sub(camera.target,camera.position)));
    const Vector3 right{-forward.z,0,forward.x};
    const auto onScreen=[&](Vector3 p) {
        return onScreenAt(p,camera,width,height);
    };
    if(!v.fighting) {
        explore(s,o);
        // The atlas exposes the active site's purpose and exit. Loose
        // pickups must actually be on screen and outside paid shop stock.
        const auto room=s.room;
        if(!s.rooms[room].rewardTaken && s.rewardAvailable(room))
            v.objectives.push_back({Goal::Upgrade,s.rewardPosition(room),!s.hasSourceTreasure(room)});
        else if(s.canUseFloorExit())
            v.objectives.push_back({Goal::Descend,s.arena.exit,true});
        auto loose=[&](const auto &p) {
            return p.room==room && !p.shopStock && p.upgradedShopSlot<0 && onScreen(p.position) &&
                   present(p.timing);
        };
        for(const auto &h:s.heartPickups)if(loose(h)) {
            auto health=s.player.sourceHealth();
            if(applyHeartPickup(health,h.kind,h.amount))v.objectives.push_back({Goal::Heal,h.position});
        }
        for(const auto &k:s.keyPickups)if(loose(k) && (k.sourceSubtype==2?!s.goldenKey:s.keys<99))
            v.objectives.push_back({Goal::Key,k.position});
        for(const auto &k:s.arena.keys)
            if(k.room==room && !k.collected && s.rooms[room].cleared && onScreen(k.position))
                v.objectives.push_back({Goal::Key,k.position});
        for(const auto &p:s.moneyPickups) {
            if(p.value<=0 || !onScreen(p.position))continue;
            if(p.sourceSubtype) {
                if(p.room!=room || v.coins>=99 || !present(p.timing))continue;
            } else if(v.coins>=MaxMoney || s.arena.roomAt(p.position)!=room)continue;
            v.objectives.push_back({Goal::Coin,p.position});
        }
        if(s.dynamite<MaxDynamite)
            for(const auto &b:s.bombPickups)if(loose(b))v.objectives.push_back({Goal::Supply,b.position});
        shop(s,v,onScreen);
    }
    // Keep nearby beams even if only the middle of a live beam is visible.
    auto beam=[&](Vector3 from,Vector3 to,float radius,bool charging) {
        if(distance(from,to)<.01f)return;
        const Danger lane{from,{},radius,false,to,charging};
        const auto closest=lane.nearest(v.position);
        if(distance(closest,v.position)<=RollDistance+2 && (charging || onScreen(closest)))
            v.dangers.push_back(lane);
    };
    for(const auto &h:s.hazards)if(h.alive && h.ownedBeam && h.harmsPlayer && h.fadeAge<0)
        beam(h.origin,h.position,h.radius,false);
    // Sight is a zero-width ray. A visible enemy can still be behind
    // cover for the current gun, especially after a projectile size change.
    const float shotRadius=primaryPlayerAttack(s,s.player.shotDamage,s.player.nextRound==6).radius;
    for(const auto &e:s.enemies) {
        if(!e.alive || e.friendly || e.state==EnemyState::Buried || e.state==EnemyState::Teleporting ||
           (e.adultLeech && e.adultLeech->intangible) || (e.environment && e.environment->spent) ||
           !onScreen(e.position))continue;
        const auto *body=e.kind==EnemyKind::Monster?s.content->monster(e.monster):nullptr;
        // Vis telegraphs every firing direction during windup. Project the
        // visible facing only as far as the first solid piece of cover.
        if(body && e.state==EnemyState::Windup) {
            const auto *vis=s.content->vis(e.monster);
            if(vis && vis->beamConfigured) {
                const auto f=e.facing;
                const Vector3 lanes[]{f,mul(f,-1),{-f.z,0,f.x},{f.z,0,-f.x}};
                for(int i=0;i<vis->beams;++i) {
                    const auto dir=lanes[i];
                    const auto origin=add(e.position,{dir.x*vis->originX,vis->beamHeight-.85f,0});
                    const auto line=mul(dir,vis->beamRange);
                    const auto hit=s.arena.trace(origin,add(origin,line),.05f);
                    beam(origin,add(origin,mul(line,hit.hit?hit.t:1.f)),vis->beamRadius,true);
                }
            }
        }
        // A returning attack is a moving hazard, even though its owner
        // created an enemy body rather than a projectile.
        if(e.returningBody)
            v.dangers.push_back({e.position,e.velocity,e.radius});
        else if(groundCampfire(e) || (body && body->roomHazard) || (e.segmentHead && s.content->shell(e.monster)))
            v.dangers.push_back({e.position,{},e.radius});
        else {
            // Hitting a closed hatch delays its next opening. Recognise
            // the exposed pose without reading its cooldown or AI clock.
            const auto *host=s.content->host(e.monster);
            const bool closed=host && host->armored && e.state!=EnemyState::Exposed;
            // These are the visible ore-covered segments and recognizable
            // enemy archetypes. Never inspect a destination or spawn timer.
            const bool armored=e.segmentedEncounter && e.segmentArmor>0;
            const bool flees=body && body->motion==MonsterMotion::Flee;
            const auto *legs=body?s.content->longLegs(e.monster):nullptr;
            const auto *maw=body?s.content->maw(e.monster):nullptr;
            const auto *boil=body?s.content->boil(e.monster):nullptr;
            const bool stationaryGrowth=(boil && !boil->walking) || (body && s.content->sack(e.monster));
            // A visible Duke keeps replacing its escorts. Use the same
            // pursuit and fallback shots as other mobile spawners.
            const bool spawner=(flees && body->attack==MonsterAttack::Spawn) || bool(e.duke);
            const bool frontalArmor=body && s.content->knight(e.monster) && s.content->maskArmor(e.monster);
            v.targets.push_back({e.position,e.radius,!closed && !armored && s.arena.sight(v.position,e.position) &&
                !s.arena.trace(v.position,e.position,shotRadius).hit,e.bossKind!=BossKind::None,e.id,
                spawner,closed,armored,flees,{},legs && !legs->flee,
                maw && maw->homing,stationaryGrowth,{},frontalArmor});
        }
    }
    // The purple homing shots are visually distinct. Only use shots on screen.
    for(const auto &p:s.projectiles)if(p.alive && p.hostile && !p.ignoresPlayer && onScreen(p.position)) {
        v.dangers.push_back({p.position,p.velocity,p.radius,p.kind==ProjectileKind::Homing && p.sourceHoming});
        // A green lob can miss the player and still explode nearby. Estimate
        // its landing from this sighting, including impacts on walls or slopes.
        if(v.testimony && p.kind==ProjectileKind::Ipecac && p.blastRadius>0 &&
           p.flightRetention>0 && !p.noWallCollision) {
            auto at=p.position;
            float up=p.velocity.y;
            constexpr float dt=1.f/30;
            for(int n=0;n<30;++n) {
                auto end=add(at,mul(horizontal(p.velocity),dt));
                end.y+=advanceLobHeight(up,p.gravity,p.flightRetention,dt);
                const auto hit=s.arena.trace(at,end,p.radius);
                if(hit.hit) {
                    v.dangers.push_back({add(at,mul(sub(end,at),hit.t)),{},p.blastRadius});
                    break;
                }
                at=end;
            }
        }
    }
    // Probe only short local steps. A clear line for a shot need not be walkable.
    const float probe=v.homingShotVisible()?RollDistance:v.dodgeProbe();
    for(int i=0;i<8;++i) {
        const auto dir=unit(add(mul(forward,std::round(std::cos(i*Pi/4))),
                                mul(right,std::round(std::sin(i*Pi/4)))));
        auto free=[&](float d) {
            auto end=add(v.position,mul(dir,d));
            // A horizontal probe hits the far side of the grade even when
            // the same WASD hold walks uphill. Keep the current layer and
            // let the normal swept movement check reject discontinuities.
            if(auto* routes=highRoutes::get(s.arena);routes&&
               (routes->lifted(s.room)||routes->onDeck(v.position))){
                auto level=s.arena.canyon->basin()->crossing->floor(end,
                    CanyonCrossing::walkingPad(pedestalGeometry::PlayerRadius));
                if(!level)return false;
                end.y=*level+.85f;
            }
            return s.arena.clear(v.position,end,pedestalGeometry::PlayerRadius);
        };
        const auto ticks=v.fighting?combatTicks:Controller::TravelTicks;
        const bool walk=free(std::clamp(v.pace*ticks*Tick,.35f,1.3f));
        v.steps[i]={dir,walk,free(probe),walk && v.canPlace && free(v.blastRadius+1.6f)};
    }
    for(const auto &h:s.hazards)if(h.alive && onScreen(h.position) &&
            (h.kind==HazardKind::Fire || h.kind==HazardKind::Creep || h.kind==HazardKind::MonsterBomb))
        v.dangers.push_back({h.position,{},h.radius});
    for(const auto &h:s.hazards)if(h.alive && h.kind==HazardKind::PlayerDynamite && onScreen(h.position) &&
            (!v.litCharge || distance(v.position,h.position)<distance(v.position,v.litCharge->position)))
        v.litCharge=Danger{h.position,h.velocity,h.radius};
    for(const auto &bomb:s.suppliedBombs)if(bomb.room==s.room) {
        const auto &charge=bomb.charge;
        if(bomb.state==SuppliedBombState::Carried) {
            v.carrying=true;
            v.reach=bomb.rules.range;
            v.blastRadius=charge.radius;
        } else if(onScreen(charge.position)) {
            if(bomb.state==SuppliedBombState::Pickup && v.fighting)
                v.objectives.push_back({Goal::Supply,add(charge.position,{0,.67f,0})});
            if(bomb.state==SuppliedBombState::Thrown &&
               (!v.litCharge || distance(v.position,charge.position)<distance(v.position,v.litCharge->position)))
                v.litCharge=Danger{charge.position,charge.velocity,charge.radius};
        }
    }
    return o;
}

void Session::river(const Simulation &s,const Camera3D &camera,int width,int height) {
    if(profile.canoes==Canoes::Off || !s.arena.isCanyonFloor() || !s.roomClear || s.canoeTrip)return;
    const auto &basin=*s.arena.canyon->basin();
    const auto prompt=canoeOffer(s);
    auto visible=[&](Vector3 p){return onScreenAt(p,camera,width,height);};
    for(size_t i=0;i<basin.canoes.size();++i) {
        const auto &route=basin.canoes[i];
        const int from=route.side(s.room);
        if(from<0 || (int(i)!=prompt.route && !visible(route.pose(from,0).position)))continue;
        auto entry=std::find_if(berths_.begin(),berths_.end(),[&](const auto &b){
            return b.route==int(i) && b.room==s.room;
        });
        if(entry==berths_.end()) {
            berths_.push_back({s.room,int(i),route.stops[from].shore});
            entry=std::prev(berths_.end());
        }
        if(prompt.route==int(i)) {
            entry->blocked=prompt.destination<0;
            if(!entry->blocked)entry->destination=prompt.destination;
        }
    }
    // The far end of a bridge can be beyond the viewport. Inspect a
    // visible approach once, even if it turns out there is no boat.
    const auto &ford=basin.ford;
    if(!ford || ford->room!=s.room || s.canUseFloorExit() ||
       std::any_of(berths_.begin(),berths_.end(),[&](const Berth &b){return b.room==s.room;}))return;
    if(!survey_ && (visible(ford->at(0,-ford->halfSpan)) || visible(ford->centre)))
        survey_=Objective{Goal::Survey,add(ford->centre,{0,.85f,0})};
    if(survey_) {
        if(planarDistance(survey_->position,s.player.position)<1.5f) {
            skipped_.push_back(*survey_);
            survey_.reset();
        } else sample.view.objectives.push_back(*survey_);
    }
}

// Use the exposed trail to plan foot travel. The route is private to the bot.
// Never submit a door, click destination or path to the simulation.
namespace {
constexpr float Body=pedestalGeometry::PlayerRadius;

// The XZ floor grid and the raised visibility graph can each cover a leg
// without finding an end-to-end route. Join them at the near landing.
std::vector<Vector3> trailPath(const Arena &arena,Vector3 from,Vector3 near,Vector3 to) {
    auto route=arena.path(from,to,Body);
    if(!route.empty() || distance(near,to)<.1f)return route;
    auto across=arena.path(near,to,Body);
    if(across.empty())return {};
    route=arena.path(from,near,Body);
    if(route.empty()) {
        // A tight bend can strand the first step between coarse grid nodes.
        // Find a reachable point from which the landing is walkable.
        for(float radius:{1.f,2.f,3.f}) {
            for(int i=0;i<16;++i) {
                float a=i*Pi/8;
                auto p=add(near,{radius*std::cos(a),0,radius*std::sin(a)});
                if(!arena.clear(p,near,Body))continue;
                route=arena.path(from,p,Body);
                if(!route.empty()){route.push_back(near);break;}
            }
            if(!route.empty())break;
        }
    }
    if(!route.empty())route.insert(route.end(),across.begin(),across.end());
    return route;
}

// On a through-room stair a single click segment can run from a distant
// clearing all the way up the slope. Give eight-way steering closer points
// along that same segment so it can follow oblique cuts between the cliffs.
std::vector<Vector3> stairSteps(const CanyonCrossing &crossing,Vector3 start,
                                const std::vector<Vector3> &route) {
    std::vector<Vector3> steps;
    for(auto end:route) {
        const int count=int(std::ceil(planarDistance(start,end)/3.f));
        for(int i=1;i<count;++i) {
            auto p=add(start,mul(sub(end,start),float(i)/count));
            if(const auto height=crossing.floor(p,0))p.y=*height+.85f;
            steps.push_back(p);
        }
        steps.push_back(end);
        start=end;
    }
    return steps;
}

// Pressing E needs sight and reach, not occupancy of the prop's centre.
std::vector<Vector3> interactionPath(const Arena &arena,Vector3 from,Vector3 target) {
    std::vector<Vector3> best;
    float cost=std::numeric_limits<float>::max();
    for(int i=0;i<16;++i) {
        float a=i*Pi/8;
        const auto p=add(target,{1.75f*std::cos(a),0,1.75f*std::sin(a)});
        if(arena.blocked(p,Body) || !arena.sight(p,target))continue;
        auto route=arena.path(from,p,Body);
        if(route.empty())continue;
        float length=0;
        auto last=from;
        for(auto point:route){length+=distance(last,point);last=point;}
        if(length<cost){best=std::move(route);cost=length;}
    }
    return best;
}

// A terrain waypoint can be inside paid stock, or a fraction of a key
// hold away from the only clear line around a corner. Search short WASD
// sequences locally and execute just the first hold before observing again.
template<class Reached>
std::optional<Vector3> detour(const Arena &arena,const View &view,int ticks,Reached reached) {
    auto safe=[&](Vector3 a,Vector3 b) {
        const auto direction=horizontal(sub(b,a));
        for(const auto &site:view.paidContacts) {
            const auto delta=horizontal(sub(site.position,a));
            const auto along=std::clamp(dot(delta,direction)/std::max(.0001f,dot(direction,direction)),0.f,1.f);
            if(along>0 && length(sub(delta,mul(direction,along)))<site.clearance+.02f)return false;
        }
        return true;
    };
    auto clear=[&](Vector3 at){return reached(at,safe);};
    if(clear(view.position))return {};
    struct Node {Vector3 at,first;};
    std::vector<Node> queue{{view.position,{}}};
    std::set<std::pair<int,int>> seen;
    const float cell=std::max(.08f,view.pace*Tick*ticks*.55f);
    const size_t budget=view.fighting?96:384;
    for(size_t i=0;i<queue.size() && i<budget;++i) {
        const auto node=queue[i];
        for(const auto &step:view.steps) {
            auto at=node.at;
            auto delta=mul(step.heading,view.pace*Tick);
            for(int j=0;j<ticks;++j)at=arena.move(at,delta,Body);
            if(planarDistance(node.at,at)<cell*.5f || !safe(node.at,at) ||
               !seen.emplace(int(std::round(at.x/cell)),int(std::round(at.z/cell))).second)continue;
            const auto first=i?node.first:step.heading;
            if(clear(at))return first;
            queue.push_back({at,first});
        }
    }
    return {};
}
}

Vector3 Session::walk(const Simulation &s) {
    const auto &v=sample.view;
    const auto here=v.position;
    Vector3 goal{};
    if(intent.objective) {
        const auto &target=*intent.objective;
        if(!destination_ || !sameTarget(*destination_,target)) {
            destination_=target;
            route_.reset();
            waypoints_.clear();
            idle_=0;
            anchor_=here;
        }
        goal=target.position;
        // E follows the ordinary interaction checks, including key payment.
        if(target.goal==Goal::Board) {
            const auto offer=canoeOffer(s);
            if(offer.route==target.canoe && offer.destination>=0) {
                controls.e=true;
                return {};
            }
        } else if(target.interact && distance(here,goal)<2.1f && s.arena.sight(here,goal)) {
            // E selects the first door in range (Simulation::interact).
            // Keep approaching until a neighboring prompt no longer wins.
            bool competing=false;
            if(target.goal==Goal::Unlock && intent.exit) {
                const int wanted=sample.passages.at(*intent.exit).first;
                for(int link:s.arena.rooms[s.room].passages) {
                    const auto &door=s.arena.passages[link];
                    if(link>=wanted || !CanyonMap::linkShown(s,door))continue;
                    const auto other=s.arena.doorApproach(link,door.rooms[0]==s.room?0:1);
                    if(distance(here,other)<2.8f){competing=true;break;}
                }
            }
            if(!competing) {
                controls.e=true;
                return {};
            }
        }
        if(target.goal==Goal::Upgrade && !target.interact) {
            if(s.hasSourceBoss(s.room) && !s.arena.bossRewardPedestal) {
                // Step out of the footprint so the game can place the base.
                auto away=unit(horizontal(sub(here,goal)));
                if(length(away)<.01f)away={1,0,0};
                return away;
            }
            goal=pedestalGeometry::approach(goal,sub(here,goal),goal.y);
        }
        if(optionalPickup(target.goal) && distance(here,goal)<.65f)
            return {}; // Wait through the native pickup appearance animation.
    } else {
        if(destination_) {
            destination_.reset();
            idle_=0;
            anchor_=here;
        }
        if(route_ && std::find(sample.passages.begin(),sample.passages.end(),*route_)==sample.passages.end()) {
            route_.reset();
            waypoints_.clear();
        }
        if(!route_ && intent.exit) {
            route_=sample.passages.at(*intent.exit);
            waypoints_.clear();
        }
        if(!route_)return {};
        const auto [link,side]=*route_;
        goal=s.arena.doorApproach(link,1-side);
    }
    if(waypoints_.empty() || idle_*Tick>1.f) {
        if(route_) {
            const auto [link,side]=*route_;
            waypoints_=trailPath(s.arena,here,s.arena.doorApproach(link,side),goal);
            if(s.arena.isCanyonFloor()) {
                const auto &crossing=*s.arena.canyon->basin()->crossing;
                const auto *rise=crossing.rise(s.arena.passages[link].rooms[1]);
                const auto& roads=crossing.highRoutes;
                const auto ends=s.arena.passages[link].rooms;
                if((rise && rise->stairCount()>1)||(roads&&(roads->lifted(ends[0])||roads->lifted(ends[1]))))
                    waypoints_=stairSteps(crossing,here,waypoints_);
            }
        } else {
            waypoints_=s.arena.path(here,goal,Body);
            if(destination_ && destination_->interact && destination_->goal==Goal::Upgrade &&
               (waypoints_.empty() || s.arena.blocked(goal,Body))) {
                waypoints_=interactionPath(s.arena,here,goal);
                if(waypoints_.empty()) {
                    auto fine=localRoomPath(s.arena,s.room,here,goal,Body);
                    if(!fine.empty() && distance(fine.back(),goal)<2.1f && s.arena.sight(fine.back(),goal))
                        waypoints_=std::move(fine);
                }
            }
        }
        corner_=0;
    }
    const float tolerance=std::max(.24f,v.pace*Controller::TravelTicks*Tick*.68f);
    while(corner_<waypoints_.size()) {
        const auto corner=waypoints_[corner_];
        // The terrain router does not know about automatic purchases. Aim
        // past an occupied intermediate waypoint so we can skirt the stock.
        const bool occupied=route_ && corner_+1<waypoints_.size() &&
            std::any_of(v.paidContacts.begin(),v.paidContacts.end(),[&](const auto &site) {
                return planarDistance(corner,site.position)<site.clearance+.12f;
            });
        if(!occupied && distance(here,corner)>tolerance)break;
        ++corner_;
    }
    if(destination_ && destination_->goal==Goal::Upgrade && !destination_->interact &&
       planarDistance(here,destination_->position)<2.6f)goal=destination_->position;
    auto aim=corner_<waypoints_.size()?waypoints_[corner_]:goal;
    // At an oblique entrance the far approach can still be on the trail.
    // Walk through the threshold until the game reports the new room.
    if(route_ && idle_*Tick>.45f && distance(here,goal)<1.f) {
        const auto [link,side]=*route_;
        const auto forward=unit(horizontal(sub(goal,s.arena.doorApproach(link,side))));
        const int next=s.arena.passages[link].rooms[1-side];
        for(float offset:{1.f,1.5f,2.f}) {
            const auto inside=add(goal,mul(forward,offset));
            if(s.arena.roomAt(inside)==next && s.arena.clear(here,inside,Body)) {
                aim=inside;
                break;
            }
        }
    }
    // A flat local search cannot model stair landings. Keep both legs
    // of elevated trails on the native route.
    if((route_ || (destination_ && destination_->goal==Goal::Upgrade && corner_+1<waypoints_.size())) &&
       std::abs(goal.y-here.y)<.2f && (!v.paidContacts.empty() || idle_*Tick>.45f)) {
        auto clear=[&](Vector3 at,auto safe){return safe(at,aim) && s.arena.clear(at,aim,Body);};
        if(auto step=detour(s.arena,v,Controller::TravelTicks,clear))return *step;
    }
    const auto desired=unit(horizontal(sub(aim,here)));
    float best=-std::numeric_limits<float>::max();
    Vector3 direction{};
    for(const auto &step:v.steps) {
        float score=dot(step.heading,desired)-(step.walk?0.f:.55f);
        if(idle_*Tick>1.f) {
            // Near a corner a straight segment can be blocked even though
            // a diagonal key pair slides along the edge. Probe only local
            // collision geometry. Movement still goes through WASD.
            const float stride=std::max(.1f,v.pace*Controller::TravelTicks*Tick);
            // Probe the same small motions as a held key. A long step can
            // cut a corner that the player cannot actually take.
            Vector3 at=here;
            const auto delta=mul(step.heading,stride/Controller::TravelTicks);
            for(int i=0;i<Controller::TravelTicks;++i)
                at=s.arena.move(at,delta,pedestalGeometry::PlayerRadius);
            if(planarDistance(here,at)<stride*.1f)continue;
            score=(planarDistance(here,aim)-planarDistance(at,aim))/stride;
            // Avoid losing the line to a reachable corner. Otherwise the
            // nearest path node can flip behind us on every other key hold.
            if(!s.arena.clear(at,aim,pedestalGeometry::PlayerRadius))score-=2.f;
        }
        // Stock is charged automatically on contact. Look ahead one key
        // hold plus a braking margin and steer around unselected purchases.
        for(const auto &contact:v.paidContacts) {
            if(destination_ && destination_->goal==Goal::Buy &&
               planarDistance(contact.position,destination_->position)<.05f)continue;
            const auto delta=horizontal(sub(contact.position,here));
            const auto along=std::clamp(dot(step.heading,delta),0.f,v.pace*(Controller::TravelTicks*Tick+.08f));
            if(along>0 && length(sub(delta,mul(step.heading,along)))<contact.clearance)
                score-=4.f;
        }
        if(score>best){best=score;direction=step.heading;}
    }
    return direction;
}

void Session::pressKeys(const Camera3D &camera,Vector3 direction) {
    const auto forward=unit(horizontal(sub(camera.target,camera.position)));
    const float y=dot(direction,forward);
    const float x=dot(direction,{-forward.z,0,forward.x});
    controls.w=y>.5f;controls.s=y<-.5f;
    controls.d=x>.5f;controls.a=x<-.5f;
}

void Session::start(const Simulation &s,const std::filesystem::path &save,bool automatic) {
    auto selection=std::move(profile);
    *this=Session{};
    profile=std::move(selection);
    aimRng_=Random(profile.behaviorSeed);
    dodgeRng_=Random(profile.behaviorSeed^0xd0d6ed0d6eULL);
    const auto folder=save.parent_path()/"autoplay";
    std::error_code ec;
    std::filesystem::create_directories(folder,ec);
    const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
    file=folder/(std::string(automatic?"bot-":"manual-")+std::to_string(s.expedition.seed)+"-"+std::to_string(stamp)+".csv");
    if(automatic) {
        profileFile=file;
        profileFile.replace_extension(".json");
        std::ofstream out(profileFile);
        out<<profile.json();
        out.close();
        if(!out){result="Cannot write autoplay profile";return;}
    }
    trace_.open(file);
    if(!trace_){result="Cannot open trace";return;}
    trace_<<TraceHeader<<'\n'
          <<std::setprecision(9);
    driving=automatic;
    previousRoom_=s.room;
    anchor_=s.player.position;
    fighting_=!s.roomClear;
    enteringFight_=fighting_;
}
void Session::stop(const char *reason) {
    if(!active())return;
    result=reason;
    trace_<<ticks<<','<<segment<<std::string(std::count(TraceHeader.begin(),TraceHeader.end(),',')-1,',')<<reason<<'\n';
    trace_.close();
    if(!trace_)result="Trace write failed";
    driving=frozen=false;
    controls={};
    route_.reset();
    stepTicks_=hold_=0;
}

void Session::replan(bool rebuilt) {
    if(!active())return;
    ++segment;
    resetNavigation(rebuilt);
}

void Session::descended() {
    if(++floorsCompleted>=floorLimit)stop("Floor completed");
    else resetNavigation(true);
}

void Session::resetNavigation(bool rebuilt) {
    // Drop references to the previous terrain, including shop visits and
    // boat destinations. Preserve counters, the input stream and both RNGs.
    controller_={};
    waypoints_.clear();
    corner_=0;
    aboard_=enteringFight_=false;
    hold_=idle_=stepTicks_=pendingDodge_=0;
    controls={};
    route_.reset();
    destination_.reset();
    skipped_.clear();
    shop_=-1;
    rememberedOffers_.clear();
    berths_.clear();
    survey_.reset();
    intent={};
    sample={};
    startTick_=ticks;
    if(rebuilt){previousRoom_=-1;fighting_=false;}
}

void Session::stepDecision() {
    frozen=true;
    hold_=0;
    stepTicks_=decisionTicks();
}

int Session::rewardKey(const Simulation &s) {
    if(!s.rewardOpen)return 0;
    // Score only the two revealed offers. Run the existing build rules on
    // a copy of the inventory, including sixth shots, caps and synergies.
    auto score=[&](const ItemKey &item) {
        const auto *def=s.content->item(item);
        if(!def || (def->category==CollectibleCategory::Active && (s.activeItem || !supportedActive(item))))
            return -1e6f;
        auto items=s.items;
        items.push_back(item);
        const auto shot=s.content->resolve(items,s.player.shotDamage,26,false);
        const auto sixth=s.content->resolve(items,s.player.shotDamage,26,true);
        using B=BuildStat;
        const float pellets=1+.55f*(shot[B::Pellets]-1);
        const float damage=(5*shot[B::Damage]+sixth[B::Damage])/6;
        float value=pellets*damage/std::max(.1f,s.player.shotDamage)*.29f/shot[B::Cadence];
        value+=.13f*std::min(4.f,shot[B::Bounces])+.12f*std::min(5.f,shot[B::Pierce]+sixth[B::Pierce]/6);
        if(shot[B::Homing]>0)value+=.45f+profile.aimSpreadPercent*.01f;
        if(shot[B::ReturnRange]>0)value+=.3f;
        if(shot[B::CapDamage]>0)value+=.4f;
        if(shot[B::CapSelfDamage]>0)value-=s.player.totalHealth()<=3?1.f:.35f;
        for(const auto &effect:def->effects) {
            if(effect.action=="split")value+=.6f;
            if(effect.action=="ghost" || effect.action=="powder")value+=.35f;
        }
        if(def->pickupHealthMultiplier<1 && s.player.maxHp>def->pickupHealthFloor)
            value-=s.player.totalHealth()<=3?2.f:1.f;
        if(item==ItemId::Braid)value-=.5f; // No safe multi-stage escape policy yet.
        if(item==YumHeartKey || item==BookOfShadowsKey)value+=profile.useActive?.65f:0;
        if(item.package=="isaac" && item.number>=22 && item.number<=26)value+=s.player.totalHealth()<=3?2.f:.45f;
        return value;
    };
    const int key=profile.adaptiveRewards && score(s.offers[1])>score(s.offers[0])?2:1;
    // Capture the revealed menu before the numbered shortcut changes the build.
    choices.push_back({ticks+1,s.floor+1,s.room+1,key,s.offers,controls,s.player.totalHealth()});
    return key;
}

void Session::before(const Simulation &s,const Camera3D &camera,int width,int height) {
    const bool inCombat=!s.roomClear;
    if(previousRoom_!=s.room || fighting_!=inCombat) {
        previousRoom_=s.room;
        fighting_=inCombat;
        enteringFight_=inCombat;
        // Traveling and shopping must not consume the next fight's budget.
        if(inCombat)startTick_=ticks;
        route_.reset();
        destination_.reset();
        skipped_.clear();
        survey_.reset();
        for(auto &b:berths_)if(b.room==s.room)b.blocked=false;
        controller_={};
        sample={};
        hold_=idle_=pendingDodge_=0;
        anchor_=s.player.position;
        if(s.hasSourceShop(s.room))rememberedOffers_.clear();
    }
    if(driving) {
        controls.space=controls.e=controls.place=controls.active=false;
        if(enteringFight_) {
            enteringFight_=false;
            // The original controller reacts immediately on crossing. Slower
            // profiles also need time to notice that the encounter started.
            hold_=std::max(0,decisionTicks()-Controller::TravelTicks);
            if(hold_) {
                controls={};
                controls.cursor={width*.5f,height*.5f};
                intent={};
                intent.goal=Goal::React;
                sample={};
            }
        }
        if(pendingDodge_ && !--pendingDodge_ && s.player.dodgeCooldown<=0)controls.space=true;
    }
    aboard_=bool(s.canoeTrip);
    if(driving && aboard_) {
        controls={};
        controls.cursor={width*.5f,height*.5f};
        hold_=1;
        pendingDodge_=0;
        intent={};
        intent.goal=Goal::Ride;
        sample={};
    }
    if(!hold_) {
        const float sampleSeconds=(ticks-sampleTick_)*Tick;
        sampleTick_=ticks;
        const auto previous=std::move(sample.view.targets);
        sample=observe(s,camera,width,height,profile.combatTicks);
        if(driving) {
            auto &v=sample.view;
            // Estimate a charge from consecutive sightings, without reading
            // the enemy's attack destination, clock or private movement state.
            const bool crowd=v.crowd();
            const bool recovering=!v.dodgeReady && !v.bossVisible();
            for(auto &body:v.targets)if(sampleSeconds>0) {
                // Keep tracking the final sprinter after the rest of a group falls.
                const bool track=body.boss || crowd || (v.testimony && body.fastChaser);
                if(!track) {
                    if(!recovering)continue;
                    const auto *enemy=s.findEnemy(body.id);
                    if(!enemy || !s.content->knight(enemy->monster))continue;
                }
                const auto old=std::find_if(previous.begin(),previous.end(),
                    [&](const Threat &other){return other.id==body.id;});
                if(old==previous.end())continue;
                const auto delta=horizontal(sub(body.position,old->position));
                if(length(delta)>RollDistance)continue;
                const auto velocity=mul(delta,1/sampleSeconds);
                if(track || (length(velocity)>2*v.pace && dot(velocity,sub(v.position,body.position))>0))
                    body.velocity=velocity;
            }
            river(s,camera,width,height);
            // A coin at the viewport edge can slip behind the minimap on
            // the first step. Remember its last seen location until we can
            // see it again. Never query the contents of the hidden area.
            if(v.carrying)destination_.reset();
            if(destination_ && optionalPickup(destination_->goal) && destination_->goal!=Goal::Browse &&
               destination_->goal!=Goal::Survey &&
               !onScreenAt(destination_->position,camera,width,height))
                v.objectives.push_back(*destination_);
            if(s.hasSourceShop(s.room) && !v.fighting) {
                // The atlas marks the wagon, but prices can still be outside
                // the camera at the entrance. Inspect the site once per visit.
                const Objective counter{Goal::Browse,s.arena.rooms[s.room].objective};
                if(planarDistance(v.position,counter.position)<2.f) {
                    if(std::none_of(skipped_.begin(),skipped_.end(),[&](const auto &p){return sameTarget(p,counter);}))
                        skipped_.push_back(counter);
                } else v.objectives.push_back(counter);
            }
            std::erase_if(sample.view.objectives,[&](const auto &site) {
                return std::any_of(skipped_.begin(),skipped_.end(),[&](const auto &p){return sameTarget(p,site);});
            });
            int revisit=-1;
            if(!profile.adaptiveShop)
                for(auto &site:v.objectives)if(site.goal==Goal::Buy)site.value=0;
            if(s.hasSourceShop(s.room)) {
                shop_=s.room;
                for(const auto &site:v.objectives)
                    if(site.goal==Goal::Buy) {
                        std::erase_if(rememberedOffers_,[&](const auto &p){return sameTarget(p,site);});
                        if(uint64_t(site.price)>v.coins)rememberedOffers_.push_back(site);
                    }
            } else if(shop_>=0 && !v.fighting && !s.canUseFloorExit() &&
                      std::any_of(rememberedOffers_.begin(),rememberedOffers_.end(),
                          [&](const auto &p){return Controller::purchasePriority(v,p)>=0;})) {
                // A previously unaffordable offer is worth one return along
                // explored trails. On arrival re-read prices and actual stock.
                revisit=shop_;
            }
            if(!v.fighting && (!berths_.empty() || revisit>=0))explore(s,sample,berths_,revisit);
            if(collectAfterFight && !floorLimit && !v.fighting) {
                // Finish free local pickups with the ordinary movement and
                // collision rules. Leave shops, story interactions and exits
                // to the caller, even if the exit is already available.
                std::erase_if(v.objectives,[](const Objective &site) {
                    return site.goal!=Goal::Heal && site.goal!=Goal::Supply &&
                           site.goal!=Goal::Upgrade && site.goal!=Goal::Key && site.goal!=Goal::Coin;
                });
                if(v.objectives.empty() && !v.litCharge && !v.carrying) {
                    stop("Encounter cleared");
                    return;
                }
            }
            // Pursue mobile spawners immediately. Close on an elusive last
            // enemy after a dry spell, or any target halfway into a long fight.
            const bool pursuit=v.fighting && ((ticks-startTick_)*Tick>=RoomLimitSeconds*.5f ||
                (idle_*Tick>8 && v.targets.size()==1 && v.targets.front().flees) ||
                std::any_of(v.targets.begin(),v.targets.end(),[](const auto &t){return t.spawner;}));
            if((pursuit || crowd) && !v.carrying) {
                const auto shot=primaryPlayerAttack(s,s.player.shotDamage,s.player.nextRound==6);
                const auto carry=shot.canonicalFlight?s.player.velocity:Vector3{};
                for(auto &body:v.targets)if(body.clearShot && distance(v.position,body.position)<v.reach+body.radius) {
                    auto point=leadShot(body,previous,sampleSeconds,v.position,carry,shot.speed);
                    if(!point || std::abs(point->y-v.position.y)>=.2f ||
                       s.arena.trace(v.position,*point,shot.radius).hit)continue;
                    // Free mouse aim intersects the ground below the player.
                    point->y=s.arena.isCanyonCrossing()?v.position.y-.85f:0.f;
                    if(onScreenAt(*point,camera,width,height))body.lead=*point;
                }
            }
            intent=controller_.decide(v,profile,pursuit);
            // A clear path to a moving or shielded body is no guarantee
            // of damage. Change angle after repeatedly missing. Close the
            // gap to a lone armored enemy so shots arrive while it is open.
            if(!pursuit && idle_*Tick>4 && v.dangers.empty() && !v.targets.empty() && (intent.goal==Goal::Aim ||
               (v.targets.size()==1 && (intent.goal==Goal::Strafe || intent.goal==Goal::Close)))) {
                const auto offset=horizontal(sub(intent.aim?*intent.aim:v.targets.front().position,v.position));
                const auto toward=unit(offset);
                auto desired=Vector3{-toward.z,0,toward.x};
                if(length(offset)>3.5f)desired=add(desired,toward);
                float best=0;
                for(const auto &step:v.steps)if(step.walk) {
                    const auto score=dot(desired,step.heading);
                    if(score>best){best=score;intent.direction=step.heading;intent.goal=Goal::Strafe;}
                }
            }
            // After several seconds without a hit, look around cover for
            // a firing position. Never override an escape or dodge.
            // Do not shuttle across the same marginal sightline. After a
            // long dry spell against a stationary target, look for a closer
            // lane even if the current shot nominally has line of sight.
            const bool stale=v.testimony && idle_*Tick>8 && v.dangers.empty() &&
                v.targets.size()==1 && previous.size()==1 && previous.front().id==v.targets.front().id &&
                !v.targets.front().boss && planarDistance(previous.front().position,v.targets.front().position)<.05f;
            if(v.fighting && idle_*Tick>3 && (!intent.aim || stale) && !v.targets.empty() &&
               (intent.goal==Goal::Close || intent.goal==Goal::Strafe || (stale && intent.goal==Goal::Aim))) {
                const auto radius=primaryPlayerAttack(s,s.player.shotDamage,s.player.nextRound==6).radius;
                // A closed hatch can stay closed behind cover. Find a
                // shorter two-way sight line and wait there for it to open.
                const bool nearLane=stale || (idle_*Tick>8 && v.targets.size()==1 && v.targets.front().closed && v.dangers.empty());
                auto lane=[&](Vector3 at) {
                    for(const auto &target:v.targets)
                        if(distance(at,target.position)<v.reach*(nearLane?.3f:.8f) &&
                           (!nearLane || s.arena.sight(target.position,at)) && s.arena.sight(at,target.position) &&
                           !s.arena.trace(at,target.position,radius).hit)return true;
                    return false;
                };
                if(nearLane && lane(v.position))intent.direction={};
                else if(auto step=detour(s.arena,v,decisionTicks(),[&](Vector3 at,auto){return lane(at);}))
                    intent.direction=*step;
            }
            // A Knight blocks even glancing frontal shots. In a long duel
            // save the round for a close pass, then fire across its path
            // with a forward component so the shot enters from behind.
            if(pursuit && v.targets.size()==1 && intent.aim && !v.carrying) {
                const auto &body=v.targets.front();
                const auto *enemy=s.findEnemy(body.id);
                if(enemy && body.frontalArmor) {
                    const auto face=enemy->facing;
                    const auto delta=horizontal(sub(body.position,v.position));
                    const float along=dot(delta,face);
                    const auto across=sub(delta,mul(face,along));
                    const float gap=length(across);
                    constexpr float closeRange=4.f;
                    if(along<0 && gap>.1f && gap<closeRange && -along<std::max(3.f,3.f*gap)) {
                        auto point=add(v.position,add(across,mul(face,.6f*gap)));
                        point.y=s.arena.isCanyonCrossing()?v.position.y-.85f:0.f;
                        if(onScreenAt(point,camera,width,height))intent.aim=point;
                        else intent.aim.reset();
                    } else if(along<0 || length(delta)>closeRange)intent.aim.reset();
                }
            }
            const bool travel=(s.roomClear && intent.goal!=Goal::Escape && intent.goal!=Goal::Activate &&
                               intent.goal!=Goal::Throw) || intent.goal==Goal::Supply;
            pressKeys(camera,travel?walk(s):intent.direction);
            pendingDodge_=0;
            if(intent.dodge && dodgeRng_.bounded(100)<unsigned(profile.dodgePercent)) {
                pendingDodge_=profile.dodgeDelayTicks;
                controls.space=!pendingDodge_;
            }
            controls.place=intent.place;
            controls.active=intent.activate;
            controls.rightMouse=intent.aim.has_value();
            if(intent.aim) {
                // Offset only the virtual cursor. The real mouse ray, aim
                // assistance, gun, collision and damage stay authoritative.
                Vector3 aim=*intent.aim;
                if(profile.aimSpreadPercent>0) {
                    const auto delta=sub(aim,v.position);
                    const float error=aimRng_.real(-1,1)*profile.aimSpreadPercent*.01f;
                    aim=add(aim,{-delta.z*error,0,delta.x*error});
                }
                const auto xy=GetWorldToScreenEx(aim,camera,width,height);
                controls.cursor={std::clamp(std::round(xy.x),0.f,float(width-1)),
                                 std::clamp(std::round(xy.y),0.f,float(height-1))};
            } else controls.cursor={width*.5f,height*.5f};
        }
        ++decisions;
        hold_=decisionTicks();
    }
    --hold_;
    keys_=s.keys;
    collected_=s.moneyCollected;
    spent_=s.moneySpent;
    charges_=s.dynamite;
    sold_=sold(s);
    goldenKey_=s.goldenKey;
    locked_=locks(s);
    rewardTaken_=s.rooms[s.room].rewardTaken;
    health_=s.player.totalHealth();
    readyItem_=s.activeItem && s.activeItem->charge==activeCapacity(s.activeItem->item) &&
               (s.activeItem->item!=IvBagKey || s.ivBagCooldown<=0)?int(s.activeItem->item.number):0;
    shots_=s.stats.shots;
    damage_=s.stats.damageDealt;
}

void Session::after(const Simulation &s,const Input &input,int reward) {
    const auto gained=s.moneyCollected-collected_;
    const auto spent=s.moneySpent-spent_;
    const int bought=std::max(0,sold(s)-sold_);
    coinsFound+=gained;
    coinsSpent+=spent;
    purchases+=bought;
    const int placed=int(input.placeDynamite && s.dynamiteCooldown>0 && charges_>0 && s.dynamite<charges_);
    chargesPlaced+=placed;
    chargesFound+=std::max(0,s.dynamite-charges_+placed);
    if(driving && (bought || gained || spent) && !pendingDodge_)hold_=0;
    keysFound+=std::max(0,s.keys-keys_)+int(s.goldenKey&&!goldenKey_);
    if(s.keys>keys_ || (s.goldenKey && !goldenKey_))for(auto &b:berths_)b.blocked=false;
    if(input.interact && locks(s)<locked_)++doorsOpened;
    if(aboard_ && !s.canoeTrip && s.room!=previousRoom_)++crossings;
    if(input.useActive && readyItem_ && s.activeItem &&
       (readyItem_==int(IvBagKey.number)?s.ivBagCooldown>0:s.activeItem->charge<activeCapacity(s.activeItem->item)))
        ++activations;
    if(reward==2 && !s.rewardOpen)++secondChoices;
    if(previousRoom_==s.room && !rewardTaken_ && s.rooms[s.room].rewardTaken)++upgrades;
    healed+=std::max(0.f,s.player.totalHealth()-health_);
    healthLost+=std::max(0.f,health_-s.player.totalHealth());
    if(fighting_)idle_=s.stats.damageDealt>damage_?0:idle_+1;
    combatTicks+=int(fighting_);
    dodges+=int(input.dodge);
    ++ticks;
    if(stepTicks_)--stepTicks_;
    const auto pos=s.player.position;
    const auto &v=sample.view;
    trace_<<ticks<<','<<segment<<','<<s.room+1<<','<<pos.x<<','<<pos.y<<','<<pos.z<<','<<s.player.totalHealth()
          <<','<<v.targets.size()<<','<<v.dangers.size()<<','<<v.reach<<','<<(driving?intent.description():"Manual")
          <<','<<controls.w<<','<<controls.a<<','<<controls.s<<','<<controls.d<<','<<controls.cursor.x<<','<<controls.cursor.y
          <<','<<controls.rightMouse<<','<<input.dodge
          <<','<<s.stats.shots-shots_<<','<<s.stats.damageDealt-damage_<<','<<std::max(0.f,health_-s.player.totalHealth())
          <<','<<input.interact<<','<<reward<<','<<s.keys<<','<<s.goldenKey<<','<<upgrades<<','<<s.floor+1
          <<','<<input.placeDynamite<<','<<s.dynamite<<','<<s.money()<<','<<gained<<','<<spent<<','<<bought<<',';
    if(intent.goal==Goal::Buy && intent.objective)trace_<<intent.objective->price;
    trace_<<','<<(driving?profile.name:"manual")<<','<<profile.behaviorSeed<<','
          <<riskName(profile.risk)<<','<<decisions<<','<<input.useActive<<','
          <<(s.activeItem?s.activeItem->item.number:0)<<','<<(s.activeItem?s.activeItem->charge:0)
          <<','<<(s.canoeTrip?s.canoeTrip->route+1:0)<<',';
    if(previousRoom_==s.room && !rewardTaken_ && s.rooms[s.room].rewardTaken && !s.items.empty())
        trace_<<itemKeyText(s.items.back());
    trace_<<",\n";
    if(!trace_)stop("Trace write failed");
    else if(s.dead)stop("Defeated");
    else if(driving && s.finished) {
        ++floorsCompleted;
        stop("Expedition completed");
    }
    else if(fighting_ && s.roomClear) {
        ++clears;
        if(!floorLimit && !collectAfterFight)stop("Encounter cleared");
        else startTick_=ticks;
    }
    else if(driving && s.floorExitRequested)return; // Game confirms the actual descent.
    else if(s.rewardOpen || s.shopOpen || s.letterOpen || s.storyOpen!=StoryRoom::None || s.floorExitRequested || s.finished)
        stop("Interaction required");
    else if(!driving || aboard_ || s.canoeTrip)return;
    else if(intent.goal==Goal::Blocked)stop("No open route");
    else if((ticks-startTick_)*Tick>=RoomLimitSeconds)stop("Time limit");
    else if(s.roomClear && intent.goal!=Goal::Escape) {
        const bool optional=destination_ && optionalPickup(destination_->goal);
        const bool advanced=optional?
            distance(pos,destination_->position)+.4f<distance(anchor_,destination_->position):
            distance(pos,anchor_)>.75f;
        if(advanced){anchor_=pos;idle_=0;}
        else if(++idle_*Tick>3) {
            if(destination_ && destination_->goal==Goal::Board) {
                for(auto &b:berths_)if(b.room==s.room && b.route==destination_->canoe)b.blocked=true;
                destination_.reset();
                hold_=idle_=0;
            } else if(optional) {
                skipped_.push_back(*destination_);
                destination_.reset();
                hold_=idle_=0;
            } else stop("Route stalled");
        }
    }
}
} // namespace dw::autoplay
