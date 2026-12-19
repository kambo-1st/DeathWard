#pragma once
#include "combat/CanyonCampfire.hpp"
#include "canyon_cliff_checks.hpp"
#include "canyon_camera_checks.hpp"
#include "canyon_junction_checks.hpp"
#include "canyon_atlas_checks.hpp"
#include "canyon_actor_checks.hpp"
#include "render/CanyonFordMesh.hpp"
#include "world/CanyonEncounter.hpp"
#include "world/CanyonAppearance.hpp"

namespace junction::sites {
// Use the original save on each bank and the ordinary movement controller.
// Only the falls inspection overrides the camera, to match the source orbit.
inline void riverMotion(const std::filesystem::path &directory,const std::filesystem::path &sites,
                        const std::filesystem::path &out) {
    std::filesystem::create_directories(directory);
    std::filesystem::create_directories(out);
    auto renderer=std::make_unique<Renderer>();
    for(std::string name:{"ford","shore"}) {
        auto resume=[&](std::string location) {
            const auto file=directory/(location+".save");
            std::filesystem::copy_file(sites/file.filename(),file);
            auto game=std::make_unique<Game>(file);
            require(game->paused && game->run && game->run->arena.isCanyonFloor() &&
                    !game->run->godMode,"river motion checkpoint");
            game->enableCanyonExpedition(false);
            game->perform(Action::Resume);
            game->updateCamera(10);
            return game;
        };
        auto game=resume(name);
        auto capture=[&](const std::string &kind,int frame) {
            BeginDrawing();
            renderer->draw(*game);
            CanyonCliffCapture::frame(out/(name+"-"+kind+"-"+std::to_string(frame)+".png"));
        };
        {
            auto &s=*game->run;
            const auto &f=s.arena.canyon->basin()->ford.value();
            const auto hp=s.player.totalHealth();
            auto along=[&]{return dot(sub(s.player.position,f.centre),f.across);};
            const float edge=f.halfSpan+.4f;
            require(along()<-f.halfSpan && !f.onDeck(s.player.position),"expected near bank");
            int tick=0;
            capture("walk",0);
            for(int sign:{1,-1}) {
                int transitions=0;
                bool deck=false;
                const int start=tick;
                while(sign*along()<edge-.04f && tick-start<600) {
                    Input input;
                    input.movement=mul(f.across,float(sign));
                    input.aimDirection=input.movement;
                    input.aim=add(s.player.position,mul(input.movement,4));
                    s.step(input);
                    game->canyonSceneTime+=Tick;
                    game->canyonDust.advance(Tick,false);
                    game->updateCamera(Tick);
                    if(++tick%2==0)capture("walk",tick/2);
                    require(s.room==f.room && !s.dead && s.player.totalHealth()==hp,"unsafe crossing");
                    if(f.onDeck(s.player.position)!=deck) {
                        deck=!deck;
                        ++transitions;
                    }
                }
                require(sign*along()>=edge-.04f && transitions==2 && !deck,"bridge traversal interrupted");
                std::cout<<"PASS "<<name<<(sign>0?" outbound":" return")<<" ticks "<<tick-start
                         <<" deck transitions "<<transitions<<" end "<<along()<<std::endl;
            }
        }
        game=resume(name=="ford"?"falls":"inlet");
        const auto &f=game->run->arena.canyon->basin()->ford.value();
        auto &view=game->camera;
        const auto offset=sub(view.position,view.target);
        view.target=add(f.fall,{0,1.3f,0});
        for(int i=0;i<120;++i) {
            view.position=add(view.target,rotateY(offset,i*Pi/60));
            game->canyonSceneTime=i/30.;
            const auto p=GetWorldToScreen(view.target,view);
            require(std::abs(p.x-640)<.1f && std::abs(p.y-400)<.1f,"spillway framing");
            capture("orbit",i);
        }
        std::cout<<"PASS "<<name<<" spillway orbit 120 views"<<std::endl;
    }
}

// Capture the whole mixer transition. Drawing just the apex on a freshly
// loaded save samples the wrong pose, even with the same dodge clock.
inline void strideFrames(const std::filesystem::path &directory,const std::filesystem::path &sites,
                         const std::filesystem::path &out) {
    std::filesystem::create_directories(directory);
    std::filesystem::create_directories(out);
    auto renderer=std::make_unique<Renderer>();
    for(std::string name:{"ford","shore"})for(bool roll:{false,true}) {
        const auto label=name+(roll?"-roll":"-run");
        const auto file=directory/(label+".save");
        std::filesystem::copy_file(sites/(name+".save"),file);
        auto game=std::make_unique<Game>(file);
        require(game->paused && game->run && game->run->arena.isCanyonFloor(),"stride checkpoint");
        game->enableCanyonExpedition(true);
        game->perform(Action::Resume);
        auto &s=*game->run;
        const auto &f=s.arena.canyon->basin()->ford.value();
        s.player.position=f.at(0,-f.halfSpan-1);
        s.player.position.y=.85f;
        s.player.facing=f.across;
        s.player.velocity={};
        for(int frame=0;frame<=14;++frame) {
            if(frame) {
                Input in;
                in.dodge=roll && frame==1;
                if(!in.dodge)in.movement=f.across;
                in.aimDirection=f.across;
                in.aim=add(s.player.position,mul(f.across,4));
                s.step(in);
            }
            game->updateCamera(10);
            BeginDrawing();
            renderer->draw(*game);
            CanyonCliffCapture::frame(out/(label+"-"+std::to_string(frame)+".png"));
            const auto &p=s.player;
            std::cout<<std::setprecision(9)<<"STRIDE "<<label<<" "<<frame<<" "<<p.position.x<<" "
                     <<p.position.y<<" "<<p.position.z<<" "<<p.dodge<<" "<<p.dodgeCooldown<<'\n';
        }
    }
}
inline void riverSettings(const std::filesystem::path &directory,const std::filesystem::path &out,
                          const OverrideProfile &wet) {
    const auto file=directory/"dry.save";
    auto dry=wet;
    dry.name="Dry trails 42-14-110";
    dry.setValue("canyon.river",0);
    dry.save(out/"dry.json");
    const auto loaded=OverrideProfile::load(out/"dry.json");
    require(loaded==dry && !loaded.canyonRiver && loaded.baselineValue("canyon.river")==1 &&
            wet.canyonRiver && OverrideProfile::parse(wet.json()).canyonRiver,"river setting round trip");
    auto start=[&](const OverrideProfile &profile,std::optional<bool> cli) {
        auto game=std::make_unique<Game>(file);
        game->seedText="42";
        game->enableCanyonExpedition(true,{},&profile,cli);
        return game;
    };
    auto check=[&](const Game &g,bool river) {
        require(g.run && g.run->arena.roomCount()==14 && g.currentOverrides().canyonRiver==river &&
                g.run->arena.canyon->basin()->ford.has_value()==river,"river setting and terrain differ");
    };
    {
        auto game=start(loaded,true);
        check(*game,true);
        require(game->overridesNeedRebuild(loaded),"river change must wait for Apply");
        game->applyOverrides(loaded,game->overrideEditRevision(),true);
        check(*game,true);
        game->applyOverrides(loaded,game->overrideEditRevision());
        check(*game,false);
        require(!game->overridesNeedRebuild(loaded),"unchanged dry setting");
        game->perform(Action::Quit);
    }
    {
        auto game=start(wet,true);
        require(game->paused,"restore saved expedition");
        check(*game,false);
        game->perform(Action::Resume);
        game->applyOverrides(wet,game->overrideEditRevision());
        check(*game,true);
        game->perform(Action::Quit);
    }
    for(bool cli:{false,true}) {
        auto game=std::make_unique<Game>(directory/(cli?"explicit-off.save":"from-export.save"));
        game->seedText="42";
        if(cli)game->enableCanyonExpedition(true,{},&wet,false);
        else game->enableCanyonExpedition(true,{},&loaded);
        check(*game,false);
    }
    std::cout<<"PASS river toggle, live-only, rebuild, export, fresh run, CLI priority and saved choice"<<std::endl;
}
// The upstream end of the stream must disappear under the sandstone or
// the actual Synty boulders at the lip. Keep the native wading line visible
// where an adjacent clearing reaches the same channel.
inline void spillwayCoverage() {
    WesternScene scene;
    require(scene.load(),"load spillway rocks");
    const auto stone=CanyonCliffCapture::fordRock(scene);
    int covered=0,open=0;
    for(auto [seed,count]:{std::pair{8,9},{16,9},{16,11},{42,14},{6,15}})for(int scale:{75,110,111,150}) {
        FloorDimensions dims;
        dims.canyonJunction=dims.canyonCrossing=dims.smallerRooms=true;
        dims.canyonRooms=count;
        dims.minHalfTiles=scale==75?5:scale==150?10:7;
        dims.maxHalfTiles=scale==75?5:scale==150?10:9;
        dims.roomSizeScale=scale/100.f;
        Arena a(seed,MissionTheme::Canyon,true,false,StoryRoom::None,count,dims);
        const auto &t=*a.canyon;
        const auto &mesh=*t.basin();
        require(t.riverKind==CanyonRiverKind::Interior && mesh.ford,"expected interior spillway");
        const auto &f=*mesh.ford;
        const auto &roof=mesh.spillwayCliff.triangles;
        const auto &head=planarDistance(f.fall,t.river.front().position)<planarDistance(f.fall,t.river.back().position)
                         ?t.river.front():t.river.back();
        if(mesh.insideSurvey(head.position)) {
            require(roof.empty(),"spillway over another clearing");
            ++open;
            continue;
        }
        // Include only the landmark rock geometry. Omit planks and glints.
        const auto rocks=crossingArt::fordMesh({},stone,mesh,a.visualSeed,[](Vector3,float){});
        const float reach=planarDistance(f.fall,head.position);
        const Vector3 side{-f.flow.z,0,f.flow.x};
        int wet=0,stones=0,deep=0,shallow=0;
        for(float x=3;x<reach+head.width+1;x+=.3f)for(float z=-head.width-1;z<head.width+1;z+=.3f) {
            const auto p=add(sub(f.fall,mul(f.flow,x)),mul(side,z));
            const float bed=mesh.height(p.x,p.z);
            if(bed>t.WaterLevel || mesh.insideSurvey(p))continue;
            ++wet;
            const Ray ray{{p.x,30,p.z},{0,-1,0}};
            auto above=[&](const auto &face){
                const auto hit=GetRayCollisionTriangle(ray,face[0],face[1],face[2]);
                return hit.hit && hit.point.y>t.WaterLevel+.02f; // Glints are only .012 above water.
            };
            if(std::any_of(roof.begin(),roof.end(),above))continue;
            if(std::any_of(rocks.triangles.begin(),rocks.triangles.end(),above))++stones;
            else if(bed<t.WaterLevel-t.WadeDepth)++deep;
            else ++shallow;
        }
        std::cout<<"SPILLWAY "<<seed<<" rooms "<<count<<" size "<<scale<<" wet "<<wet
                 <<" rocks "<<stones<<" exposed deep "<<deep<<" shallow "<<shallow<<std::endl;
        require(wet>0 && !roof.empty() && deep==0,"exposed deep river end behind falls");
        ++covered;
    }
    require(covered && open,"closed and shared river heads");
    std::cout<<"PASS "<<covered<<" cliff joins and "<<open<<" shared channels"<<std::endl;
}
inline void river(const std::filesystem::path &directory,const std::filesystem::path &out) {
    std::filesystem::create_directories(out);
    auto renderer=std::make_unique<Renderer>();
    spillwayCoverage();
    bool supported=true;
    for(bool coast:{false,true}) {
        const std::string name=coast?"shore":"ford";
        const auto path=directory/(name+".save");
        auto game=std::make_unique<Game>(path);
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->rememberBalancePreset();
        game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game->seedText=coast?"14":"42";
        game->enableCanyonExpedition(true);
        auto profile=game->currentOverrides();
        profile.setValue("canyon.rooms",coast?9:14);
        if(!coast)riverSettings(directory,out,profile);
        game->applyOverrides(profile,game->overrideEditRevision());
        auto &s=*game->run;
        const auto f=s.arena.canyon->basin()->ford.value();
        if(!coast) {
            std::ofstream pieces(out/"ford.tsv");
            pieces<<std::setprecision(10);
            crossingArt::layoutFord(s.arena.visualSeed,[&](auto kind,Color color,Vector3 c,Vector3 size,float yaw,float roll){
                // The original reference file groups foam with rock and all water pieces together.
                using P=crossingArt::FordPiece;
                if(kind==P::Foam)kind=P::Rock;
                if(kind==P::Glint || kind==P::Cascade)kind=P::Water;
                pieces<<int(kind)<<'\t'<<((color.r<<16)|(color.g<<8)|color.b);
                for(auto v:{c.x,c.y,c.z,size.x,size.y,size.z,yaw,roll})pieces<<'\t'<<v;
                pieces<<'\n';
            });
            require(bool(pieces),"river placement measurements");
        }
        const auto &field=*s.arena.canyon;
        require((field.riverKind==CanyonRiverKind::Boundary)==coast,"wrong native river course");
        std::cout<<name<<" room "<<f.room+1<<" at "<<f.centre.x<<","<<f.centre.z
                 <<" span "<<f.halfSpan<<" falls "<<f.fall.x<<","<<f.fall.z<<std::endl;
        if(s.room!=f.room) {
            require(!CanyonMap::seen(s,f.room),"unvisited boundary room");
            game->canyonMap.open=true;
            game->canyonMap.selected=s.room;
            BeginDrawing();
            renderer->draw(*game);
            CanyonCliffCapture::frame(out/(name+"-unvisited.png"));
            CanyonAtlasChecks::river(*renderer,*game);
            game->canyonMap={};
        }
        if(s.room!=f.room)s.jumpDebug(f.room,false);
        if(!s.roomClear)s.clearRoomDebug();
        auto walk=[](Simulation &live,Vector3 p) {
            live.walkWithoutInteraction(p);
            for(int i=0;i<2000 && live.moveDestination();++i)live.step({});
            require(planarDistance(live.player.position,p)<.65f,"walk to river point");
        };
        auto point=[&](float z) {auto p=f.at(0,z);p.y=.85f;return p;};
        const auto start=point(-f.halfSpan-.4f);
        require(!s.arena.blocked(start,.48f),"near bridge landing");
        s.player.position=start;
        s.player.velocity={};
        game->perform(Action::Quit);
        const auto file=directory/("resume-"+name+".save");
        std::filesystem::copy_file(path,out/path.filename(),std::filesystem::copy_options::overwrite_existing);
        std::filesystem::copy_file(path,file,std::filesystem::copy_options::overwrite_existing);
        auto reopened=std::make_unique<Game>(file);
        require(reopened->paused && reopened->run && reopened->run->room==f.room &&
                !reopened->run->godMode && distance(reopened->run->player.position,start)<.08f,"reopen river");
        reopened->enableCanyonExpedition(true);
        reopened->perform(Action::Resume);
        auto capture=[&](std::string suffix) {
            reopened->updateCamera(10);
            BeginDrawing();
            renderer->draw(*reopened);
            CanyonCliffCapture::frame(out/(name+suffix+".png"));
        };
        auto &live=*reopened->run;
        capture("");
        reopened->canyonMap.open=true;
        reopened->canyonMap.selected=live.room;
        capture("-approach");
        const auto fog=CanyonAtlasChecks::river(*renderer,*reopened);
        reopened->canyonMap.reveal=true;
        capture("-map");
        CanyonAtlasChecks::river(*renderer,*reopened);
        reopened->canyonMap.reveal=false;
        capture("-hidden");
        require(fog==CanyonAtlasChecks::river(*renderer,*reopened),"reveal changed river discovery");
        reopened->canyonMap.open=false;
        walk(live,point(0));
        capture("-deck");
        CanyonCameraChecks::riverMotion(*reopened,*renderer);
        // Hold the simulation, camera and dust steady while desktop time advances.
        WaitTime(.6);
        capture("-held");
        walk(live,point(f.halfSpan+.4f));
        capture("-bank");
        walk(live,start);
        require(live.room==f.room,"return across bridge");
        std::cout<<"PASS "<<name<<" crossing after disk resume"<<std::endl;
        if(coast) {
            // The landing looks across the entire bridge and into the falls.
            walk(live,point(f.halfSpan+1.6f));
        } else {
            int id=f.room;
            for(int other:field.riverRooms)if(planarDistance(f.fall,s.arena.rooms[other].center)<
                                                 planarDistance(f.fall,s.arena.rooms[id].center))id=other;
            if(id!=live.room)live.jumpDebug(id,false);
            if(!live.roomClear)live.clearRoomDebug();
            float best=1.e6f;
            for(float dx=-20;dx<=20;dx+=.5f)for(float dz=-20;dz<=20;dz+=.5f) {
                auto p=add(f.fall,{dx,.85f,dz});
                const float score=planarDistance(p,add(f.fall,mul(f.flow,6)))+.15f*planarDistance(p,s.arena.rooms[id].center);
                if(score>=best || live.arena.blocked(p,.6f))continue;
                best=score;
                live.player.position=p;
            }
            require(best<1.e6f,"waterfall viewpoint");
            live.player.velocity={};
        }
        capture("-falls");
        // The default camera can hide the channel behind the cascade. Inspect
        // the actual cliff joint from all four angles before saving on shore.
        const auto camera=reopened->camera;
        const auto offset=sub(camera.position,camera.target);
        for(int turn=0;turn<4;++turn) {
            auto &view=reopened->camera;
            view.target=add(f.fall,{0,1.3f,0});
            view.position=add(view.target,rotateY(offset,turn*Pi*.5f));
            BeginDrawing();
            renderer->draw(*reopened);
            CanyonCliffCapture::frame(out/(name+"-spillway-"+std::to_string(turn)+".png"));
        }
        reopened->camera=camera;
        reopened->perform(Action::Quit);
        const auto falls=out/(coast?"inlet.save":"falls.save");
        std::filesystem::copy_file(file,falls,std::filesystem::copy_options::overwrite_existing);
        auto check=std::make_unique<Game>(falls);
        require(check->paused && check->run && !check->run->godMode &&
                distance(check->run->player.position,live.player.position)<.08f,"reopen falls");
        supported&=CanyonActorChecks::riverFooting(s,name);
    }
    require(supported,"river boot contact");
}
// Compare the same contact with and without the flame. Keep the generated
// actor (including elevation, radius and template), isolate other hazards,
// and never write these damage experiments to the playable checkpoint.
inline void contact(const Simulation &s,Vector3 position,EntityId fireplace) {
    for(bool spider:{false,true})for(bool spent:{false,true}) {
        auto trial=std::make_unique<Simulation>(s);
        std::erase_if(trial->enemies,[&](const auto &actor){return actor.id!=fireplace;});
        auto *fire=trial->findEnemy(fireplace);
        require(fire && fire->environment && !fire->environment->spent,"live fire on disk");
        fire->environment->spent=spent;
        if(!spider)trial->player.position=position;
        const auto id=spider?trial->spawnMonster(monsterId(85),position):0;
        const auto health=[&] {
            if(!spider)return float(trial->player.hp);
            auto e=trial->findEnemy(id);
            require(e && e->alive,"spider survived contact");
            return e->hp;
        };
        const float initial=health();
        trial->step({});
        const float after=health();
        trial->step({});
        require(health()==after,"fire ignored contact cooldown");
        const float expected=!spent?(spider?10.f:1.f):0.f;
        require(std::abs(initial-after-expected)<.0001f,"fire contact damage");
        std::cout<<"CONTACT "<<s.expedition.seed<<" room "<<s.room+1<<" actor "<<fireplace
                 <<(fireplace==EntranceFireId?" entrance":"")<<(spent?" spent":" lit")<<(spider?" spider HP ":" player half-hearts ")
                 <<initial<<" -> "<<after<<std::endl;
    }
}

// Reopen a copy so a checkpoint at the bottom cannot replace the playable
// start. Use the actual map buttons to request the entire descent once.
inline void descentReview(Game &game,Renderer &renderer,const std::filesystem::path &out) {
    using C=CanyonCrossing;
    auto &s=*game.run;
    const int goal=s.arena.passages[C::Chute].rooms[1];
    const auto centre=s.arena.rooms[goal].center;
    const int clears=s.stats.rooms,keys=s.keys;
    require(s.room==C::East && s.roomClear && s.expedition.seed==18 &&
            CanyonMap::route(s,goal)==std::vector<int>{C::Chute},"cleared one-way map route");
    auto frame=[&](const char *name=nullptr) {
        BeginDrawing();
        const auto action=renderer.draw(game);
        if(name)CanyonCliffCapture::frame(out/name);else EndDrawing();
        game.perform(action);
    };
    auto event=[&](unsigned type,int code,int y=0) {
        PlayAutomationEvent({0,type,{code,y,0,0}});
        game.update(Tick);
        frame();
    };
    auto &map=game.canyonMap;
    // Let the resume key release before the first map input.
    game.update(Tick);
    frame();
    require(game.exhibition->inputReady,"descent input ready");
    event(2,KEY_M);event(1,KEY_M);
    require(map.open && !map.reveal,"open descent map");
    const auto pins=CanyonMap::pins(s.arena,GetScreenWidth(),GetScreenHeight(),game.mineMapActive());
    const auto pin=std::find_if(pins.begin(),pins.end(),[&](const auto &p){return p.room==goal;});
    require(pin!=pins.end(),"missing descent pin");
    event(7,int(pin->center.x),int(pin->center.y));
    event(6,MOUSE_BUTTON_LEFT);event(5,MOUSE_BUTTON_LEFT);
    require(map.selected==goal,"select descent pin");
    frame("descent-map.png");
    event(2,KEY_ENTER);event(1,KEY_ENTER);
    require(!map.open && map.walkTo==goal,"start descent");
    int ticks=0;
    bool entered=false;
    for(;ticks<2000 && map.walkTo>=0;++ticks) {
        game.update(Tick);
        if(!entered && s.room==goal) {
            entered=true;
            require(distance(s.player.position,centre)>25,"descent landing precedes pin");
            frame("descent-landing.png");
        }
    }
    const float gap=distance(s.player.position,centre);
    require(entered && map.walkTo<0 && !s.moveDestination() && gap<.1f && s.room==goal &&
            s.roomClear && !s.dead && s.stats.rooms==clears && s.keys>=keys &&
            game.error.empty(),"descent arrival after one selection");
    frame("descent-arrival.png");
    std::cout<<"PASS descent to room "<<goal+1<<" ticks "<<ticks<<" pin gap "<<gap<<std::endl;
}

inline void review(const std::filesystem::path &directory,const std::filesystem::path &out) {
    std::filesystem::create_directories(out);
    auto renderer=std::make_unique<Renderer>();
    for(const std::string name:{"fires","camp","tower","cart","ruins","west","east","crowd","perch","descent"}) {
        const bool fire=name=="fires",camp=name=="camp",crowd=name=="crowd",perch=name=="perch";
        const bool descent=name=="descent";
        const auto path=directory/(name+".save");
        auto game=std::make_unique<Game>(path);
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->rememberBalancePreset();
        game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game->seedText=fire?"5":perch?"424":descent?"18":"42";
        game->enableCanyonExpedition(true);
        if(!fire&&!camp&&!crowd) {
            auto profile=game->currentOverrides();
            profile.setValue("canyon.rooms",perch?14:descent?9:15);
            if(descent) {
                profile.setValue("canyon.population",1);
                profile.balance->roomSizeScale=1.5f;
                profile.balance->roomMinHalfTiles=profile.balance->roomMaxHalfTiles=10;
            }
            if(perch) profile.setValue("canyon.river",0);
            game->applyOverrides(profile,game->overrideEditRevision());
        }
        auto &s=*game->run;
        const auto &basin=*s.arena.canyon->basin();
        if(descent) {
            // Skip the fights on both ends of this one-way connection.
            for(int id:{s.arena.passages[CanyonCrossing::Chute].rooms[1],int(CanyonCrossing::East)}) {
                s.jumpDebug(id,false);
                if(!s.roomClear)s.clearRoomDebug();
            }
            s.player.position=s.arena.rooms[s.room].center;
        } else if(fire) {
            s.jumpDebug(4,false);
        } else if(crowd) {
            s.jumpDebug(CanyonCrossing::West);
            s.clearRoomDebug();
            s.player.position=canyonEncounter::position(*basin.crossing,CanyonCrossing::West,2).value();
        } else if(camp) {
            const auto site=add(basin.camp.value().ring,{0,.85f,0});
            s.walkWithoutInteraction(add(site,{2.1f,0,-1.3f}));
            for(int i=0;i<2800 && s.moveDestination();++i)s.step({});
            require(planarDistance(s.player.position,site)<3,"approach entrance fire");
        } else {
            const auto &rises=basin.crossing->rises;
            require(rises.size()==(perch?2:3),"expected lookout count");
            const int room=name=="west"?CanyonCrossing::West:name=="east"?CanyonCrossing::East:
                           rises.at(name=="tower"?0:(name=="cart"||perch)?1:2).room;
            if(perch) {
                require(rises[1].turn() && s.arena.visualSeed==424 && !basin.ford &&
                        std::abs(s.roomSizeScale-1.10f)<.00001f,"seed 424 dry Perch survey");
                checkMesaJoins(s.arena);
            }
            s.jumpDebug(room,false);
            if(!s.roomClear)s.clearRoomDebug();
            const auto centre=s.arena.rooms.at(size_t(room)).center;
            if(!s.arena.blocked(centre,.48f))s.player.position=centre;
        }
        const int room=s.room;
        const auto position=s.player.position;
        game->perform(Action::Quit);
        const auto file=out/path.filename();
        std::filesystem::copy_file(path,file,std::filesystem::copy_options::overwrite_existing);
        auto reopened=std::make_unique<Game>(descent?path:file);
        require(reopened->paused && reopened->run && reopened->run->room==room &&
                !reopened->run->godMode && distance(reopened->run->player.position,position)<.08f,
                "reopen site "+name);
        reopened->enableCanyonExpedition(true);
        reopened->perform(Action::Resume);
        const auto &live=*reopened->run;
        if(perch) {
            const auto &crossing=live.arena.canyon->basin()->crossing.value();
            require(crossing.rise(room) && crossing.rise(room)->turn() && live.roomClear &&
                    crossing.onCombatSurface(room,live.player.position),"resume on cleared Perch");
            checkMesaJoins(live.arena);
        }
        if(fire) {
            int tested=0;
            for(const auto &e:live.enemies)if(e.monster==monsterId(33)) {
                require(e.alive && !e.railCarrier && e.environment && !e.environment->spent,"active floor fireplace");
                contact(live,e.position,e.id);
                ++tested;
            }
            require(tested==7,"seven live fireplaces in fifth room");
        } else if(camp) {
            contact(live,live.arena.canyon->basin()->camp.value().contact(),EntranceFireId);
        }
        reopened->updateCamera(10);
        BeginDrawing();
        renderer->draw(*reopened);
        CanyonCliffCapture::frame(out/(name+".png"));
        if(descent)descentReview(*reopened,*renderer,out);
        if(crowd) {
            auto profile=reopened->currentOverrides();
            profile.setValue("canyon.population",4);
            reopened->applyOverrides(profile,reopened->overrideEditRevision());
            require(live.enemies.size()==8 && distance(live.enemies[2].position,position)<.001f,
                    "reopened west spawn slot");
            for(const auto &e:live.enemies)
                require(distance(e.position,live.player.position)>=e.radius+1.5f,"reopened player clearance");
            reopened->updateCamera(10);
            BeginDrawing();
            renderer->draw(*reopened);
            CanyonCliffCapture::frame(out/"crowd-applied.png");
        }
        std::cout<<"PASS "<<name<<" seed "<<live.expedition.seed<<" room "<<room+1
                 <<" of "<<live.arena.roomCount()<<" saved, resumed and drawn"<<std::endl;
    }
}
} // namespace junction::sites
