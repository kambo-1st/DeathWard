#pragma once
#include "canyon_frame_checks.hpp"
#include "render/CanyonCrossingMesh.hpp"
#include "render/CanyonFordMesh.hpp"
#include "render/CanyonSlope.hpp"
#include "render/CanyonCollapse.hpp"
#include "render/CanyonOasis.hpp"
#include "render/CanyonVista.hpp"
#include "render/PlayerOcclusion.hpp"
#include "world/CanyonPlan.hpp"

namespace dw {
struct CanyonCameraChecks {
    using C=CanyonCrossing;
    using Path=std::filesystem::path;
    static void breakableCover(const Path &directory) {
        using junction::require;
        auto renderer=std::make_unique<Renderer>();
        auto game=std::make_unique<Game>(directory/"cover.save");
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->rememberBalancePreset();
        game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game->seedText="2";
        game->enableCanyonExpedition(true,60);
        auto *run=game->run.get();
        const auto terrain=run->arena.canyon;
        run->jumpDebug(5,false);
        run->clearRoomDebug();
        const auto &props=run->arena.breakables;
        auto pile=std::find_if(props.begin(),props.end(),[&](const Breakable &p) {
            return p.room==run->room && p.kind==BreakableKind::Dung && p.solid();
        });
        require(pile!=props.end(),"missing seed 2 cover");
        const auto original=*pile;
        run->player.position=add(pile->rewardPosition,{-2,0,3});
        game->updateCamera(10);
        auto profile=game->currentOverrides();
        require(profile.value("view.breakable_cover")==2,"expected dried buffalo dung");
        auto &models=renderer->breakableModels_;
        for (int style : {2,0,1,2}) {
            profile.setValue("view.breakable_cover",style);
            require(!game->overridesNeedRebuild(profile),"cover should apply live");
            game->applyOverrides(profile,game->overrideEditRevision());
            BeginDrawing();
            renderer->draw(*game);
            EndDrawing();
            require(game->run.get()==run && run->arena.canyon==terrain,"cover replaced the floor");
            require(models.ready(original),"cover fell back to the old pile");
            // Exercise every exported variant and each hit step, including the
            // intermediate heights and low debris. Keep actual room state intact.
            for (int id=0; id<4; ++id) {
                auto p=original;
                p.id=id;
                float lastTop=p.bounds.max.y;
                for (p.health=p.initialHealth; p.health>=0; --p.health) {
                    p.destroyed=p.health==0;
                    const auto box=models.bounds(p,&run->arena);
                    require(box && box->min.x>=p.bounds.min.x && box->max.x<=p.bounds.max.x &&
                            box->min.z>=p.bounds.min.z && box->max.z<=p.bounds.max.z,
                            "cover outside gameplay footprint");
                    require(box->min.y<=-.05f && box->max.y>-.05f && box->max.y<lastTop,
                            "floating, buried or unchanged cover after hit");
                    if (p.destroyed) require(box->max.y<.10f,"remnants still look solid");
                    lastTop=box->max.y;
                }
            }
        }
        renderer->unload();
        require(!models.ready(original),"cover did not unload");
    }

    static void windPlateau(const Path &directory) {
        using junction::require;
        const char *key="view.wind_exposed_plateau";
        auto renderer=std::make_unique<Renderer>();
        const auto &scene=renderer->westernScene_;
        for(int rooms:{9,15}) {
            auto game=std::make_unique<Game>(directory/("winds-"+std::to_string(rooms)+".save"));
            game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
            game->rememberBalancePreset();
            game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
            game->seedText="3";
            game->enableCanyonExpedition(true,60);
            auto profile=game->currentOverrides();
            require(!profile.value(key),"wind preview must be opt-in");
            profile.setValue("canyon.rooms",rooms);
            game->applyOverrides(profile,game->overrideEditRevision());
            auto *run=game->run.get();
            const auto canyon=run->arena.canyon;
            const auto &crossing=*canyon->basin()->crossing;
            require(crossing.rises.size()==(rooms==9?1u:3u),"wind plateau fixture");
            run->jumpDebug(crossing.rises.front().room);
            game->updateCamera(10);
            auto render=[&](bool enabled) {
                profile.setValue(key,enabled);
                require(!game->overridesNeedRebuild(profile),"wind requested a new floor");
                game->applyOverrides(profile,game->overrideEditRevision());
                BeginDrawing();
                renderer->draw(*game);
                EndDrawing();
                require(game->run.get()==run && run->arena.canyon==canyon,"wind replaced a floor");
                require((GetShaderLocation(scene.terrainShader_,"plateauTime")>=0)==enabled,"wind shader");
                std::vector<float> surfaces;
                int drifts=0;
                for(const auto &chunk:scene.terrain_) {
                    if(!chunk.elevated)continue;
                    const auto &m=chunk.mesh;
                    if(!chunk.decorative) {
                        surfaces.insert(surfaces.end(),m.vertices,m.vertices+3*m.vertexCount);
                        continue;
                    }
                    require(enabled && m.triangleCount%8==0,"unexpected sand mesh");
                    drifts+=m.triangleCount/8;
                    for(int i=0;i<m.vertexCount*3;i+=3)
                        require(m.normals[i+1]>.0f,"inverted wind drift");
                }
                require(!surfaces.empty() && (drifts>0)==enabled,"missing elevated surfaces");
                return surfaces;
            };
            const auto surfaces=render(false);
            const auto original=scene.allPlacements_;
            const auto &current=scene.allPlacements_;
            auto preserved=[&] {
                require(current.size()>=original.size(),"wind removed scenery");
                for(size_t i=0;i<original.size();++i) {
                    const auto &a=original[i],&b=current[i];
                    require(a.asset==b.asset && a.yaw==b.yaw && a.vegetationLevel==b.vegetationLevel &&
                            distance(a.bounds.min,b.bounds.min)==0 && distance(a.bounds.max,b.bounds.max)==0,
                            "wind moved existing scenery");
                }
            };
            require(render(true)==surfaces,"wind changed plateau or approach geometry");
            preserved();
            require(current.size()>original.size(),"missing sheltered pockets");
            for(size_t i=original.size();i<current.size();++i) {
                const auto &p=current[i];
                const auto *rise=crossing.rise(p.decorationRoom);
                const auto centre=mul(add(p.bounds.min,p.bounds.max),.5f);
                require(rise && run->arena.rooms[rise->room].kind!=RoomKind::Boss &&
                        rise->distanceToRim(centre)<0 && std::abs(p.bounds.min.y-rise->profile.height)<.06f,
                        "wind decoration outside a supported rim");
                for(int j=0;j<rise->stairCount();++j) {
                    const auto q=rise->stairLocal(j,centre);
                    require(q.z<=0 || std::abs(q.x)>C::Rise::HalfWidth,"wind decoration on approach");
                }
            }
            require(render(false)==surfaces && current.size()==original.size(),"wind did not reset");
            preserved();
        }
        renderer->unload();
    }
    static void cliffScenery(const Path &directory,const std::string &setting) {
        using junction::require;
        const bool settlement=setting=="view.abandoned_settlement";
        const bool ruins=setting=="view.ancient_ruins";
        auto renderer=std::make_unique<Renderer>();
        const auto &scene=renderer->westernScene_;
        // A tight clearing may legitimately have no site. The first
        // suitable fixture must round-trip without moving the D4 slabs.
        bool found=false;
        for(int seed:{72,12,7,2,5,42}) {
            auto game=std::make_unique<Game>(directory/("sandstone-"+std::to_string(seed)+".save"));
            game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
            game->rememberBalancePreset();
            game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
            game->seedText=std::to_string(seed);
            game->enableCanyonExpedition(true,60);
            game->updateCamera(10);
            const auto *run=game->run.get();
            const auto canyon=run->arena.canyon;
            auto profile=game->currentOverrides();
            require(profile.value("view.abandoned_settlement") && !profile.value("view.ancient_ruins") &&
                    !profile.value("view.eroded_sandstone") && !profile.value("view.desert_oasis") &&
                    profile.value("view.collapsed_canyon"),"unexpected scenery defaults");
            if(!settlement && !ruins)profile.setValue("view.abandoned_settlement",0);
            auto apply=[&](bool enabled) {
                profile.setValue(setting,enabled);
                require(!game->overridesNeedRebuild(profile),"cliff scenery requested a new floor");
                game->applyOverrides(profile,game->overrideEditRevision());
                BeginDrawing();
                renderer->draw(*game);
                EndDrawing();
                require(game->run.get()==run && run->arena.canyon==canyon,"cliff scenery replaced a floor");
                // Preserve both existing batches when switching the ruins.
                std::array<std::vector<float>,3> data;
                for(const auto &chunk:scene.terrain_) {
                    require(!chunk.oasis,"room oasis appeared with cliff scenery");
                    require((ruins || !chunk.ruins) && (!(ruins || settlement) || !chunk.eroded) &&
                            (settlement || ruins || !chunk.settlement),"unrequested cliff scenery");
                    const bool target=ruins ? chunk.ruins : settlement ? chunk.settlement : chunk.eroded;
                    if(!target && !(chunk.decorative && chunk.rock)) continue;
                    auto &vertices=data[target ? 1 : chunk.settlement ? 2 : 0];
                    require(vertices.empty() && chunk.decorative && chunk.sandstone && chunk.rock,
                            "extra or interactive sandstone batch");
                    const auto &m=chunk.mesh;
                    vertices.assign(m.vertices,m.vertices+3*m.vertexCount);
                    if(!target)continue;
                    if(settlement || ruins) {
                        require(enabled && chunk.bounds.min.y>1 && chunk.bounds.max.y>4,
                                "cliff structure missing or placed on the arena floor");
                        for(int i=0;i<m.vertexCount*3;i+=3) {
                            const Vector3 p{vertices[i],vertices[i+1],vertices[i+2]};
                            require(!scene.canyonAppearance()->insideSurvey(p),"building intrudes on playable ground");
                            require(length(Vector3{m.normals[i],m.normals[i+1],m.normals[i+2]})>.99f,
                                    "degenerate masonry or timber facet");
                        }
                        continue;
                    }
                    require(enabled && chunk.bounds.min.y<-.05f && chunk.bounds.max.y>1,
                            "missing or ungrounded ledges");
                    for(int i=0;i<m.vertexCount*3;i+=3) {
                        const Vector3 n{m.normals[i],m.normals[i+1],m.normals[i+2]};
                        require(length(n)>.99f,"degenerate sandstone facet");
                    }
                    // Both ends of the strip close inside the parent cliff.
                    for(int i:{0,3*m.vertexCount-3})
                        require(scene.canyonAppearance()->height(vertices[i],vertices[i+2])>vertices[i+1],
                                "open end of weathered wall");
                }
                return data;
            };
            const auto original=apply(false);
            const auto count=scene.allPlacements_.size();
            const auto active=apply(true);
            require(active[0]==original[0] && active[2]==original[2] && scene.allPlacements_.size()==count,
                    "cliff scenery displaced existing scenery");
            if(active[1].empty())continue;
            require(original==apply(false) && active==apply(true),"cliff scenery changed after reapply");
            found=true;
            break;
        }
        renderer->unload();
        require(found,"no cliff scenery on any fixture");
    }
    static void desertOasis(const Path &directory) {
        using junction::require;
        auto game=std::make_unique<Game>(directory/"oasis.save");
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->rememberBalancePreset();
        game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game->seedText="72";
        game->enableCanyonExpedition(true,60);
        game->updateCamera(10);
        auto renderer=std::make_unique<Renderer>();
        const auto &scene=renderer->westernScene_;
        auto *run=game->run.get();
        const auto canyon=run->arena.canyon;
        auto profile=game->currentOverrides();
        require(profile.value("view.desert_oasis")==0,"spring must start off");
        auto apply=[&](bool enabled) {
            profile.setValue("view.desert_oasis",enabled);
            require(!game->overridesNeedRebuild(profile),"spring requested floor regeneration");
            game->applyOverrides(profile,game->overrideEditRevision());
            BeginDrawing();
            renderer->draw(*game);
            EndDrawing();
            require(game->run.get()==run && run->arena.canyon==canyon,"spring changed floor");
            std::vector<float> data;
            for (const auto &chunk:scene.terrain_) if (chunk.oasis) {
                require(data.empty() && chunk.decorative && !chunk.rock,"extra or interactive spring");
                const auto &m=chunk.mesh;
                data.assign(m.vertices,m.vertices+3*m.vertexCount);
            }
            require(enabled==!data.empty() && enabled==(scene.creeks_.back().details.vertexCount>0),
                    "pool and moving water did not switch together");
            return data;
        };
        apply(false);
        const auto count=scene.allPlacements_.size();
        const auto bank=apply(true);
        const auto &a=run->arena;
        const auto &creek=scene.creeks_.back();
        require(!creek.motion.glints.empty() && creek.motion.streaks.size()==11 && creek.motion.foam.size()==44,
                "spring is missing moving water");
        require(scene.allPlacements_.size()>count,"missing spring plants");
        const auto p=add(creek.course.at(1).position,{0,.85f,0});
        const int room=a.roomAt(p);
        require(room>0 && a.rooms[room].kind==RoomKind::Combat && !a.blocked(p,.48f),"inaccessible spring");
        const CanyonRoomEdge rim{a,*scene.canyonAppearance(),{},scene.vistas_,scene.canyonProps_};
        const Box occupied=a.bounds;
        require(!CanyonOasis::plan(rim,{&occupied,1},-1,-1,-1),"spring forced through occupied scenery");
        auto camera=game->camera;
        camera.position=add(p,sub(camera.position,camera.target));
        camera.target=p;
        auto frame=[&](double t) {
            BeginDrawing();
            renderer->drawWorld(*run,camera,false,0,0,0,false,0,t);
            EndDrawing();
            const auto &m=creek.details;
            require(creek.time==t,"spring clock stopped");
            return std::vector<float>(m.vertices,m.vertices+3*m.vertexCount);
        };
        const auto still=frame(0);
        require(still!=frame(.5) && still==frame(0),"spring motion did not follow scene time");
        apply(false);
        require(scene.allPlacements_.size()==count && scene.creeks_.back().course.empty(),"stale spring");
        require(apply(true)==bank,"spring moved after reapply");
        renderer->unload();
    }
    static void collapsedCanyon(const Path &directory) {
        using junction::require;
        auto game=std::make_unique<Game>(directory/"collapse.save");
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->rememberBalancePreset();
        game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game->seedText="72";
        game->enableCanyonExpedition(true,60);
        game->updateCamera(10);
        auto renderer=std::make_unique<Renderer>();
        const auto &scene=renderer->westernScene_;
        const auto *run=game->run.get();
        const auto canyon=run->arena.canyon;
        auto profile=game->currentOverrides();
        require(profile.value("view.collapsed_canyon")==1,"collapse must start enabled");
        auto draw=[&](bool enabled) {
            BeginDrawing();
            renderer->draw(*game);
            EndDrawing();
            require(game->run.get()==run && run->arena.canyon==canyon,"collapse changed the live floor");
            std::vector<float> vertices;
            for (const auto &chunk : scene.terrain_) if (chunk.decorative && chunk.rock && !chunk.settlement) {
                require(vertices.empty() && chunk.sandstone,"unexpected collapse batch");
                require(chunk.bounds.min.y<0 && chunk.bounds.max.y>1.5f,"missing buried or fractured slabs");
                const auto &mesh=chunk.mesh;
                vertices.assign(mesh.vertices,mesh.vertices+3*mesh.vertexCount);
            }
            require(enabled==!vertices.empty(),"collapse did not follow live setting");
            return vertices;
        };
        const auto vertices=draw(true);
        const auto count=scene.allPlacements_.size();
        auto apply=[&](bool enabled) {
            profile.setValue("view.collapsed_canyon",enabled);
            require(!game->overridesNeedRebuild(profile),"collapse required a new floor");
            game->applyOverrides(profile,game->overrideEditRevision());
            return draw(enabled);
        };
        apply(false);
        require(count==scene.allPlacements_.size(),"collapse displaced scenery");
        const auto &a=run->arena;
        const CanyonRoomEdge rim{a,*scene.canyonAppearance(),{},scene.vistas_,scene.canyonProps_};
        const Box occupied=a.bounds;
        require(!CanyonCollapse::plan(rim,{&occupied,1},-1,-1),"forced collapse in occupied scenery");
        require(vertices==apply(true),"collapse moved after reapply");
        renderer->unload();
    }
    static void dryBasin(const Path &directory) {
        using junction::require;
        auto game=std::make_unique<Game>(directory/"dry-basin.save");
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->rememberBalancePreset();
        game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game->seedText="72";
        game->enableCanyonExpedition(true,60);
        game->updateCamera(10);
        auto renderer=std::make_unique<Renderer>();
        const auto &scene=renderer->westernScene_;
        const auto *run=game->run.get();
        const auto canyon=run->arena.canyon;
        auto profile=game->currentOverrides();
        auto apply=[&](bool enabled,bool detail) {
            profile.setValue("view.dry_river_basin",enabled);
            profile.setValue("view.ground_detail",detail);
            require(!game->overridesNeedRebuild(profile),"basin required a new floor");
            game->applyOverrides(profile,game->overrideEditRevision());
            BeginDrawing();
            renderer->draw(*game);
            EndDrawing();
            require(game->run.get()==run && run->arena.canyon==canyon,"basin changed the live floor");
            const auto batches=std::count_if(scene.terrain_.begin(),scene.terrain_.end(),
                                             [](const auto &chunk){return chunk.decorative && !chunk.rock;});
            require(batches==int(enabled && detail),"wrong number of decorative gravel batches");
        };
        // One of these rays used to stop on a pebble in room six. Compare
        // all four directions to the original ground with the same camera.
        auto picks=[&] {
            std::vector<RayCollision> hits;
            auto camera=game->camera;
            auto eye=sub(camera.position,camera.target);
            camera.target={-41.369934f,.85f,16.473457f};
            for(int turn=0;turn<4;++turn) {
                camera.position=add(camera.target,eye);
                for(int y=1;y<8;++y)for(int x=1;x<10;++x) {
                    const auto ray=GetScreenToWorldRayEx({144.f*x,112.5f*y},camera,1440,900);
                    hits.push_back(renderer->pickScenery(*run,camera,ray).value());
                }
                eye={-eye.z,eye.y,eye.x};
            }
            return hits;
        };
        apply(false,true);
        const auto original=picks();
        apply(true,true);
        const auto withGravel=picks();
        for(size_t i=0;i<original.size();++i)
            require(original[i].hit==withGravel[i].hit &&
                    (!original[i].hit || distance(original[i].point,withGravel[i].point)<.0001f),
                    "new gravel intercepted a movement or aim ray");
        apply(true,false);
        apply(true,true);
        apply(false,true);
        renderer->unload();
    }
    static void cactusValley(const Path &directory) {
        using junction::require;
        auto game=std::make_unique<Game>(directory/"valley.save");
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->rememberBalancePreset();
        game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game->seedText="42";
        game->enableCanyonExpedition(true,60);
        game->updateCamera(10);
        auto renderer=std::make_unique<Renderer>();
        const auto &scene=renderer->westernScene_;
        const auto *run=game->run.get();
        const auto canyon=run->arena.canyon;
        auto profile=game->currentOverrides();
        auto apply=[&](bool enabled,int density) {
            profile.setValue("view.cactus_valley",enabled);
            profile.setValue("view.vegetation_percent",density);
            require(!game->overridesNeedRebuild(profile),"valley required a floor rebuild");
            game->applyOverrides(profile,game->overrideEditRevision());
            BeginDrawing();
            renderer->draw(*game);
            EndDrawing();
            require(game->run.get()==run && run->arena.canyon==canyon,"valley regenerated the canyon");
        };
        auto same=[](const WesternPlacement &a,const WesternPlacement &b){
            return a.asset==b.asset && a.decorationRoom==b.decorationRoom && a.yaw==b.yaw &&
                   a.vegetationLevel==b.vegetationLevel && a.naturalScale==b.naturalScale &&
                   distance(a.bounds.min,b.bounds.min)==0 && distance(a.bounds.max,b.bounds.max)==0;
        };
        apply(false,250);
        const auto original=scene.allPlacements_;
        const auto visible=scene.placements_.size();
        apply(true,250);
        const auto &all=scene.allPlacements_;
        require(all.size()>original.size() && std::equal(original.begin(),original.end(),all.begin(),same),
                "cactus valley absent or moved existing scenery");
        const auto additions=std::span(all).subspan(original.size());
        const int room=additions.front().decorationRoom;
        const auto &r=run->arena.rooms.at(room);
        const auto &view=*scene.canyonAppearance();
        require(room>0 && !r.secret && r.kind!=RoomKind::Boss && r.center.y<1,"protected clearing");
        int shown=0,large=0;
        for(const auto &p:additions) {
            const auto v=horizontal(mul(add(p.bounds.min,p.bounds.max),.5f));
            const float root=view.height(v.x,v.z)-p.bounds.min.y;
            const auto road=view.surface.roadSample(v);
            require(p.decorationRoom==room && isVegetation(p.asset) && p.vegetationLevel>0 &&
                    root>=.059f && root<.23f,"bad valley placement or floating root");
            require(!view.nearWater(v) && road.distance>road.width && planarDistance(v,r.center)>5,
                    "valley intruded on travel or combat");
            const float h=p.bounds.max.y-p.bounds.min.y;
            if(h>.78f)require(!view.insideSurvey(v),"standing cactus in walkable area");
            shown+=p.vegetationLevel<=250;
            large+=h>2.6f;
        }
        require(large>=3 && shown>large && scene.placements_.size()==visible+shown,"incomplete thickets");
        const std::vector<WesternPlacement> expected(additions.begin(),additions.end());
        apply(true,0);
        require(scene.vegetationCount()==0,"zero density left valley plants");
        apply(true,500);
        require(std::equal(expected.begin(),expected.end(),all.begin()+original.size(),all.end(),same),
                "density rerolled the valley");
        apply(false,250);
        require(all.size()==original.size() && scene.placements_.size()==visible &&
                std::equal(original.begin(),original.end(),all.begin(),same),"failed to restore the landscape");
        apply(true,250);
        require(std::equal(expected.begin(),expected.end(),all.begin()+original.size(),all.end(),same),
                "valley moved on reapply");
        std::cout<<"PASS cactus valley in room "<<room+1<<" plants "<<shown<<" of "<<expected.size()<<std::endl;
        renderer->unload();
    }
    static void vistaShadows(const Path &directory) {
        using junction::require;
        auto game=std::make_unique<Game>(directory/"vista.save");
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->rememberBalancePreset();
        game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game->seedText="10";
        game->enableCanyonExpedition(true,60);
        auto profile=game->currentOverrides();
        profile.setValue("view.open_vistas",1);
        for(auto id:{"view.vista_mine","view.vista_oasis","view.vista_canyon","view.vista_cabin"})
            profile.setValue(id,0);
        game->applyOverrides(profile,game->overrideEditRevision());
        game->updateCamera(10);
        auto renderer=std::make_unique<Renderer>();
        const auto &scene=renderer->westernScene_;
        auto &sim=*game->run;
        auto camera=game->camera;
        const auto eye=sub(camera.position,camera.target);
        auto draw=[&] {
            BeginDrawing();
            renderer->draw(*game);
            EndDrawing();
        };
        draw();
        require(scene.hasVista() && scene.vistaShadows_[0].depth.id,"missing landscape depth");
        const auto *site=&scene.vistas_.front();
        require(site && site->room==5,"seed 10 changed its overlook");
        sim.jumpDebug(site->room);
        sim.clearRoomDebug();
        camera.target=site->world({0,.85f,-2.5f});
        camera.position=add(camera.target,eye);
        camera.fovy=21.6f*1.65f/1.92f;
        const auto depth=scene.vistaShadows_[0].depth.id;
        // Hold the 192% view still. Walking through the former shadow edge
        // used to move a dark wedge across the wash on the right of the mesa.
        auto sample=[&](float z) {
            sim.player.position=site->world({0,.85f,z});
            require(!sim.arena.blocked(sim.player.position,.48f),"obstructed test approach");
            BeginDrawing();
            ClearBackground(BLACK);
            renderer->drawWorld(sim,camera,false);
            rlDrawRenderBatchActive();
            auto frame=LoadImageFromScreen();
            EndDrawing();
            require(scene.vistaShadows_[0].depth.id==depth,"rebaked on player movement");
            std::vector<Color> bank;
            for(int y=frame.height*65/900;y<frame.height*390/900;++y)
                for(int x=frame.width*1010/1440;x<frame.width*1350/1440;++x)
                    bank.push_back(GetImageColor(frame,x,y));
            UnloadImage(frame);
            return bank;
        };
        const auto start=sample(-7);
        for(float z:{-4.5f,-2.5f,-1.5f,-7.f}) {
            const auto next=sample(z);
            size_t jumps=0;
            for(size_t i=0;i<start.size();++i) {
                const auto a=start[i],b=next[i];
                if(std::max({std::abs(a.r-b.r),std::abs(a.g-b.g),std::abs(a.b-b.b)})>24) ++jumps;
            }
            std::cout<<"Vista shadow changes "<<jumps<<"/"<<start.size()<<" at "<<z<<std::endl;
            require(jumps*100<start.size(),"player shadow limit crossed the wash");
        }
        const auto &creek=scene.creeks_[0];
        const auto &current=creek.motion;
        const auto &batch=creek.details;
        require(current.glints.size()>=320 && current.streaks.size()==11 && current.foam.size()==44,
                "missing ford current, falling streaks or foam in the vista");
        const auto glintEnd=current.glints.size()*18,streakEnd=glintEnd+current.streaks.size()*18;
        size_t pale=0;
        for(const auto &g:current.glints) {
            pale+=g.color.r==0x9b;
            require(g.speed()>0 && (std::abs(g.z)<3.8f || g.speed()<1.42f),"vista bank speed");
        }
        require(std::abs(double(pale)/current.glints.size()-.2)<.02,"vista mint highlight ratio");
        require(batch.vertexCount*3u>streakEnd && creek.time==0,"missing animated creek mesh");
        auto vertices=[&]{return std::vector<float>(batch.vertices,batch.vertices+3*batch.vertexCount);};
        const auto atRest=vertices();
        auto animate=[&](double t) {
            BeginDrawing();
            renderer->drawWorld(sim,camera,false,0,0,0,false,0,t);
            EndDrawing();
            require(creek.time==t && scene.vistaShadows_[0].depth.id==depth,
                    "creek animation clock or fixed terrain shadow");
            return vertices();
        };
        const auto moved=animate(.25);
        auto changes=[&](size_t a,size_t b) {
            return !std::equal(atRest.begin()+a,atRest.begin()+b,moved.begin()+a);
        };
        require(atRest.size()==moved.size() && changes(0,glintEnd) && changes(glintEnd,streakEnd) &&
                changes(streakEnd,moved.size()),"vista current, falling streaks and foam must all move");
        require(animate(0)==atRest,"creek did not return to the same pose at the same scene time");
        std::cout<<"Vista current "<<current.glints.size()<<" glints, "<<pale<<" mint, "
                 <<current.streaks.size()<<" streaks, "<<current.foam.size()<<" foam pieces"<<std::endl;
        require(scene.eagleSite()==site && renderer->animalModels_.loaded(AnimalKind::Eagle),
                "missing eagle");
        require(scene.windRotor_.vertexCount>0 && scene.vistaLife().axle &&
                !scene.vistaLife().horses.empty() && renderer->animalModels_.loaded(AnimalKind::Horse),
                "ranch has no windmill or grazing horse");
        const auto initialLip=site->lip;
        const auto terrain=sim.arena.canyon;
        auto toggle=[&](const char *id,bool on){
            profile.setValue(id,on);
            require(!game->overridesNeedRebuild(profile),"vista activity requested a new floor");
            game->applyOverrides(profile,game->overrideEditRevision());
            draw();
            require(game->run.get()==&sim && sim.arena.canyon==terrain && scene.hasVista() &&
                    distance(scene.vistas_.front().lip,initialLip)==0,"activity moved the vista or player floor");
        };
        const auto initialPosition=sim.player.position;
        const float initialReach=scene.vistas_.front().reach();
        toggle("view.vista_open_banks",false);
        require(!scene.vistas_.front().openBanks && scene.vistas_.front().reach()==CanyonVista::Reach &&
                scene.vistas_.front().halfWidth()==CanyonVista::Width,"old vista shape not restored");
        toggle("view.vista_open_banks",true);
        require(scene.vistas_.front().openBanks && scene.vistas_.front().reach()==initialReach &&
                distance(sim.player.position,initialPosition)==0 && scene.vistaShadows_[0].depth.id &&
                scene.creeks_[0].details.vertexCount,"wider banks lost the player, shadow or creek");
        auto atHearth=[&]{
            BeginDrawing();
            renderer->drawWorld(sim,camera,false,0,0,0,false,0,1.25);
            EndDrawing();
        };
        for(const auto scale:{VistaScale::Intimate,VistaScale::Expansive,VistaScale::Original}) {
            profile.setValue("view.vista_scale",int(scale));
            game->applyOverrides(profile,game->overrideEditRevision());
            draw();
            const auto &site=scene.vistas_.front();
            // The broad cut would expose the sand plane beside room 6 on seed 10.
            const auto expected=scale==VistaScale::Expansive ? VistaScale::Original : scale;
            require(game->run.get()==&sim && sim.arena.canyon==terrain && site.scale==expected &&
                    distance(site.lip,initialLip)==0 && scene.vistaLife().axle &&
                    !scene.vistaLife().horses.empty() && scene.vistaShadows_[0].depth.id &&
                    scene.creeks_[0].details.vertexCount,"rescaled valley lost scenery or changed the floor");
        }
        toggle("view.vista_windmill",false);
        require(!scene.windRotor_.vertexCount && !scene.vistaLife().axle &&
                !scene.vistaLife().horses.empty(),"windmill switch disturbed the horses");
        toggle("view.vista_windmill",true);
        toggle("view.vista_horses",false);
        require(scene.windRotor_.vertexCount && scene.vistaLife().horses.empty(),"horse switch disturbed the mill");
        profile.setValue("view.vista_ranch",0);
        toggle("view.vista_cabin",true);
        require(!scene.windRotor_.vertexCount && scene.vistaLife().chimney && scene.vistaLife().fire,
                "cabin missing its hearth or flue");
        atHearth();
        const auto &effects=renderer->missionEffects_;
        const auto lights=effects.lights();
        const auto smoke=effects.count("smoke"),flames=effects.count("flame");
        toggle("view.vista_campfire",false);
        atHearth();
        require(!scene.vistaLife().fire && scene.vistaLife().chimney &&
                effects.count("flame")<flames && effects.count("smoke")<smoke,
                "campfire effects remained or chimney disappeared");
        toggle("view.vista_campfire",true);
        toggle("view.vista_chimney",false);
        atHearth();
        require(scene.vistaLife().fire && !scene.vistaLife().chimney &&
                effects.count("flame")==flames && effects.count("smoke")<smoke,
                "chimney switch disturbed the campfire");
        require(lights.size()==effects.lights().size(),"scenic fire used a gameplay light");
        for(size_t i=0;i<lights.size();++i)
            require(distance(lights[i].position,effects.lights()[i].position)==0 &&
                    distance(lights[i].color,effects.lights()[i].color)==0 &&
                    lights[i].range==effects.lights()[i].range,"gameplay fire light changed");
        profile.setValue("view.vista_cabin",0);
        profile.setValue("view.vista_eagle",0);
        profile.setValue("view.vista_ranch",0);
        profile.setValue("view.vista_mine",1);
        game->applyOverrides(profile,game->overrideEditRevision());
        draw();
        require(!scene.vistaLife().fire && !scene.vistaLife().chimney && !scene.eagleSite() && scene.hasVista() && scene.vistas_.front().kind==VistaKind::Mine &&
                !scene.creeks_[0].details.vertexCount,"live dry scene retained water or wildlife");
        toggle("view.vista_ridges",true);
        require(scene.vistas_.front().ridges && scene.vistaShadows_[0].depth.id &&
                !scene.creeks_[0].details.vertexCount,"live sandstone changed a dry vista");
        profile.setValue("view.vista_mine",0);
        game->applyOverrides(profile,game->overrideEditRevision());
        draw();
        require(!scene.hasVista() && !scene.vistaShadows_[0].id && !scene.creeks_[0].details.vertexCount,
                "empty landscape selection left a vista behind");
        profile.setValue("view.open_vistas",0);
        game->applyOverrides(profile,game->overrideEditRevision());
        draw();
        require(!scene.hasVista() && !scene.vistaShadows_[0].id,"stale landscape depth after disabling");
        require(!scene.creeks_[0].details.vertexCount && scene.creeks_[0].course.empty(),"stale creek after disabling");

        // The large-room preset gives two eligible valleys. Aim at each and
        // exercise its own water mesh and fixed landscape shadow.
        game=std::make_unique<Game>(directory/"large"/"vista.save");
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->balanceDraft.roomSizeScale=1.5f;
        game->balanceDraft.roomMinHalfTiles=game->balanceDraft.roomMaxHalfTiles=10;
        game->rememberBalancePreset();
        game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game->seedText="5";
        game->enableCanyonExpedition(true,60);
        profile=game->currentOverrides();
        profile.setValue("view.open_vistas",1);
        profile.setValue("view.vista_join",0);
        for(auto id:{"view.vista_cabin","view.vista_canyon","view.vista_mine"})profile.setValue(id,0);
        game->applyOverrides(profile,game->overrideEditRevision());
        game->updateCamera(10);
        draw();
        require(scene.vistas_.size()==2 && scene.vistaShadows_[0].depth.id && scene.vistaShadows_[1].depth.id &&
                scene.vistaShadows_[0].depth.id!=scene.vistaShadows_[1].depth.id,"missing independent landscape shadows");
        for(size_t i=0;i<2;++i) {
            camera.target=game->run->player.position=scene.vistas_[i].world({0,.85f,-2.5f});
            camera.position=add(camera.target,eye);
            BeginDrawing();
            renderer->drawWorld(*game->run,camera,false,0,0,0,false,0,2.+i);
            EndDrawing();
            require(scene.creeks_[i].details.vertexCount && scene.creeks_[i].time==2.+i,"second stream did not animate");
        }
        const auto openings=scene.vistas_;
        const auto terrainBefore=game->run->arena.canyon;
        const int threshold=CanyonVista::floorRoll(game->run->arena.visualSeed);
        profile.setValue("view.vista_chance",threshold-1);
        game->applyOverrides(profile,game->overrideEditRevision());
        draw();
        require(game->run->arena.canyon==terrainBefore && !scene.hasVista() && !scene.eagleSite() &&
                !scene.windRotor_.vertexCount && scene.vistaLife().horses.empty(),
                "closing a floor left scenic actors or replaced the map");
        for(size_t i=0;i<2;++i)
            require(!scene.vistaShadows_[i].id && !scene.creeks_[i].details.vertexCount &&
                    scene.creeks_[i].course.empty(),"closing a floor left a shadow or stream");
        profile.setValue("view.vista_chance",threshold);
        game->applyOverrides(profile,game->overrideEditRevision());
        draw();
        require(game->run->arena.canyon==terrainBefore && scene.vistas_.size()==openings.size(),
                "restoring chance changed the floor");
        for(size_t i=0;i<openings.size();++i)
            require(scene.vistas_[i].kind==openings[i].kind && distance(scene.vistas_[i].lip,openings[i].lip)==0 &&
                    scene.vistaShadows_[i].id && scene.creeks_[i].details.vertexCount,
                    "restoring chance rerolled the view or lost a shadow or stream");
        profile.setValue("view.vista_limit",1);
        game->applyOverrides(profile,game->overrideEditRevision());
        draw();
        require(scene.vistas_.size()==1 && !scene.vistaShadows_[1].depth.id && !scene.creeks_[1].details.vertexCount,
                "reducing the limit retained the second vista");
        renderer->unload();
    }
    static void surveyWater(const Renderer &renderer) {
        using junction::require;
        const auto &water=renderer.westernScene_.water_;
        require(water.ready() && water.shader().id && water.shader().id!=rlGetShaderIdDefault(),
                "survey water shader did not link");
        require(GetShaderLocation(water.shader(),"riverTime")==-1,"survey water depends on desktop time");
    }
    static void riverMotion(Game &game,Renderer &renderer) {
        using junction::require;
        const auto &scene=renderer.westernScene_;
        const auto &motion=scene.riverMotion_;
        const auto &batch=scene.riverDetails_;
        const auto time=game.canyonSceneTime;
        const auto camera=game.camera;
        auto draw=[&](double t) {
            game.canyonSceneTime=t;
            BeginDrawing();
            renderer.draw(game);
            EndDrawing();
            surveyWater(renderer);
            require(batch.vertexCount>0 && scene.riverTime_==t,"river batch follows scene time");
            return std::vector<float>(batch.vertices,batch.vertices+3*batch.vertexCount);
        };
        const auto initial=draw(0);
        require(!motion.glints.empty() && motion.streaks.size()==11 && motion.foam.size()==44,
                "river, eleven falling streaks and forty-four foam stones");
        const auto &field=scene.canyonAppearance_->surface;
        const auto &ford=*scene.canyonAppearance_->ford;
        const auto span=field.river.back().along;
        const auto source=field.riverSample(ford.fall).along,bridge=field.riverSample(ford.centre).along;
        size_t pale=0;
        for(const auto &g:motion.glints) {
            pale+=g.color.r==0x9b;
            require(g.speed()>0 && (std::abs(g.z)<3.8f || g.speed()<1.42f),"bank speed");
            const auto wrap=(span-double(g.start))/g.speed();
            require(g.extent(wrap,g.offset(wrap,span),span)<.0001f,"smooth highlight wrap");
        }
        require(std::abs(double(pale)/motion.glints.size()-.2)<.02,"mint highlight ratio");
        require(motion.reverse ? source>bridge : source<=bridge,"flow from inlet towards bridge");
        const auto moved=draw(.25);
        const auto endGlints=18*motion.glints.size(),endFalls=endGlints+18*motion.streaks.size();
        require(moved.size()==initial.size() && moved.size()>endFalls,"stable mesh topology");
        auto changed=[&](size_t a,size_t b){
            return !std::equal(initial.begin()+a,initial.begin()+b,moved.begin()+a);
        };
        require(changed(0,endGlints) && changed(endGlints,endFalls) && changed(endFalls,moved.size()),
                "current, falling streaks and foam all move");
        const auto shift=Vector3{1,0,-1};
        game.camera.position=add(camera.position,shift);
        game.camera.target=add(camera.target,shift);
        const auto shifted=draw(0);
        size_t shared=0;
        for(size_t i=0;i<endGlints;i+=18) {
            if(initial[i+1]==0 || shifted[i+1]==0)continue; // Outside one of the two views.
            require(std::equal(initial.begin()+i,initial.begin()+i+18,shifted.begin()+i),
                    "world positions independent of camera and previous time");
            ++shared;
        }
        require(shared>20 && std::equal(initial.begin()+endGlints,initial.end(),shifted.begin()+endGlints),
                "camera retains the visible reach, streaks and foam");
        game.camera=camera;
        game.canyonSceneTime=time;
        std::cout<<"PASS river motion "<<motion.glints.size()<<" glints, "<<pale<<" mint, "
                 <<batch.triangleCount<<" triangles in one batch, reverse="<<motion.reverse<<'\n';
    }
    // Independently project the top of each source board onto X. A ray
    // through the gap can strike a tilted end face far below the walking
    // surface. Only the upper board faces count as support.
    static bool deckTop(const C &crossing,float x) {
        for(int i=0;i<30;++i) {
            const float u=float(-6.3+(i+.5)*.42);
            const float slope=std::atan2(crossing.deck(u+.19f)-crossing.deck(u-.19f),.38f);
            if(std::abs(x-u+.095f*std::sin(slope))<=.2045f*std::cos(slope))return true;
        }
        return false;
    }
    static void deckMembers(const Path &out,const C &crossing,const crossingArt::Parts &parts,uint32_t seed) {
        using junction::require;
        using M=crossingArt::Member;
        std::ofstream record;
        if(!out.empty()) {
            record.open(out/("bridge-"+std::to_string(seed)+".tsv"));
            record<<std::setprecision(10)<<seed<<'\t'<<crossing.height(C::West)<<'\t'<<crossing.height(C::East)<<'\n';
        }
        std::array<int,6> counts{};
        size_t index=0;
        crossingArt::layoutDeck(crossing,seed,[&](M kind,Color color,Vector3 centre,Vector3 size,float angle) {
            ++counts.at(size_t(kind));
            const size_t triangles=kind==M::Bolt?13:kind==M::Plank?20:12;
            const auto begin=index;
            float left=1e6f,right=-1e6f,top=-1e6f,bottom=1e6f,front=-1e6f,back=1e6f;
            for(;index<begin+triangles;++index) {
                const auto &f=parts.deck.triangles.at(index);
                require(ColorToInt(parts.deck.colors.at(index))==ColorToInt(color),"deck paint");
                for(auto p:f) {
                    const auto d=sub(p,centre);
                    const float x=d.x*std::cos(angle)+d.y*std::sin(angle);
                    const float y=d.y*std::cos(angle)-d.x*std::sin(angle);
                    left=std::min(left,x);right=std::max(right,x);
                    top=std::max(top,y);bottom=std::min(bottom,y);
                    front=std::max(front,d.z);back=std::min(back,d.z);
                }
            }
            const float error=std::max({std::abs(left+size.x/2),std::abs(right-size.x/2),
                std::abs(bottom+size.y/2),std::abs(top-size.y/2),
                std::abs(back+size.z/2),std::abs(front-size.z/2)});
            require(error<.00005f,"deck component dimensions "+std::to_string(error));
            if(!out.empty())record<<int(kind)<<'\t'<<(unsigned(ColorToInt(color))>>8)<<'\t'
                <<centre.x<<'\t'<<centre.y<<'\t'<<centre.z<<'\t'
                <<size.x<<'\t'<<size.y<<'\t'<<size.z<<'\t'<<angle<<'\n';
        });
        require(index==parts.deck.triangles.size()&&counts==std::array<int,6>{30,60,14,14,36,12},
                "board, bolt, post, collar, rail and brace counts");
        if(!out.empty())require(record.good(),"deck manifest");
    }
    static void boards(const Path &out) {
        using junction::require;
        for(uint32_t seed:{42,72,255}) {
            const auto plan=canyonPlan::generate(seed,15,FloorDimensions{});
            C crossing;
            crossing.build(seed,&plan);
            const auto parts=crossingArt::load(sourceAssetDirectory()/"western/crossing.mesh",crossing,seed);
            deckMembers(out,crossing,parts,seed);
            auto scan=[&](const C::Section &part,const char *label,int count,float tolerance,auto at) {
                int seams=0,missing=0;
                const bool deck=&part==&parts.deck;
                float low=0,high=0;
                for(int lane=-2;lane<=2;++lane) for(int i=0;i<=count;++i) {
                    const auto p=at(.45f*lane,float(i)/float(count));
                    auto support=[&](Vector3 q) {
                        const Ray ray{{q.x,8,q.z},{0,-1,0}};
                        float y=-100;
                        for(const auto &f:part.triangles) {
                            auto hit=GetRayCollisionTriangle(ray,f[0],f[1],f[2]);
                            if(!hit.hit)continue;
                            if(deck && (std::abs(hit.normal.y)<.9f ||
                               Vector3CrossProduct(sub(f[1],f[0]),sub(f[2],f[0])).y<=0))continue;
                            y=std::max(y,hit.point.y);
                        }
                        return y;
                    };
                    float y=support(p);
                    if(deck)require((y> -5)==deckTop(crossing,p.x),
                        "expected deck face or exact board gap at "+std::to_string(p.x));
                    // Thin seams between individual treads are intentional.
                    // A boot needs a board on at least one side within .02.
                    if(y< -5) {
                        ++seams;
                        for(int delta:{1,-1}) {
                            if(i+delta<0 || i+delta>count)continue;
                            y=support(at(.45f*lane,float(i+delta)/float(count)));
                            if(y> -5) break;
                        }
                    }
                    if(y< -5) { ++missing; continue; }
                    const auto floor=crossing.floor(add(p,{0,.85f,0}),0);
                    require(bool(floor),"walkable surface in "+std::string(label));
                    low=std::min(low,y-*floor);
                    high=std::max(high,y-*floor);
                }
                std::cout<<seed<<' '<<label<<" probes="<<5*(count+1)<<" seams="<<seams<<" gaps="<<missing
                         <<" min="<<low<<" max="<<high<<std::endl;
                require(missing==0 && (deck?seams>0:seams<=60) && std::max(-low,high)<tolerance,std::string(label)+" board support");
            };
            scan(parts.deck,"bridge",600,.02f,[&](float lane,float t){return Vector3{12*t-6,3,lane};});
            scan(parts.stairs,"stairs",290,.23f,[&](float lane,float t){return Vector3{-C::Offset+lane,0,-C::Foot+C::Run*t};});
            scan(parts.chute,"chute",290,.15f,[&](float lane,float t){return Vector3{C::Offset+lane,0,C::Ledge+C::Run*t};});
            for(const auto &r:crossing.rises)
                for(int side=0;side<r.stairCount();++side)scan(canyonSlope::build(r,side).mesh,r.name(),300,.05f,[&](float lane,float t){
                    return r.stairWorld(side,lane,0,r.lip()+C::Rise::Run*t);
                });
        }
    }
    // Isolate linear sprite blending from the lamp model and dust. A covered
    // lamp must contribute nothing, even through the surrounding bloom taps.
    static void checkLanterns(Renderer &renderer,const Camera3D &cam) {
        const CanyonClipPlanes clipPlanes(true);
        using junction::require;
        const auto p=cam.target;
        const CanyonLantern lamp{p,.78f};
        const CanyonLantern pair[]{lamp,lamp};
        const auto glow=renderer.missionEffects_.canyonGlow();
        const auto &sun=renderer.westernScene_.lighting();
        const auto climate=CanyonLight::at(p);
        auto &post=renderer.postProcess_;
        auto capture=[&](size_t n,bool covered) {
            BeginDrawing();
            post.begin({42,32,28,255},distance(cam.position,p),false,VisualStyle::Original,true);
            BeginMode3D(cam);
            post.sandstorm(0,0);
            post.basinLight(sun.texture(),sun.shadowMatrix(),climate.sun);
            if(covered)DrawCube(p,5,5,5,{42,32,28,255});
            if(n)require(post.drawLanterns({pair,n},glow,climate.fog),"linear light pass unavailable");
            EndMode3D();
            post.end();
            Image image=LoadImageFromScreen();
            const auto pixels=static_cast<const unsigned char *>(image.data);
            const int bytes=GetPixelDataSize(image.width,image.height,image.format);
            require(image.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 && bytes>0,"lantern pixels");
            std::vector<unsigned char> data(pixels,pixels+bytes);
            UnloadImage(image);
            EndDrawing();
            return data;
        };
        const auto dark=capture(0,false),one=capture(1,false),two=capture(2,false);
        require(dark==capture(0,false) && one==capture(1,false),"lantern frame state leaked");
        require(capture(0,true)==capture(2,true),"lantern visible through opaque cover");
        int lit=0,brighter=0;
        for(size_t i=0;i<dark.size();i+=4) {
            if(one[i]>dark[i]+2)++lit;
            if(two[i]>one[i]+2)++brighter;
        }
        require(lit>100 && brighter>100 && lit<10000,"additive lantern footprint");
        std::cout<<"PASS lanterns "<<lit<<" lit pixels, "<<brighter<<" additive, opaque cover and reset"<<std::endl;
    }
    static void checkOpacity() {
        using junction::require;
        const auto src=withPlayerOcclusion("#version 330\nout vec4 color; void main(){color=playerOcclusionSurface(vec3(0.),vec4(1.));}");
        auto shader=LoadShaderFromMemory(nullptr,src.c_str());
        PlayerOcclusion fade;
        fade.enabled=true;
        for(auto alpha:{1.f,.19f,.22f}) {
            BeginDrawing();
            ClearBackground(BLACK);
            fade.bind(shader,alpha!=1,alpha==.19f);
            BeginShaderMode(shader);
            DrawRectangle(0,0,64,64,WHITE);
            EndShaderMode();
            Image pixels=LoadImageFromScreen();
            const auto result=GetImageColor(pixels,32,32);
            UnloadImage(pixels);
            EndDrawing();
            require(std::abs(result.r-alpha*255)<=1,"GLSL compositing alpha "+std::to_string(result.r));
        }
        UnloadShader(shader);
    }
    static std::pair<float,float> bounds(const PlayerModel &actor) {
        float low=1e6f,high=-1e6f;
        for(int j=0;j<actor.model_.meshCount;++j) {
            const auto &m=actor.model_.meshes[j];
            const auto *v=m.animVertices?m.animVertices:m.vertices;
            for(int i=0;i<m.vertexCount;++i) {
                float y=v[3*i+1]*actor.scale_+actor.floorOffset_;
                low=std::min(y,low);
                high=std::max(y,high);
            }
        }
        return {high-low,low};
    }
    static void animations(Simulation &sim,PlayerModel &actor) {
        using junction::require;
        PlayerModel normal;
        for(int frame=0;frame<145;++frame) {
            auto &p=sim.player;
            sim.stats.duration=frame/60.f;
            p.velocity={frame<10?0.f:frame<40?2.f:5.f,0,0};
            p.shootPose=frame>=46 && frame<80?.3f:0;
            p.dodge=frame>=85 && frame<109?.3f:0;
            p.dodgeMoving=true;
            sim.dead=frame>=110;
            normal.update(p,sim.stats.duration,&sim,sim.dead,0.f);
            actor.update(sim);
            if(!frame) {
                auto [height,sole]=bounds(normal);
                require(std::abs(height-2.03382f)<.0001f && std::abs(sole-.028142f)<.0001f,"unchanged native player fit");
            }
            require(normal.animation()==actor.animation() && normal.firingBlend()==actor.firingBlend() &&
                    normal.pose().size()==actor.pose().size() && !actor.pose().empty(),"unchanged animation");
            for(size_t i=0;i<actor.pose().size();++i) {
                const auto &a=actor.pose()[i],&b=normal.pose()[i];
                require(distance(a.translation,b.translation)<.00001f && distance(a.scale,b.scale)<.00001f &&
                        QuaternionEquals(a.rotation,b.rotation),"bone poses match");
            }
            if(frame==60)require(actor.animation()==PlayerAnimation::Run && actor.firingBlend()>.5f,"moving shot");
            if(frame==98)require(actor.animation()==PlayerAnimation::DodgeSlide,"slide");
            if(frame==125)require(actor.animation()==PlayerAnimation::Death,"death");
        }
        actor.update(sim.player,0,nullptr);
        require(actor.scale_==normal.scale_ && actor.floorOffset_==normal.floorOffset_,"return to ordinary fit");
    }
    static void approachVisibility(Game &game,Renderer &renderer,const Path &out) {
        using junction::require;
        using Chunk=WesternScene::TerrainChunk;
        using A=Chunk::Approach;
        auto &sim=*game.run;
        auto &scene=renderer.westernScene_;
        const auto &crossing=*sim.arena.canyon->basin()->crossing;
        const auto parts=crossingArt::load(sourceAssetDirectory()/"western/crossing.mesh",crossing,sim.arena.visualSeed);
        std::vector<const Chunk*> pieces;
        const Chunk *deck=nullptr;
        for(const auto &chunk:scene.terrainChunks()) {
            if(chunk.approach==A::Surface || chunk.approach==A::Guard)pieces.push_back(&chunk);
            if(chunk.deck)deck=&chunk;
        }
        // Temple Pass has a second incline at its west exit. Check each
        // generated side in upload order before the two guarded timber runs.
        std::vector<std::pair<const C::Rise*,int>> slopes;
        for(const auto &rise:crossing.rises)
            for(int side=0;side<rise.stairCount();++side)slopes.emplace_back(&rise,side);
        const int count=int(slopes.size());
        require(pieces.size()==slopes.size()+6 && deck,"slope surfaces, stairs, chute and trestle");
        const auto &asset=scene.assets_[size_t(WesternAsset::RockA)];
        const auto rocks=crossingArt::fordRock(scene.model_,asset.firstMesh,asset.meshCount,asset.bounds);
        game.updateCamera(10);
        const auto eye=sub(game.camera.position,game.camera.target);
        require(crossingArt::referenceAngle(game.camera),"reference stair camera");
        auto observe=[&](Vector3 p,int turn,float span) {
            auto cam=game.camera;
            cam.target=p;
            cam.position=add(p,rotateY(eye,turn*Pi*.5f));
            cam.fovy=span;
            scene.setPlayerOcclusion(cam,p);
            scene.updateTerrainOcclusion();
            return cam;
        };
        int samples=0,guards=0,triangles=0,former=0;
        std::ofstream trace;
        if(!out.empty()) {
            trace.open(out/"visibility.tsv");
            trace<<"flight\tturn\tspan\tlane\tfraction\tx\ty\tz\tboards\tleft\tright\n"<<std::setprecision(9);
        }
        for(int i=0;i<count+2;++i) {
            const auto *rise=i<count?slopes[i].first:nullptr;
            const int side=rise?slopes[i].second:0;
            const bool chute=i==count+1;
            const int index=rise?i:count+(i-count)*3;
            const auto &floor=*pieces.at(index);
            const auto *left=rise?nullptr:pieces[index+1],*right=rise?nullptr:pieces[index+2];
            require(floor.approach==A::Surface && (rise?floor.sandstone:
                    left->approach==A::Guard && right->approach==A::Guard),"surface and timber rail grouping");
            // Compare all uploaded triangles including scatter and separated rails.
            const auto whole=rise?canyonSlope::build(*rise,side,rocks).mesh:chute?parts.chute:parts.stairs;
            size_t face=0;
            for(const auto *piece:{&floor,left,right}) {
                if(!piece)continue;
                const auto &mesh=piece->mesh;
                for(int v=0;v<mesh.vertexCount;++v) {
                    const auto *p=mesh.vertices+v*3;
                    const auto *c=mesh.colors+v*4;
                    const auto t=whole.colors.at(face);
                    require(distance({p[0],p[1],p[2]},whole.triangles.at(face)[v%3])==0 &&
                            c[0]==t.r && c[1]==t.g && c[2]==t.b,"changed stair vertices or paint");
                    if(v%3==2)++face;
                }
            }
            require(face==whole.triangles.size(),"missing stair fittings");
            triangles+=int(face);
            const float edge=rise?C::Rise::HalfWidth:1.6f;
            const float height=rise?rise->profile.height:crossing.height(chute?C::East:C::West);
            for(int turn=0;turn<4;++turn)for(float span:{15.f,21.6f,30.f})
                for(int lane:{-1,0,1})for(float t:{.08f,.25f,.5f,.75f,.92f}) {
                    const float x=lane*(edge-.48f),y=.85f+height*t;
                    const float z=C::Foot-C::Run*t;
                    const auto p=rise?rise->stairWorld(side,x,y,rise->foot()-C::Rise::Run*t):
                        Vector3{(chute?C::Offset:-C::Offset)+x,y,chute?z:-z};
                    const auto cam=observe(p,turn,span);
                    require(!floor.faded && !deck->faded,"standing on transparent steps or unrelated span");
                    if(!rise && turn==0) {
                        require(!left->faded && !right->faded,"guard faded at reference angle");
                        PlayerOcclusion rays;
                        rays.set(cam,p);
                        if(rays.blocks(left->mesh,MatrixIdentity()) || rays.blocks(right->mesh,MatrixIdentity()))++former;
                    } else if(!rise) {
                        require(!(left->faded && right->faded),"both sides vanished");
                        guards+=left->faded || right->faded;
                    }
                    if(trace.is_open())trace<<i<<'\t'<<turn<<'\t'<<span<<'\t'<<lane<<'\t'<<t<<'\t'
                        <<p.x<<'\t'<<p.y<<'\t'<<p.z<<'\t'<<floor.faded<<'\t'<<(left && left->faded)<<'\t'<<(right && right->faded)<<'\n';
                    ++samples;
                }
        }
        require(guards>0 && former>0,"stair camera sweep missed obstructing rails");
        const auto &lamp=scene.assets_[size_t(WesternAsset::Lantern)];
        int glass=0;
        for(int j=lamp.firstMesh;j<lamp.firstMesh+lamp.meshCount;++j)
            glass+=scene.model_.materials[scene.model_.meshMaterial[j]].maps[MATERIAL_MAP_ALBEDO].color.a<255;
        require(lamp.meshCount==2 && glass==1,"one glass and one housing mesh in Western lantern");
        auto checkLamps=[&](bool faded) {
            require(scene.deckLamps_.size()==(faded?4u:0u),"only deck lamps in the span layer");
            for(float x:{-6.f,6.f})for(float z:{-1.56f,1.56f}) {
                auto atPost=[&](const Matrix &m) {
                    return std::abs(m.m12-x)<.001f && std::abs(m.m14-z)<.001f;
                };
                require(std::count_if(scene.deckLamps_.begin(),scene.deckLamps_.end(),atPost)==int(faded) &&
                        std::count_if(scene.litLamps_.begin(),scene.litLamps_.end(),atPost)==int(!faded),
                        "every post must have exactly one lamp in the same layer as its boards");
            }
        };
        int roads=0;
        for(int turn=0;turn<4;++turn)for(float span:{15.f,21.6f,30.f}) {
            observe({0,.85f+crossing.deck(0),0},turn,span);
            scene.updateDrawState({0,.85f+crossing.deck(0),0});
            require(!deck->faded,"deck faded from above");
            checkLamps(false);
            observe({0,.85f,0},turn,span);
            scene.updateDrawState({0,.85f,0});
            require(deck->faded,"bridge hides road");
            checkLamps(true);
            ++roads;
        }
        std::cout<<"PASS four Synty lamp housings and glass cores in "<<roads<<" deck/road pairs"<<std::endl;
        scene.setPlayerOcclusion(game.camera,sim.player.position);
        scene.updateTerrainOcclusion();
        std::cout<<"PASS stair visibility "<<samples<<" views, "<<triangles<<" triangles, "<<former
                 <<" reference rail hits, "<<guards<<" rotated fades, "<<roads<<" deck/road pairs"<<std::endl;
    }
    // Inspect the uploaded chunks and live instances on a generated floor.
    // Relative coordinates let the source use its own room centres.
    static void landmarks(const Path &directory,const Path &out,Renderer &renderer) {
        using junction::require;
        Game game(directory/"landmarks.save");
        game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game.rememberBalancePreset();
        game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game.seedText="42";
        game.enableExhibition(true,0,true,true,true);
        auto profile=game.currentOverrides();
        profile.setValue("canyon.rooms",15);
        game.applyOverrides(profile,game.overrideEditRevision());
        auto &sim=*game.run;
        const auto &crossing=*sim.arena.canyon->basin()->crossing;
        require(crossing.rises.size()==3,"all three lookout orientations");
        auto &scene=renderer.westernScene_;
        scene.setVegetationDensity(250);
        scene.prepare(sim.arena);
        approachVisibility(game,renderer,out);
        std::ofstream record,unused;
        if(!out.empty()) {
            record.open(out/"landmarks.tsv");
            record<<std::setprecision(10);
        }
        CanyonCliffCapture::verifyDressing(scene,sim.arena,unused);
        const auto density=scene.vegetationCount();
        scene.setVegetationDensity(0);
        require(scene.vegetationCount()==0,"landmark plants respect zero density");
        scene.setVegetationDensity(250);
        require(scene.vegetationCount()==density,"restore landmark plants");
        CanyonCliffCapture::verifyDressing(scene,sim.arena,unused);
        const auto &river=sim.arena.canyon->basin()->ford;
        const auto &lamps=scene.crossingLanterns();
        require(river && lamps.size()==18,"fourteen lookout and trestle lamps plus four river lamps");
        for(float x:{-2.35f,2.35f})for(float z:{-4.f,4.f}) {
            const auto post=add(river->at(x,z*(river->halfSpan/4.82f)),{0,1.46f,0});
            require(std::count_if(lamps.begin(),lamps.end(),[&](const CanyonLantern &lamp){
                return distance(lamp.center,post)<.0001f && lamp.size==.8f;
            })==1,"river post lamp");
        }
        for(int id=16;id<=20;++id) {
            const C::Rise *rise=id<19?&crossing.rises.at(size_t(id-16)):nullptr;
            const int room=rise?rise->room:id==19?C::West:C::East;
            const float floor=rise?rise->profile.height:crossing.height(room);
            const auto base=rise?rise->world(0,floor,0):Vector3{room==C::West?-C::Offset:C::Offset,floor,0};
            const auto local=[&](Vector3 p) {
                return rise?sub(rise->local(p),{0,floor,0}):sub(p,base);
            };
            auto log=[&](const char *name,int rgb,Vector3 centre,Vector3 size) {
                if(!out.empty())record<<id<<'\t'<<name<<'\t'<<rgb<<'\t'<<centre.x<<'\t'<<centre.y<<'\t'
                    <<centre.z<<'\t'<<size.x<<'\t'<<size.y<<'\t'<<size.z<<'\n';
            };
            int flags=0,rails=0;
            for(const auto &chunk:scene.terrainChunks()) {
                const auto &mesh=chunk.mesh;
                if(!chunk.elevated || chunk.sandstone || chunk.deck)continue;
                const auto centre=local(mul(add(chunk.bounds.min,chunk.bounds.max),.5f));
                if(std::abs(centre.x)>10 || std::abs(centre.z)>7)continue;
                auto part=[&](const char *name,int first,int count,int color) {
                    Vector3 lo{999,999,999},hi{-999,-999,-999};
                    for(int i=first*3;i<(first+count)*3;++i) {
                        auto v=mesh.vertices+3*i;
                        const auto p=local({v[0],v[1],v[2]});
                        const auto c=mesh.colors+4*i;
                        require((c[0]*65536+c[1]*256+c[2])==color,"plateau colour");
                        lo=Vector3Min(lo,p);hi=Vector3Max(hi,p);
                    }
                    log(name,color,mul(add(lo,hi),.5f),sub(hi,lo));
                };
                if(mesh.triangleCount==(rise?196:184)) {
                    part("mast",0,48,0x663425);
                    part("flag",48,136,rise?0xcd2318:0xdc2316);
                    if(rise)part("badge",184,12,0xffb52b);
                    ++flags;
                } else if(!rise && mesh.triangleCount==156) {
                    for(int j=0;j<13;++j)part(j%3?"rail":"post",12*j,12,j%3?0xbc7037:0x663425);
                    ++rails;
                }
            }
            require(flags==(id!=20) && rails==(id>=19),"flags and fences at "+std::to_string(id));
            if(rise) {
                int lights=0,carts=0,barrels=0,loads=0;
                for(const auto &lamp:scene.crossingLanterns()) {
                    if(planarDistance(base,lamp.center)>14)continue;
                    ++lights;
                    for(auto s:lamp.sprites())
                        log("glow",0,local({s.x,s.y,s.z}),{s.w,0,0});
                }
                require(lights==(id==18?4:3),"stair and prop lanterns");
                for(const auto &p:scene.placements())if(p.decorationRoom==room) {
                    const auto mid=local(mul(add(p.bounds.min,p.bounds.max),.5f));
                    const auto size=sub(p.bounds.max,p.bounds.min);
                    if(p.asset==WesternAsset::WaterTower)log("tower",0,mid,size);
                    if(!rise->turn())continue;
                    if(p.asset==WesternAsset::Cart) {
                        const float angle=p.yaw-Pi*.5f;
                        const auto dir=rotateY({0,0,1},angle);
                        const auto pivot=sub(horizontal(mid),mul(dir,.56f*p.naturalScale));
                        require(size.y>1.7f && std::abs(angle-.65f)<1e-5f,"wagon scale and yaw");
                        log("cart",0,pivot,dir);
                        ++carts;
                    }
                    if(p.asset==WesternAsset::Barrel && mid.z<-3 && mid.x>1) {
                        log("barrel",0,mid,size);
                        ++barrels;
                    }
                    if((p.asset==WesternAsset::Barrel || p.asset==WesternAsset::Crate) && mid.y>1) {
                        require(std::abs(p.bounds.min.y-floor-1.0416f)<.0001f,"cargo supported by cart");
                        log(p.asset==WesternAsset::Barrel?"load-barrel":"load-crate",0,horizontal(mid),{});
                        ++loads;
                    }
                }
                if(rise->turn())require(carts==1 && barrels==4 && loads==2,"loaded cart and four barrels");
            }
            if(!rise)for(const auto &p:scene.placements()) {
                if(p.decorationRoom!=room || p.bounds.max.y<floor+1)continue;
                const auto mid=local(mul(add(p.bounds.min,p.bounds.max),.5f));
                if(p.asset==WesternAsset::Barrel || p.asset==WesternAsset::Crate) {
                    log(p.asset==WesternAsset::Crate?"crate":"barrel",0,mid,sub(p.bounds.max,p.bounds.min));
                } else if(p.asset==WesternAsset::FlowerCactus && p.bounds.max.y>floor+3) {
                    log("cactus",0,{mid.x,0,mid.z},{0,p.bounds.max.y-p.bounds.min.y,0});
                }
            }
            if(out.empty())continue;
            sim.player.position=add(base,{0,.85f,0});
            sim.player.facing={0,0,1};
            sim.player.velocity={};
            game.updateCamera(10);
            const auto feet=GetWorldToScreen(base,game.camera);
            require(std::abs(feet.y-423.0241f)<.003f && std::abs(feet.x-640)<.003f,"landmark lens");
            log("lens",0,{feet.x,feet.y,floor},sub(game.camera.position,game.camera.target));
            BeginDrawing();
            renderer.draw(game);
            CanyonCliffCapture::frame(out/("site-"+std::to_string(id)+"-roughshod.png"));
        }
        if(!out.empty())require(record.good(),"landmark measurements");
        std::cout<<"PASS west and east cargo, two fences and four flags on five sites\n";

        // The landmark floor only exercises single-entry elevations. Cover
        // both inclines of the same elevated room on an ordinary expedition.
        auto pass=std::make_unique<Game>(directory/"pass-visibility.save");
        pass->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        pass->rememberBalancePreset();
        pass->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        pass->seedText="3";
        pass->enableCanyonExpedition(true);
        const auto &arena=pass->run->arena;
        const auto &rises=arena.canyon->basin()->crossing->rises;
        require(std::any_of(rises.begin(),rises.end(),[](const auto &rise){return rise.stairCount()==2;}),
                "missing two-sided Temple Pass");
        scene.prepare(arena);
        approachVisibility(*pass,renderer,{});
    }
    static void checkHat(Game &game,Renderer &renderer,const Path &out,Shader solid) {
        using junction::require;
        auto &actor=renderer.playerModel_;
        require(actor.model_.meshCount==1,"Western player mesh");
        const auto &m=actor.model_.meshes[0];
        require(m.texcoords && m.texcoords2 && m.indices,"player material streams");
        std::array<int,6> faces{};
        int coatFaces=0;
        for(int i=0;i<3*m.triangleCount;i+=3) {
            const auto coat=[&](int j) {
                const auto k=2*m.indices[i+j];
                return std::hypot(m.texcoords[k]-.30955023f,m.texcoords[k+1]-.65485513f)<.5f/2048;
            };
            require(coat(0)==coat(1) && coat(0)==coat(2),"uniform jacket swatch");
            if(coat(0)) {
                ++coatFaces;
                for(int j=0;j<3;++j) {
                    const auto y=m.vertices[3*m.indices[i+j]+1];
                    require(y>.84f && y<1.55f,"jacket excludes face, hat and boots");
                }
            }
            const auto part=[&](int j){return std::max(0.f,m.texcoords2[2*m.indices[i+j]]-1.f);};
            const float p=part(0);
            require(p==part(1) && p==part(2) && p>=0 && p<=5 && p==std::floor(p),"uniform hat facet");
            if(p)for(int j=0;j<3;++j)require(m.vertices[3*m.indices[i+j]+1]>1.65f,"hat only");
            ++faces[size_t(p)];
        }
        require(faces==std::array<int,6>{m.triangleCount-116,12,24,48,16,16},"felt, edge and hatband faces");
        require(coatFaces==570,"Western jacket triangle count");
        auto &sim=*game.run;
        const auto previous=sim.player;
        const auto camera=game.camera;
        const auto &crossing=*sim.arena.canyon->basin()->crossing;
        sim.player.position={-15,.85f+crossing.floor({-15,.85f,-9},0).value(),-9};
        game.updateCamera(10);
        // Settle the shadow and foreground passes after moving from the chute.
        BeginDrawing();
        renderer.drawContent(game);
        EndDrawing();
        std::vector<float> clear(2*m.vertexCount);
        auto render=[&](bool painted,const std::string &name) {
            actor.lastRun_=nullptr;
            UpdateMeshBuffer(m,RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD2,painted?m.texcoords2:clear.data(),
                             int(clear.size()*sizeof(float)),0);
            BeginDrawing();
            // Draw the full game beneath the wall-clock FPS readout.
            renderer.drawContent(game);
            rlDrawRenderBatchActive();
            Image image=LoadImageFromScreen();
            require(image.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 && image.width==1280 && image.height==800,
                    "hat visibility frame");
            if(!out.empty())require(ExportImage(image,(out/name).string().c_str()),"export hat turn");
            const auto *pixels=static_cast<const unsigned char *>(image.data);
            std::vector<unsigned char> data(pixels,pixels+image.width*image.height*4);
            UnloadImage(image);
            EndDrawing();
            return data;
        };
        for(int i=0;i<10;++i) {
            const float yaw=i%8*Pi*.25f;
            sim.player.facing={std::sin(yaw),0,std::cos(yaw)};
            sim.player.hurt=i==8?.1f:0;
            sim.dead=i==9;
            const auto name="turn-"+std::to_string(i);
            const auto old=render(false,name+"-plain.png");
            const auto now=render(true,name+"-trim.png");
            // Count cool pixels in the projected torso at this fixed lens.
            // The grey atlas can exceed blue minus red of 20 in shadow, but
            // never covers a sixth of this rectangle in the eight headings.
            int blue=0;
            for(int y=361;y<395;++y)for(int x=619;x<661;++x) {
                const auto *color=now.data()+4*(y*1280+x);
                if(color[2]-color[0]>20)++blue;
            }
            require(i<8 ? blue>42*34/6 : blue==0,"jacket visible only during ordinary play");
            std::cout<<"JACKET "<<i<<" cool pixels="<<blue<<'\n';
            if(!out.empty() && i<8) {
                BeginDrawing();
                ClearBackground(BLACK);
                BeginMode3D(game.camera);
                actor.draw(sim.player,true,solid);
                EndMode3D();
                CanyonCliffCapture::frame(out/(name+"-mask.png"));
            }
            const auto insideHat=[](size_t j) {
                const int x=int((j/4)%1280),y=int((j/4)/1280);
                return x>=600 && x<680 && y>310 && y<391;
            };
            int changed=0,background=0;
            for(size_t j=0;j<old.size();j+=4) {
                if(std::memcmp(&old[j],&now[j],4)==0)continue;
                if(insideHat(j))++changed;
                else ++background;
            }
            if(background) {
                junction::verifyBackground(old,now,[&](bool painted,int repeat){
                    const auto suffix=repeat?"-"+std::to_string(repeat):"";
                    return render(painted,name+(painted?"-trim":"-plain")+"-control"+suffix+".png");
                },insideHat);
                std::cout<<"CONTROL "<<i<<" transient background pixels="<<background<<'\n';
            }
            require(i<8 ? changed>100 : changed==0,"hat visible in eight headings, hurt and death unchanged");
            std::cout<<"HAT "<<i<<" changed="<<changed<<'\n';
        }
        sim.dead=false;
        sim.player=previous;
        game.camera=camera;
        actor.lastRun_=nullptr;
        std::cout<<"PASS 116 hat facets, eight headings and two unpainted states\n";
    }

    static void campPlayer(Game &game,Renderer &renderer,const Path &out,Shader solid) {
        using junction::require;
        auto &sim=*game.run;
        const auto player=sim.player;
        const auto camera=game.camera;
        const auto &camp=sim.arena.canyon->basin()->camp;
        require(camp && sim.room==C::South && game.canyonSceneTime==0,"camera at active camp");
        // Match the five distances used for the Western outlaw. The two
        // games place the entrance at different distances from the bridge.
        struct View { const char *name; float x,z; };
        const View views[]={{"fire-near",1.546456f,-.550511f},{"fire-side",.6f,1.8f},
                            {"fire-middle",3.2f,-.550511f},{"fire-edge",5.1f,-.550511f},
                            {"fire-far",7.5f,-.550511f}};
        std::ofstream record;
        if(!out.empty()) {
            record.open(out/"camp-player.json");
            record<<std::setprecision(10)<<"[\n";
        }
        for(const auto &v:views) {
            const auto feet=add(camp->ring,{v.x,0,v.z});
            sim.player.position=add(feet,{0,.85f,0});
            game.updateCamera(10);
            const auto pixel=GetWorldToScreen(feet,game.camera);
            require(crossingArt::referenceAngle(game.camera) && std::abs(game.camera.fovy-21.6f)<.00001f &&
                    std::abs(pixel.y-423.0241f)<.003f && std::abs(pixel.x-640)<.003f,"camp player lens");
            BeginDrawing();
            renderer.drawContent(game);
            if(out.empty())EndDrawing();
            else CanyonCliffCapture::frame(out/(std::string(v.name)+"-roughshod.png"));
            const auto lamp=renderer.westernScene_.lighting().campLight();
            require(lamp.w==15 && lamp.x==camp->ring.x && lamp.z==camp->ring.z,"player beside lit fire");
            if(out.empty())continue;
            BeginDrawing();
            ClearBackground(BLACK);
            BeginMode3D(game.camera);
            renderer.playerModel_.draw(sim.player,true,solid);
            EndMode3D();
            CanyonCliffCapture::frame(out/(std::string(v.name)+"-roughshod-mask.png"));
            if(&v!=views)record<<",\n";
            record<<"{\"name\":\""<<v.name<<"\",\"x\":"<<v.x<<",\"z\":"<<v.z
                  <<",\"floor\":"<<feet.y<<",\"feet\":["<<pixel.x<<','<<pixel.y<<"]}";
        }
        if(!out.empty()) {
            record<<"\n]\n";
            require(record.good(),"camp player manifest");
        }
        sim.player=player;
        game.camera=camera;
        std::cout<<"PASS 570 jacket faces and five player views beside the active campfire\n";
    }

    static void run(const Path &directory,const Path &out) {
        using junction::require;
        Game game(directory/"camera.save");
        game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game.rememberBalancePreset();
        game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game.seedText="42";
        game.enableExhibition(true,0,true,true);
        Renderer renderer;
        auto &sim=*game.run;
        auto &actor=renderer.playerModel_;
        const auto &crossing=*sim.arena.canyon->basin()->crossing;
        struct View { std::string name; float x,z; bool deck; };
        const View views[]={
            {"sun",0,6,false},
            {"road",-0.6,-2,false},
            {"stairs",-15,-9,false},
            {"deck",0,0,true},
            {"west",-15,-4,false},
            {"shade",2,-5,false},
            {"scrub",4,10,false},
            {"chute",15,9,false}
        };
        std::ofstream manifest;
        if(!out.empty()) {
            std::filesystem::create_directories(out);
            manifest.open(out/"camera.json");
            manifest<<std::setprecision(10)<<std::boolalpha<<"[\n";
        }
        const Shader solid=LoadShaderFromMemory(nullptr,"#version 330\nout vec4 color; void main(){color=vec4(1.);}");
        sim.player.facing={0,0,1};
        sim.player.velocity={};
        sim.stats.duration=0;
        float levelSole=0;
        for(const auto &v:views) {
            const float floor=crossing.floor({v.x,v.deck?4.f:.85f,v.z},0.f).value();
            sim.player.position={v.x,floor+.85f,v.z};
            game.updateCamera(10);
            const auto &cam=game.camera;
            const auto eye=sub(cam.position,cam.target);
            const auto feet=GetWorldToScreen({v.x,floor,v.z},cam);
            require(crossingArt::referenceAngle(cam)&&std::abs(cam.fovy-21.6f)<.00001f &&
                    std::abs(feet.y-423.0241f)<.003f && std::abs(feet.x-640)<.003f,"lens "+v.name);
            auto snapshot=[&]{
                const auto save=directory/"camera-state.save";
                saveCrossing(save,sim,game.balancePreset);
                std::ifstream bytes(save,std::ios::binary);
                return std::string(std::istreambuf_iterator<char>(bytes),{});
            };
            const auto before=snapshot();
            const auto previousNear=rlGetCullDistanceNear(),previousFar=rlGetCullDistanceFar();
            BeginDrawing();
            renderer.draw(game);
            if(!out.empty())CanyonCliffCapture::frame(out/(v.name+"-roughshod.png"));
            else EndDrawing();
            require(before==snapshot(),"rendering leaves simulation unchanged");
            require(rlGetCullDistanceNear()==previousNear && rlGetCullDistanceFar()==previousFar,
                    "play camera depth does not leak into atlas or menus");
            const auto &scene=renderer.westernScene_;
            const auto &surface=*scene.canyonAppearance_;
            require(scene.terrainSections_.size()==surface.triangles.size(),"one occlusion entry per contact triangle");
            if(v.name=="sun") {
                std::vector<int> owners(surface.shelves.size(),-1);
                for(size_t i=0;i<surface.triangles.size();++i) {
                    const auto &face=surface.triangles[i];
                    const int section=scene.terrainSections_[i];
                    if(!face.rock)require(section<0,"sand owns an occluding face");
                    if(!face.shelf || !face.rock)continue;
                    auto &owner=owners.at(face.shelf-1);
                    if(owner<0)owner=section;
                    require(section>=0 && section==owner && scene.terrain_.at(section).sandstone,
                            "first shelf children must fade together");
                }
                require(!owners.empty() && std::count_if(owners.begin(),owners.end(),[](int i){return i>=0;})>100,
                        "missing dry cliff feet");
                const Mesh &sand=scene.terrainBase_;
                require(sand.vertexCount>=6,"dry sand surface");
                for(int i=0;i<sand.vertexCount;++i)
                    require(sand.vertices[3*i+1]==-.05f,"main.js sand height");
                for(const auto &chunk:scene.terrain_)if(!chunk.sandstone && !chunk.elevated)
                    throw std::runtime_error("Duplicate dry contact plane");
            }
            const auto [height,sole]=bounds(actor);
            int decks=0;
            bool faded=false;
            for(const auto &chunk:renderer.westernScene_.terrainChunks())if(chunk.deck) {
                ++decks;
                faded=chunk.faded;
            }
            std::cout<<v.name<<" height="<<height<<" sole="<<sole<<" floor="<<floor<<" faded="<<faded<<std::endl;
            const auto &lights=renderer.westernScene_.crossingLanterns();
            require(lights.size()==4,"four lamps on bridge rails, found "+std::to_string(lights.size()));
            for(float x:{-6.f,6.f})for(float z:{-1.56f,1.56f}) {
                require(std::count_if(lights.begin(),lights.end(),[&](const CanyonLantern &lamp) {
                    const auto c=lamp.center;
                    return c.x==x && c.z==z && std::abs(c.y-crossing.deck(x)-1.4f)<1e-5f && lamp.size==.78f;
                })==1,"endpoint light position");
            }
            require(decks==1 && faded==(v.name=="road"||v.name=="shade"),"bridge visibility "+v.name);
            require(renderer.postProcess_.trestle_.visible==faded,"linear span layer "+v.name);
            const auto boardLift=actor.floorOffset_-actor.canyonFit_.floorOffset;
            const bool inclined=v.name=="stairs" || v.name=="chute" || v.deck;
            require(inclined ? boardLift>0 && boardLift<.35f : boardLift==0,
                    "inclined timber support "+v.name);
            // Same frame of the idle clip throughout. On a raised arrow
            // the lowest boot can move relative to the hips as the knee bends.
            if(v.name=="sun")levelSole=sole;
            const float kneeLift=v.name=="chute"?sole-boardLift-levelSole:0;
            require(kneeLift>=-.00001f && kneeLift<.09f &&
                    std::abs(height+kneeLift-2.399046f)<.00005f &&
                    std::abs(sole-boardLift-kneeLift-.000315f)<.00005f,"canyon player fit "+v.name);
            if(inclined)std::cout<<"FIT "<<v.name<<" board "<<boardLift<<" knee "<<kneeLift<<std::endl;
            if(out.empty())continue;
            BeginDrawing();
            ClearBackground(BLACK);
            BeginMode3D(cam);
            actor.draw(sim.player,true,solid);
            EndMode3D();
            CanyonCliffCapture::frame(out/(v.name+"-roughshod-mask.png"));
            if(&v!=views)manifest<<",\n";
            manifest<<"{\"name\":\""<<v.name<<"\",\"x\":"<<v.x<<",\"z\":"<<v.z<<",\"deck\":"<<v.deck
                    <<",\"height\":"<<height<<",\"sole\":"<<sole<<",\"boardLift\":"<<boardLift<<",\"kneeLift\":"<<kneeLift
                    <<",\"floor\":"<<floor<<",\"span\":"<<cam.fovy
                    <<",\"width\":"<<cam.fovy*GetScreenWidth()/GetScreenHeight()<<",\"eye\":["<<eye.x<<','<<eye.y<<','<<eye.z
                    <<"],\"feet\":["<<feet.x<<','<<feet.y<<"],\"alpha\":"<<(faded?.19f:1.f)<<",\"depthWrite\":"<<!faded<<"}";
        }
        checkHat(game,renderer,out,solid);
        campPlayer(game,renderer,out,solid);
        UnloadShader(solid);
        // The same foot projection should select the right surface at both
        // elevations, even when the camera is zoomed out and turned around.
        const Vector3 road{0,.85f,0},deck{0,.85f+crossing.deck(0),0};
        for(float angle:{0.f,Pi*.5f,Pi,Pi*1.5f})for(float span:{15.f,21.6f,30.f}) {
            auto cam=game.camera;
            cam.fovy=span;
            cam.position=add(cam.target,rotateY(sub(cam.position,cam.target),angle));
            auto ray=[&](Vector3 p){
                return GetScreenToWorldRay(GetWorldToScreen(sub(p,{0,.85f,0}),cam),cam);
            };
            const auto upper=crossing.pick(ray(deck),deck);
            require(upper && distance(*upper,deck)<.08f && !crossing.pick(ray(road),road),"rotated and zoomed deck/road picks");
        }
        // Return to the road after drawing an opaque deck and a full set of
        // other views. Ambient dust and the optional weather are distinct.
        sim.player.position={-.6f,.85f,-2};
        game.updateCamera(10);
        sim.stats.duration=6; // Allow native weather emitters to pass the initial zero-age tick.
        for(bool storm:{false,true,false}) {
            game.sandstorm=storm;
            renderer.sandstormStrength_=storm?1.f:0.f;
            BeginDrawing();
            renderer.draw(game);
            if(storm && !out.empty()) CanyonCliffCapture::frame(out/"storm.png");
            else EndDrawing();
            const auto &effects=renderer.missionEffects_;
            std::cout<<"storm="<<storm<<" motes="<<renderer.postProcess_.dustCount()<<" gusts="<<effects.count("sandstorm")<<std::endl;
            require(renderer.postProcess_.dustCount()>140 && (effects.count("sandstorm")>0)==storm,"ambient dust and storm independent");
            const auto &chunks=renderer.westernScene_.terrainChunks();
            require(std::any_of(chunks.begin(),chunks.end(),[](const auto &c){return c.deck&&c.faded;}),"bridge re-entry");
            require(renderer.postProcess_.trestle_.visible,"missing span on return to road");
        }
        if(!out.empty())manifest<<"\n]\n";
        checkLanterns(renderer,game.camera);
        auto from=game.camera.target;
        sim.player.velocity={3,0,4};
        sim.player.position.y+=1;
        game.updateCamera(.05f);
        const auto target=add(sim.player.position,{.63f*.6f,0,.63f*.8f});
        require(distance(game.camera.target,add(from,mul(sub(target,from),1-std::exp(-.375f))))<.00001f,"height and movement follow");
        sim.player.velocity={};
        animations(sim,actor);
        checkOpacity();
        boards(out);
        landmarks(directory,out,renderer);
        std::cout<<"PASS paired lens, bridge opacity, native animation mixer and walkable surfaces\n";
    }
};
} // namespace dw
