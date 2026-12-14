#pragma once
#include "persistence/ExpeditionSave.hpp"
#include "world/PedestalGeometry.hpp"
namespace junction {
// Separate non-development playthrough. Actual click routes between fights,
// eight movement directions and mouse aim in combat. No reloads or grants.
inline void openingFloorSurvival(const std::filesystem::path &directory) {
    Game game(directory/"survival.save");
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText="42";
    game.enableCanyonExpedition(false);
    require(!game.debug&&!game.run->godMode&&game.run->player.totalHealth()==6,"starting hearts");
    const std::array<std::vector<int>,2> routes{{
        {5,5,6,6,0,1,2,3,4,7,8,0,4,7,9},
        {0,7,7,9,6,4,1,2,3,8,8,0,5,5,0,7,10}
    }};
    for(int depth=0;depth<2;++depth) {
        auto &s=*game.run;
        auto &a=s.arena;
        auto walk=[&](Vector3 target,bool mustArrive=true) {
            s.walkWithoutInteraction(target);
            for(int i=0;i<3500&&s.moveDestination()&&s.roomClear&&!s.dead;++i)s.step({});
            require(!s.dead && (!mustArrive||!s.roomClear||planarDistance(s.player.position,target)<.6f),"survival walk");
        };
        auto collect=[&] {
            auto &state=s.rooms[s.room];
            if(s.rewardAvailable(s.room)&&!state.rewardTaken) {
                if(s.hasSourceTreasure(s.room)) {
                    walk(pedestalGeometry::approach(s.rewardPosition(s.room),{1,0,0},.85f),false);
                    for(int i=0;i<80;i++)s.step({});
                } else {
                    walk(s.rewardPosition(s.room),false);
                    s.interact();
                    if(s.rewardOpen)s.chooseReward(0);
                }
                require(state.rewardTaken,"survival reward");
                std::cout<<"REWARD floor "<<depth+1<<" room "<<s.room+1<<" items "<<s.items.size()<<std::endl;
            }
            std::vector<Vector3> drops;
            for(const auto &h:s.heartPickups)if(h.room==s.room&&!h.shopStock)drops.push_back(h.position);
            for(auto p:drops)walk(p,false);
            for(const auto &key:a.keys)if(key.room==s.room&&!key.collected)walk(key.position);
            require(s.roomClear&&!s.dead,"survival drops");
        };
        int fights=0;
        for(int link:routes[depth]) {
            collect();
            const auto &door=a.passages.at(link);
            int side=door.rooms[0]==s.room?0:1;
            require(door.rooms[side]==s.room,"survival passage "+std::to_string(link));
            if(depth==1&&s.room==8) {
                // Regression for the blocked return from the second treasure.
                // A direct diagonal can clear the pedestal while X-first stalls.
                require(s.rooms[8].rewardTaken,"second treasure acquired");
                Vector3 p{-.999966f,.85f,68.9925f},q{3,.85f,49};
                require(a.clear(p,q,.48f),"clear pedestal tangent");
                for(int i=0;i<250&&distance(p,q)>.1f;++i)p=a.move(p,mul(unit(sub(q,p)),.088f),.48f);
                require(distance(p,q)<.1f,"follow the diagonal beside the pedestal");
            }
            walk(a.doorApproach(link,side));
            if(door.locked)require(s.useDoor(link,side)&&!door.locked,"survival key");
            require(door.open(),"survival open door");
            walk(a.doorApproach(link,1-side));
            require(s.room==door.rooms[1-side],"entered");
            if(s.roomClear)continue;
            const auto shots=s.stats.shots;
            for(int t=0;t<5000&&!s.dead&&!s.roomClear;++t) {
                Input attack;
                float best=1.e6f;
                for(const auto &enemy:s.enemies)if(enemy.alive&&!enemy.friendly) {
                    const auto d=distance(s.player.position,enemy.position);
                    if(d<best){best=d;attack.aim=enemy.position;attack.fire=true;}
                }
                if(attack.fire) {
                    const auto p=s.player.position;
                    // Prefer a clear shot from mid range. Penalize directions
                    // that close on a live body or cross a projectile's path.
                    float bestScore=-1e8f;
                    for(int i=-1;i<8;i++) {
                        const auto v=i==-1?Vector3{}:Vector3{std::cos(i*Pi/4),0,std::sin(i*Pi/4)};
                        auto q=add(p,mul(v,1.35f));
                        if(i>=0&&!s.arena.clear(p,q,.48f))continue;
                        float score=-std::abs(planarDistance(q,attack.aim)-4.5f);
                        if(s.arena.trace(q,attack.aim,.18f).hit)score-=6;
                        for(const auto &e:s.enemies)if(e.alive&&!e.friendly) {
                            auto d=planarDistance(e.position,q)-e.radius;
                            score-=8.f*std::max(0.f,2.4f-d);
                        }
                        for(const auto &b:s.projectiles)if(b.alive&&b.hostile) {
                            for(float dt:{.1f,.2f,.3f}) {
                                auto d=planarDistance(add(p,mul(v,4.5f*dt)),add(b.position,mul(b.velocity,dt)));
                                score-=10*std::max(0.f,1.2f+b.radius-d);
                            }
                        }
                        if(score>bestScore){bestScore=score;attack.movement=v;}
                    }
                    if(s.player.position.y<s.arena.rooms[s.room].center.y-.12f) {
                        attack.movement={0,0,1};
                    }
                }

                s.step(attack);
            }
            std::cout<<"SURVIVAL floor "<<depth+1<<" room "<<s.room+1<<" shots "<<s.stats.shots-shots
                     <<" hp "<<s.player.totalHealth()<<" left "<<s.roomThreats()<<" pos "<<s.player.position.x
                     <<","<<s.player.position.z<<std::endl;
            require(!s.dead&&s.roomClear&&!s.godMode&&s.stats.shots>shots&&door.open(),"combat");
            ++fights;
        }
        for(const auto &room:s.rooms)require(room.visited&&room.cleared,"public room visited and cleared");
        require(fights==6&&s.bossKilled&&s.canUseFloorExit(),"all six fights");
        collect();
        require(s.rooms.back().rewardTaken,"boss reward");
        walk(a.exit);
        game.update(Tick);
        PlayAutomationEvent({0,2,{KEY_E,0,0,0}});game.update(Tick);
        PlayAutomationEvent({0,1,{KEY_E,0,0,0}});game.update(Tick);
        require(game.run&&game.run->floor==depth+1&&!game.run->godMode&&game.error.empty(),"descent "+game.error);
        std::cout<<"PASS survival, native reward and descent to floor "<<depth+2<<" with "
                 <<game.run->player.totalHealth()<<" half-hearts"<<std::endl;
    }
}

inline void expeditionReview(const std::filesystem::path &directory,const std::filesystem::path &out) {
    openingFloorSurvival(directory);
    const auto path=directory/"expedition.save";
    if(!out.empty())std::filesystem::create_directories(out);
    auto game=std::make_unique<Game>(path);
    game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game->rememberBalancePreset();
    game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game->seedText="42";
    game->enableCanyonExpedition(true,0);
    Renderer renderer;
    auto frame=[&](std::string name="") {
        game->update(Tick);
        BeginDrawing();
        const auto action=renderer.draw(*game);
        if(!out.empty() && !name.empty()) CanyonCliffCapture::frame(out/(name+".png"));
        else EndDrawing();
        game->perform(action);
        require(game->error.empty(),"frame "+name+" "+game->error);
    };
    auto key=[&](int code) {
        PlayAutomationEvent({0,2,{code,0,0,0}});frame();
        PlayAutomationEvent({0,1,{code,0,0,0}});frame();
    };
    auto walk=[&](Vector3 target,float tolerance=.55f) {
        auto &s=*game->run;
        s.walkWithoutInteraction(target);
        for(int i=0;i<3200&&s.moveDestination();++i)s.step({});
        require(planarDistance(s.player.position,target)<tolerance,
            "walk on floor "+std::to_string(s.floor+1)+" room "+std::to_string(s.room)+
            " missed by "+std::to_string(planarDistance(s.player.position,target)));
    };
    auto tick=[&](int n){for(int i=0;i<n;++i)game->run->step({});};
    auto reopen=[&](std::string name) {
        game->perform(Action::Quit);
        require(game->quit && !game->campaign.data().liveExpedition.empty(),"persistent save");
        const auto profile=game->currentOverrides();
        const auto snapshot=game->campaign.data().liveExpedition;
        const std::string oldRegion=game->run->arena.profile.name;
        const auto oldId=game->run->summary().id;
        const auto oldFloor=game->run->floor;
        const auto oldPosition=game->run->player.position;
        const auto oldTerrain=game->run->arena.canyon;
        require(snapshot.size()<2*1024*1024,"checkpoint should omit terrain samples");
        if(!out.empty())std::filesystem::copy_file(path,out/(name+".save"),std::filesystem::copy_options::overwrite_existing);
        game.reset();
        game=std::make_unique<Game>(path);
        require(game->paused && game->canyonExpedition() && !game->shortDevelopment() &&
                !game->debug && game->run->floor==oldFloor && game->run->summary().id==oldId &&
                !game->run->dead && !game->run->finished,"fresh Game restores in pause");
        auto &s=*game->run;
        require(oldRegion==s.arena.profile.name,"map region name restored");
        require(distance(oldPosition,s.player.position)<.001f&&s.arena.canyon!=oldTerrain&&s.arena.isCanyonFloor()&&
                game->camera.projection==CAMERA_ORTHOGRAPHIC,"fresh terrain owner, position and lens");
        require(encodeExpedition(s,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub,game->canyonDust.checkpoint)==snapshot,
                "all serialized fields round-trip on "+name);
        const auto &a=*oldTerrain->basin(),&b=*s.arena.canyon->basin();
        require(a.triangles.size()==b.triangles.size() && a.decorations.size()==b.decorations.size(),"mesh and plant counts");
        for(size_t i=0;i<a.triangles.size();++i)for(int j=0;j<3;++j)
            require(distance(a.triangles[i].vertices[j],b.triangles[i].vertices[j])==0,"mesh vertex changed");
        game->enableCanyonExpedition(true,0);
        require(profile==game->currentOverrides() && game->campaign.data().history.empty(),"saved settings and history");
        std::cout<<"PASS reload "<<name<<" floor "<<s.floor+1<<" bytes "<<snapshot.size()
                 <<" exact vertices "<<a.triangles.size()*3<<std::endl;
        frame(name+"-pause");
        game->perform(Action::Resume);
        frame();
        frame(name+"-resumed");
    };
    frame("entrance");
    auto &first=*game->run;
    const auto id=first.summary().id;
    require(game->canyonExpedition() && first.arena.isCanyonFloor() && first.expedition.floorCount==7 &&
            first.arena.roomCount()==9 && first.arena.shopRoom==6 && first.room==0 &&
            game->campaign.data().pending && !game->campaign.data().liveExpedition.empty(),"seed 42 native schedule");
    // Make a live change, then make sure it follows the expedition.
    auto settings=game->currentOverrides();
    settings.name="Canyon expedition check";
    settings.setValue("room_clear.extra_dynamite_chance",17.25);
    settings.setValue("canyon.mine_map",0);
    game->applyOverrides(settings,game->overrideEditRevision());
    const auto &entry=first.arena.passages[6];
    const int side=entry.rooms[0]==0?0:1;
    require(entry.open()&&entry.rooms[1-side]==first.arena.shopRoom,"open first-floor shop");
    walk(first.arena.doorApproach(6,side));
    walk(first.arena.doorApproach(6,1-side));
    require(first.room==first.arena.shopRoom&&first.hasSourceShop(first.room)&&first.shopVariationActive(),"first shop on foot");
    const auto at=first.shopUpgradePosition();
    const auto price=first.shopPrice(first.shopUpgradePrice,first.shopUpgradeSlot);
    const ItemKey item{"isaac",ItemKind::Collectible,uint32_t(first.shopUpgradeItem)};
    std::cout<<"SHOP price "<<price<<" item "<<item.number<<" cash "<<first.money()<<std::endl;
    require(price>0 && first.money()<uint64_t(price),"insufficient cash");
    walk(at);tick(35);
    require(!first.shopUpgradeSold && !first.itemStacks(item) && !first.moneySpent,"first purchase refused");
    game->updateCamera(10);frame("shop-before");
    // Supply test money through the actual pickup code. Do not edit the bank.
    for(int i=0;i<40;++i)first.moneyPickups.push_back({first.player.position,1,1,true});
    tick(60);
    require(first.moneyCollected>=40 && first.shopUpgradeSold && first.itemStacks(item)==1 &&
            first.moneySpent==uint64_t(price),"physical sale at the displayed price");
    frame("shop-after");
    reopen("purchase");
    require(game->run->shopUpgradeSold&&game->run->itemStacks(item)==1,"item and sold flag restored");
    tick(35);
    require(game->run->moneySpent==uint64_t(price),"no duplicate charge after reload");
    auto &s=*game->run;
    s.grant(CanyonMap::ProspectorKey);
    s.goldenKey=true;
    const int ordinaryKeys=s.keys;
    s.jumpDebug(CanyonCrossing::West);
    require(!s.roomClear && s.player.position.y>2.85f,"live upper encounter");
    s.godMode=true;
    reopen("plateau");
    require(!game->run->roomClear && game->run->room==CanyonCrossing::West &&
            game->run->player.position.y>2.85f && game->run->goldenKey && !game->mineMapActive(),"active upstairs restore");
    game->run->clearRoomDebug();
    game->run->godMode=false;
    const int floors=game->run->expedition.floorCount;
    for(int level=0;level<floors;++level) {
        auto &run=*game->run;
        const auto &arena=run.arena;
        const auto &plan=run.expedition;
        require(run.floor==level && run.summary().id==id && arena.visualSeed==plan.floorSeed(level) &&
                arena.isCanyonFloor() && arena.roomCount()==plan.roomsOnFloor(level) &&
                arena.profile.floor==level && arena.shopRoom>0 && arena.rooms.back().kind==RoomKind::Boss,
                "native floor identity");
        require(game->campaign.data().pending->floor==level && !game->campaign.data().liveExpedition.empty() &&
                game->campaign.data().history.empty(),"only current floor is pending");
        require(run.extraDynamiteChance==17.25 && !game->currentOverrides().canyonMineMap &&
                !game->overridesNeedRebuild(game->currentOverrides()),"tuning survives growth");
        std::cout<<"FLOOR "<<level+1<<"/"<<floors<<" rooms "<<arena.roomCount()<<" seed "<<arena.visualSeed
                 <<" shop "<<arena.shopRoom<<" boss "<<arena.profile.bossMonster.type<<" gold "<<run.money()<<std::endl;
        if(level>0) {
            require(run.room==0 && run.roomClear && !run.goldenKey && run.keys>=ordinaryKeys &&
                    run.itemStacks(item)>=1 && run.itemStacks(CanyonMap::ProspectorKey)==1 &&
                    !run.shopUpgradeSold && !game->canyonMap.open && game->canyonMap.walkTo<0,
                    "fresh entrance, inventory, expiring key and map");
            for(size_t i=1;i<run.rooms.size();++i)require(!run.rooms[i].visited,"fresh fog");
            if(level==1) {
                frame("second");
                run.jumpDebug(arena.shopRoom);
                const auto center=arena.rooms[arena.shopRoom].objective;
                const auto offset=unit(sub(arena.rooms[arena.shopRoom].entry,center));
                bool positioned=false;
                for(int i=0;i<16&&!positioned;++i) {
                    const auto approach=add(center,mul(rotateY(offset,i*Pi/8),2.1f));
                    if(arena.blocked(approach,.48f)||!arena.sight(approach,center)||
                       arena.path(run.player.position,approach,.48f).empty())continue;
                    walk(approach);
                    positioned=true;
                }
                require(positioned,"later shop reachable");
                game->updateCamera(10);
                key(KEY_E);
                require(run.shopOpen,"ordinary shop opened by E");
                frame("second-shop");
                const int cost=run.shopOffers[3].price;
                const auto cash=run.money();
                const auto supply=run.dynamite;
                game->perform(Action::BuyShop3);
                game->perform(Action::BuyShop3);
                require(run.shopOffers[3].sold && run.money()+cost==cash && run.dynamite==supply+3,"once-only later purchase");
                game->perform(Action::CloseShop);
                std::cout<<"PASS later shop price "<<cost<<" initial "<<cash<<" remaining "<<run.money()<<std::endl;
            }
        }
        // Isolate progression from combat difficulty. The exit and reward
        // still go through their normal walking, input and transaction paths.
        run.jumpDebug(run.finalRoom());
        require(!run.roomClear && !run.canUseFloorExit(),"boss locks the exit");
        run.clearRoomDebug();
        require(run.canUseFloorExit() && run.bossKilled,"clear opens exit");
        const auto reward=run.rewardPosition(run.finalRoom());
        if(run.hasSourceTreasure(run.room)) {
            walk(pedestalGeometry::approach(reward,{1,0,0},.85f),1.f);
            tick(70);
        } else {
            walk(reward,1.1f);
            run.interact();
            require(run.rewardOpen,"native reward choice");
            game->perform(Action::Reward0);
        }
        require(run.rooms.back().rewardTaken&&!run.rewardOpen,"exactly one boss reward");
        walk(arena.exit);
        game->updateCamera(10);
        if(!level||level==floors-1)frame(!level?"exit":"last-exit");
        const auto money=run.money(),spent=run.moneySpent;
        const auto items=run.items;
        const auto keys=run.keys,charges=run.dynamite;
        const auto prev=arena.canyon;
        key(KEY_E);
        if(level+1<floors) {
            require(game->run && game->run->floor==level+1 && game->run->arena.canyon!=prev,"E descends to new terrain");
            require(game->run->items==items && game->run->money()==money && game->run->moneySpent==spent &&
                    game->run->keys==keys && game->run->dynamite==charges,"inventory and exact accounts after descent");
            if(level==1)reopen("third");
            if(level==floors-2) {
                key(KEY_M);frame("last-map");key(KEY_M);
                reopen("last");
            }
        } else {
            require(!game->run && game->screen==Screen::Summary && game->lastSummary.reason==EndReason::Victory &&
                    game->lastSummary.floor==floors-1 && game->lastSummary.moneySpent==spent &&
                    !game->campaign.data().pending && game->campaign.data().liveExpedition.empty() &&
                    game->campaign.data().history.size()==1 && game->campaign.data().world.money==money,
                    "one native campaign resolution on the final exit");
            frame("victory");
            std::cout<<"PASS victory and bank "<<money<<" spent "<<spent<<std::endl;
        }
    }
    const auto bank=game->campaign.data().world.money;
    game->perform(Action::ExhibitionRestart);
    require(game->run && game->run->summary().id!=id && game->run->floor==0 &&
            game->run->arena.roomCount()==9 && game->run->expedition.seed==42 &&
            game->run->money()==bank && game->run->items.empty() && game->run->extraDynamiteChance==17.25 &&
            game->campaign.data().history.size()==1,"retry uses campaign history and applied rules");
    game->perform(Action::ExhibitionTitle);
    game->restartExhibition(true);
    require(game->campaign.data().history.size()==1 && !game->exhibition->title,"visitor reset unavailable");
    auto p=game->currentOverrides();
    p.setValue("canyon.growth",0);
    p.setValue("canyon.rooms",11);
    p.setValue("canyon.population",2);
    p.setValue("canyon.mine_map",1);
    game->applyOverrides(p,game->overrideEditRevision());
    require(game->run->arena.roomCount()==11 && game->exhibition->population()==2 &&
            game->currentOverrides().roomsOnFloor(game->run->expedition,6)==11,"fixed floor count and population");
    p.save(directory/"fixed.json");
    require(OverrideProfile::load(directory/"fixed.json")==p,"export and parse fixed count");
    game->run->jumpDebug(game->run->finalRoom());game->run->clearRoomDebug();
    walk(game->run->arena.exit);
    frame();
    key(KEY_E);
    require(game->run && game->run->floor==1 && game->run->arena.roomCount()==11 &&
            game->run->rooms[CanyonCrossing::West].residents.size()==4,"fixed count persists alongside two enemy copies");
    const auto secondId=game->run->summary().id;
    game->run->dead=true;
    game->run->player.hp=0;
    game->perform(Action::RetryExpedition);
    require(game->run && game->run->summary().id!=secondId && !game->run->dead && !game->run->floor &&
            game->campaign.data().history.size()==2 && game->campaign.data().history.back().reason==EndReason::Death &&
            game->run->arena.roomCount()==11,"death resolved once on retry");
    std::cout<<"PASS saved growth policy, fixed-count descent, two enemy copies and death retry"<<std::endl;
}
} // namespace junction
