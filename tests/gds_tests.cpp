#include "core/Game.hpp"
#include "core/ExhibitionConfig.hpp"
#include "core/ExhibitionText.hpp"
#include "render/Renderer.hpp"
#include "render/MonsterVisuals.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "platform/Assets.hpp"
#include "world/PedestalGeometry.hpp"
#include "canyon_junction_checks.hpp"
#include "canyon_floor_checks.hpp"
#include "canyon_temple_checks.hpp"
#include "canyon_encounter_checks.hpp"
#include "canyon_cliff_checks.hpp"
#include "canyon_light_checks.hpp"
#include "canyon_camera_checks.hpp"
#include "canyon_relief_checks.hpp"
#include "canyon_dust_checks.hpp"
#include "canyon_camp_checks.hpp"
#include "canyon_barricade_checks.hpp"
#include "autoplay_checks.hpp"
#include "canyon_atlas_checks.hpp"
#include "canyon_mine_checks.hpp"
#include "canyon_expedition_checks.hpp"
#include "hub_expedition_checks.hpp"
#include "canyon_completion_checks.hpp"
#include "canyon_site_checks.hpp"
#include "canyon_actor_checks.hpp"
#include "rlgl.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace dw;
namespace {
void check(bool value,const std::string &message) {
    if(!value)throw std::runtime_error(message);
}
void event(unsigned type,int first,int second=0) {PlayAutomationEvent({0,type,{first,second,0,0}});}
std::string snapshot(const Game &game) {
    return encodeExpedition(*game.run,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub);
}
void configure(Game &game,std::optional<uint64_t> seed=std::nullopt,bool development=false) {
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset(); // Same staged-map boundary as the actual CLI.
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText=seed?std::to_string(*seed):exhibitionSeed();game.enableExhibition(development);
    check(game.run&&game.error.empty(),"demo starts an ordinary expedition: "+game.error);
}
void hubPalette(const std::filesystem::path &directory,const std::filesystem::path &captures) {
    if(!captures.empty())std::filesystem::create_directories(captures);
    auto renderer=std::make_unique<Renderer>();
    for(auto kind:{HubKind::BlackCreek,HubKind::Redstone,HubKind::Frontier}) {
        const std::string name=hubFolder(kind);
        auto game=std::make_unique<Game>(directory/(name+".save"),kind);
        check(game->error.empty(),name+" loads: "+game->error);
        game->updateCamera(1);
        const auto camera=game->camera;
        const auto position=game->town.player.position;
        const auto time=game->town.time;
        // Fort Mercy fades its storm in over real frame time. Compare styles
        // in still air, then exercise the fully developed storm separately.
        game->sandstorm=false;
        renderer->setSandstormStrength(0);
        auto draw=[&](const std::string &label) {
            BeginDrawing();
            renderer->draw(*game);
            rlDrawRenderBatchActive();
            auto image=LoadImageFromScreen();
            EndDrawing();
            if(!captures.empty() && !label.empty())
                check(ExportImage(image,(captures/(label+".png")).string().c_str()),"export "+label);
            // Sample the world around the player, excluding the HUD and FPS counter.
            ImageCrop(&image,{430,245,420,355});
            auto pixels=LoadImageColors(image);
            std::vector<Color> result(pixels,pixels+image.width*image.height);
            UnloadImageColors(pixels);
            UnloadImage(image);
            return result;
        };
        const auto original=draw(name);
        auto changed=[&](const std::vector<Color> &frame) {
            int count=0;
            for(size_t i=0;i<original.size();++i) {
                const auto a=original[i], b=frame[i];
                if(std::abs(a.r-b.r)+std::abs(a.g-b.g)+std::abs(a.b-b.b)>6)++count;
            }
            return count;
        };
        game->visualStyle=VisualStyle::Matte;
        check(changed(draw(""))>10000,name+" retains the separate Matte style");
        game->visualStyle=VisualStyle::Original;
        check(changed(draw(""))<150,name+" restores expedition lighting after Matte");
        game->camera.target=position;
        game->camera.position=add(position,{3.4f,3.8f,5.1f});
        const auto close=draw(name+"-close");
        int teal=0;
        for(int y=300;y<405;++y)for(int x=590;x<690;++x) {
            const auto c=close[(y-245)*420+x-430];
            if(c.g>c.r+12 && c.b>c.r+10 && c.b>55)++teal;
        }
        check(teal>500,name+" shows the expedition coat at close range");
        game->camera=camera;
        if(kind==HubKind::Redstone) {
            game->sandstorm=true;
            renderer->setSandstormStrength(1);
            check(changed(draw("arrival"))>10000,"Fort Mercy retains the arrival sandstorm");
            game->sandstorm=false;
            renderer->setSandstormStrength(0);
            ArrivalQuest::advance(game->campaign,ArrivalStage::Conductor);
            ArrivalQuest::advance(game->campaign,ArrivalStage::Tent);
            check(changed(draw("morning"))>10000,"Fort Mercy still changes from sunset to morning");
        }
        check(game->town.time==time && distance(position,game->town.player.position)==0,name+" rendering leaves player and clock unchanged");
        std::cout<<"PASS hub palette "<<name<<" coat pixels="<<teal<<'\n';
    }
    renderer->unload();
}
void canoeGame(const std::filesystem::path &directory,const std::filesystem::path &captures,
               int seed,int origin,bool preview) {
    const auto path=directory/("canoe-"+std::to_string(seed)+".save");
    auto game=std::make_unique<Game>(path);
    game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game->rememberBalancePreset();
    game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game->seedText=std::to_string(seed);
    game->enableCanyonExpedition(true);
    auto &run=*game->run;
    const auto &routes=run.arena.canyon->basin()->canoes;
    check(routes.size()==1,"one canoe on test seed");
    const auto &route=routes.front();
    const int from=route.side(origin);
    check(from>=0 && route.stops[1-from].room==7,"river connects departure to room 8");
    const auto departure=route.stops[from].shore,arrival=route.stops[1-from].shore;
    if(seed==715) {
        check(route.passage<0 && run.room==origin && run.roomClear,"river-only route from the entrance");
    } else {
        run.jumpDebug(origin,false);
        if(!run.roomClear)run.clearRoomDebug();
    }
    check(!run.rooms[7].visited,"far bank starts undiscovered");
    const auto bridge=*run.arena.canyon->basin()->ford;
    check(bridge.room==origin && bridge.onLanding(departure) && run.arena.roomAt(departure)==origin,
          "depart from a pier across the boundary bridge");
    check(run.canoePrompt().empty(),"cannot board across the river");
    const auto start=run.player.position;
    bool crossed=false;
    run.walkWithoutInteraction(departure);
    for(int tick=0;tick<1000 && run.moveDestination();++tick) {
        run.step({});
        if(!crossed && bridge.onDeck(run.player.position)) {
            crossed=true;
            if(!captures.empty()) {
                std::filesystem::create_directories(captures);
                run.checkpointNeeded=true;
                game->advanceRun(Tick,{});
                std::filesystem::copy_file(path,captures/"bridge.save",std::filesystem::copy_options::overwrite_existing);
                const auto saved=std::make_unique<Game>(captures/"bridge.save");
                check(saved->paused && saved->run && bridge.onDeck(saved->run->player.position) &&
                      distance(saved->run->player.position,run.player.position)<.001f,"resume on the approach");
            }
        }
    }
    check(crossed && run.room==origin && distance(run.player.position,departure)<.6f &&
          run.canoePrompt().starts_with("E / CANOE"),"walk from room centre over bridge to canoe");
    game->perform(Action::Quit);
    if(!captures.empty()) {
        std::filesystem::create_directories(captures);
        std::filesystem::copy_file(path,captures/"canoe.save",std::filesystem::copy_options::overwrite_existing);
    }
    game=std::make_unique<Game>(path);
    check(game->paused && game->run && !game->run->godMode,"reopen playable landing");
    game->enableCanyonExpedition(true);
    game->perform(Action::Resume);
    auto renderer=std::make_unique<Renderer>();
    game->updateCamera(10);
    const auto before=snapshot(*game);
    CanyonCameraChecks::riverMotion(*game,*renderer);
    if(preview) {
        const auto &ford=*game->run->arena.canyon->basin()->ford;
        const auto camera=game->camera;
        const auto target=add(ford.fall,mul(sub(ford.centre,ford.fall),.46f));
        game->camera.position=add(target,sub(camera.position,camera.target));
        game->camera.target=target;
        std::ofstream frames(captures/"river.rgba",std::ios::binary);
        for(int i=0;i<72;++i) {
            BeginDrawing();
            renderer->drawWorld(*game->run,game->camera,false,0,0,0,false,0,i/24.);
            rlDrawRenderBatchActive();
            Image image=LoadImageFromScreen();
            check(image.width==1280 && image.height==800 && image.format==PIXELFORMAT_UNCOMPRESSED_R8G8B8A8,
                  "river preview frame format");
            frames.write(static_cast<const char*>(image.data),image.width*image.height*4);
            UnloadImage(image);
            EndDrawing();
        }
        check(bool(frames),"write river preview");
        game->camera=camera;
    }
    check(snapshot(*game)==before,"river animation leaves the saved expedition unchanged");
    auto frame=[&](const std::string &name) {
        if(captures.empty())return;
        game->updateCamera(10);
        BeginDrawing();
        renderer->draw(*game);
        CanyonCliffCapture::frame(captures/(name+".png"));
    };
    frame("departure");
    if(!captures.empty()) {
        const auto camera=game->camera;
        const auto target=bridge.at(0,bridge.halfSpan*.43f);
        game->camera.position=add(target,sub(camera.position,camera.target));
        game->camera.target=target;
        BeginDrawing();
        renderer->draw(*game);
        CanyonCliffCapture::frame(captures/"bridge.png");
        game->camera=camera;
    }
    Input board;
    board.interact=true;
    game->advanceRun(Tick,board);
    check(game->run->canoeTrip && !game->run->rooms[7].visited,"boarding does not discover the far bank");
    for(int i=0;i<80;++i)game->advanceRun(Tick,{});
    frame("falls");
    const auto position=game->run->player.position;
    const auto elapsed=game->run->canoeTrip.value().elapsed;
    const auto keys=game->run->keys;
    game->perform(Action::Quit);
    game=std::make_unique<Game>(path);
    check(game->paused && game->run && game->run->canoeTrip && !game->run->rooms[7].visited &&
          game->run->canoeTrip->elapsed==elapsed && distance(position,game->run->player.position)<.001f,
          "exact midstream save and reload");
    game->enableCanyonExpedition(true);
    game->perform(Action::Resume);
    for(int i=0;i<75;++i)game->advanceRun(Tick,{});
    frame("midstream");
    const auto finish=[&]() {
        for(int i=0;i<900 && game->run->canoeTrip;++i)game->advanceRun(Tick,{});
        check(!game->run->canoeTrip && game->error.empty(),"finish trip");
    };
    finish();
    auto &s=*game->run;
    check(s.room==7 && s.rooms[7].visited && distance(s.player.position,arrival)<.01f &&
          s.canoePrompt().starts_with("E / CANOE"),"arrive on the other shore");
    frame("arrival");
    const auto target=add(s.arena.rooms[7].center,mul(unit(sub(arrival,s.arena.rooms[7].center)),3.f));
    const auto walk=[&](Vector3 p) {
        s.walkWithoutInteraction(p);
        for(int i=0;i<600 && s.moveDestination();++i)s.step({});
        check(distance(s.player.position,p)<.65f,"walk to and from far room");
    };
    walk(target);
    walk(arrival);
    game->advanceRun(Tick,board);
    check(s.canoeTrip.has_value(),"return trip available");
    finish();
    check(s.room==origin && s.keys==keys && !s.godMode && distance(s.player.position,departure)<.01f,
          "return with ordinary room state and no duplicate charge");
    s.walkWithoutInteraction(start);
    for(int tick=0;tick<1000 && s.moveDestination();++tick)s.step({});
    check(s.room==origin && distance(s.player.position,start)<.65f,"walk back across bridge after return trip");
    std::cout<<"PASS seed "<<seed<<", bridge, pier, first visit by canoe, midstream save and return\n";
}
void playerDamageEffects(Game &game,Renderer &renderer,const std::filesystem::path &captures) {
    game.restartExhibition(false);
    game.update(Tick);
    auto &s=*game.run;
    const auto hp=s.player.totalHealth();
    s.godMode=true;
    check(!s.takeHeartDamage(1),"god mode");
    s.godMode=false;
    s.bookProtectionRemaining=1;
    check(!s.takeHeartDamage(1),"protection");
    s.bookProtectionRemaining=0;
    s.player.dodge=.1f;
    check(!s.takeHeartDamage(1),"dodge protection");
    s.player.dodge=0;
    check(!s.takeHeartDamage(0) && s.combatBursts.empty() && s.player.totalHealth()==hp,
          "blocked hits produced feedback or changed hearts");
    check(s.takeHeartDamage(1) && s.player.totalHealth()==hp-1,"lose half a heart");
    s.drainEvents();
    check(!s.takeHeartDamage(1) && s.combatBursts.size()==1 &&
          s.combatBursts.front().kind==CombatBurst::PlayerHurt &&
          distance(s.combatBursts.front().position,s.player.position)<1e-5f,
          "one injury effect despite repeated contact");
    const auto cue=s.combatBursts.front();
    const auto state=snapshot(game);
    for(int width:{1280,800}) {
        CanyonAtlasChecks::resize(width,width*5/8);
        game.updateCamera(10);
        const auto frame=[&](const std::string &name) {
            BeginDrawing();
            renderer.draw(game);
            rlDrawRenderBatchActive();
            Image image=LoadImageFromScreen();
            EndDrawing();
            if(!captures.empty())
                check(ExportImage(image,(captures/("hurt-"+std::to_string(width)+"-"+name+".png")).string().c_str()),
                      "export injury effect");
            return image;
        };
        s.combatBursts.clear();
        auto base=frame("off");
        s.combatBursts.push_back(cue);
        const int w=base.width,h=base.height;
        for(float t:{0.f,.1f,.21f,.42f}) {
            s.combatBursts.front().age=t;
            auto image=frame(std::to_string(int(std::lround(1000*t))));
            // Recover blend opacity against the actual canyon background.
            const auto opacity=[&](int x,int y) {
                const auto a=GetImageColor(base,x,y),b=GetImageColor(image,x,y);
                const Vector3 tint{248.f-a.r,34.f-a.g,14.f-a.b};
                const Vector3 change{float(b.r-a.r),float(b.g-a.g),float(b.b-a.b)};
                return dot(tint,change)/std::max(1.f,dot(tint,tint));
            };
            const float fade=1.f-t/.42f;
            for(int d:{1,h/16}) {
                const float expected=fade>0?.5f*fade*std::erfc((d+.5f)*16/(h*fade*std::sqrt(2.f))):0.f;
                for(float a:{opacity(d,h/2),opacity(w-1-d,h/2),opacity(w/2,d),opacity(w/2,h-1-d)})
                    check(std::abs(a-expected)<.04f,"all four damage edges scale and fade at "+std::to_string(t));
            }
            check(std::abs(opacity(w/3,h/2))<.01f,"injury tint leaked into central field");
            UnloadImage(image);
        }
        UnloadImage(base);
        check(snapshot(game)==state,"rendering changed saved gameplay");
    }
    s.player.hurt=0;
    check(s.collectHeart(HeartKind::Soul,1) && s.takeHeartDamage(1) && s.combatBursts.size()==2,
          "a new soul-heart hit triggers once");
    s.player.hurt=0;
    check(s.takeHeartDamage(20),"fatal hit");
    s.step({});
    check(s.dead && s.combatBursts.size()==3,"fatal injury produces one cue");
    for(int i=0;i<30;++i)game.update(Tick);
    check(s.combatBursts.back().age>=.42f,"death menu froze the vignette");
    std::cout<<"PASS player damage, blocked hits, invulnerability, four edges at two sizes and fatal fade\n";
}
void combatEffects(const std::filesystem::path &directory,const std::filesystem::path &captures) {
    Game game(directory/"combat-effects.save");
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText="72";
    game.enableExhibition(true,60,true,true,true);
    check(game.run && game.run->arena.isCanyonFloor() && !game.paused,"seed 72 start "+game.error);
    Renderer renderer;
    const auto compare=[&](const std::string &name) {
        game.updateCamera(10);
        auto &settings=game.visualSettings.combatEffects;
        const auto on=settings;
        const auto before=snapshot(game);
        const auto render=[&](const std::string &suffix) {
            BeginDrawing();
            renderer.draw(game);
            rlDrawRenderBatchActive();
            Image image=LoadImageFromScreen();
            EndDrawing();
            if(!captures.empty()) {
                std::filesystem::create_directories(captures);
                check(ExportImage(image,(captures/(name+suffix+".png")).string().c_str()),"export "+name);
            }
            return image;
        };
        settings.dodge.intensity=settings.hit.intensity=settings.death.intensity=0;
        auto off=render("-off");
        settings=on;
        auto active=render("");
        const auto a=LoadImageColors(off),b=LoadImageColors(active);
        size_t changed=0;
        for(int i=0;i<off.width*off.height;++i)
            if(std::abs(a[i].r-b[i].r)+std::abs(a[i].g-b[i].g)+std::abs(a[i].b-b[i].b)>20) ++changed;
        UnloadImageColors(a);UnloadImageColors(b);UnloadImage(off);UnloadImage(active);
        std::cout<<name<<" changed pixels "<<changed<<std::endl;
        check(changed>12 && snapshot(game)==before,"visible effect with unchanged simulation for "+name);
    };
    for(bool moving:{false,true}) {
        game.restartExhibition(false);
        game.update(Tick);
        auto &s=*game.run;
        Input in;
        in.aimDirection=Vector3{1,0,0};
        if(moving)in.movement=*in.aimDirection;
        auto coarse=std::make_unique<Simulation>(s);
        for(int i=0;i<12;++i) {
            in.dodge=i==0;
            s.step(in);
            if(i%2==0)coarse->step(in,2*Tick);
        }
        check(s.player.dodgeMoving==moving && s.combatBursts.size()==12 &&
              coarse->combatBursts.size()==s.combatBursts.size(),"fixed dodge emission");
        for(size_t i=0;i<s.combatBursts.size();++i) {
            const auto &b=s.combatBursts[i];
            check(b.kind==CombatBurst::Dodge && b.dust==(i%4==0) &&
                  std::abs(b.age-coarse->combatBursts[i].age)<1e-5f,"dodge pulse age and dust cadence");
        }
        compare(moving?"slide":"standing");
        for(int i=0;i<70;++i)s.step({});
        check(s.combatBursts.empty(),"dodge effects expire");
    }
    game.restartExhibition(false);
    game.update(Tick);
    auto &s=*game.run;
    // Isolate one real shooter on the quiet starting pad. Use the actual gun,
    // projectile collision and ordinary damage/kill path for both frames.
    const auto target=s.spawnMonster(monsterId(12),add(s.player.position,{4,0,0}));
    auto *enemy=s.findEnemy(target);
    check(enemy && enemy->alive,"spawn a target");
    enemy->cooldown=10;
    Event blocked;
    blocked.type=EventType::Damage;blocked.damage=0;blocked.target=target;blocked.position=enemy->position;
    s.queueRoot(blocked);s.drainEvents();
    check(s.combatBursts.empty(),"zero damage produces no hit");
    const auto kills=s.stats.kills;
    bool hit=false;
    for(int i=0;i<240 && s.stats.kills==kills;++i) {
        const auto *body=s.findEnemy(target);
        check(body && body->alive,"live target");
        Input shot;shot.aim=body->position;shot.fire=true;
        s.step(shot);
        if(!hit && !s.combatBursts.empty() && s.stats.kills==kills) {
            check(s.combatBursts.size()==1 && s.combatBursts.front().kind==CombatBurst::Hit,"one hit");
            hit=true;
            for(int j=0;j<4;++j)s.step({});
            compare("hit");
        }
    }
    check(hit && s.stats.kills==kills+1 && s.combatBursts.size()>=2 &&
          s.combatBursts[s.combatBursts.size()-2].kind==CombatBurst::Hit &&
          s.combatBursts.back().kind==CombatBurst::Death,"lethal hit adds a kill burst");
    for(int j=0;j<6;++j)s.step({});
    compare("kill");
    auto saved=snapshot(game);
    s.combatBursts.clear();
    check(snapshot(game)==saved,"transient effects do not enter a save");
    playerDamageEffects(game,renderer,captures);
    std::cout<<"PASS combat effects, both dodges, fixed clock, real projectile hit and kill, rendering and saves\n";
}
void catalog(const std::filesystem::path &directory,uint64_t first=2,uint64_t last=2) {
    for(uint64_t seed=first;seed<=last;++seed) {
        Game game(directory/("seed-"+std::to_string(seed)+".save"));configure(game,seed);
        const auto &run=*game.run;
        std::cout<<"SEED "<<seed<<" rooms="<<run.arena.roomCount()<<" zoom="<<game.cameraZoomPercent()<<" speed="<<run.player.attributes.speed
                 <<" damage="<<run.player.shotDamage<<" preset="<<game.balancePreset.revision()<<'\n';
        std::set<std::string> variety;int largest=0,combat=0,total=0;
        for(int i=0;i<run.arena.roomCount();++i) {
            const auto &r=run.arena.rooms[size_t(i)];
            std::cout<<"ROOM "<<i+1<<" kind="<<int(r.kind)<<" source="<<r.sourceCombatTemplate<<" secret="<<r.secret<<" super="<<r.superSecret<<" adjacent=";
            for(int p:r.passages)for(int other:run.arena.passages[size_t(p)].rooms)if(other!=i)std::cout<<other+1<<',';
            std::cout<<" enemies=";
            int threats=0;
            for(const auto &e:run.roomEnemies(i)) {
                std::cout<<monsterIdText(e.monster)<<',';
                const auto *definition=run.content->monster(e.monster);
                if(r.kind==RoomKind::Combat&&definition&&!definition->roomHazard){variety.insert(monsterIdText(e.monster));++threats;}
            }
            if(r.kind==RoomKind::Combat){largest=std::max(largest,threats);total+=threats;++combat;}
            std::cout<<'\n';
        }
        std::cout<<"CANDIDATE "<<seed<<" variety="<<variety.size()<<" max_room="<<largest<<" total="<<total<<" combats="<<combat<<" types=";
        for(const auto &id:variety)std::cout<<id<<',';
        std::cout<<'\n';
    }
}
void navigation(Game &game) {
    auto &run=*game.run;
    // Geometry-only audit: clear combat and unlock doors in this test fixture.
    // No such modifications are used by the public exhibition mode.
    for(int i=0;i<run.arena.roomCount();++i){run.jumpDebug(i);run.clearRoomDebug();}
    for(auto &p:run.arena.passages){p.locked=false;p.sealed={false,false};if(p.secret)p.discovered=true;}
    run.arena.rebuildWalls();
    int routes=0,walks=0;
    for(int i=0;i<run.arena.roomCount();++i) {
        run.jumpDebug(i);
        const auto &room=run.arena.rooms[size_t(i)];
        const auto origin=run.player.position;
        std::vector<Vector3> targets;
        for(int p:room.passages) {
            const auto &door=run.arena.passages[size_t(p)];
            const int side=door.rooms[0]==i?0:1;
            targets.push_back(door.secret?run.arena.doorPosition(p,side):run.arena.doorApproach(p,side));
        }
        if(room.kind==RoomKind::Power||room.kind==RoomKind::Boss)targets.push_back(run.rewardPosition(i));
        if(i==run.finalRoom())targets.push_back(run.arena.exit);
        if(room.kind==RoomKind::Shop)targets.push_back(room.objective);
        for(auto target:targets) {
            // Interaction positions may be solid (pedestal/shop body). Check a
            // reachable approach within the normal interaction distance.
            bool reachable=false;Vector3 goal{};
            for(float radius:{0.f,.8f,1.4f,2.f})for(int n=0;n<16&&!reachable;++n) {
                const float a=n*Pi/8;auto at=add(target,{radius*std::cos(a),0,radius*std::sin(a)});at.y=origin.y;
                if((room.kind==RoomKind::Power||room.kind==RoomKind::Boss)&&planarDistance(target,run.rewardPosition(i))<.1f&&
                   pedestalGeometry::intersects(at,at,target,.48f))continue;
                if(run.arena.blocked(at,.48f)||run.arena.roomAt(at)!=i)continue;
                const auto route=run.arena.path(origin,at,.48f);
                if(!route.empty()||planarDistance(origin,at)<.2f){reachable=true;goal=at;}
            }
            check(reachable,"reachable demo interaction/door: room "+std::to_string(i+1));++routes;
            run.jumpDebug(i);run.player.position=origin;run.player.velocity={};
            const bool rewardTarget=(room.kind==RoomKind::Power||room.kind==RoomKind::Boss)&&planarDistance(target,run.rewardPosition(i))<.1f;
            const bool exitTarget=i==run.finalRoom()&&planarDistance(target,run.arena.exit)<.1f;
            Input input;input.moveTarget=rewardTarget?target:goal;run.step(input);
            if(rewardTarget) {
                // A click on a pedestal deliberately selects a reachable edge,
                // not its solid centre or an arbitrary point on the far side.
                goal=run.moveDestination().value_or(run.player.position);
                check(planarDistance(goal,target)<2.6f,"pedestal route ends within collection range");
            }
            for(int step=0;step<3600&&(planarDistance(run.player.position,goal)>.3f||
                (rewardTarget&&!run.rooms[size_t(i)].rewardTaken))&&!(exitTarget&&run.floorExitRequested);++step)run.step({});
            check(planarDistance(run.player.position,goal)<=.3f||(exitTarget&&run.floorExitRequested),"actual movement reaches demo approach: room "+std::to_string(i+1)+" distance="+std::to_string(planarDistance(run.player.position,goal)));++walks;
            if(rewardTarget)check(run.rooms[size_t(i)].rewardTaken,"actual approach collects the ordinary reward: room "+std::to_string(i+1));
        }
    }
    std::cout<<"PASS geometry approaches="<<routes<<" actual_walks="<<walks<<" rooms="<<run.arena.roomCount()<<'\n';
}
}
int main(int argc,char **argv) {
    const auto directory=std::filesystem::temp_directory_path()/("roughshod-gds-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        if(argc==2 && std::string(argv[1])=="--canyon-slots") { junction::encounterSamples(); return 0; }
        if(argc==2 && std::string_view(argv[1])=="--autoplay-abilities") {
            pilotChecks::abilities(directory);
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc==2 && std::string_view(argv[1])=="--autoplay-profiles") {
            pilotChecks::profiles(directory);
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc==2 && std::string_view(argv[1])=="--autoplay-economy") {
            pilotChecks::economy(directory);
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && (std::string_view(argv[1])=="--temple-pass" || std::string_view(argv[1])=="--elevated-size")) {
            if(argc>2) {
                SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);
                InitWindow(1280,800,"Temple Pass");SetTargetFPS(0);
                check(IsWindowReady(),"graphics display available");
            }
            if(std::string_view(argv[1])=="--elevated-size")junction::elevatedSize(directory,argc>2 ? argv[2] : "");
            else junction::templePass(directory,argc>2 ? argv[2] : "");
            if(argc>2)CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string_view(argv[1])=="--autoplay-route") {
            pilotChecks::route(directory,argc>2 ? argv[2] : "");
            std::filesystem::remove_all(directory);
            return 0;
        }
        SetTraceLogLevel(LOG_ERROR);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1280,800,"Roughshod exhibition checks");
        check(IsWindowReady(),"graphics display available");SetExitKey(KEY_NULL);SetTargetFPS(0);
        if(argc>1 && std::string_view(argv[1])=="--hub-expedition") {
            junction::hubExpedition(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string_view(argv[1])=="--hub-palette") {
            hubPalette(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string_view(argv[1])=="--autoplay") {
            pilotChecks::test(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string_view(argv[1])=="--barricades") {
            junction::barricades(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string_view(argv[1])=="--canyon-hud") {
            const std::filesystem::path out=argc>2 ? argv[2] : "";
            if(!out.empty())std::filesystem::create_directories(out);
            {
                Renderer renderer;
                CanyonAtlasChecks::hud(directory,out,renderer);
            }
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string_view(argv[1])=="--canoe") {
            const std::filesystem::path captures=argc>2 ? argv[2] : "";
            const bool preview=argc==4 && std::string_view(argv[3])=="--preview" && !captures.empty();
            canoeGame(directory,captures,72,1,preview);
            canoeGame(directory,captures.empty() ? captures : captures/"seed-715",715,0,preview);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string_view(argv[1])=="--combat-effects") {
            combatEffects(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if((argc==2 || argc==3) && std::string_view(argv[1])=="--canyon-treads") {
            junction::stairReview(directory,argc==3?argv[2]:"");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc==2 && std::string_view(argv[1])=="--canyon-soil") {
            CanyonLightCheck::scenery(directory,{});
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc==3 && (std::string_view(argv[1])=="--canyon-light" || std::string_view(argv[1])=="--canyon-daylight")) {
            if(std::string_view(argv[1])=="--canyon-daylight")CanyonLightCheck::scenery(directory,argv[2]);
            else CanyonLightCheck::run(argv[2]);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && (std::string(argv[1])=="--canyon-actors" || std::string(argv[1])=="--canyon-visibility" ||
                      std::string(argv[1])=="--canyon-firelight" || std::string(argv[1])=="--canyon-outlaw" ||
                      std::string_view(argv[1])=="--canyon-outlaw-second" ||
                      std::string(argv[1])=="--canyon-wildlife" || std::string(argv[1])=="--canyon-pursuit" ||
                      std::string_view(argv[1])=="--canyon-span" || std::string_view(argv[1])=="--canyon-underpass")) {
            const std::string_view command=argv[1];
            const bool expedition=argc>2 && std::string_view(argv[argc-1])=="--expedition";
            junction::castReview(directory,argc>(expedition?3:2) ? argv[2] : "",
                command=="--canyon-underpass"?junction::CastReview::Underpass:
                command=="--canyon-span"?junction::CastReview::Span:
                command=="--canyon-pursuit"?junction::CastReview::Pursuit:
                command=="--canyon-wildlife"?junction::CastReview::Wildlife:
                command=="--canyon-outlaw"?junction::CastReview::Outlaw:
                command=="--canyon-outlaw-second"?junction::CastReview::SecondOutlaw:
                command=="--canyon-visibility"?junction::CastReview::Visibility:
                command=="--canyon-firelight"?junction::CastReview::Firelight:junction::CastReview::All,expedition);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc==3 && std::string_view(argv[1])=="--canyon-bank-map") {
            CanyonAtlasChecks::riverViews(directory,argv[2]);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc==4 && (std::string_view(argv[1])=="--canyon-stride" ||
                       std::string_view(argv[1])=="--canyon-river-motion")) {
            if(std::string_view(argv[1])=="--canyon-stride")
                junction::sites::strideFrames(directory,argv[2],argv[3]);
            else junction::sites::riverMotion(directory,argv[2],argv[3]);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if((argc==3 && (std::string_view(argv[1])=="--canyon-landing" || std::string_view(argv[1])=="--canyon-bank" ||
                        std::string_view(argv[1])=="--canyon-sites")) ||
           ((argc==2 || argc==3) && std::string_view(argv[1])=="--canyon-ford")) {
            if(std::string_view(argv[1])=="--canyon-ford")
                junction::sites::river(directory,argc==3?std::filesystem::path(argv[2]):directory/"river");
            else if(std::string_view(argv[1])=="--canyon-sites")junction::sites::review(directory,argv[2]);
            else junction::completion::stairLanding(directory,argv[2],std::string_view(argv[1])=="--canyon-bank");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc==4 && std::string(argv[1])=="--canyon-checkpoints") {
            junction::completion::checkPreviews(directory,argv[2],argv[3]);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc==3 && std::string(argv[1])=="--canyon-hatch") {
            junction::completion::hatch(directory,argv[2]);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--canyon-rails") {
            junction::completion::railReview(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string_view(argv[1])=="--canyon-travel-review") {
            junction::completion::travelReview(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if((argc>1 && std::string_view(argv[1])=="--canyon-completion") ||
           (argc==4 && std::string_view(argv[1])=="--canyon-pressure")) {
            junction::completion::run(directory,argc>2 ? std::stoi(argv[2]) : 42,argc>3 ? argv[3] : "",
                                      std::string_view(argv[1])=="--canyon-pressure");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--canyon-expedition") {
            junction::expeditionReview(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--canyon-mines") {
            junction::mineReview(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && (std::string_view(argv[1])=="--canyon-atlas" ||
                      std::string_view(argv[1])=="--canyon-routes" ||
                      std::string_view(argv[1])=="--canyon-map-range" ||
                      std::string_view(argv[1])=="--canyon-map-snap")) {
            if(std::string_view(argv[1])=="--canyon-atlas" || std::string_view(argv[1])=="--canyon-routes") {
                bool displays=false,perimeter=false;
                std::filesystem::path output;
                for(int i=2;i<argc;++i) {
                    const std::string_view arg=argv[i];
                    if(arg=="--displays")displays=true;
                    else if(arg=="--perimeter")perimeter=true;
                    else if(!arg.starts_with("--") && output.empty())output=argv[i];
                    else throw std::invalid_argument("Unknown canyon atlas test option");
                }
                CanyonAtlasChecks::run(directory,output,std::string_view(argv[1])=="--canyon-routes",
                                       displays,perimeter);
            } else CanyonAtlasChecks::mapRange(directory,argc>2 ? argv[2] : "",
                                             std::string_view(argv[1])=="--canyon-map-snap");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--canyon-camp") {
            CanyonCampChecks::run(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--canyon-dust") {
            CanyonDustChecks::run(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--breakable-cover") {
            CanyonCameraChecks::breakableCover(directory);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--room-relief") {
            checkRoomRelief(directory);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--wind-plateau") {
            CanyonCameraChecks::windPlateau(directory);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--ancient-ruins") {
            CanyonCameraChecks::cliffScenery(directory,"view.ancient_ruins");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--abandoned-settlement") {
            CanyonCameraChecks::cliffScenery(directory,"view.abandoned_settlement");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--eroded-sandstone") {
            CanyonCameraChecks::cliffScenery(directory,"view.eroded_sandstone");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--desert-oasis") {
            CanyonCameraChecks::desertOasis(directory);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--collapsed-canyon") {
            CanyonCameraChecks::collapsedCanyon(directory);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--canyon-dry-basin") {
            CanyonCameraChecks::dryBasin(directory);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--canyon-cactus-valley") {
            CanyonCameraChecks::cactusValley(directory);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--canyon-vista-shadows") {
            CanyonCameraChecks::vistaShadows(directory);
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--canyon-camera") {
            CanyonCameraChecks::run(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1 && std::string(argv[1])=="--canyon-encounter") {
            junction::encounter(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if (argc>1 && (std::string(argv[1])=="--canyon-floor" || std::string(argv[1])=="--canyon-floor-sweep")) {
            junction::floorReview(directory,argc>2 ? argv[2] : "",std::string(argv[1])=="--canyon-floor-sweep");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        const bool contours=argc==4 && std::string(argv[1])=="--cliff-contours";
        if (contours || (argc==3 && (std::string(argv[1])=="--cliff-audit" || std::string(argv[1])=="--cliff-floor-audit" ||
                                    std::string(argv[1])=="--canyon-dressing"))) {
            SetTraceLogLevel(LOG_WARNING);
            CanyonCliffCapture::run(directory,argv[2],std::string(argv[1])=="--canyon-dressing",
                                    contours || std::string(argv[1])=="--cliff-floor-audit",contours ? argv[3] : "");
            CloseWindow();std::filesystem::remove_all(directory);return 0;
        }
        if (argc>1 && (std::string(argv[1])=="--canyon-junction" || std::string(argv[1])=="--canyon-crossing")) {
            auto checkCanyon=std::string(argv[1])=="--canyon-crossing" ? junction::crossing : junction::review;
            checkCanyon(directory,argc>2 ? argv[2] : "");
            CloseWindow();
            std::filesystem::remove_all(directory);
            return 0;
        }
        if(argc>1&&std::string(argv[1])=="--catalog") {
            catalog(directory,argc>2?std::stoull(argv[2]):2,argc>3?std::stoull(argv[3]):2);CloseWindow();std::filesystem::remove_all(directory);return 0;
        }
        // The default GDS check takes an optional output directory. Never
        // mistake a misspelled test selector for a screenshot directory.
        if(argc>1 && std::string_view(argv[1]).starts_with("--"))
            throw std::invalid_argument("Unknown review option "+std::string(argv[1]));
        Game game(directory/"campaign.save");configure(game);
        check(!game.balancePreset.sourceSacrificeRooms&&!game.run->sacrificeTuning.enabled,"sacrifice generation and payment disabled");
        for(const auto &room:game.run->arena.rooms)check(!room.sacrifice,"no sacrifice rooms");
        for(const auto &item:game.run->content->items())if(item.id.package=="isaac") {
            const auto renamed=exhibitionText(item.name);
            check(renamed!=item.name,"public item renamed: "+item.name);
            check(exhibitionText(renamed)==renamed,"public names remain stable when wrapped");
            const auto description=exhibitionText(item.description);
            check(exhibitionText(description)==description,"description replacement is stable");
            for(const auto &forbidden:{"Pooter","Charger","Tears","tear per","source Tears"})
                check(description.find(forbidden)==std::string::npos,"public description: "+description);
        }
        check(exhibitionText("C / YUM HEART 4/4")=="C / RESTORATIVE FLASK 4/4","HUD all-caps active name");
        check(exhibitionText("TEMPERANCE")=="BLOOD CONTRACT","card renamed");
        check(exhibitionText("CANCEROUS SCREWDRIVER")=="CANCEROUS SCREWDRIVER","whole-word names only");
        check(game.run->arena.rooms.front().kind==RoomKind::Empty&&game.run->roomClear&&game.run->roomThreats()==0&&game.run->enemies.empty(),"starting room is safe and empty");
        check(game.run->stats.rooms==1,"safe entrance has ordinary clear accounting");
        for(int i=1;i<game.run->arena.roomCount();++i) {
            const auto &room=game.run->arena.rooms[size_t(i)];
            if(!room.secret&&!room.superSecret)check(room.kind!=RoomKind::Empty,"only the entrance is a quiet ordinary room");
        }
        // Rasterize the actual warning function in both helper states. This
        // catches the old line even when no enemy name or selection ring exists.
        const auto beforeWarnings=snapshot(game);
        for(int type:{14,249}) {
            std::optional<Enemy> bee;
            for(int i=0;i<game.run->arena.roomCount();++i)for(const auto &e:game.run->roomEnemies(i))
                if(e.monster==monsterId(type))bee=e;
            check(bee.has_value(),"selected demo contains both shooting bee variants");
            bee->state=EnemyState::Windup;bee->target=add(bee->position,{6,0,0});
            const Camera3D camera{add(bee->position,{10,20,10}),bee->position,{0,1,0},32,CAMERA_ORTHOGRAPHIC};
            for(bool helpers:{false,true}) {
                BeginDrawing();ClearBackground(BLACK);BeginMode3D(camera);
                drawMonsterWarning(*bee,*game.run,helpers);
                EndMode3D();rlDrawRenderBatchActive();
                Image shot=LoadImageFromScreen();Color *pixels=LoadImageColors(shot);
                int drawn=0;for(int n=0;n<shot.width*shot.height;++n)if(pixels[n].r||pixels[n].g||pixels[n].b)++drawn;
                UnloadImageColors(pixels);
                if(argc>1) {
                    std::filesystem::create_directories(argv[1]);
                    const auto name="bee-"+std::to_string(type)+(helpers?"-helpers-on.png":"-helpers-off.png");
                    check(ExportImage(shot,(std::filesystem::path(argv[1])/name).string().c_str()),"bee helper capture");
                }
                UnloadImage(shot);EndDrawing();
                check(helpers?drawn>20:drawn==0,"bee aiming guide respects visual helpers");
                std::cout<<"PASS bee="<<type<<" helpers="<<helpers<<" warning_pixels="<<drawn<<'\n';
            }
        }
        check(snapshot(game)==beforeWarnings,"bee warning rendering never mutates combat");
        Renderer renderer;
        auto frame=[&](float dt=Tick){game.update(dt);BeginDrawing();auto action=renderer.draw(game);EndDrawing();game.perform(action);};
        auto key=[&](int k){event(2,k);frame();event(1,k);frame();};
        auto click=[&](int x,int y){event(7,x,y);frame();event(6,MOUSE_BUTTON_LEFT);frame();event(5,MOUSE_BUTTON_LEFT);frame();};
        auto capture=[&](const char *name) {
            if(argc<2)return;
            std::filesystem::create_directories(argv[1]);
            BeginDrawing();renderer.draw(game);rlDrawRenderBatchActive();
            Image image=LoadImageFromScreen();check(ExportImage(image,(std::filesystem::path(argv[1])/name).string().c_str()),"capture exported");UnloadImage(image);EndDrawing();
        };
        const auto original=snapshot(game);
        const auto camera=game.camera;
        check(game.cameraZoomPercent()==165&&game.visualSettings.vegetation==250&&!game.visualSettings.visualHelpers,"accepted presentation baseline");
        auto preset=BalancePreset::load(sourceAssetDirectory()/"gds/preset.json",defaultMechanics()->fingerprint());
        preset.sourceSacrificeRooms=false;preset.sacrifice.enabled=false;
        check(game.balancePreset.revision()==preset.revision()&&game.run->roomSizeScale==preset.roomSizeScale&&game.run->routeLengthScale==preset.routeLengthScale,"complete preset includes staged map and boss choices");
        check(!game.debug&&!game.run->godMode&&game.run->player.hp==6,"normal health and no cheats");
        frame();capture("01-title.png");
        key(KEY_W);key(KEY_UP);check(snapshot(game)==original,"title freezes simulation");
        click(200,510);check(game.controlsOpen,"mouse controls button");capture("02-controls.png");
        key(KEY_ESCAPE);check(!game.controlsOpen&&game.exhibition->title,"controls returns to title");
        click(200,445);check(!game.exhibition->title&&!game.paused,"mouse Play starts same run");
        const auto start=game.run->player.position;
        event(2,KEY_W);for(int i=0;i<12;++i)frame();event(1,KEY_W);frame();
        check(planarDistance(start,game.run->player.position)>.1f,"actual WASD moves");
        const auto shots=game.run->stats.shots;
        event(7,800,400);event(6,MOUSE_BUTTON_RIGHT);for(int i=0;i<80;++i)frame();event(5,MOUSE_BUTTON_RIGHT);frame();
        check(game.run->stats.shots>shots,"actual right mouse shoots");
        capture("03-play.png");
        const int charges=game.run->dynamite;
        const auto offset=sub(game.camera.position,game.camera.target);
        event(2,KEY_Q);for(int i=0;i<12;++i)frame();event(1,KEY_Q);frame();
        check(game.run->dynamite==charges-1,"held Q places exactly one dynamite charge in the demo");
        check(distance(offset,sub(game.camera.position,game.camera.target))<.001f,"Q placement does not rotate the demo camera");
        check(std::count_if(game.run->hazards.begin(),game.run->hazards.end(),[](const auto &h){return h.alive&&h.kind==HazardKind::PlayerDynamite;})==1,"Q creates a real lit dynamite charge");
        key(KEY_B);check(game.run->dynamite==charges-1,"old B binding is inactive in the demo");
        capture("09-q-dynamite.png");
        for(int k:{KEY_F1,KEY_F2,KEY_F4,KEY_F7,KEY_GRAVE})key(k);
        check(!game.debug&&!game.run->godMode&&!game.editorRequested&&!game.balanceOpen,"developer shortcuts disabled");
        const auto protectedState=snapshot(game);
        for(Action a:{Action::OpenBalance,Action::Reset,Action::EditTown,Action::HealthUp,Action::DamageUp,Action::ApplyMapChanges,Action::Hub,Action::Retreat,Action::ToggleVisualHelpers,Action::DevelopmentFpsDown,Action::DevelopmentFpsUp,Action::DevelopmentFpsUncapped})game.perform(a);
        check(snapshot(game)==protectedState&&!game.balanceOpen&&game.screen==Screen::Expedition,"hidden actions cannot bypass exhibition boundary");
        check(game.exhibition->frameCap==60,"booth frame limit cannot be changed through developer actions");
        key(KEY_ESCAPE);check(game.paused,"Escape pauses");capture("04-pause.png");
        const auto pauseState=snapshot(game);key(KEY_W);check(snapshot(game)==pauseState,"pause freezes simulation");
        click(200,615);check(game.exhibition->confirmRestart,"new visitor requires confirmation");capture("05-reset.png");
        key(KEY_ESCAPE);check(!game.exhibition->confirmRestart&&game.paused,"cancel keeps current attempt");
        key(KEY_ESCAPE);check(!game.paused,"Escape resumes");
        game.run->dead=true;game.run->player.hp=0;frame();capture("06-defeat.png");
        key(KEY_ENTER);check(game.run&&!game.run->dead&&game.run->player.hp==6&&game.run->stats.shots==0,"death retry restores baseline");
        game.campaign.setFlag("gds-test-progress",true);game.visualSettings.vegetation=10;game.audioSettings.muted=true;
        game.perform(Action::ExhibitionTitle);
        check(snapshot(game)==original&&game.campaign.data().history.empty()&&!game.campaign.data().world.flags.contains("gds-test-progress"),"complete visitor reset restores exact fresh snapshot and campaign");
        check(game.visualSettings==game.exhibition->visuals&&game.audioSettings==game.exhibition->audio&&distance(game.camera.position,camera.position)<.001f,"reset restores visual/audio/camera settings");
        navigation(game);
        game.perform(Action::ExhibitionPlay);game.perform(Action::InspectBuild);capture("08-public-items.png");
        game.perform(Action::ExhibitionTitle);game.perform(Action::ExhibitionPlay);frame();
        auto &run=*game.run;run.jumpDebug(run.finalRoom());run.clearRoomDebug();
        check(run.bossKilled&&run.canUseFloorExit(),"boss fixture has a usable exit");
        run.floorExitRequested=true;frame();check(game.run&&game.run->floor==0&&!game.run->floorExitRequested,"cannot descend or skip boss reward");
        // Take the normal physical reward; fixture clearance is explicitly not
        // a combat balance test. Completion still uses the real exit request.
        run.player.position=pedestalGeometry::approach(run.rewardPosition(run.finalRoom()),{1,0,0},.85f);
        run.step({},Tick);
        check(run.rooms[size_t(run.finalRoom())].rewardTaken,"ordinary boss reward collected");
        run.floorExitRequested=true;frame();
        check(!game.run&&game.screen==Screen::Summary&&game.lastSummary.reason==EndReason::Victory&&game.lastSummary.floor==0,"victory completes first floor without descent");capture("07-complete.png");
        key(KEY_ENTER);check(game.run&&game.run->floor==0&&!game.run->bossKilled&&game.run->items.empty(),"win Play Again starts clean");
        event(2,KEY_LEFT_CONTROL);event(2,KEY_LEFT_SHIFT);key(KEY_F12);event(1,KEY_LEFT_SHIFT);event(1,KEY_LEFT_CONTROL);frame();
        check(game.exhibition->title&&snapshot(game)==original,"operator reset returns to clean title");
        for(int i=0;i<5;++i){game.perform(Action::ExhibitionRestart);game.perform(Action::ExhibitionTitle);check(snapshot(game)==original,"repeated reset deterministic");}
        Game ordinary(directory/"ordinary.save");check(ordinary.debug&&!ordinary.exhibition,"ordinary development mode retained");ordinary.perform(Action::OpenBalance);check(ordinary.balanceOpen,"ordinary tuning retained");ordinary.perform(Action::CloseBalance);
        ordinary.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");ordinary.rememberBalancePreset();ordinary.nextBalancePreset->sourceSacrificeRooms=false;ordinary.nextBalancePreset->sacrifice.enabled=false;ordinary.visualSettings=game.exhibition->visuals;ordinary.seedText=exhibitionSeed();ordinary.launch(true);
        std::set<EntityId> identities;
        int originalThreats=0,demoThreats=0,bosses=0,hazards=0;
        for(int i=0;i<ordinary.run->arena.roomCount();++i) {
            const auto &before=ordinary.run->roomEnemies(i),&after=game.run->roomEnemies(i);
            const auto ordinaryThreat=[&](const Enemy &e) {
                const auto *d=ordinary.run->content->monster(e.monster);
                return e.alive&&!e.friendly&&e.kind!=EnemyKind::Boss&&!e.componentOwner&&
                    !(d&&(d->roomHazard||ordinary.run->content->monsterBoss(e.monster)||ordinary.run->content->environmentActor(e.monster)));
            };
            const auto count=std::count_if(before.begin(),before.end(),ordinaryThreat);
            const auto doubled=std::count_if(after.begin(),after.end(),ordinaryThreat);
            const bool seededQuiet=ordinary.run->arena.rooms[size_t(i)].kind==RoomKind::Empty&&game.run->arena.rooms[size_t(i)].kind==RoomKind::Combat;
            const auto expected=(seededQuiet&&count==0?1:count)*exhibitionConfig().enemyCopies;
            check(doubled==expected,"exact enemy count in room "+std::to_string(i+1));
            std::cout<<"ROOM "<<i+1<<" ordinary="<<doubled<<" kind="<<int(game.run->arena.rooms[size_t(i)].kind)<<'\n';
            originalThreats+=int(count);demoThreats+=int(doubled);
            for(const auto &e:before) {
                const auto found=std::find_if(after.begin(),after.end(),[&](const auto &other){return other.id==e.id;});
                check(found!=after.end()&&found->monster==e.monster&&found->hp==e.hp&&distance(found->position,e.position)<.001f,"original body unchanged");
                if(e.kind==EnemyKind::Boss)++bosses;
                if(e.environment)++hazards;
            }
            for(const auto &e:after) {
                check(identities.insert(e.id).second,"unique actor identity across rooms");
                if(std::none_of(before.begin(),before.end(),[&](const auto &old){return old.id==e.id;})) {
                    check(!game.run->arena.blocked(e.position,e.radius),"new body clear of terrain");
                    for(const auto &other:after)if(other.id!=e.id)check(planarDistance(e.position,other.position)>=e.radius+other.radius,"new body does not overlap another actor");
                }
            }
        }
        std::cout<<"PASS enemies "<<originalThreats<<" -> "<<demoThreats<<", bosses="<<bosses<<", environment actors="<<hazards<<'\n';
        check(ordinary.run->player.attributes.speed==game.run->player.attributes.speed&&ordinary.run->player.attributes.tearsPerSecond==game.run->player.attributes.tearsPerSecond&&ordinary.run->player.attributes.shotSpeed==game.run->player.attributes.shotSpeed&&ordinary.run->player.attributes.rangeTiles==game.run->player.attributes.rangeTiles&&ordinary.run->player.shotDamage==game.run->player.shotDamage,"player balance unchanged");
        ordinary.run->multiplyInitialRoomEnemies(exhibitionConfig().enemyCopies);
        ordinary.run->announce("Explore the canyon. Find an upgrade. Defeat the boss.",8);
        check(snapshot(ordinary)==original,"demo equals ordinary game plus only the documented sacrifice, population and welcome overrides");
        const auto ordinaryOffset=sub(ordinary.camera.position,ordinary.camera.target);
        const int ordinaryCharges=ordinary.run->dynamite;
        event(2,KEY_Q);ordinary.update(Tick);event(1,KEY_Q);ordinary.update(Tick);
        check(ordinary.run->dynamite==ordinaryCharges&&distance(ordinaryOffset,sub(ordinary.camera.position,ordinary.camera.target))>.01f,"ordinary Q still rotates without placing dynamite");
        event(2,KEY_B);ordinary.update(Tick);event(1,KEY_B);ordinary.update(Tick);
        check(ordinary.run->dynamite==ordinaryCharges-1,"ordinary B still places dynamite");
        std::cout<<"PASS demo Q placement/held-key/camera and ordinary Q/B controls\n";
        // A visitor walking away must leave a fresh, frozen run behind the movie.
        BeginDrawing();EndDrawing(); // Drain the ordinary B-release event.
        game.perform(Action::ExhibitionTitle);frame();
        check(game.exhibition->attractAfter==60,"default attract delay is 60 seconds");
        game.exhibition->idleSeconds=59.9f;
        event(2,KEY_W);frame(.25f);event(1,KEY_W);frame();
        check(!game.exhibition->attract&&game.exhibition->idleSeconds==0,"held visitor input prevents idle takeover");
        game.perform(Action::ExhibitionPlay);frame();
        game.run->player.hp=2;game.paused=true;game.audioSettings.muted=true;
        game.exhibition->idleSeconds=59.9f;frame(.25f);
        check(game.exhibition->attract&&game.exhibition->title&&snapshot(game)==original,"idle paused attempt resets exactly before trailer");
        check(game.audioSettings.muted&&renderer.attractVideoPlaying(),"trailer preserves operator mute and starts real video");
        for(int i=0;i<5;++i)frame();
        check(snapshot(game)==original,"simulation freezes during trailer");capture("10-attract.png");
        click(200,445); // Wake directly over PLAY: releasing the same click must not start a run.
        check(!game.exhibition->attract&&game.exhibition->title&&!renderer.attractVideoPlaying(),"wake click stops movie and cannot leak into PLAY");
        frame();key(KEY_ENTER);frame();
        check(!game.exhibition->title&&game.run->dynamite==3&&game.run->stats.shots==0,"fresh explicit Play works after wake release");
        game.exhibition->idleSeconds=59.9f;frame(.25f);
        check(game.exhibition->attract,"abandoned live attempt also enters trailer");
        key(KEY_Q);frame();check(game.exhibition->title&&game.run->dynamite==3,"wake Q cannot place dynamite");
        game.exhibition->attractAfter=0;game.exhibition->idleSeconds=3600;frame(.25f);
        check(!game.exhibition->attract,"operator can disable attract timeout");
        std::cout<<"PASS attract idle/active-input/fresh-reset/freeze/mute/click-and-Q wake/disable\n";
        // The manual menu option must preserve an existing attempt, including
        // its injury/inventory. Activation and wake gestures are both consumed.
        game.perform(Action::ExhibitionTitle);frame();
        for(int i=0;i<4;++i)key(KEY_DOWN);
        check(game.keyboardFocus()==Action::ExhibitionTrailer,"title keyboard navigation reaches Play Trailer");
        event(2,KEY_ENTER);frame();for(int i=0;i<5;++i)frame();
        check(game.exhibition->attract&&renderer.attractVideoPlaying(),"held activation Enter does not dismiss manual trailer");
        event(1,KEY_ENTER);frame();frame();key(KEY_SPACE);frame();
        check(game.exhibition->title&&!game.exhibition->attract,"manual title trailer returns safely to title");
        click(200,715);frame();check(game.exhibition->attract,"title Play Trailer mouse button");
        key(KEY_ESCAPE);frame();
        click(200,445);frame();game.run->player.hp=2;key(KEY_ESCAPE);
        const auto manualPaused=snapshot(game);check(game.paused,"manual review begins paused");
        click(200,685);frame();check(game.exhibition->attract,"pause Play Trailer mouse button");
        for(int i=0;i<5;++i)frame();
        key(KEY_Q);frame();
        check(game.paused&&!game.exhibition->title&&!game.exhibition->attract&&snapshot(game)==manualPaused,"manual trailer returns to same paused run; wake Q cannot spend a bomb");
        capture("11-manual-return.png");
        std::cout<<"PASS title/pause Play Trailer, keyboard activation, held-key guard and exact paused-run return\n";
#if defined(__linux__) && !defined(__EMSCRIPTEN__)
        const int windowedWidth=GetScreenWidth(),windowedHeight=GetScreenHeight();
        const auto beforeFullscreen=snapshot(game);
        for(int repeat=0;repeat<2;++repeat) {
            // The desktop may place a restored window on another monitor.
            const int monitor=GetCurrentMonitor();
            const int desktopWidth=GetMonitorWidth(monitor),desktopHeight=GetMonitorHeight(monitor);
            game.perform(Action::ExhibitionFullscreen);
            for(int i=0;i<4;++i)frame();
            std::cout<<"FULLSCREEN repeat="<<repeat<<" monitor="<<monitor<<" expected="<<desktopWidth<<'x'<<desktopHeight
                     <<" actual="<<GetScreenWidth()<<'x'<<GetScreenHeight()<<'\n';
            check(IsWindowFullscreen()&&!IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE),"Linux requests real fullscreen, not an undecorated window");
            check(GetScreenWidth()==desktopWidth&&GetScreenHeight()==desktopHeight,"fullscreen uses current monitor resolution");
            check(snapshot(game)==beforeFullscreen&&game.paused,"fullscreen preserves paused attempt");
            game.perform(Action::ExhibitionFullscreen);
            for(int i=0;i<4;++i)frame();
            check(!IsWindowFullscreen()&&GetScreenWidth()==windowedWidth&&GetScreenHeight()==windowedHeight,"leaving fullscreen restores windowed dimensions");
        }
        std::cout<<"PASS Linux fullscreen/native resolution/window restoration and paused state\n";
#endif
        // The development profile shares the exact booth run but deliberately
        // enables the ordinary tools, without enabling cheats automatically.
        game=Game(directory/"short-dev.save");configure(game,std::nullopt,true);
        check(game.shortDevelopment()&&game.debug&&!game.run->godMode,"short development enables tools, not invincibility");
        check(snapshot(game)==original,"short development starts with exact GDS gameplay/preset/population");
        check(game.exhibition->attractAfter==0,"short development disables idle takeover");
        frame();capture("12-short-dev-title.png");
        game.exhibition->idleSeconds=3600;frame(.25f);
        check(!game.exhibition->attract&&snapshot(game)==original,"idle development title preserves the run");
        game.perform(Action::ExhibitionPlay);frame();frame();
        key(KEY_F2);check(game.run->godMode,"development F2 enables invincibility");
        key(KEY_F1);check(!game.debug&&!game.run->godMode,"F1 disables shortcuts and active invincibility");
        key(KEY_F2);check(!game.run->godMode,"disabled shortcuts cannot enable cheats");
        key(KEY_F1);key(KEY_GRAVE);check(game.debug&&game.debugPanelOpen,"F1 and backtick expose existing cheat panel");
        capture("13-short-dev-tools.png");
        key(KEY_F12);check(game.run->room==1,"development next-room shortcut works");
        game.perform(Action::ExhibitionRestart);frame();frame();
        check(game.debug&&!game.debugPanelOpen&&!game.run->godMode&&game.run->room==0,"development retry retains profile but resets cheats and room");
        key(KEY_ESCAPE);check(game.paused,"development Escape pauses");
        const auto beforeFps=snapshot(game);
        check(game.exhibition->frameCap==60,"short development defaults to 60 FPS");
        click(985,415);check(game.exhibition->frameCap==90,"FPS plus mouse button applies immediately");
        click(925,415);click(925,415);check(game.exhibition->frameCap==30,"FPS minus mouse button reaches 30");
        // Empty rendering isolates the requested delay from scene cost. Do not
        // assert an uncapped FPS minimum: driver/desktop/hardware can limit it.
        double cappedElapsed=GetTime();
        for(int i=0;i<6;++i){BeginDrawing();ClearBackground(BLACK);EndDrawing();}
        cappedElapsed=GetTime()-cappedElapsed;
        check(cappedElapsed>=5.0/30*.95,"30 FPS actually throttles raylib rendering");
        click(1090,415);check(game.exhibition->frameCap==0,"Uncapped mouse button removes the configured limit");
        double uncappedElapsed=GetTime();
        for(int i=0;i<6;++i){BeginDrawing();ClearBackground(BLACK);EndDrawing();}
        uncappedElapsed=GetTime()-uncappedElapsed;
        for(int expected:{30,60,90,120,144,165,240,360,0}) {
            game.perform(Action::DevelopmentFpsUp);check(game.exhibition->frameCap==expected,"FPS presets cycle upward");
        }
        game.perform(Action::DevelopmentFpsDown);check(game.exhibition->frameCap==360,"uncapped steps down to highest preset");
        game.setDevelopmentFrameCap(75);game.perform(Action::DevelopmentFpsUp);
        check(game.exhibition->frameCap==90,"custom cap steps to next higher preset");
        game.setDevelopmentFrameCap(75);game.perform(Action::DevelopmentFpsDown);
        check(game.exhibition->frameCap==60,"custom cap steps to next lower preset");
        bool invalidCapRejected=false;
        try{game.setDevelopmentFrameCap(-1);}catch(const std::invalid_argument &){invalidCapRejected=true;}
        check(invalidCapRejected&&game.exhibition->frameCap==60,"invalid cap leaves the previous setting intact");
        game.perform(Action::DevelopmentFpsUncapped);
        check(snapshot(game)==beforeFps&&game.paused,"changing FPS preserves exact paused gameplay state");
        std::cout<<"PASS short-dev FPS buttons/custom presets/invalid guard/exact state; six empty frames at 30="<<cappedElapsed<<"s uncapped="<<uncappedElapsed<<"s\n";
        capture("14-short-dev-pause.png");
        click(900,376);check(!game.balanceOpen&&!game.overridesEditorVisible(),"old advanced row has no active action");
        click(925,335);check(game.overridesEditorVisible()&&!game.balanceOpen&&game.paused,"pause opens Game Tuning through actual mouse input");game.overridesEditor.reset();
        game.perform(Action::OpenBalance);check(game.overridesEditorVisible()&&!game.balanceOpen,"legacy short-dev open action redirects to new editor");game.overridesEditor.reset();
        const auto initialSpeed=game.balancePreset.playerSpeed;
        game.perform(Action::SpeedUp);
        check(game.balancePreset.playerSpeed>initialSpeed&&game.error.empty(),"development tuning action applies live");
        const auto resizedFrom=game.run->roomSizeScale;
        game.perform(Action::RoomSizeUp);
        check(game.hasPendingMapChanges()&&game.run->roomSizeScale==resizedFrom,"map edit remains staged");
        game.perform(Action::ApplyMapChanges);
        check(!game.hasPendingMapChanges()&&game.run->roomSizeScale>resizedFrom&&game.error.empty(),"development map Apply works");
        int resizedThreats=0;
        for(int i=1;i<game.run->arena.roomCount();++i)for(const auto &e:game.run->roomEnemies(i)) {
            const auto *d=game.run->content->monster(e.monster);
            if(e.alive&&!e.friendly&&e.kind!=EnemyKind::Boss&&!e.componentOwner&&
               !(d&&(d->roomHazard||game.run->content->monsterBoss(e.monster)||game.run->content->environmentActor(e.monster))))++resizedThreats;
        }
        // A new room size may select different fitting native layouts. Compare
        // with ordinary generation at that size, not the old floor's total.
        Game resizeControl(directory/"resize-control.save");
        resizeControl.nextBalancePreset=game.balancePreset;
        resizeControl.visualSettings=game.visualSettings;
        resizeControl.themeChoice=ThemeChoice::Canyon;
        resizeControl.expeditionPacing=ExpeditionPacing::Compact;
        resizeControl.seedText=exhibitionSeed();resizeControl.launch(true);
        check(resizeControl.run&&resizeControl.error.empty(),"ordinary resize control starts");
        auto threats=[](const Simulation &run,int room) {
            int count=0;
            for(const auto &e:run.roomEnemies(room)) {
                const auto *d=run.content->monster(e.monster);
                if(e.alive&&!e.friendly&&e.kind!=EnemyKind::Boss&&!e.componentOwner&&
                   !(d&&(d->roomHazard||run.content->monsterBoss(e.monster)||run.content->environmentActor(e.monster))))++count;
            }
            return count;
        };
        for(int i=1;i<game.run->arena.roomCount();++i) {
            const auto &site=resizeControl.run->arena.rooms[size_t(i)];
            if(site.kind==RoomKind::Boss)continue;
            int base=threats(*resizeControl.run,i);
            if(site.kind==RoomKind::Empty&&!site.secret&&!site.superSecret&&!site.sacrifice&&site.story==StoryRoom::None&&base==0)base=1;
            check(threats(*game.run,i)==base*exhibitionConfig().enemyCopies,"resized room retains exhibition population multiplier: room "+std::to_string(i+1));
        }
        std::cout<<"SHORT_DEV resized ordinary enemies="<<resizedThreats<<" entrance threats="<<game.run->roomThreats()<<" clear="<<game.run->roomClear<<'\n';
        check(game.run->roomThreats()==0&&game.run->roomClear&&game.run->arena.rooms.front().kind==RoomKind::Empty,"map Apply retains open safe entrance");
        game.balanceFile=(directory/"short-dev-export.json").string();
        game.perform(Action::ExportBalance);
        const auto exported=BalancePreset::load(game.balanceFile,game.balancePreset.mechanicsFingerprint);
        check(exported.revision()==game.balanceDraft.revision(),"development export round-trips complete edited preset");
        game.perform(Action::RememberBalance);
        check(game.exhibition->preset.revision()==exported.revision(),"remember selects development reset baseline");
        capture("15-short-dev-tuning.png");
        check(!game.balanceOpen&&game.paused,"new editor leaves game paused with legacy panel closed");
        const auto devPaused=snapshot(game);
        game.exhibition->idleSeconds=3600;frame(.25f);
        check(!game.exhibition->attract&&snapshot(game)==devPaused,"idle development pause never resets edited run");
        game.perform(Action::ExhibitionTrailer);frame();frame();
        check(renderer.attractVideoPlaying(),"development manual trailer remains available");
        key(KEY_Q);frame();
        check(!game.exhibition->attract&&game.paused&&snapshot(game)==devPaused,"development trailer returns to same paused run");
        check(game.exhibition->frameCap==0,"manual trailer preserves Uncapped");
        game.perform(Action::ExhibitionTitle);
        check(game.exhibition->frameCap==0,"New Visitor preserves the selected FPS cap");
        check(game.shortDevelopment()&&game.debug&&game.exhibition->title&&game.balancePreset.revision()==exported.revision(),"New Visitor keeps development and remembered preset");
        check(!game.run->godMode&&game.run->player.hp==6&&game.run->room==0,"New Visitor clears cheats and progress");
        Game reloaded(directory/"short-dev-reload.save");
        reloaded.loadBalancePreset(directory/"short-dev-export.json");reloaded.rememberBalancePreset();
        reloaded.seedText=exhibitionSeed();reloaded.enableExhibition(true);
        check(reloaded.balancePreset.revision()==exported.revision(),"export can initialize a fresh development session");
        std::cout<<"PASS short-dev exact baseline, tools/input, no idle reset, tuning/staged map/population, export/load, remembered reset and manual trailer\n";
        // View reaches the actual renderer without advancing simulation.
        game=Game(directory/"t05-render.save");configure(game,std::nullopt,true);
        game.perform(Action::ExhibitionPlay);game.paused=true;game.run->jumpDebug(2);
        const auto viewState=snapshot(game);
        auto view=game.currentOverrides();view.setValue("view.vegetation_percent",0);view.setValue("view.ground_detail",0);view.setValue("view.shot_size_percent",22);view.setValue("view.style",7);
        game.applyOverrides(view,game.overrideEditRevision());
        BeginDrawing();renderer.draw(game);EndDrawing();
        check(renderer.missionVegetationCount()==0&&renderer.shotSize==22&&renderer.visualStyle==VisualStyle(7),"View reaches actual scene vegetation, shot and style consumers");
        capture("16-view-no-vegetation.png");
        view.setValue("view.vegetation_percent",350);view.setValue("view.ground_detail",1);view.setValue("view.visual_helpers",1);view.setValue("view.style",0);view.setValue("view.sandstorm",1);
        game.applyOverrides(view,game.overrideEditRevision());
        BeginDrawing();renderer.draw(game);EndDrawing();
        check(renderer.missionVegetationCount()>0&&renderer.visualStyle==VisualStyle::Original,"live vegetation Apply rebuilds decoration cache and restores original style");
        capture("17-view-vegetation.png");
        auto viewActual=decodeExpedition(snapshot(game),game.run->summary());auto viewExpected=decodeExpedition(viewState,game.run->summary());
        viewActual.run->developmentOverrideProfile=viewExpected.run->developmentOverrideProfile;
        check(encodeExpedition(*viewActual.run,viewExpected.applied,viewExpected.draft,viewExpected.next,viewExpected.hub)==viewState,"View Apply and actual rendering preserve exact simulation");
        std::cout<<"PASS T05 actual renderer vegetation cache/shot/style, helper/weather/detail owners and exact simulation equality; plants="<<renderer.missionVegetationCount()<<'\n';
        renderer.unload();CloseWindow();std::filesystem::remove_all(directory);
        std::cout<<"PASS actual Game/Renderer visitor flow, input, guards, exact reset, reward/exit and normal-mode regression\n";
        return 0;
    } catch(const std::exception &e) {std::cerr<<"FAIL "<<e.what()<<"\nEvidence state: "<<directory<<'\n';if(IsWindowReady())CloseWindow();return 1;}
}
