#pragma once
#include "canyon_junction_checks.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/CanyonAppearance.hpp"

namespace dw {
inline void checkRoomRelief(const std::filesystem::path &directory) {
    using junction::require;
    constexpr auto key="canyon.room_relief";
    auto game=std::make_unique<Game>(directory/"relief.save");
    game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game->rememberBalancePreset();
    game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game->seedText="42";
    game->enableCanyonExpedition(true,60);
    auto flat=game->currentOverrides();
    const auto old=game->run->arena.canyon;
    const auto cells=game->run->arena.floorCells;
    require(flat.value(key)==0 && !old->basin()->crossing->relief,"unexpected default slope");
    auto draft=flat;
    draft.setValue(key,100);
    require(game->overridesNeedRebuild(draft),"terrain change must rebuild");
    game->applyOverrides(draft,game->overrideEditRevision(),true);
    require(game->run->arena.canyon==old && !game->currentOverrides().value(key),"live apply changed the ground");
    game->applyOverrides(OverrideProfile::parse(draft.json()),game->overrideEditRevision());
    auto &s=*game->run;
    const auto &a=s.arena;
    const auto &basin=*a.canyon->basin();
    const auto &crossing=*basin.crossing;
    require(crossing.relief && a.floorCells==cells,"missing slopes or changed connectivity");
    const auto &r=*crossing.relief;
    require(r.room>0 && a.rooms[r.room].kind==RoomKind::Combat && a.rooms[r.room].center.y==.85f &&
            !a.rooms[r.room].secret && !crossing.rise(r.room),"graded a special site");
    require(a.canyon->river.size()==old->river.size() && a.canyon->trails.size()==old->trails.size() &&
            old->basin()->triangles.size()==basin.triangles.size(),"survey changed");
    for(size_t i=0;i<basin.triangles.size();++i)for(int j=0;j<3;++j) {
        const auto p=basin.triangles[i].vertices[j],q=old->basin()->triangles[i].vertices[j];
        if(distance(p,q)==0)continue;
        require(q.y==0 && p.x==q.x && p.z==q.z && r.contains(p) && !basin.triangles[i].rock &&
                !basin.nearWater(p) && p.y<.11f && p.y>-.08f,"slope escaped the dry floor");
    }
    for(int z=0;z<=60;++z)for(int x=0;x<=60;++x) {
        auto p=add(r.origin,{r.cells*r.step*x/60,.85f,r.cells*r.step*z/60});
        float h=r.height(p);
        require(std::abs(a.canyon->height(p.x,p.z)-h)<.00001f &&
                std::abs(crossing.floor(p,.4f).value_or(5)-h)<.00001f,"contact mismatch");
        if(!(x%5 || z%5)) {
            const auto ray=a.canyon->trace(add(p,{0,1,0}),sub(p,{0,2,0}));
            require(ray.hit && std::abs(p.y+1-3*ray.t-h)<.0001f,"shot missed sand");
            const auto pick=crossing.pick({{p.x,8,p.z},{0,-1,0}},p);
            if(h!=0)require(pick && std::abs(pick->y-.85f-h)<.0001f,"cursor missed ground");
        }
    }
    s.jumpDebug(r.room);
    s.clearRoomDebug();
    Vector3 low{},high{};
    float range=0;
    for(const auto &a0:r.vertices)for(const auto &b0:r.vertices) {
        auto p=a0,q=b0;
        if(p.y>-.026f || q.y<.035f || q.y-p.y<=range || planarDistance(p,q)<3 || planarDistance(p,q)>7)continue;
        p.y+=.85f;q.y+=.85f;
        if(!a.blocked(p,.65f)&&!a.blocked(q,.65f)&&a.clear(p,q,.65f)&&a.clear(q,p,.65f)) {
            low=p;high=q;range=high.y-low.y;
        }
    }
    require(range>.085f,"no clear low and high pair");
    auto planted=[&](Vector3 p){return std::abs(p.y-.85f-r.height(p))<.0001f;};
    for(int direction=0;direction<2;++direction) {
        const auto start=direction?high:low,end=direction?low:high;
        require(a.sight(start,end) && !a.path(start,end,.48f).empty() && !a.path(start,end,.6f).empty(),
                "one-way line of sight or pursuit");
        s.player.position=start;
        s.walkWithoutInteraction(end);
        for(int i=0;i<600 && s.moveDestination();++i) {
            s.step({});
            require(planted(s.player.position),"walker left ground");
        }
        require(planarDistance(s.player.position,end)<.08f,"walk stopped on slope");
        s.player.position=start;
        s.player.dodgeCooldown=0;
        Input move{};
        move.movement=unit(horizontal(sub(end,start)));
        move.dodge=true;
        for(int i=0;i<30;++i) {
            s.step(move);
            if(!i)require(s.player.dodge>0,"dodge did not start");
            move.dodge=false;
            require(planted(s.player.position),"dodge left ground");
        }
        require(planarDistance(s.player.position,start)>1.f,"dodge blocked on slope");
        for(int i=0;i<60;++i)s.step({});
        s.player.position=start;
        s.player.hp=5;
        require(s.spawnHeartPickup(HeartKind::Red,start,1),"heart placement");
        require(std::abs(PickupModels::floorY(s,{start.x,.85f,start.z})-r.height(start))<.00001f,"floating loot");
        s.step({});
        require(s.player.hp==6,"heart not collected");
        s.player.position=start;
        const auto id=s.spawn(EnemyKind::Rusher,end);
        auto *enemy=s.findEnemy(id);
        require(enemy && planted(enemy->position),"enemy spawn footing");
        const auto hp=enemy->hp;
        enemy->state=EnemyState::Stunned;
        enemy->stateTime=4;
        s.player.fireCooldown=0;
        Input attack{};
        attack.aim=end;
        attack.fire=true;
        for(int i=0;i<100 && enemy->hp==hp;++i) {
            s.step(attack);
            attack.fire=false;
            enemy=s.findEnemy(id);
            require(enemy!=nullptr,"lost test target");
        }
        require(enemy->hp<hp,"shot missed across slope");
        enemy->state=EnemyState::Ready;
        enemy->stateTime=0;
        for(int i=0;i<180 && planarDistance(enemy->position,start)>2.f;++i) {
            s.step({});
            enemy=s.findEnemy(id);
            require(enemy && planted(enemy->position),"pursuer left ground");
        }
        require(planarDistance(enemy->position,start)<2.5f,"enemy stuck on bank");
        s.clearRoomDebug();
    }
    s.player.position=low;
    auto summary=s.summary();
    summary.mechanicsFingerprint=game->campaign.data().pending->mechanicsFingerprint;
    const auto bytes=encodeExpedition(s,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub);
    auto restored=decodeExpedition(bytes,summary,s.content);
    const auto &grade=restored.run->arena.canyon->basin()->crossing->relief;
    require(grade && grade->room==r.room && grade->height(low)==r.height(low) && planted(restored.run->player.position),
            "restored slope or feet changed");
    std::cout<<"room "<<r.room+1<<" low "<<low.y-.85f<<" high "<<high.y-.85f<<" span "<<planarDistance(low,high)<<std::endl;
    game->applyOverrides(flat,game->overrideEditRevision());
    require(!game->run->arena.canyon->basin()->crossing->relief && game->run->arena.floorCells==cells,
            "flat floor did not restore");
}
} // namespace dw
