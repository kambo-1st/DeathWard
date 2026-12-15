#pragma once
#include "persistence/ExpeditionSave.hpp"
#include "world/CanyonEncounter.hpp"
#include "world/FlightNavigation.hpp"
#include "world/CanyonPlan.hpp"
#include <iomanip>

namespace junction {
// Headless input for scripts/canyon-encounter-reference.mjs.
inline void encounterSamples() {
    using C=CanyonCrossing;
    std::cout<<std::setprecision(12);
    uint32_t seed;
    while(std::cin>>seed) {
        FloorDimensions dimensions;
        const auto plan=canyonPlan::generate(seed,15,dimensions);
        C map;
        map.build(seed,&plan);
        auto emit=[&](int room,int level,Vector3 centre) {
            for(int i=0;i<5;++i) {
                const auto p=canyonEncounter::position(map,room,i);
                if(!p) break;
                std::cout<<seed<<' '<<level<<' '<<i<<' '<<p->x-centre.x<<' '<<p->y-.85f<<' '<<p->z-centre.z<<'\n';
            }
        };
        for(int i=0;i<3;++i) emit(map.rises[i].room,16+i,map.rises[i].origin);
        emit(C::West,19,{-15,0,0});
        emit(C::East,20,{15,0,0});
    }
}

inline void encounter(const std::filesystem::path &directory,const std::filesystem::path &captures) {
    using C=CanyonCrossing;
    Game game(directory/"canyon-encounter.save");
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText="42";
    game.enableExhibition(true,0,true,true,true);
    require(game.run && game.run->arena.isCanyonFloor() && !game.paused && !game.run->godMode,"direct start "+game.error);
    Renderer renderer;
    auto capture=[&](std::string name) {
        if(captures.empty()) return;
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
    auto configure=[&](int count,int copies) {
        auto p=game.currentOverrides();
        p.setValue("canyon.rooms",count);
        p.setValue("canyon.population",copies);
        game.exhibition->overrides=p;
        game.restartExhibition(false);
        game.update(Tick);
        require(game.run && game.run->arena.roomCount()==count && !game.run->godMode,"rebuild");
    };
    configure(15,4);
    {
        const auto &run=*game.run;
        const auto &map=*run.arena.canyon->basin()->crossing;
        int matched=0;
        for(int room=0;room<run.arena.roomCount();++room) {
            if(run.arena.rooms[room].center.y<2.85f) continue;
            const auto &population=run.rooms[room].residents;
            require(population.size()==8,"population multiplier on raised room");
            for(size_t i=0;i<population.size();++i) {
                const auto &e=population[i];
                const auto p=canyonEncounter::position(map,room,i);
                require(e.monster==(i%2?monsterId(12):monsterId(10,1)),"native pair");
                require(run.arena.roomAt(e.position)==room&&!run.arena.blocked(e.position,e.radius),"safe spawn support");
                if(p) {
                    if(distance(*p,e.position)>.0001f)
                        std::cout<<"relocated "<<room<<"/"<<i<<" expected "<<p->x<<","<<p->z<<" actual "<<e.position.x<<","<<e.position.z<<std::endl;
                    require(distance(*p,e.position)<.0001f,"actual body at authored position");
                    ++matched;
                }
            }
        }
        require(matched==17,"all original slots");
        for(const auto &r:map.rises) {
            for(const auto &e:run.rooms[r.room].residents)
                require(!run.arena.path(run.arena.rooms[r.room].entry,e.position,.48f).empty(),"click route around cover");
            for(auto site:canyonEncounter::cover(r.kind)) {
                const auto p=r.world(site.x,r.profile.height+.85f,site.y);
                require(run.arena.blocked(p,.48f) && run.arena.trace(sub(p,{1,0,0}),add(p,{1,0,0})).hit,
                        "native lookout cover blocks walking and shots");
            }
        }
        std::cout<<"PASS 24 click routes around eight solid lookout props"<<std::endl;
        std::cout<<"PASS 17 original positions and 23 native extra bodies across five upper encounters"<<std::endl;
    }
    configure(9,1);
    // At one copy the third west slot is empty. The player can stand
    // there, then ask Game Tuning to populate all four copies.
    {
        auto &s=*game.run;
        s.jumpDebug(C::West);
        s.clearRoomDebug();
        const auto slot=canyonEncounter::position(*s.arena.canyon->basin()->crossing,C::West,2);
        require(slot && !s.arena.blocked(*slot,.48f),"open west spawn before Apply");
        s.player.position=*slot;
        const auto original=game.currentOverrides();
        const auto revision=game.overrideEditRevision();
        auto profile=original;
        profile.setValue("canyon.population",4);
        const auto health=s.player.hp;
        const auto snapshot=[&] {
            return encodeExpedition(s,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub);
        };
        // Force a failed factory admission after the layout has been built.
        // The same draft must still be applicable to the original room.
        const auto limit=s.limits.enemies;
        s.limits.enemies=2;
        const auto before=snapshot();
        bool rejected=false;
        try {
            game.applyOverrides(profile,revision);
        } catch(const std::runtime_error &error) {
            rejected=std::string(error.what()).starts_with("Cannot safely place exhibition enemies");
        }
        require(rejected && snapshot()==before && game.currentOverrides()==original &&
                game.overrideEditRevision()==revision,"failed population rebuild changed the running game");
        s.limits.enemies=limit;
        game.applyOverrides(profile,revision);
        require(s.room==C::West && !s.roomClear && s.enemies.size()==8 &&
                s.arena.roomAt(s.player.position)==s.room && !s.arena.blocked(s.player.position,.48f),
                "rebuild returns to an occupied west mesa");
        require(distance(s.enemies[2].position,*slot)<.0001f,"third authored slot moved");
        for(const auto &e:s.enemies)
            require(distance(e.position,s.player.position)>=e.radius+1.5f,"player inside rebuilt population");
        for(int tick=0;tick<5;++tick)s.step({});
        require(s.player.hp==health,"immediate contact damage after population change");
        std::cout<<"PASS population rollback, eight west enemies, player clearance and five damage-free ticks"<<std::endl;
    }
    configure(9,1);
    // Walk into a real encounter, retreat onto the incline, and press
    // against the seal. Neither the pursuer nor a dodge may cross it.
    {
        auto &run=*game.run;
        const auto &arena=run.arena;
        const auto &stair=arena.passages[C::Stairs];
        auto walk=[&](Vector3 target) {
            run.walkWithoutInteraction(target);
            for(int i=0;i<2400 && run.roomClear && run.moveDestination();++i) run.step({});
        };
        walk(arena.doorApproach(C::Road,0));
        walk(arena.doorApproach(C::Road,1));
        require(run.room==stair.rooms[0] && !run.roomClear,"underpass into ordinary fight");
        for(int i=0;i<1800 && !run.roomClear && !run.dead;++i) {
            Input attack;
            float best=1.e6f;
            for(const auto &e:run.enemies) if(e.alive&&!e.friendly) {
                const auto d=distance(run.player.position,e.position);
                if(d<best){best=d;attack.aim=e.position;attack.fire=true;}
            }
            if(attack.fire&&best>5) attack.movement=unit(horizontal(sub(attack.aim,run.player.position)));
            run.step(attack);
        }
        require(!run.dead && run.roomClear && !run.godMode && !run.rooms[C::West].visited,
                "ordinary weapons and health on the road, upper encounter asleep");
        std::cout<<"PASS walked under bridge, ground encounter hp "<<run.player.hp<<std::endl;
        walk(arena.doorApproach(C::Stairs,0));
        run.walkWithoutInteraction(arena.doorApproach(C::Stairs,1));
        for(int tick=0;tick<600 && run.roomClear && run.moveDestination();++tick)run.step({});
        require(run.room==C::West&&!run.roomClear&&!stair.open(),"walk across the lip to engage");
        run.stopClickMovement();
        capture("arrival");
        const auto gate=stair.gates[1];
        const auto mid=mul(add(gate.min,gate.max),.5f);
        const Vector3 through{0,0,1};
        require(stair.closed(1) && traceFlightBoundary(arena,sub(mid,through),add(mid,through),.14f).hit,
                "sealed stairs stop spectral shots");
        const auto &dormant=run.rooms[C::East];
        const float initial=dormant.residents.at(0).hp;
        const auto count=run.stats.shots;
        bool pursuit=false;
        for(int i=0;i<230;++i) {
            Input input;
            input.movement={0,0,-1};
            input.dodge=i==78;
            run.step(input);
            require(run.room==C::West && run.player.position.z>stair.from.z && !run.dead,"combat lockdown");
            for(const auto &e:run.enemies) {
                require(e.position.z>stair.from.z,"no enemy pursuit outside encounter");
                if(e.position.z<-6.3f) pursuit=true;
            }
            if(i==90)capture("retreat");
        }
        std::cout<<"retreat "<<run.player.position.x<<" "<<run.player.position.y<<" "<<run.player.position.z<<std::endl;
        require(run.player.position.z<-9 && run.stats.shots==count,"stair remains open with no automatic fire");
        require(pursuit,"native pursuer reaches slope");
        require(!dormant.visited && dormant.residents.at(0).hp==initial,"adjacent encounter remains asleep");
        std::cout<<"PASS arrival, sealed retreat, pursuit, dodge, no auto-fire and dormant neighbour"<<std::endl;
        const auto file=directory/"slope.save";
        saveCrossing(file,run,game.balancePreset);
        auto restored=loadCrossing(file,run,game.balancePreset);
        require(restored->room==run.room && !restored->roomClear && !restored->arena.passages[C::Stairs].open() &&
                distance(restored->player.position,run.player.position)<.00001f &&
                !restored->arena.blocked(restored->player.position,.48f) &&
                restored->enemies.size()==run.enemies.size(),"active seal and actors restored on incline");
        for(int i=0;i<20;++i) {
            run.step({});restored->step({});
            require(run.player.hp==restored->player.hp && run.projectiles.size()==restored->projectiles.size() &&
                    run.enemies.size()==restored->enemies.size(),"slope checkpoint advances consistently");
            for(size_t n=0;n<run.enemies.size();++n)
                require(distance(run.enemies[n].position,restored->enemies[n].position)<.00001f,"same pursuit after reload");
        }
        std::cout<<"PASS active slope save, reload and 20 further ticks"<<std::endl;
    }

    // Isolate one shooter at measured positions on the same supported floor.
    // Keep both controllers, the weapon, simulation, and hit tests live.
    auto setup=[&](float playerZ,float shooterZ) -> Simulation& {
        game.restartExhibition(false);
        game.update(Tick);
        auto &run=*game.run;
        run.enterRoom(C::West);
        const auto &map=*run.arena.canyon->basin()->crossing;
        auto at=[&](float z) { return Vector3{-15,.85f+map.ramp(C::West,z),z}; };
        run.player.position=at(playerZ);
        std::erase_if(run.enemies,[](const auto &e){return e.monster!=monsterId(12);});
        require(run.enemies.size()==1&&!run.roomClear,"native ranged controller");
        auto &e=run.enemies.front();
        e.home=e.position=at(shooterZ);
        e.cooldown=0;
        require(!run.arena.blocked(e.position,e.radius)&&!run.arena.blocked(run.player.position,.48f),"grounded test points");
        game.updateCamera(10);
        return run;
    };
    // A cover-passing attack keeps that native property. A raised surface
    // remains solid even for an attack that can ignore a prop.
    for(bool lip:{false,true}) {
        auto &run=setup(-10.2f,lip?-1.f:-6.4f);
        auto &e=run.enemies.front();
        e.cooldown=10;
        const auto from=e.position,to=run.player.position;
        if(!lip) {
            const auto middle=mul(add(from,to),.5f);
            const Vector3 half{.4f,.55f,.15f};
            run.arena.obstacles.push_back({sub(middle,half),add(middle,half)});
            run.arena.rebuildWalls();
        }
        require(run.arena.trace(from,to,.14f).hit &&
                traceFlightBoundary(run.arena,from,to,.14f).hit==lip,"cover and lip traces");
        Projectile p;
        p.position=p.origin=from;p.velocity=mul(unit(sub(to,from)),30);
        p.hostile=true;p.noWallCollision=true;p.damage=10;p.context.sourceEntity=e.id;
        run.projectiles.push_back(p);
        const float health=run.player.hp;
        for(int i=0;i<60&&!run.projectiles.empty();++i)run.step({});
        require(run.projectiles.empty()&&health-run.player.hp==(lip?0:1),"spectral damage through prop only");
    }
    std::cout<<"PASS spectral attacks cross ordinary cover but stop at solid lips and seals"<<std::endl;
    auto event=[](unsigned type,int code,int y=0){PlayAutomationEvent({0,type,{code,y,0,0}});};
    for(bool up:{true,false}) {
        const auto label=std::string(up?"uphill":"downhill");
        for(bool mouse:{false,true}) {
            auto &run=setup(up?-10.2f:-6.4f,up?-6.4f:-10.2f);
            const auto &e=run.enemies.front();
            const auto delta=sub(e.position,run.player.position);
            const auto original=e.hp,health=run.player.hp;
            const auto count=run.stats.shots;
            require(run.arena.sight(run.player.position,e.position),"open sight line");
            if(mouse) {
                auto p=GetWorldToScreen(e.position,game.camera);
                event(7,int(p.x),int(p.y));
                event(6,MOUSE_BUTTON_RIGHT);
                game.update(Tick,[&](const auto &sim,const auto &camera,Ray ray){
                    return renderer.pickScenery(sim,camera,ray);
                });
                event(5,MOUSE_BUTTON_RIGHT);
                require(game.hoveredEnemy==e.id,"RMB targets actual active actor");
            } else {
                // The default camera points down a 45 degree diagonal.
                // Two arrows therefore align with the stair's world Z axis.
                const int a=up?KEY_DOWN:KEY_UP,b=up?KEY_LEFT:KEY_RIGHT;
                event(2,a);event(2,b);
                game.update(Tick);
                event(1,a);event(1,b);
            }
            require(run.stats.shots==count+1 && run.projectiles.size()==1,"one manual shot");
            const auto p=run.projectiles.front();
            require(!p.hostile && dot(unit(p.velocity),unit(delta))>.99999f,"exact XZ bearing and correct elevation");
            require(p.attack.canonicalFlight && std::abs(length(p.velocity)-p.attack.speed)<.0001f,"native projectile speed");
            for(int i=0;i<330 && (run.player.hp==health||e.hp==original);++i) {
                if(mouse && i==6) capture(label);
                run.step({});
            }
            std::cout<<label<<" "<<(mouse?"RMB":"direction")<<" speed="<<length(p.velocity)
                     <<" range="<<p.attack.maxDistance<<" dealt="<<original-e.hp<<" received="<<health-run.player.hp<<std::endl;
            require(std::abs((original-e.hp)-p.damage)<.0001f && health-run.player.hp==1 &&
                    run.stats.shots==count+1,"both shots deal native damage with one trigger pull");
        }
    }
    {
        auto &run=setup(-10.2f,-1.f);
        const auto &e=run.enemies.front();
        const auto hp=e.hp,health=run.player.hp;
        require(!run.arena.sight(run.player.position,e.position) && !run.arena.sight(e.position,run.player.position),"lip occludes both ways");
        for(int i=0;i<240;++i) {
            Input shot;
            shot.aim=e.position;shot.fire=true;
            run.step(shot);
        }
        require(e.hp==hp&&run.player.hp==health&&run.stats.shots>0,"solid lip stops actual shots");
        std::cout<<"PASS solid lip blocks sight and incoming and outgoing damage"<<std::endl;
        capture("lip");
        const auto &map=*run.arena.canyon->basin()->crossing;
        require(!map.onCombatSurface(C::West,{0,.85f,0}) && !map.onCombatSurface(C::West,run.arena.rooms[C::East].center) &&
                !map.onCombatSurface(C::East,run.player.position),"neither the road nor an adjacent incline belongs to this fight");
    }
}
} // namespace junction
