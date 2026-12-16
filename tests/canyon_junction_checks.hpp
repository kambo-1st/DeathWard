#pragma once
#include "core/Game.hpp"
#include "platform/Assets.hpp"
#include "render/Renderer.hpp"
#include "rlgl.h"
#include <iostream>
#include <map>
#include <stdexcept>

namespace junction {
using namespace dw;
inline void require(bool valid, const std::string &message) {
    if (!valid) throw std::runtime_error("Canyon junction: " + message);
}

inline void checkGeometry(const Arena &arena) {
    require(arena.isCanyonJunction() && arena.roomCount()==2 && arena.passages.size()==1,"two connected rooms");
    const auto &field = *arena.canyon;
    const auto &mesh = *field.basin();
    using Point = std::array<float,3>;
    struct Edge { int count=0, balance=0; };
    std::map<std::pair<Point,Point>,Edge> edges;
    int floor=0, rock=0;
    for (const auto &face : mesh.triangles) {
        const auto &v = face.vertices;
        face.rock ? ++rock : ++floor;
        for (int i=0; i<3; ++i) {
            const auto &a=v[size_t(i)], &b=v[size_t((i+1)%3)];
            Point p{a.x,a.y,a.z}, q{b.x,b.y,b.z};
            require(std::isfinite(a.x+a.y+a.z) && p!=q,"finite noncollapsed edge");
            auto &edge=edges[std::minmax(p,q)];
            ++edge.count;
            edge.balance+=p<q ? 1 : -1;
        }
    }
    std::map<Point,Point> rim;
    for (const auto &[ends,edge] : edges) {
        const auto &p=ends.first;
        const auto &q=ends.second;
        auto onBoundary=[&](const Point &v) {
            return v[0]<field.x+.4f || v[2]<field.z+.4f ||
                   v[0]>field.x+(field.width-1)*field.step-.4f ||
                   v[2]>field.z+(field.depth-1)*field.step-.4f;
        };
        if (edge.count==1 && onBoundary(p) && onBoundary(q)) {
            require(rim.emplace(edge.balance>0?p:q,edge.balance>0?q:p).second,"branched perimeter");
            continue;
        }
        require(edge.count==2 && edge.balance==0,"unpaired interior edge at "+std::to_string(p[0])+","+std::to_string(p[2]));
    }
    // Shelf cuts can subdivide even an outside grid edge. Follow every
    // unmatched edge and require a single closed outer boundary.
    const auto perimeter=rim.size();
    require(perimeter>=size_t(2*(field.width+field.depth-2)) && floor>0 && rock>0,"outer grid");
    auto first=rim.begin()->first, point=first;
    do {
        const auto next=rim.at(point);
        rim.erase(point);
        point=next;
    } while(point!=first);
    require(rim.empty(),"only the outer grid is open");
    const auto &trail=field.trails.at(0);
    require(field.road.size()==trail.size() && field.roadRooms==std::vector<int>{0,1} &&
            field.roadPassages==std::vector<int>{0},"wagon track follows both clearings");
    for (size_t i=0; i<trail.size(); ++i) {
        const auto &p=field.road[i];
        require(p.position.y==0 && planarDistance(p.position,trail[i])<1e-4f &&
                (i==0 || p.along>field.road[i-1].along),"road arc length");
    }
    std::array<int,4> count{};
    for (const auto &d : mesh.decorations) {
        if(d.excluded!=CanyonDecoration::Exclusion::None) continue;
        ++count[size_t(d.zone)];
        require(std::abs(mesh.height(d.position.x,d.position.z)-d.position.y)<.001f,"decoration support");
        if (d.zone==CanyonZone::CliffBase || d.zone==CanyonZone::Floor) {
            const auto road=field.roadSample(d.position);
            require(road.distance>=road.width+d.span*.5f,"clear wheel tracks");
        }
    }
    for (auto n : count) require(n>0,"dressing on each shelf and floor");
    require(arena.floorProps.size()==2,"wagon scene");
    for (const auto &prop : arena.floorProps) {
        const auto p=mul(add(prop.bounds.min,prop.bounds.max),.5f);
        require(arena.blocked(p,.48f) && mesh.height(p.x,p.z)==0,"grounded solid wagon and crate");
    }
    for (size_t i=1; i<trail.size(); ++i) {
        require(!arena.blocked(trail[i],.48f) && arena.clear(trail[i-1],trail[i],.48f) &&
                arena.clear(trail[i],trail[i-1],.48f),"open trail through both mouths");
    }
    for (const auto &room : arena.rooms) {
        const auto end=add(room.center,{0,0,45});
        require(!arena.clear(room.center,end,.48f) && arena.trace(room.center,end).hit,"cliffs block travel and shots");
    }
    std::cout<<"faces="<<floor+rock<<" interior_edges="<<edges.size()-size_t(perimeter)<<" ";
}

inline void walk(Simulation &run, int room) {
    Input input;
    input.moveTarget=run.arena.rooms[size_t(room)].center;
    run.step(input);
    for (int i=0; i<1800 && run.room!=room; ++i) run.step({});
    require(run.room==room,"walk to room "+std::to_string(room+1));
}

inline void review(const std::filesystem::path &directory, const std::filesystem::path &captures) {
    Game game(directory/"review.save");
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText="42";
    game.enableExhibition(true,0,true);
    require(!game.paused && !game.exhibition->title && game.run && !game.run->godMode,"direct start");
    Renderer renderer;
    auto capture=[&](std::string name,float yaw=0.f) {
        if (captures.empty()) return;
        std::filesystem::create_directories(captures);
        game.updateCamera(10);
        auto camera=game.camera;
        game.camera.position=add(camera.target,rotateY(sub(camera.position,camera.target),yaw));
        BeginDrawing();
        renderer.draw(game);
        rlDrawRenderBatchActive();
        Image image=LoadImageFromScreen();
        require(ExportImage(image,(captures/(name+".png")).string().c_str()),"export "+name);
        UnloadImage(image);
        EndDrawing();
        game.camera=camera;
    };
    auto frame=[&] {
        game.update(Tick);
        BeginDrawing();
        const auto action=renderer.draw(game);
        EndDrawing();
        game.perform(action);
        require(game.error.empty(),"frame "+game.error);
    };
    auto event=[](unsigned type,int code,int y=0){PlayAutomationEvent({0,type,{code,y,0,0}});};
    auto key=[&](int code){event(2,code);frame();event(1,code);frame();};
    auto click=[&](float x,float y) {
        event(7,int(x),int(y));frame();
        event(6,MOUSE_BUTTON_LEFT);frame();event(5,MOUSE_BUTTON_LEFT);frame();
    };
    auto button=[&](Rectangle r){click(r.x+r.width*.5f,r.y+r.height*.5f);};
    auto pin=[&](int room) {
        CanyonMap::Survey survey(game.run->arena);
        const auto p=survey.screen(game.run->arena.rooms[size_t(room)].center,CanyonMap::viewport(1280,800));
        click(p.x,p.y);
        require(game.canyonMap.selected==room,"select actual projected pin");
    };
    auto &state=game.canyonMap;
    frame();
    const auto offset=sub(game.camera.position,game.camera.target);
    require(game.camera.projection==CAMERA_ORTHOGRAPHIC && std::abs(game.camera.fovy-21.6f)<.001f &&
            std::abs(length(offset)-44.6f)<.001f && std::abs(offset.x-offset.z)<.001f &&
            std::abs(offset.y/44.6f-std::sin(43*DEG2RAD))<.001f,"orthographic framing");
    const auto &start=*game.run;
    require(renderer.missionShadowsReady(),"orthographic shadows");
    const int plants=renderer.missionVegetationCount();
    require(plants>0 && renderer.missionDecorationCount()>plants,"Synty rocks and scrub");
    game.visualSettings.vegetation=0;frame();
    require(renderer.missionVegetationCount()==0,"live plant suppression");
    game.visualSettings.vegetation=500;frame();
    require(renderer.missionVegetationCount()>plants,"extra plant stream");
    game.visualSettings.vegetation=250;frame();
    require(renderer.missionVegetationCount()==plants,"restore 250% reference density");
    std::cout<<"PASS orthographic camera, shadows, vegetation="<<plants<<std::endl;
    const auto origin=start.player.position;
    button(CanyonMap::mini(1280,800));
    require(state.open && !state.visible(start,1) && !start.rescued,"click minimap at start");
    const auto frozen=start.stats.duration;
    capture("map-fog");
    button(CanyonMap::controls(game.run->arena,1280,800).reveal());
    require(state.reveal && state.visible(start,1) && !start.rooms[1].visited,"temporary reveal");
    pin(1);
    button(CanyonMap::controls(game.run->arena,1280,800).ride());
    require(state.open && CanyonMap::route(start,1).empty(),"reveal cannot unlock travel");
    capture("map-reveal");
    button(CanyonMap::controls(game.run->arena,1280,800).exportTerrain());
    button(CanyonMap::controls(game.run->arena,1280,800).exportMap());
    for (auto stem : {"canyon-map-42","canyon-terrain-42"}) {
        const auto field=directory/"maps"/(std::string(stem)+".png");
        auto image=LoadImage(field.string().c_str());
        require(image.data && image.width==3172 && image.height==1984,"high resolution survey export");
        ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        const auto *pixels=static_cast<const Color *>(image.data);
        require(std::all_of(pixels,pixels+image.width*image.height,[](Color p){return p.a==255;}),
                std::string(stem)+" should be opaque on disk");
        std::cout<<"PASS opaque export "<<stem<<" "<<image.width<<" x "<<image.height<<std::endl;
        UnloadImage(image);
    }
    button(CanyonMap::controls(game.run->arena,1280,800).reveal());
    require(!state.visible(start,1) && state.selected==0 && start.stats.duration==frozen,"fog restoration and pause");
    key(KEY_ESCAPE);
    require(!state.open && !game.paused && !start.moveDestination() && start.projectiles.empty() &&
            planarDistance(origin,start.player.position)<.001f,"Escape and click isolation");
    key(KEY_M);require(state.open&&!start.rescued,"M opens survey without rescue");
    key(KEY_M);require(!state.open&&!start.rescued,"M closes survey without rescue");
    button(CanyonMap::shortcut(1280,800,start));
    require(state.open,"bottom shortcut");
    button(CanyonMap::controls(game.run->arena,1280,800).back);
    require(!state.open&&!start.moveDestination(),"button closes map");
    // A ground click projected through the orthographic camera must retain the
    // same aim point after the wheel changes the visible span.
    event(7,580,382);frame();event(8,0,-1);frame();game.updateCamera(10);
    require(game.camera.fovy>21.6f,"wheel alters orthographic span");
    const auto goal=add(origin,{2,0,0});
    const auto screen=GetWorldToScreen(horizontal(goal),game.camera);
    const auto ray=GetScreenToWorldRay(screen,game.camera);
    require(planarDistance(add(ray.position,mul(ray.direction,-ray.position.y/ray.direction.y)),goal)<.01f,
            "projection and mouse ray agree");
    event(8,0,1);frame();game.updateCamera(10);
    std::cout<<"PASS map inputs, frozen state, fog, reveal, PNG exports and zoom"<<std::endl;
    float lastWidth=0;
    for (int percent : {110,111,75,150,110}) {
        auto profile=game.currentOverrides();
        profile.balance->roomSizeScale=percent*.01f;
        game.applyOverrides(profile,game.overrideEditRevision());
        auto &run=*game.run;
        const auto &arena=run.arena;
        const auto &bounds=arena.rooms[0].bounds;
        const float width=bounds.max.x-bounds.min.x;
        require(std::abs(width-28*percent*.01f)<.0001f,"fractional width");
        require(arena.rooms[1].usableArea()>arena.rooms[0].usableArea(),"unequal clearings");
        if (percent==111) require(std::abs(width-lastWidth-.28f)<.0001f,"one percent step");
        lastWidth=width;
        require(std::abs(arena.rooms[1].bounds.min.x-bounds.max.x-11.736899f)<.0001f,"edge gap");
        require(run.room==0 && run.roomClear && run.roomThreats()==0,"quiet start");
        checkGeometry(arena);
        capture("entrance-"+std::to_string(percent));
        if (percent==110) {
            capture("side",1.3f);
            capture("reverse",3.1f);
        }
        walk(run,1);
        require(!run.roomClear && run.roomThreats()==size_t(game.exhibition->enemyCopies*2) &&
                !run.boss() && !arena.passages[0].open(),"ordinary encounter seals");
        require(!arena.clear(arena.doorApproach(0,1),arena.doorApproach(0,0),.48f),"sealed return");
        if (percent==110) {
            capture("encounter");
            key(KEY_M);
            require(state.open && state.visible(run,0) && state.visible(run,1) &&
                    CanyonMap::route(run,0).empty() && !CanyonMap::canTravel(run,run.room,{}),
                    "discovery on entry and no combat travel, including current pin");
            key(KEY_ESCAPE);
        }
        // Clear through real movement and attacks. Step into range if knockback
        // holds the last enemy beyond the stationary player's reach.
        run.godMode=true;
        for (int tick=0; tick<10800 && !run.roomClear; ++tick) {
            Input attack;
            float best=1e6f;
            for (const auto &enemy : run.enemies) if (enemy.alive) {
                const auto d=distance(run.player.position,enemy.position);
                if (d<best) { best=d; attack.aim=enemy.position; attack.fire=true; }
            }
            if (attack.fire && best>5) attack.movement=unit(horizontal(sub(attack.aim,run.player.position)));
            run.step(attack);
        }
        run.godMode=false;
        if(!run.roomClear) {
            capture("stalled-"+std::to_string(percent));
            std::cerr<<"hero "<<run.player.position.x<<","<<run.player.position.z<<" room "<<run.room
                     <<" threats "<<run.roomThreats()<<" hp "<<run.player.hp<<" dead "<<run.dead<<std::endl;
            for (const auto &enemy : run.enemies) if (enemy.alive)
                std::cerr<<"enemy "<<enemy.position.x<<","<<enemy.position.z<<" hp "<<enemy.hp<<std::endl;
        }
        require(run.roomClear && !run.bossKilled && !run.canUseFloorExit() && arena.passages[0].open(),"ordinary clear reopens pass");
        const auto cleared=run.stats.rooms;
        if (percent==110) {
            key(KEY_M);pin(0);
            require(CanyonMap::route(run,0)==std::vector<int>{0},"cleared return route");
            capture("map-route");
            run.arena.passages[0].locked=true;
            require(CanyonMap::route(run,0).empty(),"locked route");
            run.arena.passages[0].locked=false;
            button(CanyonMap::controls(game.run->arena,1280,800).ride());
            frame();
            require(!state.open && run.moveDestination(),"start map walk");
            key(KEY_W);
            require(state.walkTo<0 && !run.moveDestination(),"manual cancel");
            key(KEY_M);pin(0);key(KEY_ENTER);
            for (int step=0; step<1800 && state.walkTo>=0; ++step) game.update(Tick);
            require(run.room==0 && planarDistance(run.player.position,arena.rooms[0].center)<.1f &&
                    state.walkTo<0,"complete map walk");
        } else walk(run,0);
        walk(run,1);
        require(run.roomClear && run.roomThreats()==0 && run.stats.rooms==cleared,"no second encounter or clear");
        walk(run,0);
        std::cout<<"PASS scale="<<percent<<" width="<<width<<" rooms="<<cleared<<std::endl;
    }
    auto preset=game.currentOverrides();
    preset.balance->roomMinHalfTiles=5;
    preset.balance->roomMaxHalfTiles=5;
    preset.balance->roomSizeScale=.75f;
    game.applyOverrides(preset,game.overrideEditRevision());
    checkGeometry(game.run->arena);
    capture("minimum");
    const auto file=directory/"junction.json";
    game.currentOverrides().save(file);
    game.restartExhibition(false);
    require(game.run->arena.isCanyonJunction() && game.run->roomSizeScale==.75f,"retry retains junction");
    game=Game(directory/"reload.save");
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.seedText="42";
    game.enableExhibition(true,0,true);
    game.loadOverrides(file);
    const auto &run=*game.run;
    require(run.arena.isCanyonJunction() && run.roomSizeScale==.75f && run.roomMinHalfTiles==5 &&
            run.roomMaxHalfTiles==5 && run.arena.rooms[0].bounds.max.x==10.f,"retry, export and minimum size");
    walk(*game.run,1);
    require(game.run->roomThreats()>0,"minimum size walk");
    std::cout<<"PASS minimum size and retry"<<std::endl;
    renderer.unload();
}
// Every upper wall edge must coincide exactly with one cap edge, even
// between the 16 original corners. Only the buried base may be open.
inline void checkMesaJoins(const Arena &arena) {
    using C=CanyonCrossing;
    using Point=std::array<float,3>;
    struct Edge { int count=0,balance=0,caps=0; };
    const auto &crossing=arena.canyon->basin()->crossing.value();
    auto check=[&](int room,const C::Mesa &mesa,const C::Profile &profile) {
        const auto &rim=profile.rim;
        const float height=profile.height;
        double area=0,expected=0;
        for (size_t i=0;i<rim.size();++i) {
            const auto a=rim[i],b=rim[(i+1)%rim.size()];
            expected+=double(a.x)*b.y-double(b.x)*a.y;
        }
        const auto &surface=mesa.surface;
        require(surface.triangles.size()==mesa.contacts.size() &&
                surface.gains.size()==surface.triangles.size() && surface.colors.size()==surface.gains.size(),
                "matching mesh and palette sizes");
        auto topology=[&](const std::vector<C::Triangle> &faces,size_t stitches) {
            std::map<std::pair<Point,Point>,Edge> edges;
            size_t caps=0;
            area=0;
            for (size_t j=0;j<faces.size();++j) {
                const auto &t=faces[j];
                const bool cap=t[0].y==height && t[1].y==height && t[2].y==height;
                const bool stitch=j>=faces.size()-stitches;
                require(!stitch || (cap && surface.gains[j]>0),"rim closure on top");
                if (cap) {
                    auto p=sub(t[1],t[0]), q=sub(t[2],t[0]);
                    const double up=double(p.z)*q.x-double(p.x)*q.z;
                    if(stitch) {
                        // Bound the perpendicular distance to the rim, including
                        // the rounding of Float32 positions far from the origin.
                        require(std::abs(up)<.0001*std::hypot(p.x,p.z),"stitch outside rim");
                    } else {
                        require(up>0,"upward cap facet");
                        ++caps;
                    }
                    area+=up;
                }
                for (size_t i=0;i<3;++i) {
                    auto a=t[i],b=t[(i+1)%3];
                    Point p{a.x,a.y,a.z},q{b.x,b.y,b.z};
                    require(p!=q && a.y>=0 && a.y<=height,"finite mesa facet");
                    auto &e=edges[std::minmax(p,q)];
                    ++e.count;
                    e.balance+=p<q ? 1 : -1;
                    e.caps+=cap;
                }
            }
            int joins=0,base=0;
            for (auto &[pair,e]:edges) {
                if (pair.first[1]==0 && pair.second[1]==0) {
                    require(e.count==1,"one base edge");
                    ++base;
                } else {
                    require(e.count==2 && !e.balance,"unpaired mesa edge");
                    if(e.caps==1) ++joins;
                }
            }
            require(joins==base && joins>16,"one wall/cap join per column");
            require(std::abs(area-expected)<.0001+std::abs(expected)*.000004,"cap area equals rim area");
            require(caps+stitches==size_t(joins)-2,"cap face count");
            return joins;
        };
        const int joins=topology(mesa.contacts,0);
        require(mesa.stitches+rim.size()==size_t(joins) &&
                topology(surface.triangles,mesa.stitches)==joins,"visible and contact joins");
        std::cout<<"plateau "<<(arena.isCanyonFloor()?room+1:C::labels[room])
                 <<" wall/cap joins="<<joins<<" area="<<area*.5<<" original faces="<<rim.size()-2
                 <<" stitches="<<mesa.stitches<<'\n';
    };
    for(int i=0;i<2;++i) check(C::West+i,crossing.mesas[i],crossing.sides[i]);
    for(const auto &r:crossing.rises) check(r.room,r.mesh,r.profile);
}

inline void crossing(const std::filesystem::path &directory,const std::filesystem::path &captures) {
    using C=CanyonCrossing;
    Game game(directory/"crossing-campaign.save");
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText="42";
    game.enableExhibition(true,0,true,true);
    auto surface=[&]() -> const C& { return *game.run->arena.canyon->basin()->crossing; };
    require(surface().height(C::West)==float(3.7818897839821872) &&
            surface().height(C::East)==float(3.2889290151512247),
            "seed 42 Dust Devils mesa heights");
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
    auto go=[&](Vector3 target,int room) {
        auto &run=*game.run;
        run.walkWithoutInteraction(target);
        for (int tick=0;tick<2800 && run.moveDestination() && run.roomClear;++tick) run.step({});
        auto p=run.player.position;
        std::cout<<"walk "<<target.x<<","<<target.y<<","<<target.z<<" -> "<<p.x<<","<<p.y<<","<<p.z
                 <<" room "<<run.room<<" threats "<<run.roomThreats()<<std::endl;
        require(run.room==room && (run.roomClear ? distance(p,target)<.18f : std::abs(p.y-target.y)<.05f),"walk to "+std::string(C::names[room]));
    };
    auto visit=[&](int room){go(game.run->arena.rooms[room].center,room);};
    auto fight=[&](int room) {
        auto &run=*game.run;
        require(!run.roomClear && run.room==room && run.roomThreats()>0 && !run.arena.passages[C::Deck].open(),"upper combat seals");
        run.godMode=true;
        for (int i=0;i<10800 && !run.roomClear;++i) {
            Input attack;
            float best=1e6f;
            for (const auto &enemy : run.enemies) if (enemy.alive) {
                require(std::abs(enemy.position.y-run.arena.rooms[room].center.y)<.05f,"enemy on plateau");
                const auto d=distance(run.player.position,enemy.position);
                if (d<best) { best=d; attack.aim=enemy.position; attack.fire=true; }
            }
            if (attack.fire && best>5) attack.movement=unit(horizontal(sub(attack.aim,run.player.position)));
            run.step(attack);
        }
        run.godMode=false;
        if(!run.roomClear) capture("stalled");
        require(run.roomClear && run.arena.passages[C::Deck].open(),"upper encounter clears");
        for (auto drop:run.bombPickups) if (drop.room==room) {
            require(std::abs(drop.position.y-run.arena.rooms[room].center.y)<.05f,"pickup on plateau");
            for(int i=0;i<60;++i) run.step({});
            bool drawn=false;
            PickupModels::visit(run,[&](const PickupModels::Instance &instance){
                if (instance.slot==PickupModels::Dynamite && instance.transform.m13>drop.position.y-.85f) drawn=true;
            });
            require(drawn,"upper reward model visible above the rim");
            capture("reward");
            go(drop.position,room);
            for (int i=0;i<120;++i) run.step({});
        }
        std::cout<<"after combat "<<room<<" charges "<<run.dynamite<<std::endl;
    };
    require(game.run && game.run->arena.isCanyonCrossing() && !game.paused && !game.run->godMode,"direct start");
    checkMesaJoins(game.run->arena);
    auto dormant=[&] {
        auto &run=*game.run;
        require(run.roomClear && !run.roomThreats(),"quiet ground");
        for (auto k:{C::West,C::East}) {
            const auto &r=run.rooms[k];
            std::cout<<"plateau "<<C::labels[k]<<" residents "<<r.residents.size()<<std::endl;
            require(!r.visited && !r.cleared && !r.residents.empty(),"upper room stays asleep");
        }
    };
    const Vector3 road{0,.85f,0}, deck{0,.85f+surface().deck(0),0};
    game.update(Tick); // release visitor input guard before sending keyboard events
    capture("entrance");
    dormant();
    {
        const auto &arena=game.run->arena;
        require(arena.trace(road,deck).hit && arena.trace(deck,road).hit &&
                arena.trace(road,{-15,.85f,0}).hit &&
                !arena.trace(road,{0,.85f,-9}).hit,"independent sight under deck and solid cliff faces");
        require(!arena.clear(road,deck,.48f),"no vertical teleport");
    }
    go(road,C::South);
    capture("below");
    for(int i=0;i<90;++i) {
        Input shot;
        shot.fire=true;
        shot.aim=game.run->arena.rooms[C::West].center;
        game.run->step(shot);
    }
    visit(C::North);
    capture("north");
    visit(C::South);
    visit(C::North);
    dormant();
    go({-15,.85f+surface().ramp(C::West,-9),-9},C::North);
    capture("stairs");
    visit(C::West);
    capture("west");
    fight(C::West);
    require(!game.run->rooms[C::East].visited,"east remains independent");
    go(deck,C::West);
    capture("deck");
    for (float angle : {0.f,Pi*.5f,Pi}) {
        game.updateCamera(10);
        auto view=game.camera;
        view.position=add(view.target,rotateY(sub(view.position,view.target),angle));
        const auto ray=GetScreenToWorldRay(GetWorldToScreen(sub(deck,{0,.85f,0}),view),view);
        const auto onDeck=surface().pick(ray,deck);
        require(onDeck && distance(*onDeck,deck)<.08f,"deck click with rotated camera");
        const auto under=GetScreenToWorldRay(GetWorldToScreen(sub(road,{0,.85f,0}),view),view);
        require(!surface().pick(under,road),"deck does not steal road click");
    }
    visit(C::East);
    capture("east");
    fight(C::East);
    visit(C::East);
    const auto clears=game.run->stats.rooms;
    const auto charges=game.run->dynamite;
    const auto position=game.run->player.position;
    auto checkpoint=[&](int key) {
        PlayAutomationEvent({0,2,{KEY_LEFT_CONTROL,0,0,0}});
        PlayAutomationEvent({0,2,{key,0,0,0}});
        game.update(Tick);
        PlayAutomationEvent({0,1,{key,0,0,0}});
        PlayAutomationEvent({0,1,{KEY_LEFT_CONTROL,0,0,0}});
        game.update(Tick);
    };
    checkpoint(KEY_F5);
    require(std::filesystem::exists(directory/"crossing.save"),"isolated checkpoint");
    visit(C::West);
    checkpoint(KEY_F6);
    require(game.run->room==C::East && game.run->roomClear && distance(game.run->player.position,position)<.1f &&
            game.run->dynamite==charges && game.run->arena.isCanyonCrossing(),"reload upstairs with inventory");
    visit(C::West);
    visit(C::North);
    visit(C::West);
    visit(C::East);
    go({15,.85f+surface().ramp(C::East,9),9},C::East);
    capture("slide");
    visit(C::South);
    auto &arena=game.run->arena;
    const Vector3 foot{15,.85f,C::Foot+.02f};
    require(arena.move(foot,{0,0,-.12f},.48f).z>=C::Foot,"no reverse chute");
    require(CanyonMap::route(*game.run,C::East)==std::vector<int>{C::Road,C::Stairs,C::Deck},"return route through stairs");
    game.canyonMap.open=true;
    game.canyonMap.selected=C::East;
    capture("atlas");
    PlayAutomationEvent({0,2,{KEY_ENTER,0,0,0}});
    game.update(Tick);
    PlayAutomationEvent({0,1,{KEY_ENTER,0,0,0}});
    for(int i=0;i<4500 && game.canyonMap.walkTo>=0;++i)game.update(Tick);
    require(game.run->room==C::East && game.run->roomClear && game.run->stats.rooms==clears && game.error.empty(),"automatic map return without repeated clear");
    std::cout<<"charges before save "<<charges<<" on return "<<game.run->dynamite<<std::endl;
    require(charges>StartingDynamite && game.run->dynamite==charges,"collected clear drop stays collected");
    Input place;
    place.placeDynamite=true;
    game.run->step(place);
    require(!game.run->hazards.empty() && game.run->hazards.back().position.y>surface().height(C::East),"placed item rests on the plateau");
    for(int percent:{75,111,150}) {
        if(percent!=75)game.restartExhibition(false);
        auto preset=game.currentOverrides();
        preset.balance->roomSizeScale=percent*.01f;
        game.applyOverrides(preset,game.overrideEditRevision());
        require(game.run->arena.isCanyonCrossing(),"staged rebuild retains crossing");
        checkMesaJoins(game.run->arena);
        if (percent==75) {
            require(game.run->room==C::East && !game.run->roomClear,"rebuild while upstairs");
            game.restartExhibition(false);
        }
        visit(C::North);
        visit(C::West);
        require(!game.run->roomClear,"rebuild has active upper encounter");
    }
    std::cout<<"PASS crossing"<<std::endl;
    renderer.unload();
}
} // namespace junction
