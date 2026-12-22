#pragma once
#include "autoplay_checks.hpp"
#include "render/BackgroundCliffs.hpp"
#include "render/CanyonPassages.hpp"
#include "render/CanyonBarricades.hpp"

namespace junction {
inline void checkCreekStyles(const Arena &arena, const CanyonAppearance &view) {
    using Mode=PassageScenery;
    const CanyonPassages mixed(arena,view,Mode::CreeksAndSlides);
    const CanyonPassages dry(arena,view,Mode::DryCreek);
    const auto first=arena.visualSeed==3 ? Sediment::Erosion : Sediment::Clay;
    const auto second=first==Sediment::Clay ? Sediment::Erosion : Sediment::Clay;
    require(mixed.detail.layers.positive==first && mixed.detail.layers.negative==Sediment::Sandstone &&
            dry.detail.layers.positive==first && dry.detail.patches.size()==(arena.visualSeed==3 ? 1u : 2u) &&
            dry.detail.layers.negative==(arena.visualSeed==3 ? Sediment::None : second),
            "seeds 3 and 72 start on different styles and preserve the first creek");
    const auto samePatch=[](const CanyonTrailDetail::Patch &a, const CanyonTrailDetail::Patch &b) {
        require(a.link==b.link && a.creek==b.creek && a.stones.size()==b.stones.size(),"same patch and stone count");
        for (size_t i=0; i<a.stones.size(); ++i) {
            const auto &p=a.stones[i], &q=b.stones[i];
            require(distance(p.position,q.position)==0 && p.span==q.span && p.yaw==q.yaw &&
                    p.aspect==q.aspect && p.colour==q.colour,"switching surfaces preserves stones");
        }
    };
    const CanyonPassages channels(arena,view,Mode::CreeksAndSlides,{true,true,false});
    require(channels.detail.patches.size()==2 && mixed.detail.patches.size()==2 &&
            channels.detail.patches.front().link==mixed.detail.patches.front().link &&
            channels.detail.deposits.size()<mixed.detail.deposits.size(),
            "both approved surfaces widen into a lake without relocating the creek");
    samePatch(channels.detail.patches.back(),mixed.detail.patches.back());
    size_t i=0;
    for (const auto &d : channels.detail.deposits) {
        if (d.strength<0) break;
        const auto &p=mixed.detail.deposits[i++];
        require(distance(p.centre,d.centre)==0 && p.radius==d.radius && p.strength==d.strength,
                "lake switch preserves the channel");
    }
    require(i && mixed.detail.deposits[i].strength>0,"lake matches the creek material");
    CreekStyles custom;
    auto &t=custom.placement;
    t.slideLimit=0;
    const CanyonPassages noSlide(arena,view,Mode::CreeksAndSlides,custom);
    require(noSlide.detail.patches.size()==1,"disable just the slide");
    samePatch(noSlide.detail.patches.front(),mixed.detail.patches.front());
    t.creekLimit=0;
    require(CanyonPassages(arena,view,Mode::CreeksAndSlides,custom).detail.deposits.empty(),
            "zero limits clear both treatments");
    t.slideLimit=1;
    const CanyonPassages noCreek(arena,view,Mode::CreeksAndSlides,custom);
    require(noCreek.detail.patches.size()==1,"disable just the creek");
    samePatch(noCreek.detail.patches.front(),mixed.detail.patches.back());
    t={1,0,100,0,100,0};
    const CanyonPassages zero(arena,view,Mode::CreeksAndSlides,custom);
    samePatch(zero.detail.patches.front(),channels.detail.patches.front());
    t.reachPercent=60;
    const CanyonPassages shortCreek(arena,view,Mode::CreeksAndSlides,custom);
    require(shortCreek.detail.patches.size()==1 && shortCreek.detail.deposits.size()<zero.detail.deposits.size(),
            "shorter channel with the same room entry guards");
    t={1,0,100,100,75,0};
    const CanyonPassages small(arena,view,Mode::CreeksAndSlides,custom);
    require(small.detail.deposits.size()==noSlide.detail.deposits.size() &&
            small.detail.deposits.at(i).radius==noSlide.detail.deposits.at(i).radius*.75f,
            "scale the lake independently");
    if (arena.visualSeed==72) {
        t={2,2};
        const CanyonPassages both(arena,view,Mode::CreeksAndSlides,custom);
        const auto &detail=both.detail;
        require(detail.patches.size()==4 && detail.layers.separateSlides &&
                detail.layers.positive==first && detail.layers.negative==second,
                "two creek styles and two slides coexist");
        samePatch(detail.patches[0],dry.detail.patches[0]);
        samePatch(detail.patches[1],dry.detail.patches[1]);
        samePatch(detail.patches[2],mixed.detail.patches[1]);
        require(!detail.patches[3].creek && detail.patches[3].link!=detail.patches[2].link &&
                detail.deposits.back().mask==GroundMask::Slide,"independent slide sites and mask");
    }
    for (CreekStyles styles : {CreekStyles{true,false}, CreekStyles{false,true}, CreekStyles{false,false}}) {
        const CanyonPassages trial(arena,view,Mode::CreeksAndSlides,styles);
        const CanyonPassages all(arena,view,Mode::DryCreek,styles);
        const auto material=styles.erosion ? Sediment::Erosion : styles.driedMud ? Sediment::Clay : Sediment::None;
        const bool enabled=material!=Sediment::None;
        require(trial.detail.patches.size()==(enabled?2:1) && trial.detail.layers.positive==material &&
                trial.detail.layers.negative==Sediment::Sandstone,"independent mixed-floor creek controls");
        samePatch(trial.detail.patches.back(),mixed.detail.patches.back());
        if (enabled) samePatch(trial.detail.patches.front(),mixed.detail.patches.front());
        require(all.detail.patches.size()==(enabled?dry.detail.patches.size():0) &&
                all.detail.layers.positive==material && all.detail.layers.negative==Sediment::None &&
                all.detail.deposits.empty()==!enabled,"one surface everywhere or no creek gravel or tint");
        for(size_t i=0;i<all.detail.patches.size();++i) samePatch(all.detail.patches[i],dry.detail.patches[i]);
    }
}

inline void checkPassageScenery(const Arena &arena, const CanyonAppearance &original) {
    using Mode=PassageScenery;
    for (auto mode : {Mode::Original, Mode::Mixed, Mode::Gorge, Mode::Valley,
                      Mode::CreeksAndSlides, Mode::DryCreek, Mode::Landslide}) {
        auto view=original;
        const CanyonPassages banks(arena,view,mode);
        banks.shape(view);
        int up=0, down=0;
        require(view.triangles.size()==original.triangles.size() &&
                view.surface.heights==original.surface.heights,"passages preserve navigation and topology");
        for (size_t i=0; i<view.triangles.size(); ++i)
            for (int j=0; j<3; ++j) {
                const auto p=original.triangles[i].vertices[j], q=view.triangles[i].vertices[j];
                if (p.y==q.y && p.x==q.x && p.z==q.z) continue;
                require(p.x==q.x && p.z==q.z && p.y>1.3f && q.y>=1.3f &&
                        original.triangles[i].rock && !original.nearWater(p),
                        "change dry rock above the path only");
                up+=q.y>p.y;
                down+=q.y<p.y;
            }
        require((up>0)==(mode==Mode::Mixed || mode==Mode::Gorge) &&
                (down>0)==(mode==Mode::Mixed || mode==Mode::Valley),
                "mixed includes both banks and forced comparisons isolate each look");
        const auto &detail=banks.detail;
        if (mode<Mode::CreeksAndSlides)
            require(detail.patches.empty() && detail.deposits.empty(),"no extra debris in older modes");
        else {
            require(!detail.patches.empty() && !detail.deposits.empty(),"dry passage preview visible");
            if (mode==Mode::CreeksAndSlides) {
                require(detail.patches.size()==2 && detail.patches[0].creek && !detail.patches[1].creek &&
                        detail.patches[0].link!=detail.patches[1].link,"separate creek and slide");
            }
            for (const auto &patch : detail.patches) {
                const auto &pass=arena.passages.at(patch.link);
                require(!pass.secret && pass.from.y<1 && pass.to.y<1 && patch.link>CanyonCrossing::Chute,
                        "dry ground gates only");
                require(mode==Mode::CreeksAndSlides || patch.creek==(mode==Mode::DryCreek),
                        "isolate the chosen treatment");
                for (const auto &s : patch.stones) {
                    const auto p=s.position;
                    const auto road=view.surface.roadSample(p);
                    require(!view.nearWater(p) && std::abs(view.height(p.x,p.z))<=.01f &&
                            road.distance>road.width+s.span*.5f && s.span<=(patch.creek?.33f:1.08f),
                            "keep stones low and off water, wagon tracks and raised ground");
                    for (const auto &gate : pass.gates)
                        require(!sphereBox(p,.5f+s.span*.5f,gate),"keep encounter seals clear");
                }
            }
        }
        for (size_t i=0; i<view.decorations.size(); ++i) {
            const auto p=original.decorations[i].position, q=view.decorations[i].position;
            require(p.x==q.x && p.z==q.z && (p.y==q.y || q.y==view.height(p.x,p.z)),
                    "keep props rooted on the new ledge");
            const auto density=banks.plantDensity(p);
            require(density>0 && density<=1 && (density==1 || mode==Mode::Valley || mode==Mode::Mixed),
                    "only valley plants may be thinned");
        }
    }
}

inline void checkCliffHeights(const std::filesystem::path &directory) {
    for(int seed:{3,72}) {
        auto game=pilotChecks::expedition(directory/std::to_string(seed),seed);
        auto peak=[&] {
            float highest=0;
            for(const auto &face:game->run->arena.canyon->basin()->triangles)
                if(face.rock)for(auto vertex:face.vertices)highest=std::max(highest,vertex.y);
            return highest;
        };
        const float shaped=peak();
        const auto &arena=game->run->arena;
        const auto view=buildCanyonAppearance(arena);
        checkPassageScenery(arena,view);
        checkCreekStyles(arena,view);
        const BackgroundCliffs lifted(arena,view,game->visualSettings.backgroundCliffLift);
        const BackgroundCliffs off(arena,view,0);
        float maxLift=0;
        for(const auto &face:view.triangles)if(face.rock)for(auto p:face.vertices) {
            const auto base=p;
            off.apply(p);
            require(distance(p,base)==0,"zero lift preserves every rock vertex");
            lifted.apply(p);
            if(p.y==base.y)continue;
            require(p.x==base.x && p.z==base.z && base.y>4.4f && p.y>base.y &&
                    p.y<=base.y*1.080001f && !view.nearWater(base),"only distant upper rock may rise");
            float closest=1e20f,front=0;
            for(const auto &room:arena.rooms) {
                const auto &b=room.bounds;
                require(p.x<b.min.x-1 || p.x>b.max.x+1 || p.z<b.min.z-1 || p.z>b.max.z+1,
                        "preserve room rims");
                const auto delta=sub(p,room.center);
                const float d=delta.x*delta.x+delta.z*delta.z;
                if(d<closest){closest=d;front=delta.x+delta.z;}
            }
            require(front<0,"preserve foreground cliffs");
            maxLift=std::max(maxLift,p.y/base.y-1);
        }
        require(std::abs(maxLift-.08f)<.00001f && peak()==shaped,"eight percent on the visual mesh only");
        auto original=game->currentOverrides();
        for(const auto *id:{"canyon.room_outlines","canyon.rock_shelves","canyon.passage_banks"})
            original.setValue(id,0);
        game->applyOverrides(original,game->overrideEditRevision());
        require(shaped>0 && shaped==peak(),"shaped canyon keeps the original cliff peak");
    }
}

inline void checkCliffExtension(const Arena &arena) {
    CanyonVisualParameters plain;
    plain.extendCliffs=false;
    const auto before=buildCanyonAppearance(arena,plain);
    const auto after=buildCanyonAppearance(arena);
    require(before.triangles.size()==after.triangles.size(),"preserve canyon faces");
    bool moved=false;
    for(size_t i=0;i<before.triangles.size();++i)for(int j=0;j<3;++j) {
        const auto a=before.triangles[i].vertices[j],b=after.triangles[i].vertices[j];
        require(a.y==b.y,"retain the height of every cliff stratum");
        if(a.x==b.x && a.z==b.z)continue;
        require(!before.nearWater(a) && !after.nearWater(b),"preserve the river bank");
        moved=true;
    }
    require(moved,"surrounding cliffs extend toward the plateau");
    for(const auto &rise:after.crossing->rises) {
        const auto &original=before.crossing->rise(rise.room)->mesh;
        const auto same=[](const auto &a,const auto &b) {
            if(a.size()!=b.size())return false;
            for(size_t i=0;i<a.size();++i)for(int j=0;j<3;++j)
                if(distance(a[i][j],b[i][j])!=0)return false;
            return true;
        };
        require(same(original.surface.triangles,rise.mesh.surface.triangles) &&
                same(original.contacts,rise.mesh.contacts),"preserve elevated faces and collision");
        for(int side=0;side<rise.stairCount();++side)for(float lane:{-.8f,0.f,.8f})
            for(int i=0;i<=60;++i) {
                const auto p=rise.stairWorld(side,lane,rise.profile.height*(1-i/60.f),rise.lip()+i*.1f);
                require(after.height(p.x,p.z)<=std::max(p.y,before.height(p.x,p.z))+.002f,
                        "cliff stays clear of the slope");
            }
    }
}
inline void checkSlope(const Arena &a,const CanyonCrossing::Rise &r) {
    const auto &crossing=*a.canyon->basin()->crossing;
    const CanyonBarricades art;
    for(int id:a.rooms[r.room].passages)for(int side:{0,1})
        require(art.style(a,a.passages[id],side)==CanyonBarricades::Style::Rockfall,"terrain seal");
    for(int side=0;side<r.stairCount();++side) for(bool pass:{false,true}) {
        const auto path=canyonSlope::build(r,side,{},pass);
        const auto &mesh=path.mesh;
        require(path.sandFaces>0 && path.sandFaces<mesh.triangles.size(),"slope materials");
        for(float lane:{-.8f,0.f,.8f})for(int i=1;i<60;++i) {
            const float z=i*.1f;
            const auto p=r.stairWorld(side,lane,.85f+r.profile.height*(1-i/60.f),r.lip()+z);
            const auto footing=CanyonFooting::at(&crossing,p);
            require(footing.slope==&r && !footing.treads,"continuous boot support");
            float soil=-10,top=-10;
            for(size_t j=0;j<mesh.triangles.size();++j) {
                const auto &f=mesh.triangles[j];
                const auto hit=GetRayCollisionTriangle({p,{0,-1,0}},f[0],f[1],f[2]);
                if(!hit.hit)continue;
                if(j<path.sandFaces)soil=std::max(soil,hit.point.y);
                top=std::max(top,hit.point.y);
            }
            require(std::abs(soil+.85f-p.y)<.0001f,"continuous visible grade");
            require(top<=footing.treadSurface(p)+.001f && top-soil<=.043f,"path boot clearance");
            if(r.kind==9 && lane && i==5)require(top-soil>.04f,"paved temple entrance");
            if(r.kind!=9 || i>44)require(top==soil,"natural sand");
        }
    }
}
inline void templePass(const std::filesystem::path &directory,const std::filesystem::path &captures,int percent=100) {
    for(int seed:{3,13}) {
        auto game=pilotChecks::expedition(directory/std::to_string(seed),seed);
        auto draft=game->currentOverrides();
        const auto key="canyon.elevated_size";
        require(draft.value(key)==100 && draft.baselineValue(key)==100 &&
                draft.json().find(key)==std::string::npos,"original experiment omits elevated size");
        const auto old=game->run->arena.canyon;
        const auto cells=game->run->arena.floorCells;
        if(percent!=100) {
            draft.setValue(key,percent);
            require(game->overridesNeedRebuild(draft),"size edit requires rebuild");
            game->applyOverrides(draft,game->overrideEditRevision(),true);
            require(old==game->run->arena.canyon && game->currentOverrides().value(key)==100,
                    "live-only Apply retains current size");
            game->applyOverrides(OverrideProfile::parse(draft.json()),game->overrideEditRevision());
            require(old!=game->run->arena.canyon && !game->overridesNeedRebuild(draft),"size applied once");
        }
        auto &s=*game->run;
        const auto &a=s.arena;
        const auto &crossing=*a.canyon->basin()->crossing;
        checkMesaJoins(a);
        const auto *r=crossing.rise(1);
        require(a.roomCount()==9 && r && r->kind==9 && r->stairCount()==2 &&
                r->parent==(seed==3?0:5) && r->west==(seed==3?5:0),"two connected clearings");
        checkSlope(a,*r);
        const auto *original=old->basin()->crossing->rise(1);
        require(original && r->scale==percent/100.f && r->profile.height==original->profile.height &&
                r->profile.rim.size()==original->profile.rim.size(),"pass scale and height");
        for(size_t j=0;j<r->profile.rim.size();++j) {
            const auto v=r->profile.rim[j],q=original->profile.rim[j];
            require(v.x==q.x*r->scale && v.y==q.y*r->scale,"same scaled rim");
        }
        require(game->currentOverrides().value(key)==percent,"applied experiment value");
        if(!captures.empty() && seed==3) {
            std::filesystem::create_directories(captures);
            draft.name="Elevated rooms "+std::to_string(percent)+"%";
            draft.save(captures/"size.json");
        }
        const auto &room=a.rooms[r->room];
        require(room.passages.size()==2 && a.roomAt(room.center)==r->room,"temple owns plateau");
        const int in=room.passages[seed==3?0:1],out=room.passages[seed==3?1:0];
        const float h=room.center.y;
        const auto turn=r->world(0,h,r->turnZ());
        for(float x:{-3.25f,3.25f})
            require(a.blocked(r->site(x,h,-5),.48f),"solid arch support");
        require(a.clear(room.center,turn,.48f),"open tiled route under the lintel");
        auto renderer=captures.empty()||seed!=3?nullptr:std::make_unique<Renderer>();
        auto capture=[&](std::string name) {
            if(!renderer)return;
            std::filesystem::create_directories(captures);
            game->updateCamera(10);
            BeginDrawing();
            renderer->draw(*game);
            CanyonCliffCapture::frame(captures/(name+".png"));
        };
        auto walk=[&](Vector3 target,int next) {
            const int start=s.room;
            s.walkWithoutInteraction(target);
            for(int i=0;i<3200 && s.moveDestination() && s.roomClear;++i)s.step({});
            std::cout<<"seed "<<seed<<" room "<<start+1<<" -> "<<s.room+1<<" gap "
                     <<distance(s.player.position,target)<<std::endl;
            require(s.room==next && (!s.roomClear || distance(s.player.position,target)<.1f),"reached landing");
        };
        auto link=[&](int passage,int side) {
            walk(a.doorApproach(passage,side),s.room);
            walk(a.doorApproach(passage,1-side),a.passages[passage].rooms[1-side]);
        };
        walk(a.doorApproach(in,0),0);
        capture("approach");
        walk(a.doorApproach(in,1),r->room);
        require(!s.roomClear && s.roomThreats()>0,"entry starts temple encounter");
        capture("temple");
        for(int i:room.passages) {
            const auto &p=a.passages[i];
            const auto bottom=a.doorApproach(i,0),top=a.doorApproach(i,1);
            require(!p.open() && a.blocked(p.from,.48f) &&
                    a.path(top,bottom,.48f).empty() && a.path(bottom,top,.48f).empty(),"sealed stair");
            const auto mid=mul(add(p.from,p.to),.5f);
            const auto contact=crossing.trace(add(mid,{0,2,0}),sub(mid,{0,2,0}),0);
            require(contact.hit && std::abs(contact.t*4-2.85f)<.001f,"shots meet incline");
        }
        // Exercise victory through the normal attack and room-clear handlers.
        s.godMode=true;
        const auto shots=s.stats.shots;
        for(int tick=0;tick<21600 && !s.roomClear;++tick) {
            Input attack;
            float best=1.e6f;
            for(const auto &enemy:s.enemies) if(enemy.alive&&!enemy.friendly) {
                const auto d=distance(s.player.position,enemy.position);
                if(d<best){best=d;attack.aim=enemy.position;attack.fire=true;}
            }
            if(attack.fire && (best>5 || a.trace(s.player.position,attack.aim,.2f).hit)) {
                if(!s.moveDestination() || tick%90==0)s.walkWithoutInteraction(attack.aim);
                attack.fire=false;
            }
            s.step(attack);
        }
        s.godMode=false;
        require(s.stats.shots>shots && s.roomClear && a.passages[in].open() && a.passages[out].open(),
                "victory opens both stairs");
        s.stopClickMovement();
        walk(room.center,r->room);
        capture("plateau");
        walk(turn,r->room);
        capture("turn");
        const auto bytes=encodeExpedition(s,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub);
        auto summary=s.summary();
        summary.mechanicsFingerprint=game->campaign.data().pending->mechanicsFingerprint;
        auto restored=decodeExpedition(bytes,summary,s.content);
        const auto &loaded=*restored.run->arena.canyon->basin()->crossing;
        require(loaded.elevatedRoomPercent==percent && loaded.rise(1) && loaded.rise(1)->scale==r->scale,
                "saved pass size restored");
        require(restored.run->room==r->room && restored.run->roomClear &&
                restored.run->arena.roomAt(turn)==r->room && restored.run->arena.passages[out].open() &&
                restored.run->arena.passages[in].open(),"restored pass and gates");
        link(out,1);
        require(s.room==5 && s.player.position.y<1.1f,"exit to the other clearing");
        if(!s.roomClear)s.clearRoomDebug();
        const int clears=s.stats.rooms;
        link(out,0);
        require(s.roomClear,"temple stays clear on return");
        link(in,1);
        require(s.room==0 && s.roomClear && s.stats.rooms==clears,"return to start without extra clear");
        if(percent!=100) {
            draft.setValue(key,draft.baselineValue(key));
            game->applyOverrides(draft,game->overrideEditRevision());
            const auto *reset=s.arena.canyon->basin()->crossing->rise(1);
            require(reset && reset->scale==1 && reset->mesh.contacts.size()==original->mesh.contacts.size() &&
                    s.arena.floorCells==cells,"original size restored");
        }
        std::cout<<"PASS Temple Pass "<<percent<<"% seed "<<seed<<" there and back"<<std::endl;
    }
}
inline void elevatedSize(const std::filesystem::path &directory,const std::filesystem::path &captures) {
    checkCliffHeights(directory/"cliff-heights");
    for(int percent:{75,100,150}) {
        const auto name=std::to_string(percent);
        templePass(directory/name,captures.empty()?captures:captures/name,percent);
    }
    auto game=pilotChecks::expedition(directory/"lookouts",3);
    auto draft=game->currentOverrides();
    const auto key="canyon.elevated_size";
    for(double invalid:{74.,151.,89.5}) {
        bool rejected=false;
        try { draft.setValue(key,invalid); } catch(const std::runtime_error &) {rejected=true;}
        require(rejected,"reject invalid elevated room size");
    }
    draft.setValue("canyon.rooms",15);
    std::vector<Vector3> feet;
    for(int percent:{100,75,111,150}) {
        draft.setValue(key,percent);
        game->applyOverrides(draft,game->overrideEditRevision());
        const auto &a=game->run->arena;
        const auto &crossing=*a.canyon->basin()->crossing;
        require(crossing.rises.size()==3 && crossing.elevatedRoomPercent==percent,"three lookouts");
        checkMesaJoins(a);
        checkCliffExtension(a);
        std::cout<<game->overrideSettingContext(key)<<std::endl;
        for(size_t i=0;i<crossing.rises.size();++i) {
            const auto &r=crossing.rises[i];
            checkSlope(a,r);
            const auto foot=r.stairWorld(0,0,.85f,r.foot());
            if(percent==100)feet.push_back(foot);
            require(distance(feet.at(i),foot)<.0001f,"lookout keeps lower landing");
            require(r.scale==percent/100.f || (percent>100 && r.scale==1),"lookout scale");
            const auto lip=r.stairWorld(0,0,.85f+r.profile.height,r.lip());
            require(crossing.traversable(foot,lip,.48f) && crossing.traversable(lip,foot,.48f),
                    "lookout stair traversal");
            for(int j=0;j<=16;++j) {
                const auto p=add(foot,mul(sub(lip,foot),j/16.f));
                const auto y=crossing.floor(p,.48f);
                require(y && std::abs(*y+.85f-p.y)<.0001f,"same incline");
            }
        }
        if(percent==100 && !captures.empty()) {
            draft.save(captures/"lookouts.json");
            Renderer renderer;
            auto &s=*game->run;
            for(const auto &r:crossing.rises) {
                s.jumpDebug(r.room,false);
                if(!s.roomClear)s.clearRoomDebug();
                s.player.position=r.stairWorld(0,0,.85f+r.profile.height,r.lip()-.75f);
                game->updateCamera(10);
                BeginDrawing();
                renderer.draw(*game);
                CanyonCliffCapture::frame(captures/(r.kind==0?"ridge.png":r.turn()?"perch.png":"sun-temple.png"));
            }
        }
    }
    const auto original=game->run->arena.canyon;
    for(const char *id:{"canyon.room_outlines","canyon.rock_shelves","canyon.passage_banks"}) {
        auto edit=draft;
        require(edit.value(id)==1 && edit.baselineValue(id)==1,"canyon terrain enabled by default");
        edit.setValue(id,0);
        require(game->overridesNeedRebuild(edit) && OverrideProfile::parse(edit.json())==edit,
                "each terrain switch persists and needs a rebuild");
    }
    draft.setValue("canyon.rock_shelves",0);
    draft.setValue("view.extend_cliffs",0);
    draft.setValue("view.background_cliff_percent",0);
    game->applyOverrides(draft,game->overrideEditRevision(),true);
    require(game->run->arena.canyon==original && game->currentOverrides().landscape.rockShelves &&
            !game->currentOverrideView().extendCliffs && game->currentOverrideView().backgroundCliffLift==0,
            "live Apply only changes cliff rendering");
    game->applyOverrides(OverrideProfile::parse(draft.json()),game->overrideEditRevision());
    const auto &run=*game->run;
    require(run.arena.canyon!=original && run.arena.canyon->basin()->landscape==draft.landscape,
            "rebuild applies the selected terrain");
    const auto bytes=encodeExpedition(run,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub);
    auto summary=run.summary();
    summary.mechanicsFingerprint=game->campaign.data().pending->mechanicsFingerprint;
    const auto restored=decodeExpedition(bytes,summary,run.content);
    require(restored.run->arena.canyon->basin()->landscape==draft.landscape &&
            restored.run->arena.floorCells==run.arena.floorCells,"restore the selected terrain");
    // A small ground-room layout can leave too little clearance to grow.
    // Only that site falls back. Preserve the request for a larger layout.
    draft.setValue("canyon.rooms",9);
    draft.setValue("room_size_scale",75);
    draft.setValue("room_size_mode",1);
    draft.setValue("room_min_half_tiles",10);
    draft.setValue("room_max_half_tiles",10);
    game->applyOverrides(draft,game->overrideEditRevision());
    const auto &tight=*game->run->arena.canyon->basin()->crossing;
    require(tight.elevatedRoomPercent==150 && tight.rise(1) && tight.rise(1)->scale==1 &&
            game->currentOverrides().value(key)==150,"crowded site keeps original size");
    draft.setValue("room_size_scale",150);
    game->applyOverrides(draft,game->overrideEditRevision());
    const auto &spacious=*game->run->arena.canyon->basin()->crossing;
    require(spacious.rise(1) && spacious.rise(1)->scale==1.5f,"restored clearance reapplies size");
    auto &s=*game->run;
    s.jumpDebug(s.finalRoom());
    s.clearRoomDebug();
    s.floorExitRequested=true;
    require(s.advanceFloor(15) && s.arena.canyon->basin()->crossing->elevatedRoomPercent==150,
            "elevated size survives descent");
    require(s.arena.canyon->basin()->landscape==draft.landscape,"terrain choices survive descent");
    std::cout<<"PASS fallback, clearance recovery and floor descent"<<std::endl;
}
} // namespace junction
