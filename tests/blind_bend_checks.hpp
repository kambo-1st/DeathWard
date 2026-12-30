#pragma once
#include "persistence/ExpeditionSave.hpp"
#include "world/BlindBend.hpp"
#include "world/plateau/Surface.hpp"
#include <iostream>

namespace dw::bendChecks {
inline void require(bool ok,const char *reason) {
    if(!ok)throw std::runtime_error(reason);
}
// The hub uses the GDS room dimensions but ordinary campaign route length
// and encounter settings. No short-dev multiplication or map modifications.
inline std::unique_ptr<Simulation> generate(int seed,float scale=1.1f,size_t attempt=0,bool river=true,
                                            CanyonLandscape landscape={}, bool legacy=false,float routeScale=1) {
    ExpeditionPlan plan(seed,false,WitnessAccount::Rourke);
    const int floor=plan.floorCount/3;
    WorldState world;
    world.flags.insert("journey.started");
    if(!legacy)world.flags.insert("journey.signal");
    BalancePreset p;
    return std::make_unique<Simulation>(seed,1,world,MissionTheme::Canyon,river,false,plan.account,floor,
        plan.pacing,defaultMechanics(),scale,7,9,routeScale,p.sourceCombatRoom,p.roomHeartLayouts,p.coinClearRewards,
        p.sourceRoomLocks,p.sourceTreasureUpgrade,p.sourceShopHeart,p.sourceShopKey,p.sourceShopVariation,
        p.shopCollectiblePool,p.treasureCollectiblePool,p.monstro,p.duke,p.seededBosses,p.bossRewardItem,p.roomProps,
        p.sourceSecretRooms,p.sourceSuperSecretRooms,p.sourceSacrificeRooms,p.sourceFloorContents,false,false,
        plan.roomsOnFloor(floor),100,landscape,attempt);
}
inline BlindBend inspect(const Simulation &s) {
    const auto &a=s.arena;
    const auto site=s.storyRoomIndex();
    const auto b=BlindBend::read(a);
    require(b && b->valid(a,site),"invalid placement");
    require(a.roomCount()==s.expedition.roomsOnFloor(s.floor),"changed room count");
    require(a.rooms[site].kind==RoomKind::Combat && !a.rooms[site].secret && !a.rooms[site].superSecret,
            "nonpublic room");
    for(float side:{-.68f,0.f,.68f})for(float depth:{-.6f,0.f,.6f}) {
        auto foot=b->point(side,depth);
        require(b->onStep(foot) && a.sight(foot,a.rooms[site].objective),"invalid pump corner");
        for(float x:{-.55f,0.f,.55f})for(float hand:{-.5f,.5f})for(float height:{.05f,.52f}) {
            auto eye=add(b->point(x,2*b->reach),{0,.82f,0});
            auto draw=add(b->point(side+hand,depth),{0,height,0});
            require(!a.sight(eye,draw) && !a.sight(draw,eye),"draw visible from stake");
        }
    }
    require(!b->onStep(b->point(.7f,0))&&!b->onStep(add(b->step,{0,.2f,0})),"pad overflow");
    return *b;
}
inline std::string encode(const Simulation &s) {
    BalancePreset p;p.mechanicsFingerprint=s.content->fingerprint();
    return encodeExpedition(s,p,p,{},HubKind::Redstone,{},true);
}
inline void verify(int seed,float scale=1.1f,size_t attempt=0,bool river=true,CanyonLandscape landscape={}) {
    std::cout<<"seed "<<seed<<" scale "<<scale<<" attempt "<<attempt<<std::flush;
    auto s=generate(seed,scale,attempt,river,landscape);
    auto b=inspect(*s);
    const int site=s->storyRoomIndex();
    auto &a=s->arena;
    auto *high=highRoutes::get(a);
    std::cout<<" length "<<s->expedition.floorCount<<" site "<<site<<" Y "<<b.step.y<<" reach "<<b.reach
             <<" links "<<(high?high->links.size():0)<<" canoes "<<a.canyon->basin()->canoes.size()<<std::flush;
    auto before=encode(*s);
    const auto summary=s->summary();
    auto restored=decodeExpedition(before,summary);
    auto reloaded=inspect(*restored.run);
    require(restored.fromHub && distance(b.step,reloaded.step)<.001f && distance(b.stake(),reloaded.stake())<.001f &&
            before==encode(*restored.run),"changed live state or placement");
    if(seed==1 || seed==3) {
        auto other=generate(seed,scale,attempt,river,landscape);
        require(before==encode(*other),"nondeterministic birth");
        auto &copy=other->arena;
        copy.storyProps[0].bounds.max.y-=.5f;
        copy.rebuildWalls();
        bool rejected=false;
        try {decodeExpedition(encode(*other),summary);}catch(const std::exception &){rejected=true;}
        require(rejected && !other->storySeen(),"damaged shoulder accepted");
        if(!attempt) {
            auto old=generate(seed,scale,0,river,landscape,true);
            require(old->storyRoomIndex()==site && old->arena.rooms[site].story==StoryRoom::SplitRock,"legacy site changed");
            require(old->encounterRng.state==s->encounterRng.state && old->combatRng.state==s->combatRng.state &&
                    old->rewardRng.state==s->rewardRng.state,"placement consumed gameplay randomness");
            require(old->arena.passages.size()==a.passages.size(),"changed links");
            for(size_t i=0;i<a.passages.size();++i)
                require(a.passages[i].rooms==old->arena.passages[i].rooms,"different connection");
            for(size_t i=0;i<a.rooms.size();++i)
                require(a.rooms[i].kind==old->arena.rooms[i].kind && s->rooms[i].residents.size()==old->rooms[i].residents.size()
                    && s->rooms[i].offers==old->rooms[i].offers,"changed roles, enemies or offers");
        }
    }
    s->jumpDebug(site);
    if(seed==1 || seed==3) {
        auto combat=encode(*s);
        auto active=decodeExpedition(combat,s->summary());
        require(combat==encode(*active.run),"combat, residents or seals changed on resume");
    }
    s->clearRoomDebug();
    s->player.position=b.point(.95f,0);
    s->interact();
    require(!s->storySeen()&&s->storyOpen==StoryRoom::None,"off-step examination");
    s->player.position=b.step;
    require(s->canoePrompt().empty(),"canoe conflicts with pump");
    for(auto waypoint:{b.approach(),b.point(4.6f,2*b.reach),b.stake()}) {
        for(int tick=0;tick<200 && distance(s->player.position,waypoint)>.16f;++tick) {
            Input input;input.movement=unit(sub(waypoint,s->player.position));s->step(input);
        }
        require(distance(s->player.position,waypoint)<.2f,"cannot walk flank");
    }
    auto after=encode(*s);
    auto cleared=decodeExpedition(after,s->summary());
    inspect(*cleared.run);
    require(after==encode(*cleared.run),"cleared checkpoint changed");
    cleared.run->player.position=b.step;
    cleared.run->interact();
    require(cleared.run->storySeen()&&cleared.run->storyOpen==StoryRoom::BlindBend&&
            cleared.run->evidence.size()==1,"the cleared step must open the Blind Bend page");
    std::cout<<" PASS"<<std::endl;
}
inline void suite() {
    for(int seed:{1,2,3,5,14,34,72,715})verify(seed);
    verify(1,.75f);verify(6,.75f);verify(14,.75f);verify(3,1.5f);
    verify(1,1.1f,1);
    CanyonLandscape high;
    high.plateaus.chance=100;high.plateaus.bridgeChance=100;
    verify(34,1.1f,0,false,high);
    auto &o=high.plateaus;
    o.automatic=false;o.limit=3;o.bridgeLimit=2;o.gap=0;o.maxLength=95;o.maxSlope=30;
    auto linked=generate(22,1.1f,0,true,high,false,.5f);
    auto routes=highRoutes::get(linked->arena);
    require(routes && !routes->links.empty(),"expected an optional raised link");
    auto bytes=encode(*linked);
    auto load=decodeExpedition(bytes,linked->summary());
    inspect(*load.run);
    require(encode(*load.run)==bytes,"extra link restore");
    std::cout<<"PASS raised link retained on seed 22"<<std::endl;
}
}
