#pragma once
#include "combat/ChestGeometry.hpp"
#include "combat/SourceRoomRewards.hpp"
#include "world/CanyonAppearance.hpp"
#include "render/CanyonMapInk.hpp"
#include "world/MinePortalGeometry.hpp"

namespace junction {
inline void mineReview(const std::filesystem::path &directory,const std::filesystem::path &out) {
    using Map=CanyonMap;
    Game game(directory/"canyon-mines.save");
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText="13";
    game.enableExhibition(true,0,true,true,true);
    auto profile=game.currentOverrides();
    profile.name="Seed 13 - old mines";
    profile.setValue("canyon.rooms",11);
    game.applyOverrides(profile,game.overrideEditRevision());
    Renderer renderer;
    if(!out.empty()) {
        std::filesystem::create_directories(out);
        profile.save(out/"mines.json");
    }
    auto &map=game.canyonMap;
    auto frame=[&](std::string name="") {
        game.update(Tick);
        BeginDrawing();
        const auto action=renderer.draw(game);
        if(!out.empty() && !name.empty()) CanyonCliffCapture::frame(out/(name+".png"));
        else EndDrawing();
        game.perform(action);
        require(game.error.empty(),"frame "+name+" "+game.error);
    };
    auto event=[](unsigned type,int code,int y=0){PlayAutomationEvent({0,type,{code,y,0,0}});};
    auto key=[&](int code){event(2,code);frame();event(1,code);frame();};
    auto click=[&](Vector2 p) {
        event(7,int(p.x),int(p.y));frame();
        event(6,MOUSE_BUTTON_LEFT);frame();event(5,MOUSE_BUTTON_LEFT);frame();
    };
    auto mini=[&] {
        canyonInk::Mini sprite(141);
        sprite.draw(*game.run,140.796875f,game.mineMapActive());
        uint64_t hash=1469598103934665603ULL;
        for(auto c:sprite.pixels())hash=(hash^ColorToInt(c))*1099511628211ULL;
        return hash;
    };
    auto pins=[&]{return Map::pins(game.run->arena,1280,800,game.mineMapActive());};
    auto openMap=[&]{key(KEY_M);require(map.open,"open map");};
    auto closeMap=[&]{key(KEY_ESCAPE);require(!map.open,"close map");};
    auto tick=[&](int n){for(int i=0;i<n;++i)game.run->step({});};
    auto walk=[&](Vector3 target){
        Input input;
        input.moveTarget=target;game.run->step(input);
        for(int i=0;i<1800 && game.run->moveDestination();++i)game.run->step({});
        input={};input.standStill=true;game.run->step(input);
        require(planarDistance(game.run->player.position,target)<.55f,"walk to mine approach");
    };
    auto checkpoint=[&](int code){event(2,KEY_LEFT_CONTROL);key(code);event(1,KEY_LEFT_CONTROL);frame();};
    const int first=game.run->arena.secretRoom,second=game.run->arena.superSecretRoom;
    require(first>=0 && second>=0,"two mine pockets on seed 13");
    {
        auto &run=*game.run;
        const auto &arena=run.arena;
        require(!game.mineMapActive() && pins().size()==9,"concealed before ownership");
        require(arena.secretPits.size()==4,"four pit footprints");
        const auto mesh=buildCanyonAppearance(arena,CanyonVisualParameters{});
        for(const auto &pit:arena.secretPits) {
            for(float u:{.2f,.5f,.8f})for(float v:{.2f,.5f,.8f}) {
                const Vector3 p{std::lerp(pit.min.x,pit.max.x,u),.85f,std::lerp(pit.min.z,pit.max.z,v)};
                require(arena.blocked(p,.05f) && std::abs(mesh.height(p.x,p.z)-pit.min.y)<.001f,
                        "collision matches the visible pit bottom");
            }
            const auto c=mul(add(pit.min,pit.max),.5f);
            for(auto p:{Vector2{pit.min.x-.05f,c.z},Vector2{pit.max.x+.05f,c.z},
                        Vector2{c.x,pit.min.z-.05f},Vector2{c.x,pit.max.z+.05f}})
                require(std::abs(mesh.height(p.x,p.y)-arena.canyon->height(p.x,p.y))<.001f,"floor around pit preserved");
        }
        std::cout<<"PASS 36 pit and 16 adjacent surface samples"<<std::endl;
        require(profile.value("canyon.mine_map")==1 && profile.baselineValue("canyon.mine_map")==1,"mine map default");
        for(int room:{first,second}) {
            const auto &site=arena.rooms[room];
            const auto &link=arena.passages[site.passages.front()];
            require(!arena.roomRevealed(room)&&link.portalReady&&!Map::linkShown(run,link),"concealed entrance");
            require(!Map::marker(arena,room,false) && arena.canyon->trails.at(site.passages.front()).empty(),"no secret branch");
            require(!run.rooms[room].visited && !run.rooms[room].cleared,"no mine visit at birth");
        }
        run.keys=1;
        const auto concealed=mini();
        frame("hidden");
        openMap();
        const auto controls=Map::controls(arena,1280,800);
        const auto r=controls.reveal();click({r.x+15,r.y+12});
        require(map.reveal && !map.visible(run,first) && !map.visible(run,second) && mini()==concealed,
                "temporary reveal excludes both mines");
        frame("developer");closeMap();
        const auto fog=canyonInk::fog(run,map);
        // Select a real chest seed producing the existing Prospector's Key.
        // No changes to the runtime pool or generation.
        uint32_t seed=1;
        for(;seed<10000;++seed) {
            uint32_t pool;
            const auto d=goldenChestContents(seed,nullptr,nullptr,&pool);
            if(d.size()==1 && d[0].variant==100 && ChestCollectiblePool{}.draw(pool,false,true,true,true)==343)break;
        }
        require(seed<10000,"chest seed");
        bool placed=false;
        for(auto [x,z]:arena.floorCells) {
            Vector3 at{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
            if(arena.roomAt(at)!=0||arena.blocked(at,2)||planarDistance(at,run.player.position)<4)continue;
            if(run.spawnChest(at,seed,true)){placed=true;break;}
        }
        require(placed && run.chests.back().contents[0].subtype==343,"real chest actor");
        auto &chest=run.chests.back();
        chest.age=.8f;
        const auto home=run.player.position;
        run.player.position=add(chest.position,{chestGeometry::StopX,0,0});
        run.step({});run.player.position=home;tick(100);
        require(!run.keys && run.machineCollectibles.size()==1 && !game.mineMapActive(),"preview and unlock do not give sight");
        run.player.position=run.machineCollectibles.front().position;
        tick(1);
        require(game.mineMapActive() && run.itemStacks({"isaac",ItemKind::Collectible,343})==1,"owned Prospector's Key");
        run.player.position=home;tick(80);
        const auto marked=mini();
        require(marked!=concealed && pins().size()==11 && canyonInk::fog(run,map)==fog,"only entrance symbols");
        require(!run.rooms[first].visited&&!run.rooms[second].visited,"no discovery from item");
        frame("owned");openMap();frame("marked");
        for(const auto &pin:pins())if(arena.rooms[pin.room].secret) {
            const auto &site=arena.rooms[pin.room];
            const int link=site.passages.front();
            const int side=arena.passages[link].rooms[0]==pin.room?1:0;
            require(distance(*Map::marker(arena,pin.room,true),arena.doorPosition(link,side))<.001f,"real cliff coordinates");
            click(pin.center);
            const auto view=map.inspect(run,true);
            require(map.selected==pin.room && Map::route(run,pin.room).empty() && view.links.empty() &&
                    !view.walkable && !map.visible(run,pin.room,false),"mapped mine inspected only");
            key(KEY_ENTER);
            require(map.open && map.walkTo<0 && !run.rooms[pin.room].visited && !arena.roomRevealed(pin.room),"no instant access");
            frame(pin.room==first?"selected":"other");
        }
        closeMap();
        auto off=game.currentOverrides();
        off.setValue("canyon.mine_map",0);
        require(!game.overridesNeedRebuild(off),"live switch");
        const auto terrain=arena.canyon;
        off.save(directory/"map-off.json");
        game.loadOverrides(directory/"map-off.json");
        require(!game.mineMapActive() && mini()==concealed && pins().size()==9 && game.currentOverrides()==off,
                "live disable and file round trip");
        game.applyOverrides(profile,game.overrideEditRevision());
        require(game.mineMapActive() && mini()==marked && game.run->arena.canyon==terrain,"restore without rebuilding");
        std::cout<<"PASS 11 rooms, test chest seed "<<seed<<", two mine symbols, fog, reveal, key, live switch"<<std::endl;
    }
    bool combatMine=false;
    for(int room:{first,second}) {
        const std::string label=room==first?"mine":"deep";
        const int link=game.run->arena.rooms[room].passages.front();
        auto gate=[&]() -> const Passage& {return game.run->arena.passages.at(link);};
        const int side=gate().rooms[0]==room?1:0,host=gate().rooms[side];
        game.run->jumpDebug(host);
        if(!combatMine && !game.run->roomClear && game.run->roomThreats()) {
            auto fight=std::make_unique<Simulation>(*game.run);
            auto &portal=fight->arena.passages[link];
            const auto entrance=fight->arena.doorApproach(link,side);
            fight->player.position=entrance;
            fight->godMode=true;
            fight->inventoryBombTuning=InventoryBombTuning{};
            fight->inventoryBombTuning->damage=1;
            require(!CanyonBarricades::visible(portal,*fight) && fight->placeDynamite(),"no sealed mine spoiler");
            for(int i=0;i<110;++i)fight->step({});
            require(portal.discovered && !fight->roomClear && portal.sealed[side] &&
                    CanyonBarricades::visible(portal,*fight) && !fight->useDoor(link,side),"discovery preserves combat seal");
            Input dash;
            dash.movement=mul(portal.mineFacing[side],-1);dash.dodge=true;
            for(int i=0;i<16;++i)fight->step(dash);
            require(fight->room==host && !portal.open(),"cannot dash through a sealed mine");
            fight->clearRoomDebug();
            fight->player.position=entrance;
            require(portal.open() && fight->useDoor(link,side) && fight->room==room,"mine opens after victory");
            combatMine=true;
            std::cout<<"PASS discovered mine seals during combat and reopens after victory"<<std::endl;
        }
        game.run->clearRoomDebug();
        game.run->messageTime=0;
        require(game.run->roomClear,"host clear");
        auto approach=[&](int end){return game.run->arena.doorApproach(link,end);};
        for(int end:{side,1-side}) {
            const auto &arena=game.run->arena;
            const auto at=arena.doorPosition(link,end);
            const auto facing=gate().mineFacing[end];
            const Vector3 right{facing.z,0,-facing.x};
            for(float offset:{-1.25f,-.65f,0.f,.65f,1.25f}) {
                const auto back=add(add(at,mul(right,offset)),mul(facing,-.45f));
                require(arena.canyon->height(back.x,back.z)>CanyonTerrain::WalkableHeight,"frame seated against cliff");
            }
            require(!arena.blocked(approach(end),.6f),"clear approach");
        }
        if(room==second)require(combatMine,"hostile mine witness");
        const auto outside=approach(side);
        std::cout<<"MINE room "<<room<<" host "<<host<<" link "<<link<<" outside "<<outside.x<<","<<outside.z
                 <<" inside "<<approach(1-side).x<<","<<approach(1-side).z<<std::endl;
        walk(outside);
        game.updateCamera(10);
        frame(label+"-before");
        require(!gate().discovered && !game.run->useDoor(link,side),"item never unlocks the mine");
        const auto prior=game.run->dynamite;
        key(KEY_Q);
        require(game.run->dynamite==prior-1,"one Q placement");
        walk(add(outside,mul(gate().mineFacing[side],5)));
        tick(110);
        require(gate().discovered && game.run->room==host && !game.run->dead,"discover with native Q action");
        walk(outside);
        game.run->messageTime=0;
        game.updateCamera(10);
        frame(label+"-opened");
        auto enter=[&](int end) {
            const auto source=game.run->room;
            Input in;
            in.movement=mul(gate().mineFacing[end],-1);
            for(int i=0;i<120 && game.run->room==source;++i)game.run->step(in);
            require(game.run->room==gate().rooms[1-end],"walk into "+label+" end "+std::to_string(end));
        };
        enter(side);
        const auto &site=game.run->arena.rooms[room];
        require(site.secret && game.run->roomClear && game.run->rooms[room].visited,"peaceful hidden pocket");
        std::cout<<"CONTENTS "<<site.sourceSecretTemplate<<" pits "<<game.run->arena.secretPits.size()
                 <<" coins "<<site.coinSpawns.size()<<" beggar "<<bool(site.coinBeggarSpawn)
                 <<" machine "<<bool(site.bloodMachineSpawn)<<std::endl;
        require(room==first?site.sourceSecretTemplate==8 && site.coinSpawns.size()==3:
                site.coinBeggarSpawn.has_value() && site.bloodMachineSpawn.has_value(),"native room contents");
        Input held;
        held.movement=mul(gate().mineFacing[1-side],-1);
        for(int i=0;i<100;++i)game.run->step(held);
        require(game.run->room==room,"no held-input bounce");
        tick(3);
        walk(approach(1-side));
        game.updateCamera(10);
        frame(label+"-inside");
        const auto money=game.run->money();
        int value=0;
        if(room==first) {
            for(const auto &coin:site.coinSpawns) {
                value+=sourceOrdinaryCoinValue(coin.subtype);
                walk(coin.preferred);
                tick(15);
                if(&coin==site.coinSpawns.data()) {
                    game.updateCamera(10);
                    frame("mine-pit");
                }
            }
            require(game.run->money()==money+value,"collected all three hidden coins");
            walk(approach(1-side));
        }
        const auto before=game.run->player.position;
        checkpoint(KEY_F5);
        enter(1-side);
        require(game.run->room==host && gate().discovered,"automatic return");
        checkpoint(KEY_F6);
        require(game.run->room==room && gate().discovered && game.mineMapActive() &&
                distance(before,game.run->player.position)<.2f,"reload inside");
        require(game.run->money()==money+value,"coin total restored");
        openMap();
        require(map.selected==room && Map::route(*game.run,host).empty() && !Map::canTravel(*game.run,room,{}),
                "inside uses entrance mark without surface travel or travel to the mine pin");
        key(KEY_ENTER);
        require(map.open && map.walkTo<0,"current mine stays on foot");
        frame(label+"-inside-map");closeMap();
        enter(1-side);
        tick(60);
        require(game.run->room==host && !game.run->dead,"safe return from save");
        if(room==first) {
            walk(approach(side));
            enter(side);
            tick(70);
            require(game.run->money()==money+value && std::all_of(game.run->rooms[room].roomCoinsDelivered.begin(),
                    game.run->rooms[room].roomCoinsDelivered.end(),[](bool v){return v;}),"revisit cannot duplicate coins");
            walk(approach(1-side));
            enter(1-side);
            tick(60);
        }
        std::cout<<"PASS Q discovery, automatic entry, no bounce, save/load, automatic return "<<label<<std::endl;
    }
    game.restartExhibition(false);
    require(!game.mineMapActive() && game.run->arena.roomCount()==11 && pins().size()==9 &&
            !game.run->arena.roomRevealed(first) && !game.run->arena.roomRevealed(second),"retry has no inherited marks");
    std::cout<<"PASS retry clears items, discovery and map marks"<<std::endl;
    frame();
    event(2,KEY_LEFT_SHIFT);key(KEY_I);key(KEY_I);event(1,KEY_LEFT_SHIFT);frame();
    require(game.mineMapActive() && game.run->itemStacks(Map::ProspectorKey)==1,"repeatable review shortcut without stacking");
    std::cout<<"PASS Shift+I grants the real collectible only once"<<std::endl;
}
} // namespace junction
