#pragma once
#include "combat/CanyonCampfire.hpp"
#include "render/CanyonCamp.hpp"
#include <fstream>

namespace dw {
struct CanyonCampChecks {
    using Path=std::filesystem::path;
    static void run(const Path &directory,const Path &out) {
        using junction::require;
        using C=CanyonCrossing;
        if(!out.empty())std::filesystem::create_directories(out);
        std::ofstream trace;
        if(!out.empty())trace.open(out/"camp.f32",std::ios::binary);
        int count=0;
        auto sample=[&](float v) {
            require(std::isfinite(v),"nonfinite spark");
            if(!out.empty())trace.write(reinterpret_cast<const char*>(&v),sizeof(v));
            ++count;
        };
        for(int frame=0;frame<4096;++frame) {
            const bool start=frame%4!=3;
            const auto c=CanyonCamp::at({},frame/64.,start);
            require(c.light.y==1.42f && (start?(c.light.w>=11&&c.light.w<=15):c.light.w==0),"active camp intensity");
            sample(c.light.w);sample(c.halo);
            for(const auto &s:c.sparks) {
                for(float value:{s.position.x,s.position.y,s.position.z,s.scale.x,s.scale.y,s.scale.z,s.turn})sample(value);
            }
        }
        require(count==4096*191 && (out.empty()||trace.good()),"trace size");
        std::cout<<"PASS 4096 frames, "<<count<<" flame, ember, halo and light values"<<std::endl;
        Game game(directory/"camp-crossing.save");
        auto setup=[](Game &g) {
            g.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
            g.rememberBalancePreset();
            g.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
            g.seedText="42";
        };
        setup(game);
        game.enableExhibition(true,0,true,true);
        Renderer renderer;
        auto &sim=*game.run;
        auto ring=[](const Arena &arena) {
            const auto &camp=arena.canyon->basin()->camp;
            junction::require(camp.has_value(),"missing start camp");
            return camp->ring;
        };
        const auto fire=ring(sim.arena);
        const auto center=sim.arena.rooms[0].center;
        std::cout<<"FIXED ring "<<fire.x<<" "<<fire.z<<" offset "<<fire.x-center.x<<" "<<fire.z-center.z<<std::endl;
        require(std::abs(fire.x-center.x+4)<1e-5f && std::abs(fire.z-center.z+5.7f)<1e-5f,"source placement");
        auto snapshot=[&](const Game &g) -> std::string {
            if(!g.run->arena.isCanyonFloor()) {
                const auto save=directory/"camp.fixed";
                saveCrossing(save,*g.run,g.balancePreset);
                std::ifstream input(save,std::ios::binary);
                require(input.good(),"fixed snapshot");
                return {std::istreambuf_iterator<char>(input),{}};
            }
            return encodeExpedition(*g.run,g.balancePreset,g.balanceDraft,g.nextBalancePreset,g.activeHub);
        };
        auto capture=[&](const std::string &name) {
            if(!out.empty() && !name.empty())CanyonCliffCapture::frame(out/(name+"-roughshod.png"));
            else EndDrawing();
        };
        auto render=[&](Game &g,const std::string &name,bool focused=false) {
            const auto before=snapshot(g);
            const auto point=ring(g.run->arena);
            g.updateCamera(10);
            if(focused) {
                auto &camera=g.camera;
                auto offset=sub(camera.position,camera.target);
                camera.target=add(point,{0,.89f,0});
                camera.position=add(camera.target,offset);
            }
            BeginDrawing();
            renderer.draw(g);
            capture(name);
            const auto lamp=renderer.westernScene_.lighting().campLight();
            std::cout<<"VIEW "<<name<<" active "<<g.run->room<<" intensity "<<lamp.w<<" span "<<g.camera.fovy<<std::endl;
            const auto *actor=entranceFire(*g.run);
            require(actor,"camp resident");
            const auto expected=CanyonCamp::at(point,g.canyonSceneTime,g.run->room==0);
            if(actor->environment->spent)require(lamp.w==0,"spent camp still casts light");
            else require(lamp.w==expected.light.w*campfireHeat(*actor) && lamp.x==point.x && lamp.z==point.z,"room light binding");
            require(renderer.campfireModel_.ready(),"Synty ring");
            require(before==snapshot(g),"render changed game");
        };
        // Walk from both sides into the passage. The room remains the
        // previous one until actually entering the opposite clearing.
        auto go=[&](Vector3 target,int room) {
            sim.walkWithoutInteraction(target);
            for(int i=0;i<2800 && sim.moveDestination();++i)sim.step({});
            std::cout<<"WALK "<<sim.player.position.x<<" "<<sim.player.position.z<<" room "<<sim.room<<std::endl;
            require(sim.room==room && distance(sim.player.position,target)<.18f && !sim.roomThreats(),"camp traversal");
        };
        const Vector3 road{0,.85f,6};
        const auto hp=sim.player.hp;
        go(road,C::South);
        auto view=[&](std::string name) {
            sim.player.position=road;
            sim.player.facing={0,0,1};sim.player.velocity={};
            render(game,name);
        };
        view("south");
        go(sim.arena.rooms[C::North].center,C::North);
        render(game,"");
        go(road,C::North);
        view("north");
        go(center,C::South);
        go(add(fire,{0,.85f,0}),C::South);
        require(sim.player.hp==hp-1 && sim.roomClear,"lit camp contact should cost one half-heart");
        for(int i=0;i<180 && sim.player.hp==hp-1;++i)sim.step({});
        require(sim.player.hp==hp-2,"standing in fire after immunity expires");
        sim.player.position=add(fire,{3.546456f,.85f,-.9505107f});
        sim.player.velocity={};
        sim.player.facing={0,0,1};
        game.canyonSceneTime=.625;
        render(game,"near",true);
        game.perform(Action::Pause);
        game.update(.125f);
        require(game.paused && std::abs(game.canyonSceneTime-.675)<1e-8,"pause and time cap");
        game.perform(Action::Resume);
        game.exhibition->inputReady=true;
        PlayAutomationEvent({0,2,{KEY_M,0,0,0}});
        game.update(.03125f);
        BeginDrawing();EndDrawing();
        PlayAutomationEvent({0,1,{KEY_M,0,0,0}});
        game.update(.03125f);
        require(game.canyonMap.open && std::abs(game.canyonSceneTime-.7375)<1e-8,"atlas keeps scene time");
        std::cout<<"PASS two directions, ring contact and cooldown, pause and map clock"<<std::endl;
        game.canyonMap={};
        const auto glow=renderer.missionEffects_.canyonGlow();
        require(glow.id,"source radial texture");
        PostProcess lens;
        auto cam=game.camera;
        cam.position=sub(cam.position,cam.target);
        cam.target={};
        auto isolated=[&](const char *name,double t,float span) {
            cam.fovy=span;
            BeginDrawing();
            lens.begin(BLACK,0,false,VisualStyle::Original,true);
            BeginMode3D(cam);
            lens.sandstorm(0,float(t));
            lens.drawCamp(CanyonCamp::at({},t,false),glow);
            EndMode3D();
            lens.end();
            rlDrawRenderBatchActive();
            auto frame=LoadImageFromScreen();
            int bright=0;
            for(int y=0;y<frame.height;++y)for(int x=0;x<frame.width;++x)
                if(GetImageColor(frame,x,y).r>180)++bright;
            UnloadImage(frame);
            capture(name);
            std::cout<<"ISOLATED "<<name<<" lit pixels "<<bright<<std::endl;
            require(bright>200 && bright<50000,"missing or oversized camp");
        };
        isolated("kindle",0,8);
        isolated("spark",.625,8);
        isolated("distant",1.875,21.6f);
        auto live=std::make_unique<Game>(directory/"camp-expedition.save");
        setup(*live);
        live->enableCanyonExpedition(true,0);
        const auto site=ring(live->run->arena);
        const auto origin=live->run->arena.rooms.front().center;
        std::cout<<"GENERATED ring "<<site.x<<" "<<site.z<<" offset "<<site.x-origin.x<<" "<<site.z-origin.z<<std::endl;
        render(*live,"entrance");
        auto &s=*live->run;
        const auto health=s.player.hp;
        s.walkWithoutInteraction(add(site,{0,.85f,0}));
        for(int i=0;i<2800 && s.moveDestination();++i)s.step({});
        require(planarDistance(s.player.position,site)<.18f && s.player.hp==health-1,"generated camp damage");
        s.walkWithoutInteraction(add(site,{2.1f,.85f,-1.3f}));
        for(int i=0;i<2800 && s.moveDestination();++i)s.step({});
        render(*live,"wagon");
        live->perform(Action::Quit);
        const auto checkpoint=live->campaign.data().liveExpedition;
        require(!checkpoint.empty(),"campaign saved");
        live.reset();
        const auto path=directory/"camp-expedition.save";
        live=std::make_unique<Game>(path);
        require(live->paused && live->run && snapshot(*live)==checkpoint,"camp resume changed simulation");
        if(!out.empty())std::filesystem::copy_file(path,out/"camp.save",std::filesystem::copy_options::overwrite_existing);
        live->enableCanyonExpedition(true);
        live->perform(Action::Resume);
        for(int halves:{0,1,3}) {
            auto profile=live->currentOverrides();
            profile.setValue("room_props.fire_damage_half_hearts",halves*.5);
            const auto imported=OverrideProfile::parse(profile.json());
            live->applyOverrides(imported,live->overrideEditRevision());
            auto trial=std::make_unique<Simulation>(*live->run);
            trial->player.position=trial->arena.canyon->basin()->camp->contact();
            trial->player.hurt=0;
            const auto before=trial->player.hp;
            trial->step({});
            require(before-trial->player.hp==halves,"live fire contact setting");
        }
        std::cout<<"PASS generated camp, disk resume, live and exported 0/1/3 half-hearts"<<std::endl;
        // Use the same spot as Play Camp. Shoot one round, reload mid-damage,
        // finish the fire, then check the extinguished checkpoint in a new Game.
        const auto shots=live->run->stats.shots;
        auto reload=[&] {
            live->perform(Action::Quit);
            live.reset();
            live=std::make_unique<Game>(path);
            require(live->paused && live->run && entranceFire(*live->run),"reload damaged camp");
            live->enableCanyonExpedition(true);
            live->perform(Action::Resume);
        };
        Input input;
        input.fire=true;
        input.aim=entranceFire(*live->run)->position;
        input.aimDirection=unit(Vector3{-1,0,1});
        const auto full=nearbyFireHeat(*live->run);
        require(full>.5f,"camp within earshot");
        render(*live,"lit",true);
        for(int left=2;left>=0;--left) {
            for(int i=0;i<120 && campfireSteps(*entranceFire(*live->run))>left;++i)live->run->step(input);
            require(campfireSteps(*entranceFire(*live->run))==left && live->run->stats.shots==shots+3-left,
                    "one heat step per projectile");
            require(std::abs(nearbyFireHeat(*live->run)-full*left/3)<1.e-5f,"crackle follows heat");
            reload();
            const auto *actor=entranceFire(*live->run);
            require(campfireSteps(*actor)==left,"fire heat survived disk");
            const auto pose=CampfirePose::sample(*live->run,*actor);
            if(left)require(dot(pose.recoil,*input.aimDirection)>.2f && pose.height<pose.heat,"directional recoil");
            for(int i=0;i<6;++i)live->run->step({});
            render(*live,"hit-"+std::to_string(3-left),true);
            const auto &effects=renderer.missionEffects();
            require(effects.count("fire-spark")==16,"impact spark count");
            const auto bounds=effects.bounds("fire-spark").value();
            require(dot(sub(mul(add(bounds.min,bounds.max),.5f),actor->position),*input.aimDirection)>0,
                    "sparks follow the projectile");
            for(int i=0;i<35;++i)live->run->step({});
            render(*live,left?"heat-"+std::to_string(left):"smoke",true);
            require(!effects.count("fire-spark") && (left?!effects.count("fire-wisp"):effects.count("fire-wisp")>=6),
                    "final plume persists after sparks");
        }
        for(int i=0;i<110;++i)live->run->step({});
        reload();
        require(entranceFire(*live->run)->environment->spent && live->run->roomClear,"spent camp on disk");
        render(*live,"spent",true);
        require(!renderer.missionEffects().count("fire-wisp") && nearbyFireHeat(*live->run)==0,"cold ash");
        std::cout<<"PASS extinguished entrance in "<<live->run->stats.shots-shots
                 <<" shots, partial and spent saves, light off"<<std::endl;
        // Check the whole opening scene after the same rebuild used by
        // Game Tuning. Keep the saved launch checkpoint at its usual scale.
        live=std::make_unique<Game>(directory/"camp-resize.save");
        setup(*live);
        live->enableCanyonExpedition(true,0);
        require(campfireSteps(*entranceFire(*live->run))==3,"fresh run relights fire");
        for(const int percent:{75,150,110}) {
            auto profile=live->currentOverrides();
            profile.balance->roomSizeScale=percent/100.f;
            live->applyOverrides(profile,live->overrideEditRevision());
            // Rebuilding deliberately keeps the player's hurt timer.
            // Test each contact on a fresh copy so a previous hit cannot
            // shield the next approach or change subsequent resize inputs.
            auto copy=std::make_unique<Simulation>(*live->run);
            auto &attempt=*copy;
            const auto &arena=attempt.arena;
            const auto centre=ring(arena);
            require(attempt.roomSizeScale==percent/100.f && attempt.room==0,"camp size change");
            const auto cart=std::find_if(arena.floorProps.begin(),arena.floorProps.end(),
                [](const auto &p){return p.kind==StoryPropKind::Cart;});
            require(cart!=arena.floorProps.end(),"lost entrance wagon on resize");
            const auto wagon=mul(add(cart->bounds.min,cart->bounds.max),.5f);
            const auto &wood=arena.canyon->basin()->camp->wood;
            for(const auto &obstacle:arena.floorProps) {
                require(!sphereBox(centre,.94f,obstacle.bounds),"wagon or cargo inside fire");
                require(!sphereBox(wood,.79f,obstacle.bounds),"wagon or cargo inside firewood");
            }
            const auto hpBefore=attempt.player.hp;
            attempt.walkWithoutInteraction(add(centre,{0,.85f,0}));
            for(int i=0;i<2800 && attempt.moveDestination();++i)attempt.step({});
            require(planarDistance(attempt.player.position,centre)<.18f && attempt.player.hp==hpBefore-1,
                    "resized camp contact");
            std::cout<<"RESIZE "<<percent<<" cart distance "<<planarDistance(wagon,centre)
                     <<" wood distance "<<planarDistance(wood,centre)<<std::endl;
            render(*live,"resize-"+std::to_string(percent));
        }
        // Generated room fires use the town attachment renderer, separate
        // from the entrance flame. Keep all seven residents in this test.
        const auto roomPath=directory/"fires.save";
        live=std::make_unique<Game>(roomPath);
        setup(*live);
        live->seedText="5";
        live->enableCanyonExpedition(true);
        live->run->jumpDebug(4,false);
        live->perform(Action::Quit);
        if(!out.empty())std::filesystem::copy_file(roomPath,out/"fires.save",std::filesystem::copy_options::overwrite_existing);
        live=std::make_unique<Game>(roomPath);
        live->enableCanyonExpedition(true);
        live->perform(Action::Resume);
        auto &room=*live->run;
        const auto lit=[&] {
            return std::count_if(room.enemies.begin(),room.enemies.end(),[](const auto &e){
                return groundCampfire(e) && campfireSteps(e)==3;
            });
        };
        require(lit()==7,"seven independent fires");
        const auto target=std::find_if(room.enemies.begin(),room.enemies.end(),groundCampfire)->id;
        const auto centerFire=room.findEnemy(target)->position;
        bool ready=false;
        for(int i=0;i<8 && !ready;++i) {
            const auto dir=rotateY({1,0,0},Pi*i/4);
            const auto stand=add(centerFire,mul(dir,2.4f));
            if(room.arena.roomAt(stand)!=4 || room.arena.blocked(stand,.48f) ||
               !room.arena.clear(stand,centerFire,.25f))continue;
            room.player.position=stand;
            input.aim=centerFire;
            input.aimDirection=mul(dir,-1);
            ready=true;
        }
        require(ready,"room fire approach");
        auto viewFire=[&](int left) {
            live->updateCamera(10);
            BeginDrawing();
            renderer.draw(*live);
            capture("room-"+std::to_string(left));
            const auto &lights=renderer.missionEffects().lights();
            const auto light=std::find_if(lights.begin(),lights.end(),[&](const auto &lamp){
                return planarDistance(lamp.position,centerFire)<.75f;
            });
            if(!left)require(light==lights.end(),"spent fireplace casts light");
            else require(light!=lights.end() && light->color.x>=1.35f*left/3 && light->color.x<=1.95f*left/3,
                         "town flame light follows heat");
        };
        viewFire(3);
        for(int left=2;left>=0;--left) {
            for(int i=0;i<120 && campfireSteps(*room.findEnemy(target))>left;++i)room.step(input);
            require(campfireSteps(*room.findEnemy(target))==left && lit()==6,"only selected fire struck");
            for(int i=0;i<12;++i)room.step({});
            viewFire(left);
        }
        live->perform(Action::Quit);
        const auto restored=std::make_unique<Game>(roomPath);
        require(restored->run && restored->run->findEnemy(target)->environment->spent,
                "room fire stayed cold on disk");
        std::cout<<"PASS seven fires, one extinguished, independent light, room save"<<std::endl;
    }
};
} // namespace dw
