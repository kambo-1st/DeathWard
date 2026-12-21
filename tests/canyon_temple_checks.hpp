#pragma once
#include "autoplay_checks.hpp"
#include "render/CanyonBarricades.hpp"

namespace junction {
inline void checkSlope(const Arena &a,const CanyonCrossing::Rise &r) {
    const auto &crossing=*a.canyon->basin()->crossing;
    const CanyonBarricades art;
    for(int id:a.rooms[r.room].passages)for(int side:{0,1})
        require(art.style(a,a.passages[id],side)==CanyonBarricades::Style::Rockfall,"terrain seal");
    for(int side=0;side<r.stairCount();++side) {
        const auto path=canyonSlope::build(r,side);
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
    std::cout<<"PASS fallback, clearance recovery and floor descent"<<std::endl;
}
} // namespace junction
