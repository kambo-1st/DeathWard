#pragma once
#include "canyon_cliff_checks.hpp"
#include "canyon_junction_checks.hpp"
#include "canyon_atlas_checks.hpp"
#include "render/CanyonFordMesh.hpp"
#include "world/CanyonAppearance.hpp"

namespace junction::sites {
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
inline void river(const std::filesystem::path &directory,const std::filesystem::path &out) {
    std::filesystem::create_directories(out);
    auto game=std::make_unique<Game>(directory/"ford.save");
    game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game->rememberBalancePreset();
    game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game->seedText="42";
    game->enableCanyonExpedition(true);
    auto profile=game->currentOverrides();
    profile.setValue("canyon.rooms",14);
    riverSettings(directory,out,profile);
    game->applyOverrides(profile,game->overrideEditRevision());
    auto &s=*game->run;
    const auto f=s.arena.canyon->basin()->ford.value();
    std::ofstream pieces(out/"ford.tsv");
    pieces<<std::setprecision(10);
    crossingArt::layoutFord(s.arena.visualSeed,[&](auto kind,Color color,Vector3 c,Vector3 size,float yaw,float roll){
        pieces<<int(kind)<<'\t'<<((color.r<<16)|(color.g<<8)|color.b);
        for(auto v:{c.x,c.y,c.z,size.x,size.y,size.z,yaw,roll})pieces<<'\t'<<v;
        pieces<<'\n';
    });
    require(bool(pieces),"river placement measurements");
    s.jumpDebug(f.north,false);
    if(!s.roomClear)s.clearRoomDebug();
    auto walk=[](Simulation &live,Vector3 p) {
        live.walkWithoutInteraction(p);
        for(int i=0;i<2000 && live.moveDestination();++i)live.step({});
        require(planarDistance(live.player.position,p)<.65f,"walk to river point");
    };
    const Vector3 centre{float(f.x),.85f,float(f.z)};
    walk(s,add(centre,{0,0,-7}));
    const auto start=s.player.position;
    game->perform(Action::Quit);
    const auto file=out/"ford.save";
    std::filesystem::copy_file(directory/"ford.save",file,std::filesystem::copy_options::overwrite_existing);
    auto reopened=std::make_unique<Game>(file);
    require(reopened->paused && reopened->run && reopened->run->room==f.north &&
            !reopened->run->godMode && distance(reopened->run->player.position,start)<.08f,"reopen river");
    reopened->enableCanyonExpedition(true);
    reopened->perform(Action::Resume);
    auto renderer=std::make_unique<Renderer>();
    auto capture=[&](std::string name) {
        reopened->updateCamera(10);
        BeginDrawing();
        renderer->draw(*reopened);
        CanyonCliffCapture::frame(out/(name+".png"));
    };
    auto &live=*reopened->run;
    for(int id:{f.north,f.bank})for(const auto &e:live.roomEnemies(id))
        require(!live.arena.canyon->waterBlocked(e.position),"enemy placed in water");
    require(CanyonMap::route(live,f.bank).empty(),"unknown river destination");
    capture("ford");
    reopened->canyonMap.open=true;
    capture("river-approach");
    CanyonAtlasChecks::river(*renderer,*reopened,centre,false);
    reopened->canyonMap.reveal=true;
    capture("river-reveal");
    CanyonAtlasChecks::river(*renderer,*reopened,centre,false);
    require(CanyonMap::route(live,f.bank).empty(),"temporary reveal enabled river travel");
    reopened->canyonMap.reveal=false;
    capture("river-hidden");
    CanyonAtlasChecks::river(*renderer,*reopened,centre,false);
    reopened->canyonMap.open=false;
    require(CanyonMap::route(live,f.bank).empty(),"opening map revealed the far bank");
    walk(live,centre);
    capture("deck");
    walk(live,add(centre,{0,0,8}));
    require(live.room==f.bank,"cross into southern room");
    capture("bank");
    const auto route=CanyonMap::route(live,f.north);
    require(route.size()==1 && route.front()==live.arena.rooms[f.bank].passages.at(0),"return trail on map");
    reopened->canyonMap.open=true;
    reopened->canyonMap.selected=f.north;
    capture("river-map");
    CanyonAtlasChecks::river(*renderer,*reopened,centre,true);
    reopened->canyonMap.open=false;
    walk(live,add(centre,{0,0,-8}));
    require(live.room==f.north,"return across bridge");
    std::cout<<"PASS seed "<<live.arena.visualSeed<<" ford "<<f.x<<" "<<f.z<<" room "<<f.north+1
             <<" to "<<f.bank+1<<" and back after disk resume"<<std::endl;
}
// Compare the same contact with and without the flame. Keep the generated
// actor (including elevation, radius and template), isolate other hazards,
// and never write these damage experiments to the playable checkpoint.
inline void contact(const Simulation &s,Vector3 position,int fireplace) {
    for(bool spider:{false,true})for(bool spent:{false,true}) {
        auto trial=std::make_unique<Simulation>(s);
        std::erase_if(trial->enemies,[&](const auto &actor){return actor.id!=fireplace;});
        if(fireplace)trial->findEnemy(fireplace)->environment->spent=spent;
        else if(spent)continue; // Scenic camp has no actor to extinguish.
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
        const float expected=fireplace&&!spent?(spider?10.f:1.f):0.f;
        require(std::abs(initial-after-expected)<.0001f,"fire contact damage");
        std::cout<<"CONTACT "<<s.expedition.seed<<" room "<<s.room+1<<" actor "<<fireplace
                 <<(!fireplace?" scenic":spent?" spent":" lit")<<(spider?" spider HP ":" player half-hearts ")
                 <<initial<<" -> "<<after<<std::endl;
    }
}

inline void review(const std::filesystem::path &directory,const std::filesystem::path &out) {
    std::filesystem::create_directories(out);
    auto renderer=std::make_unique<Renderer>();
    for(const std::string name:{"fires","camp","tower","cart","ruins","west","east"}) {
        const bool fire=name=="fires",camp=name=="camp";
        const auto path=directory/(name+".save");
        auto game=std::make_unique<Game>(path);
        game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game->rememberBalancePreset();
        game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game->seedText=fire?"5":"42";
        game->enableCanyonExpedition(true);
        if(!fire&&!camp) {
            auto profile=game->currentOverrides();
            profile.setValue("canyon.rooms",15);
            game->applyOverrides(profile,game->overrideEditRevision());
        }
        auto &s=*game->run;
        const auto &basin=*s.arena.canyon->basin();
        if(fire) {
            s.jumpDebug(4,false);
        } else if(camp) {
            const auto site=add(basin.camp.value().ring,{0,.85f,0});
            s.walkWithoutInteraction(add(site,{2.1f,0,-1.3f}));
            for(int i=0;i<2800 && s.moveDestination();++i)s.step({});
            require(planarDistance(s.player.position,site)<3,"approach scenic camp");
        } else {
            const auto &rises=basin.crossing->rises;
            require(rises.size()==3,"all three lookout orientations");
            const int room=name=="west"?CanyonCrossing::West:name=="east"?CanyonCrossing::East:
                           rises.at(name=="tower"?0:name=="cart"?1:2).room;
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
        auto reopened=std::make_unique<Game>(file);
        require(reopened->paused && reopened->run && reopened->run->room==room &&
                !reopened->run->godMode && distance(reopened->run->player.position,position)<.08f,
                "reopen site "+name);
        reopened->enableCanyonExpedition(true);
        reopened->perform(Action::Resume);
        const auto &live=*reopened->run;
        if(fire) {
            int tested=0;
            for(const auto &e:live.enemies)if(e.monster==monsterId(33)) {
                require(e.alive && !e.railCarrier && e.environment && !e.environment->spent,"active floor fireplace");
                contact(live,e.position,e.id);
                ++tested;
            }
            require(tested==7,"seven live fireplaces in fifth room");
        } else if(camp) {
            contact(live,add(live.arena.canyon->basin()->camp.value().ring,{0,.85f,0}),0);
        }
        reopened->updateCamera(10);
        BeginDrawing();
        renderer->draw(*reopened);
        CanyonCliffCapture::frame(out/(name+".png"));
        std::cout<<"PASS "<<name<<" seed "<<live.expedition.seed<<" room "<<room+1
                 <<" of "<<live.arena.roomCount()<<" saved, resumed and drawn"<<std::endl;
    }
}
} // namespace junction::sites
