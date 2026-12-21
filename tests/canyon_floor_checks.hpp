#pragma once
namespace junction {
// Atlas travel starts from the player's actual position, which can be
// well away from a stair or a door. Prepare cleared rooms with debug
// commands, then let the live controller walk the whole selected route.
inline void returnTrips(Game &game,const OverrideProfile &initial) {
    using C=CanyonCrossing;
    for(int seed:{2,81,5,18,172}) {
        auto profile=initial;
        profile.setValue("canyon.rooms",9);
        profile.setValue("canyon.population",1);
        if(seed==5)profile.balance->playerSpeed=1;
        profile.balance->roomSizeScale=1.5f;
        profile.balance->roomMinHalfTiles=profile.balance->roomMaxHalfTiles=10;
        game.exhibition->overrides=profile;
        game.exhibition->preset=*profile.balance;
        game.exhibition->seed=std::to_string(seed);
        game.restartExhibition(false);
        game.update(Tick);
        auto &s=*game.run;
        const auto &a=s.arena;
        const int north=a.passages[C::Stairs].rooms[0];
        const bool descent=seed==18 || seed==172;
        const int start=seed==2 || descent ? C::East : seed==81 ? north : a.passages[8].rooms[1];
        const int goal=descent ? a.passages[C::Chute].rooms[1] :
                       seed==2 ? north : seed==81 ? C::West : s.finalRoom();
        const auto context="return trip seed "+std::to_string(seed);
        auto clear=[&](int room) {
            s.jumpDebug(room);
            if(!s.roomClear)s.clearRoomDebug();
        };
        clear(goal);
        if(seed==2)clear(C::West);
        clear(start);
        // Stand on the east cap, across the wide lower room, or just
        // inside the last clearing before the boss, respectively.
        s.player.position=start==C::East ? a.rooms[start].center :
                          seed==81 ? Vector3{3,.85f,-37} : a.doorApproach(8,1);
        const auto route=CanyonMap::route(s,goal);
        require(!a.blocked(s.player.position,.48f) && route.size()==(seed==2?2:1),context+" setup");
        if(descent) {
            // The one-way landing is inside the room, well short of its
            // unobstructed pin. The ground path has to go around cover.
            const auto landing=a.doorApproach(C::Chute,1);
            const auto pin=a.rooms[goal].center;
            require(route.front()==C::Chute && !a.blocked(pin,.48f) && distance(landing,pin)>25 &&
                    !a.path(landing,pin,.48f).empty(),context+" landing and pin");
        }
        const int clears=s.stats.rooms,keys=s.keys;
        std::vector<int> locks;
        for(int i=0;i<int(a.passages.size());++i) if(a.passages[i].locked)locks.push_back(i);
        game.canyonMap.walkTo=goal;
        int ticks=0;
        while(game.canyonMap.walkTo>=0 && ticks<3500) {
            game.update(Tick);
            ++ticks;
        }
        require(game.canyonMap.walkTo<0 && s.room==goal && s.roomClear && !s.moveDestination() &&
                s.stats.rooms==clears && s.keys>=keys && !s.dead && game.error.empty(),context+" arrival");
        if(descent) {
            const float gap=distance(s.player.position,a.rooms[goal].center);
            require(gap<.1f,context+" stopped short of the map pin by "+std::to_string(gap));
            std::cout<<"PIN seed "<<seed<<" after chute gap "<<gap<<std::endl;
        }
        for(int i:locks)require(a.passages[i].locked,context+" spent a key");
        std::cout<<"PASS "<<context<<" from "<<start<<" to "<<goal<<" in "<<ticks<<" ticks"<<std::endl;
    }
}

inline void floorReview(const std::filesystem::path &directory,const std::filesystem::path &captures,bool sweep) {
    using C=CanyonCrossing;
    Game game(directory/"canyon-floor.save");
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText="42";
    game.enableExhibition(true,0,true,true,true);
    require(game.run && game.run->arena.isCanyonFloor() && !game.paused && !game.run->godMode,"direct start "+game.error);
    Renderer renderer;
    auto capture=[&](std::string name) {
        if (captures.empty()) return;
        std::filesystem::create_directories(captures);
        game.updateCamera(10);
        BeginDrawing();
        renderer.draw(game);
        rlDrawRenderBatchActive();
        Image image=LoadImageFromScreen();
        require(ExportImage(image,(captures/(name+".png")).string().c_str()),"export "+name);
        UnloadImage(image);
        EndDrawing();
    };
    auto inspect=[&] {
        auto &run=*game.run;
        auto &arena=run.arena;
        std::cout<<"room count "<<arena.roomCount()<<" edges "<<arena.passages.size()<<" start "<<run.room<<std::endl;
        for(int i=0;i<arena.roomCount();++i) {
            const auto &r=arena.rooms[i];
            std::cout<<i<<" role="<<int(r.kind)<<" center="<<r.center.x<<","<<r.center.y<<","<<r.center.z
                <<" residents="<<run.rooms[i].residents.size()<<" secret="<<r.secret<<" links:";
            for(int j:r.passages) {
                const auto &link=arena.passages[j];
                std::cout<<" "<<j<<"->"<<link.rooms[link.rooms[0]==i?1:0]<<(link.open()?"":"!");
            }
            std::cout<<std::endl;
        }
    };
    inspect();
    game.update(Tick);
    capture("entrance");
    if(!captures.empty()) require(renderer.campfireModelReady(),"Synty stone ring loaded at start");
    game.canyonMap.open=game.canyonMap.reveal=true;
    game.canyonMap.selected=game.run->arena.roomCount()-1;
    capture("map");
    game.canyonMap={};
    require(game.run->arena.roomCount()==9 && game.run->room==0 && game.run->roomClear,"quiet entry");
    require(!game.run->rooms[C::West].residents.empty()&&!game.run->rooms[C::East].residents.empty(),"upper residents");
    auto checkRoutes=[&] {
        auto &arena=game.run->arena;
        checkMesaJoins(arena);
        const auto &mesh=*arena.canyon->basin();
        require(mesh.camp.has_value(),"review entrance has a whole campsite");
        {
            for(const auto &[point,radius]:{std::pair{mesh.camp->ring,.94f},std::pair{mesh.camp->wood,.79f}}) {
                const auto track=mesh.surface.roadSample(point);
                require(mesh.supports(point,radius,.03f) && track.distance>=track.width+radius,
                        "camp on flat ground beside tracks");
                for(const auto &prop:arena.floorProps) require(!sphereBox(point,radius,prop.bounds),"camp clear of wagon");
            }
            std::cout<<"CAMP ring "<<mesh.camp->ring.x<<","<<mesh.camp->ring.z
                     <<" wood "<<mesh.camp->wood.x<<","<<mesh.camp->wood.z<<std::endl;
        }
        const auto &crossing=*arena.canyon->basin()->crossing;
        require(crossing.height(C::West)>=3.55f && crossing.height(C::West)<=3.97f &&
                crossing.height(C::West)-crossing.height(C::East)>=.48f &&
                crossing.height(C::West)-crossing.height(C::East)<=.74f,"source height bands");
        for(int room:{C::West,C::East}) {
            const auto center=arena.rooms[room].center;
            const auto top=crossing.height(room);
            const auto hit=crossing.trace(add(center,{0,2,0}),sub(center,{0,2,0}),0);
            require(std::abs(center.y-top-.85f)<1.e-6f && hit.hit &&
                    std::abs(hit.t*4-2.85f)<1.e-5f && arena.roomAt(center)==room,
                    "same generated mesa for encounter, player and projectile");
        }
        const auto lookouts=std::count_if(crossing.rises.begin(),crossing.rises.end(),
                                          [](const auto &r){return r.west<0;});
        require(lookouts==std::max(0,arena.roomCount()-12),"dead-end lookout count");
        for(const auto &r:crossing.rises) {
            const auto &site=arena.rooms[r.room];
            require(int(site.passages.size())==r.stairCount() && !site.secret && site.kind==RoomKind::Combat &&
                    arena.roomAt(site.center)==r.room,"independent lookout");
            for(int stair=0;stair<r.stairCount();++stair) {
                const auto foot=r.stairWorld(stair,0,.85f,r.foot());
                const auto lip=r.stairWorld(stair,0,.85f+r.profile.height,r.lip());
                require(crossing.traversable(foot,lip,.48f) && crossing.traversable(lip,foot,.48f),"bidirectional incline");
                for(int j=0;j<=16;++j) {
                    const auto p=add(foot,mul(sub(lip,foot),j/16.f));
                    const auto y=crossing.floor(p,.48f);
                    require(y && std::abs(*y+.85f-p.y)<.0001f,"continuous stair profile");
                }
            }
        }
        for(auto [width,height]:{std::pair{640,480},{800,450},{1024,768},{768,1024},{1280,800},{1440,900},{1920,1080},{2560,1080}}) {
            for(bool mines:{false,true}) {
              const auto ui=CanyonMap::controls(arena,width,height,mines);
              require(!CheckCollisionRecs(ui.log,ui.back) && !CheckCollisionRecs(ui.log,ui.location) &&
                      !CheckCollisionRecs(ui.back,ui.location),"atlas panels overlap");
              const auto markers=CanyonMap::pins(arena,width,height,mines);
              for(const auto &[i,anchor,point]:markers) {
                if(arena.rooms[i].secret)for(const auto &other:markers)if(other.room!=i)
                    require(!CheckCollisionPointCircle(point,other.center,2*CanyonMap::pinClearance(width,height)),"mine icon overlap");
                for(const auto panel:{ui.log,ui.location,ui.back}) {
                    require(panel.x>=0 && panel.y>=0 && panel.x+panel.width<=width && panel.y+panel.height<=height,
                            "atlas panel outside viewport");
                    require(!CheckCollisionCircleRec(point,(CanyonMap::pinClearance(width,height)+6)*1.15f,panel),
                            "atlas hides room "+std::to_string(i+1)+" at "+std::to_string(width));
                }
              }
            }
        }
        require(arena.passages.size()>arena.rooms.size(),"branch and ground loop");
        require(arena.rooms.back().kind==RoomKind::Boss && arena.shopRoom>0 &&
                arena.rooms[arena.shopRoom].kind==RoomKind::Shop,"special roles");
        int powers=0,openRoads=0;
        for(const auto &room:arena.rooms) powers+=room.kind==RoomKind::Power;
        require(powers==(arena.roomCount()<12?1:2),"treasure count");
        for(int i=0;i<int(arena.passages.size());++i) {
            auto &link=arena.passages[i];
            if (link.secret) continue;
            const auto a=arena.doorApproach(i,0),b=arena.doorApproach(i,1);
            const bool locked=link.locked;
            if(locked) {
                require(arena.path(a,b,.48f).empty() && arena.path(b,a,.48f).empty(),"locked approach");
                link.locked=false;
                arena.rebuildWalls();
            }
            if(sweep) {
                for(int side:{0,1}) {
                    const int room=link.rooms[side];
                    if(arena.rooms[room].kind!=RoomKind::Combat) continue;
                    arena.sealRoom(room);
                    require(!arena.blocked(side?b:a,.48f),"sealed landing "+std::to_string(i)+" side "+std::to_string(side));
                    const auto path=arena.path(side?b:a,side?a:b,.48f);
                    require(path.empty(),"sealed route "+std::to_string(i)+" side "+std::to_string(side));
                }
                arena.sealRoom(-1);
            }
            const auto forward=arena.path(a,b,.48f),reverse=arena.path(b,a,.48f);
            if(locked){link.locked=true;arena.rebuildWalls();}
            std::cout<<"route "<<i<<" "<<link.rooms[0]<<"->"<<link.rooms[1]<<" walk "<<forward.size()<<" / "<<reverse.size()
                <<" blocked "<<arena.blocked(a,.48f)<<","<<arena.blocked(b,.48f)<<" at "<<a.x<<","<<a.z<<" / "<<b.x<<","<<b.z<<std::endl;
            require(!forward.empty() && (i==C::Chute||!reverse.empty()),"accessible passage "+std::to_string(i));
            ++openRoads;
        }
        require(openRoads>=arena.roomCount()-1,"network");
    };
    const auto initialProfile=game.currentOverrides();
    if(sweep) {
        int rejected=0;
        // Include two hidden mines, a single hidden mine and the sparse
        // three-lookout reservation that exhausted the previous search.
        constexpr int samples=40;
        for(int sample=0;sample<samples;++sample) {
            const int group=sample<28?sample/7:(sample-28)/3;
            const int extra=sample<28?0:(sample-28)%3;
            const int count=sample<28?9+sample%7:std::array<int,3>{11,13,15}[extra];
            const int size=std::array<int,4>{110,75,111,150}[group];
            const int copies=group+1;
            const int seed=sample<28?std::array<int,7>{1,2,7,17,42,72,153}[sample%7]+group:
                                      std::array<int,3>{13,12,879}[extra];
            std::cout<<"SWEEP seed="<<seed<<" rooms="<<count<<" scale="<<size<<" population="<<copies<<std::endl;
            try {
                auto p=initialProfile;
                p.setValue("canyon.rooms",count);
                p.setValue("canyon.population",copies);
                p.balance->roomSizeScale=size/100.f;
                if(size==75) p.balance->roomMinHalfTiles=p.balance->roomMaxHalfTiles=5;
                if(size==150) p.balance->roomMinHalfTiles=p.balance->roomMaxHalfTiles=10;
                game.exhibition->overrides=p;
                game.exhibition->preset=*p.balance;
                game.exhibition->seed=std::to_string(seed);
                game.restartExhibition(false);
                require(game.run->roomClear && game.run->room==0 && game.run->arena.roomCount()==count,"start");
                checkRoutes();
                auto &arena=game.run->arena;
                for(int i:{arena.secretRoom,arena.superSecretRoom}) if(i>=0) {
                    const auto &link=arena.passages[arena.rooms[i].passages.front()];
                    const CanyonMap::Survey survey(arena);
                    const auto west=arena.rooms[i].bounds.min.x;
                    require(west>survey.camera.target.x+survey.width*.5f+12,"no pocket on clean export");
                    require(link.secret&&link.portalReady&&!link.open()&&!arena.roomShownOnMap(i)&&arena.roomShownOnMap(i,true),
                            "concealed mine");
                }
            } catch(const std::exception &e) {
                ++rejected;
                std::cout<<"REJECT seed="<<seed<<" rooms="<<count<<" scale="<<size<<" "<<e.what()<<std::endl;
            }
        }
        require(!rejected,std::to_string(rejected)+" rejected generated floors");
        std::cout<<"PASS "<<samples<<" generated floors"<<std::endl;
        return;
    }
    checkRoutes();
    auto walkGap=[&]() {
        auto &run=*game.run;
        const auto &arena=run.arena;
        const auto &road=arena.passages[C::Road];
        const int side=road.rooms[0]==0?0:1;
        const auto begin=arena.doorApproach(C::Road,side),end=arena.doorApproach(C::Road,1-side);
        require(run.room==0 && road.rooms[side]==0,"seed 42 underpass");
        run.walkWithoutInteraction(begin);
        for(int i=0;i<2000&&run.moveDestination();++i)run.step({});
        require(distance(run.player.position,begin)<.08f,"walk to road");
        const auto &nearRoom=arena.rooms[0],&farRoom=arena.rooms[road.rooms[1-side]];
        float walked=0;
        run.walkWithoutInteraction(end);
        for(int i=0;i<2000&&run.moveDestination()&&run.roomClear;++i) {
            const auto before=run.player.position;
            run.step({});
            const auto after=run.player.position;
            auto edge=[&](float z){return std::clamp(z,farRoom.bounds.max.z,nearRoom.bounds.min.z);};
            if(before.z!=after.z)
                walked+=planarDistance(before,after)*std::abs((edge(before.z)-edge(after.z))/(before.z-after.z));
        }
        require(run.room==road.rooms[1-side]&&!run.roomClear&&walked>10,"cross under occupied bridge");
        std::cout<<"PLAYED underpass scale="<<run.roomSizeScale<<" distance="<<walked<<std::endl;
        game.restartExhibition(false);
        game.update(Tick);
        return walked;
    };
    const float standardGap=walkGap();
    auto move=[&](Vector3 target,int room) {
        auto &run=*game.run;
        run.walkWithoutInteraction(target);
        for(int i=0;i<3200 && run.moveDestination() && run.roomClear;++i) run.step({});
        auto p=run.player.position;
        std::cout<<"walk to "<<room<<" ("<<target.x<<","<<target.z<<") -> "<<run.room<<" ("<<p.x<<","<<p.z<<") threats "<<run.roomThreats()<<std::endl;
        require(run.room==room,"walk to room "+std::to_string(room));
    };
    auto walkLink=[&](int link) {
        auto &run=*game.run;
        const auto &p=run.arena.passages[link];
        const int side=p.rooms[0]==run.room?0:1;
        require(p.open()&&run.roomClear&&run.room==p.rooms[side]&&C::permits(link,run.room),"can take link "+std::to_string(link));
        const int target=p.rooms[1-side];
        move(run.arena.doorApproach(link,side),run.room);
        move(run.arena.doorApproach(link,1-side),target);
        if(!run.roomClear) {
            require(!p.open() && run.roomThreats()>0 && CanyonMap::route(run,0).empty(),"combat locks the route");
            require(!run.arena.blocked(run.player.position,.48f),"combat seal leaves player clear");
            if(target==run.finalRoom()) {
                const auto *boss=run.boss();
                require(boss && game.expeditionNotice()==bossHint(*boss),"boss warning without controller name");
            } else capture("fight-"+std::to_string(target+1));
            {
                const auto shots=run.stats.shots;
                run.godMode=true;
                for(int tick=0;tick<21600&&!run.roomClear;++tick) {
                    if(tick==100 && target==run.finalRoom())capture("fight-"+std::to_string(target+1));
                    Input attack;
                    float best=1.e6f;
                    for(const auto &enemy:run.enemies) if(enemy.alive&&!enemy.friendly) {
                        const auto d=distance(run.player.position,enemy.position);
                        if(d<best){best=d;attack.aim=enemy.position;attack.fire=true;}
                    }
                    if(run.arena.rooms[target].center.y>2.85f && attack.fire) {
                        // Stationary ranged opponents can be behind cover.
                        // Walk around it using the actual click route.
                        if(best>5 || run.arena.trace(run.player.position,attack.aim,.2f).hit) {
                            if(!run.moveDestination() || tick%90==0) run.walkWithoutInteraction(attack.aim);
                            attack.fire=false; // Firing cancels a click order.
                        } else run.stopClickMovement();
                        if(tick>0 && tick%2400==0) {
                            const auto a=run.player.position,b=attack.aim;
                            std::cout<<"stalled "<<a.x<<","<<a.z<<" -> "<<b.x<<","<<b.z
                                     <<" path="<<run.moveDestination().has_value()<<" sight="<<run.arena.sight(a,b)<<std::endl;
                        }
                    } else if(attack.fire&&best>5)attack.movement=unit(horizontal(sub(attack.aim,run.player.position)));
                    run.step(attack);
                }
                run.godMode=false;
                require(run.stats.shots>shots&&run.roomClear,"play through ground and upper fights "+std::to_string(target));
                std::cout<<"PASS cleared room "<<target<<" shots "<<run.stats.shots-shots<<std::endl;
            }
            require(run.roomClear&&p.open(),"clearing unlocks the route");
        }
    };
    walkLink(5);
    require(game.run->room==7,"treasure");
    capture("treasure");
    walkLink(5);
    walkLink(6);
    require(game.run->room==game.run->arena.shopRoom,"shop");
    capture("shop");
    walkLink(6);
    walkLink(C::Road);
    require(!game.run->rooms[C::West].visited&&!game.run->rooms[C::East].visited,"underpass leaves both mesas alone");
    walkLink(C::Stairs);
    walkLink(C::Deck);
    auto checkpoint=[&](int key) {
        PlayAutomationEvent({0,2,{KEY_LEFT_CONTROL,0,0,0}});
        PlayAutomationEvent({0,2,{key,0,0,0}});
        game.update(Tick);
        PlayAutomationEvent({0,1,{key,0,0,0}});
        PlayAutomationEvent({0,1,{KEY_LEFT_CONTROL,0,0,0}});
        game.update(Tick);
    };
    const auto upstairs=game.run->player.position;
    checkpoint(KEY_F5);
    walkLink(C::Chute);
    require(game.run->room==0,"chute returns to start");
    checkpoint(KEY_F6);
    require(game.run->room==C::East&&game.run->roomClear&&distance(game.run->player.position,upstairs)<.15f,"generated floor reload "+game.error);
    walkLink(C::Chute);
    walkLink(4);
    walkLink(7);
    walkLink(8);
    walkLink(C::Road);
    require(game.run->room==0 && CanyonMap::route(*game.run,5).size()==2,"ground loop completed");
    game.canyonMap.walkTo=5;
    for(int i=0;i<5000 && game.canyonMap.walkTo>=0;++i)game.update(Tick);
    require(game.run->room==5&&game.run->roomClear&&game.error.empty(),"automatic walk around loop "+game.error);
    walkLink(9);
    auto &run=*game.run;
    require(run.room==run.finalRoom()&&run.bossKilled&&run.canUseFloorExit(),"boss room and exit");
    const auto reward=run.rewardPosition(run.finalRoom());
    move(pedestalGeometry::approach(reward,{1,0,0},.85f),run.finalRoom());
    for(int i=0;i<80;i++)run.step({});
    require(run.rooms.back().rewardTaken,"boss reward");
    capture("exit");
    move(run.arena.exit,run.finalRoom());
    require(distance(run.player.position,run.arena.exit)<.5f,"walk to exit");
    run.floorExitRequested=true;
    game.update(Tick);
    require(!game.run && game.screen==Screen::Summary && game.lastSummary.reason==EndReason::Victory,"first floor victory");
    game.restartExhibition(false);
    const auto &base=game.run->arena;
    auto roadLengths=[](const Arena &arena) {
        std::vector<float> gaps;
        for(int i=0;i<int(arena.passages.size());++i) {
            if(i>=C::Stairs && i<=C::Chute) continue;
            const auto &link=arena.passages[i];
            gaps.push_back(planarDistance(link.from,link.to));
        }
        return gaps;
    };
    const auto initial=roadLengths(base);
    for(const int percent:{75,111,150}) {
        auto p=game.currentOverrides();
        p.balance->roomSizeScale=percent/100.f;
        p.setValue("canyon.population",1);
        game.applyOverrides(p,game.overrideEditRevision());
        const auto gaps=roadLengths(game.run->arena);
        require(gaps.size()==initial.size(),"same routes on resize");
        for(size_t i=0;i<gaps.size();++i)
            require(std::abs(gaps[i]-initial[i])<.25f,"passage distance drift");
        checkRoutes();
        require(game.run->rooms[C::West].residents.size()==2,"live population");
        require(std::abs(walkGap()-standardGap)<.25f,"actual edge-to-edge walk varies with room scale");
        std::cout<<"PASS size="<<percent<<std::endl;
    }
    for(int count:{10,11,12,13,14,15}) {
        auto p=game.currentOverrides();
        p.balance->roomSizeScale=1.1f;
        p.setValue("canyon.rooms",count);
        p.setValue("canyon.population",2);
        require(game.overridesNeedRebuild(p),"staged map change");
        game.applyOverrides(p,game.overrideEditRevision(),true);
        require(game.run->arena.roomCount()==count-1,"live-only leaves count alone");
        game.applyOverrides(p,game.overrideEditRevision());
        require(game.run->room==0&&game.run->arena.roomCount()==count,"rebuild count");
        inspect();checkRoutes();
        std::cout<<"PASS count="<<count<<std::endl;
    }
    const auto path=directory/"fifteen.json";
    game.currentOverrides().save(path);
    if(!captures.empty()) game.currentOverrides().save(captures/"fifteen.json");
    auto verify=[&] {
        require(game.run->arena.isCanyonFloor()&&game.run->arena.roomCount()==15&&
                game.run->rooms[C::West].residents.size()==4&&game.currentOverrides().canyonPopulation==2,
                "count and population persist");
    };
    game.restartExhibition(false);
    verify();
    game=Game(directory/"reload.save");
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.seedText="42";
    game.enableExhibition(true,0,true,true,true);
    game.loadOverrides(path);
    verify();
    auto checkDressing=[&](int density) {
        auto p=game.currentOverrides();
        p.setValue("view.vegetation_percent",density);
        game.applyOverrides(p,game.overrideEditRevision());
        game.updateCamera(10);
        BeginDrawing();renderer.draw(game);EndDrawing();
        const int plants=renderer.missionVegetationCount();
        std::cout<<"plants at "<<density<<"%="<<plants<<" per-room decorations";
        for(int i=0;i<game.run->arena.roomCount();++i) {
            const int count=renderer.missionDecorationCount(i);
            std::cout<<" "<<count;
            require(count>0,"dressing reaches room "+std::to_string(i));
        }
        std::cout<<std::endl;
        return plants;
    };
    const int bare=checkDressing(0);
    const int lush=checkDressing(500);
    const int basePlants=checkDressing(250);
    require(!bare&&basePlants>0&&lush>basePlants,"vegetation density survives a full floor");
    game.canyonMap.open=game.canyonMap.reveal=true;
    game.canyonMap.selected=0;
    capture("map-fifteen");
    game.canyonMap={};
    capture("fifteen-entrance");
    for(const auto &r:game.run->arena.canyon->basin()->crossing->rises) {
        auto &sim=*game.run;
        sim.jumpDebug(r.parent);
        if(!sim.roomClear) sim.clearRoomDebug();
        const int link=sim.arena.rooms[r.room].passages.front();
        require(!sim.rooms[r.room].visited && !sim.rooms[r.room].residents.empty(),"unvisited lookout");
        std::cout<<"STAIRS "<<r.name()<<" climb from "<<r.parent<<" to "<<r.room<<std::endl;
        walkLink(link);
        require(sim.room==r.room && sim.roomClear,"cleared lookout");
        move(sim.arena.rooms[r.room].center,r.room);
        capture("lookout-"+std::to_string(r.kind));
        walkLink(link);
        require(sim.room==r.parent && sim.roomClear,"return down stairs");
        walkLink(link);
        require(sim.room==r.room && sim.roomClear && sim.roomThreats()==0,"no respawn on return");
    }
    // The accepted first-stage policy leaves the shop and upgrade free.
    // Exercise the alternate keyed rule through the same editable settings.
    auto keyed=game.currentOverrides();
    keyed.setValue("canyon.rooms",9);
    keyed.setValue("source_room_locks",0);
    keyed.setValue("keyed_door_cost",2);
    game.applyOverrides(keyed,game.overrideEditRevision());
    auto &paid=*game.run;
    require(paid.room==0 && paid.roomClear && paid.keyedDoorCost==2,"alternate lock policy");
    const int door=5;
    const auto &lock=paid.arena.passages[door];
    require(lock.rooms[0]==0 && lock.rooms[1]==7 && lock.locked,"keyed seed 42 upgrade");
    const auto approach=paid.arena.doorApproach(door,0);
    const auto destination=paid.arena.doorApproach(door,1);
    move(approach,0);
    paid.keys=1;
    require(!paid.useDoor(door,0) && lock.locked && paid.keys==1 &&
            paid.arena.path(approach,destination,.48f).empty(),"short payment cannot bypass the gate");
    paid.keys=3;
    require(paid.useDoor(door,0) && !lock.locked && paid.keys==1,"pay once to unlock");
    auto arrive=[&](int room) {
        for(int i=0;i<2400 && paid.moveDestination();++i) paid.step({});
        require(paid.room==room && paid.keys==1 && !lock.locked,"crossing never charges a second time");
    };
    arrive(7);
    require(paid.useDoor(door,1),"return through paid gate");
    arrive(0);
    std::cout<<"PASS two-key door, refused short payment, entered and returned"<<std::endl;
    returnTrips(game,initialProfile);
    std::cout<<"PASS generated floor, presentation, passage checks and tuning"<<std::endl;
}
}
