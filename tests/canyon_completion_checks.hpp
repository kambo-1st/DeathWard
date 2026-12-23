#pragma once
#include "canyon_test_route.hpp"
#include "canyon_test_combat.hpp"
#include "combat/PlayerShooting.hpp"
#include "canyon_cliff_checks.hpp"
#include "canyon_junction_checks.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/FlightNavigation.hpp"
#include "world/PedestalGeometry.hpp"
#include <fstream>
#include <set>
#include <tuple>

namespace junction::completion {
// Test-only input selection. No changes to the live run, its random streams
// or its balance. Armored encounters require the normal supplied pickups.
using canyonTest::DecisionTicks;
inline Input fight(const Simulation &s,int t) {
    Input attack;
    const auto p=s.player.position;
    auto hostile=[](const Enemy &e){return e.alive&&!e.friendly&&!(e.environment&&e.environment->spent);};
    if(!s.rooms[s.room].segmented.empty()) {
        const Enemy *cover=nullptr,*exposed=nullptr;
        auto dist=[&](Vector3 q){return planarDistance(q,p);};
        for(const auto &e:s.enemies)if(hostile(e)&&!s.content->statue(e.monster)&&!(e.segmentHead&&s.content->shell(e.monster))){
            auto &candidate=e.segmentArmor>0?cover:exposed;
            if(!candidate||dist(e.position)<dist(candidate->position))candidate=&e;
        }
        auto dir=[&](Vector3 to) {
            const auto v=sub(to,p);
            const float a=std::round(std::atan2(v.z,v.x)*4/Pi)*Pi/4;
            return Vector3{std::cos(a),0,std::sin(a)};
        };
        if(auto *held=s.carriedBomb()) {
            auto *target=cover?cover:exposed;
            if(target){
                attack.aim=add(target->position,mul(target->velocity,.64f));
                auto gap=dist(target->position);
                attack.movement=mul(dir(target->position),gap>7.5f?1.f:gap<6?-1.f:0.f);
                attack.fire=held->charge.age>2.10f;
                return attack;
            }
        }
        if(cover) {
            const SuppliedBomb *pickup=nullptr;
            for(const auto &b:s.suppliedBombs)if(b.state==SuppliedBombState::Pickup&&
                    (!pickup||dist(b.charge.position)<dist(pickup->charge.position)))pickup=&b;
            if(pickup){
                attack.movement=dir(pickup->charge.position);
                attack.fire=exposed!=nullptr;
                if(exposed)attack.aim=exposed->position;
                if(t%360>=270 && !s.arena.clear(p,add(p,attack.movement),.48f))attack.movement=rotateY(attack.movement,Pi*.5f);
                return attack;
            }
        }
        if(exposed){
            attack.aim=add(exposed->position,mul(exposed->velocity,.25f));
            attack.fire=true;
            const float d=dist(exposed->position);
            attack.movement=dir(exposed->position);
            if(d<3.2f)attack.movement=mul(attack.movement,-1.f);
            else if(d<6)attack.movement=rotateY(attack.movement,Pi*.5f);
            return attack;
        }
    }
    const float gap=5.2f;
    float best=1.e6f;
    const Enemy *target=nullptr;
    for(const auto &e:s.enemies)if(hostile(e)) {
        if(const auto *def=s.content->monster(e.monster);def && def->roomHazard)continue;
        if(const auto *link=s.content->linkedRemnant(e.monster);link && e.monster==link->body)continue;
        const float d=planarDistance(p,e.position)-e.radius;
        const auto score=d-(e.monster.type==22 && d<15?18.f:0.f)+(e.environment?25.f:0.f)+(e.state==EnemyState::Buried?20.f:0.f)
                          +(s.arena.sight(p,e.position)?0.f:7.f);
        if(score<best){best=score;target=&e;}
    }
    if(!target)return attack;
    const auto aim=target->position;
    const auto velocity=horizontal(target->velocity);
    const auto lead=mul(velocity,std::min(.28f,planarDistance(p,aim)*.085f));
    attack.aim=length(lead)<2 && s.arena.sight(p,add(aim,lead))?add(aim,lead):aim;
    attack.fire=true;
    // After a prolonged exchange, stop refreshing an armored lid's delay.
    // Wait for the opening instead of holding the trigger indefinitely.
    if(t*Tick>=30 && target->host && target->host->frame<0) {
        const auto *host=s.content->host(target->monster);
        if(host&&host->armored)attack.fire=false;
    }
    float bestScore=-1e8f;
    for(int i=-1;i<8;i++) {
        const auto v=i==-1?Vector3{}:Vector3{std::cos(i*Pi/4),0,std::sin(i*Pi/4)};
        auto q=add(p,mul(v,1.35f));
        if(i>=0&&!s.arena.clear(p,q,.48f))continue;
        float score=-std::abs(planarDistance(q,aim)-gap);
        if(s.arena.trace(q,aim,.18f).hit)score-=6;
        for(const auto &e:s.enemies)if(hostile(e)) {
            const float d=planarDistance(e.position,q)-e.radius;
            score-=9.f*std::max(0.f,2.4f-d);
            const auto future=add(e.position,mul(e.velocity,.24f));
            score-=7.f*std::max(0.f,1.9f+e.radius-planarDistance(q,future));
        }
        for(const auto &b:s.projectiles)if(b.alive&&b.hostile) {
            for(float dt:{.08f,.16f,.24f,.32f,.4f}) {
                auto d=planarDistance(add(p,mul(v,s.player.walkingSpeed()*dt)),add(b.position,mul(b.velocity,dt)));
                score-=18*std::max(0.f,.95f+b.radius-d);
            }
        }
        if(score>bestScore){bestScore=score;attack.movement=v;}
    }
    if(s.player.position.y<s.arena.rooms[s.room].center.y-.12f) {
        const auto &crossing=*s.arena.canyon->basin()->crossing;
        const auto *r=crossing.rise(s.room);
        attack.movement=!r?Vector3{0,0,1}:r->turn()?Vector3{-1,0,0}:Vector3{0,0,-1};
    }

    // The cart usually outruns a shot. Aim where its track crosses the
    // shot's path, using a copy with the same input but no trigger pull.
    if(target->monster.type==906 && s.player.fireCooldown<=DecisionTicks*Tick) {
        const auto shot=AcceptedPlayerShooting.resolve(s.effectivePlayerStats());
        const int wait=std::max(1,int(std::ceil(s.player.fireCooldown/Tick)));
        Simulation future=s;
        auto move=attack;move.fire=false;
        Vector3 launch=p;
        float miss=100;
        for(int i=1;i<=wait+int(shot.reach/shot.launchSpeed/Tick)&&!future.dead&&!future.roomClear;++i) {
            future.step(move);
            if(i<=wait)launch=future.player.position;
            auto *cart=future.findEnemy(target->id);
            if(!cart||!cart->alive)break;
            if(cart->state==EnemyState::Teleporting||i<wait)continue;
            const float d=std::abs(planarDistance(launch,cart->position)-(i-wait+1)*Tick*shot.launchSpeed-.4f);
            if(d<miss&&future.arena.sight(launch,cart->position)) {
                miss=d;attack.aim=cart->position;
                if(d<.1f)break;
            }
        }
    }
    return attack;
}

// The survey moves the bend at a stair. Entering a room on a new line
// can leave the nearest-target controller wedged against cover, or out of
// range. Plan a different line of attack on a copy *before* committing the
// inputs. Every real fight and replay still has one life and the same limit.
inline std::vector<Input> planFight(const Simulation &entry,int limit) {
    std::vector<Input> inputs;
    // At low health, a short dodge forecast can commit to a dead end.
    // Retry those same approaches with more warning before the next hit.
    for(int attempt=0;attempt<6;++attempt) {
        const int approach=attempt%3;
        const int forecast=attempt<3?DecisionTicks:DecisionTicks+18;
        Simulation trial=entry;
        inputs.clear();
        for(int t=0;t<limit&&!trial.dead&&!trial.roomClear;) {
            auto attack=fight(trial,t);
            if(approach && attack.fire && !trial.carriedBomb() && trial.rooms[trial.room].segmented.empty()) {
                const auto v=sub(attack.aim,trial.player.position);
                const float d=length(horizontal(v));
                const float side=approach==1?1.f:-1.f;
                constexpr float ideal=4.f;
                const float angle=std::atan2(v.z,v.x);
                // Strafe past cover, then close again on the target.
                const bool strafe=t%630<140;
                const float turn=strafe?.5f:d>ideal+2.f?0.f:d<ideal-1.f?.8f:.44f;
                const float heading=std::round((angle+side*Pi*turn)*4/Pi)*Pi/4;
                attack.movement={std::cos(heading),0,std::sin(heading)};
            }
            attack=canyonTest::planCombat(trial,attack,forecast);
            for(int i=0;i<DecisionTicks&&t<limit&&!trial.dead&&!trial.roomClear;++i,++t) {
                trial.step(attack);
                inputs.push_back(attack);
                attack.dodge=false;
            }
        }
        if(!trial.dead&&trial.roomClear&&trial.roomThreats()==0&&trial.room==entry.room) {
            if(attempt)std::cout<<"ALTERNATE floor "<<trial.floor+1<<" room "<<trial.room+1
                                <<" choice "<<attempt<<" ticks "<<inputs.size()<<std::endl;
            break;
        }
        std::cout<<"PLAN floor "<<trial.floor+1<<" room "<<trial.room+1<<" choice "<<attempt
                 <<(trial.dead?" died":" timed out")<<" remaining "<<trial.roomThreats()
                 <<" starting hp "<<entry.player.totalHealth()<<" ticks "<<inputs.size()
                 <<" at "<<trial.player.position.x<<","<<trial.player.position.z<<std::endl;
    }
    return inputs;
}

enum class Action { Step,Walk,Door,Interact,Choose };
struct Command {
    Action action;
    Input input{};
    Vector3 point{};
    int link=0,side=0;

    void apply(Simulation &s) const {
        switch(action) {
        case Action::Step: s.step(input);break;
        case Action::Walk: s.walkWithoutInteraction(point);break;
        case Action::Door: require(s.useDoor(link,side),"use a collected key");break;
        case Action::Interact: s.interact();break;
        case Action::Choose: s.chooseReward(0);break;
        }
    }
};

struct FloorTape {
    std::vector<Command> commands;
    std::string snapshot;
    int fights=0,visits=0,dodges=0;
};
inline void record(Simulation &s,FloorTape &tape,bool fixedStart) {
    const auto &a=s.arena;
    auto issue=[&](Command c) {
        c.apply(s);
        if(c.input.dodge)++tape.dodges;
        tape.commands.push_back(c);
    };
    auto walk=[&](Vector3 target,bool mustArrive=true) {
        issue({Action::Walk,{},target});
        for(int i=0;i<3500&&s.moveDestination()&&s.roomClear&&!s.dead;++i) {
            Input input{};
            // A cleared room can still have an active stone shooter. At half
            // a heart, forecast one decision interval on a copy. Space leaves
            // the click path intact and is recorded like a combat dodge.
            if(i%DecisionTicks==0&&s.player.totalHealth()==1&&s.player.dodgeCooldown<=0) {
                Simulation trial=s;
                for(int j=0;j<DecisionTicks&&trial.moveDestination()&&trial.roomClear&&!trial.dead;++j)
                    trial.step({});
                input.dodge=trial.dead;
                if(input.dodge)std::cout<<"EVADE floor "<<s.floor+1<<" room "<<s.room+1<<" tick "<<i<<std::endl;
            }
            issue({Action::Step,input});
        }
        require(!s.dead,"died while walking through room "+std::to_string(s.room+1));
        require(!mustArrive||!s.roomClear||planarDistance(s.player.position,target)<=.6f,
                "physical click route in room "+std::to_string(s.room+1));
    };
    auto loot=[&] {
        if(s.rewardAvailable(s.room)&&!s.rooms[s.room].rewardTaken) {
            if(s.hasSourceTreasure(s.room)) {
                walk(pedestalGeometry::approach(s.rewardPosition(s.room),{1,0,0},.85f),false);
                for(int i=0;i<80;i++)issue({Action::Step});
            } else {
                walk(s.rewardPosition(s.room),false);
                issue({Action::Interact});
                if(s.rewardOpen)issue({Action::Choose});
            }
        }
        std::vector<Vector3> drops;
        for(const auto &h:s.heartPickups)if(h.room==s.room&&!h.shopStock)drops.push_back(h.position);
        for(const auto &p:drops)walk(p,false);
        for(const auto &key:a.keys)if(key.room==s.room&&!key.collected)walk(key.position);
        require(!s.dead&&s.roomClear,"collecting drops");
    };
    // Same opening route as the previously measured two-floor walk.
    constexpr std::array opening={5,5,6,6,0,1,2,3,4,7,8,0,4,7,9};
    for(int n=0;s.room!=s.finalRoom()&&n<100;++n) {
        loot();
        int link=fixedStart?opening.at(n):canyonTest::nextLink(s,false);
        if(link<0)link=canyonTest::nextLink(s,true);
        require(link>=0,"route");
        const auto &door=a.passages[link];
        const int side=door.rooms[0]==s.room?0:1;
        const int target=door.rooms[1-side];
        walk(a.doorApproach(link,side));
        if(door.locked)issue({Action::Door,{},{},link,side});
        walk(a.doorApproach(link,1-side));
        require(s.room==target&&!door.locked,"entered");
        if(s.roomClear)continue;
        // The cart can spend several passes outside the player's reach.
        const bool longFight=a.profile.bossMonster.type==19||a.profile.bossRails;
        const int limit=longFight&&s.room==s.finalRoom()?36000:9500;
        for(auto attack:planFight(s,limit))issue({Action::Step,attack});
        require(!s.dead&&s.roomClear&&!s.godMode&&door.open(),
                "combat in room "+std::to_string(s.room+1)+" hp "+std::to_string(s.player.totalHealth())+
                " remaining "+std::to_string(s.roomThreats()));
        ++tape.fights;
    }
    require(s.bossKilled&&s.canUseFloorExit(),"boss");
    loot();
    require(s.rooms[s.finalRoom()].rewardTaken,"boss reward");
    for(size_t i=0;i<s.rooms.size();++i)if(!a.rooms[i].secret) {
        require(s.rooms[i].visited&&s.rooms[i].cleared,"cleared public rooms");
        ++tape.visits;
    }
    walk(a.exit);
}

// Branch the earned seed 42 fight at the west gate. Walk backwards down
// the stairs until a pursuing outlaw is on the treads, with room to react.
inline void pursuitReview(Game &game,const std::filesystem::path &path,const std::filesystem::path &out) {
    using C=CanyonCrossing;
    auto branch=std::make_unique<Simulation>(*game.run);
    auto &s=*branch;
    s.stopClickMovement();
    for(int tick=0;tick<300 && !s.dead && !s.roomClear;++tick) {
        Input retreat;
        retreat.movement={0,0,-1};
        s.step(retreat);
        for(const auto &e:s.enemies) {
            if(!e.alive || e.monster.type!=10 || e.position.z>-C::Ledge-1 || e.position.z<=-C::Foot)continue;
            require(s.room==C::West && !s.arena.passages[C::Stairs].open() && !s.godMode &&
                    !s.dead && distance(e.position,s.player.position)>2,"live stair pursuit");
            s.checkpointNeeded=false;
            s.developmentOverrideProfile=game.currentOverrides().json();
            auto summary=s.summary();
            summary.mechanicsFingerprint=game.campaign.data().pending->mechanicsFingerprint;
            const auto bytes=encodeExpedition(s,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub);
            std::filesystem::create_directories(out);
            const auto save=out/"pursuit.save";
            std::filesystem::copy_file(path,save,std::filesystem::copy_options::overwrite_existing);
            CampaignStore(save).checkpoint(summary,bytes);
            auto reopened=std::make_unique<Game>(save);
            require(reopened->paused && reopened->run && reopened->run->room==C::West &&
                    !reopened->run->godMode && !reopened->run->roomClear &&
                    distance(reopened->run->player.position,s.player.position)<.0001f,"resume stair pursuit");
            reopened->enableCanyonExpedition(true);
            reopened->perform(dw::Action::Resume);
            auto renderer=std::make_unique<Renderer>();
            reopened->updateCamera(10);
            BeginDrawing();
            renderer->draw(*reopened);
            CanyonCliffCapture::frame(out/"pursuit.png");
            const auto &actors=reopened->run->enemies;
            auto find=[&]{return std::find_if(actors.begin(),actors.end(),[&](const Enemy &a){return a.id==e.id;});};
            require(find()!=actors.end() && distance(find()->position,e.position)<.0001f,"pursuer restored");
            for(int i=0;i<20;++i)reopened->update(Tick);
            require(!reopened->paused && !reopened->run->dead && find()!=actors.end() &&
                    find()->position.z<e.position.z-.05f,"outlaw descends after resume");
            std::cout<<"PASS pursuit save tick "<<tick<<" health "<<s.player.totalHealth()
                     <<" player z "<<s.player.position.z<<" enemy z "<<e.position.z<<" to "<<find()->position.z<<std::endl;
            return;
        }
    }
    require(false,"outlaw never reached the stairs");
}

// Cancel only the copy's pending walk so the reviewer can move immediately
// after resuming. Keep the earned inventory, health and exploration state.
inline std::unique_ptr<Game> travelBranch(Game &game,const Simulation &source,
        const std::filesystem::path &path,const std::filesystem::path &out,const std::string &name) {
    auto branch=std::make_unique<Simulation>(source);
    auto &s=*branch;
    s.stopClickMovement();
    s.checkpointNeeded=false;
    s.developmentOverrideProfile=game.currentOverrides().json();
    auto summary=s.summary();
    summary.mechanicsFingerprint=game.campaign.data().pending->mechanicsFingerprint;
    const auto bytes=encodeExpedition(s,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub);
    const auto save=out/(name+".save");
    std::filesystem::create_directories(out);
    std::filesystem::copy_file(path,save,std::filesystem::copy_options::overwrite_existing);
    CampaignStore(save).checkpoint(summary,bytes);
    auto resumed=std::make_unique<Game>(save);
    require(resumed->paused && resumed->run && !resumed->run->godMode && resumed->run->roomClear &&
            !resumed->run->moveDestination() && resumed->run->stats.rooms==s.stats.rooms &&
            resumed->run->player.totalHealth()==s.player.totalHealth() &&
            distance(resumed->run->player.position,s.player.position)<.0001f,"resume "+name);
    resumed->enableCanyonExpedition(true);
    resumed->perform(dw::Action::Resume);
    return resumed;
}

inline void spanReview(Game &game,const std::filesystem::path &path,const std::filesystem::path &out,
                       const std::string &name) {
    auto resumed=travelBranch(game,*game.run,path,out,name);
    auto renderer=std::make_unique<Renderer>();
    resumed->updateCamera(10);
    BeginDrawing();
    renderer->draw(*resumed);
    CanyonCliffCapture::frame(out/(name+".png"));
    Input walk;
    const auto d=name=="span"?Vector3{1,0,0}:Vector3{0,0,1};
    walk.movement=d;
    for(int i=0;i<20;++i)resumed->run->step(walk);
    const auto p=game.run->player.position;
    const float progress=dot(d,sub(resumed->run->player.position,p));
    require(!resumed->paused && !resumed->run->dead && progress>1,"walk from "+name);
    std::cout<<"PASS timber save "<<name<<" at "<<p.x<<" "<<p.y<<" "<<p.z<<" walked "<<progress<<std::endl;
}

// On seed 42 the last road runs into the shaded northwest edge of the
// atlas. Walk out and back from the earned post-boss save using M and Enter.
inline void northwestReview(Game &game,const Simulation &source,const std::filesystem::path &path,
                            const std::filesystem::path &out) {
    auto resumed=travelBranch(game,source,path,out,"northwest");
    auto &live=*resumed->run;
    auto &map=resumed->canyonMap;
    require(live.room==8 && live.bossKilled && live.rooms[8].rewardTaken,"earned northwest start");
    auto renderer=std::make_unique<Renderer>();
    auto frame=[&](const char *capture=nullptr) {
        resumed->update(Tick);
        BeginDrawing();
        const auto action=renderer->draw(*resumed);
        if(capture)CanyonCliffCapture::frame(out/capture);else EndDrawing();
        resumed->perform(action);
        require(resumed->error.empty(),"northwest travel "+resumed->error);
    };
    auto event=[&](unsigned type,int code,int y=0) {
        PlayAutomationEvent({0,type,{code,y,0,0}});
        frame();
    };
    resumed->updateCamera(10);
    frame();
    for(int to:{5,8}) {
        event(2,KEY_M);event(1,KEY_M);
        require(map.open && !map.reveal,"open northwest map without reveal");
        const auto pins=CanyonMap::pins(live.arena,GetScreenWidth(),GetScreenHeight(),resumed->mineMapActive());
        const auto pin=std::find_if(pins.begin(),pins.end(),[&](const auto &p){return p.room==to;});
        require(pin!=pins.end(),"missing northwest pin");
        event(7,int(pin->center.x),int(pin->center.y));
        event(6,MOUSE_BUTTON_LEFT);event(5,MOUSE_BUTTON_LEFT);
        require(map.selected==to && CanyonMap::route(live,to)==std::vector<int>{9},"northwest selection");
        frame(to==5?"northwest-inbound.png":"northwest-outbound.png");
        event(2,KEY_ENTER);event(1,KEY_ENTER);
        require(!map.open && map.walkTo==to,"start northwest travel");
        for(int i=0;i<5000 && map.walkTo>=0;++i)resumed->update(Tick);
        require(map.walkTo<0 && live.room==to && live.roomClear && live.stats.rooms==source.stats.rooms &&
                live.player.totalHealth()==source.player.totalHealth() && !live.dead && !live.godMode &&
                resumed->error.empty(),"complete northwest travel");
        std::cout<<"PASS northwest travel to room "<<to+1<<" after boss reward, "
                 <<live.stats.rooms<<" clears and "<<live.player.totalHealth()<<" half-hearts"<<std::endl;
    }
}

// A playable checkpoint after taking the one-way chute. Earn the cleared
// rooms and equipment using the same recording as the campaign check.
inline void travelReview(const std::filesystem::path &dir,const std::filesystem::path &out) {
    using C=CanyonCrossing;
    const auto path=dir/"route.save";
    auto game=std::make_unique<Game>(path);
    game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game->rememberBalancePreset();
    game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game->seedText="42";
    game->enableCanyonExpedition(false);
    auto &s=*game->run;
    require(!game->debug&&!s.godMode&&s.player.totalHealth()==6,"ordinary start for route review");
    FloorTape tape;
    auto trial=std::make_unique<Simulation>(s);
    record(*trial,tape,true);
    if(!out.empty())northwestReview(*game,*trial,path,out);
    const int south=s.arena.passages[C::Road].rooms[0];
    bool pursuit=false;
    for(const auto &command:tape.commands) {
        command.apply(s);
        if(!out.empty() && !pursuit && s.room==C::West && !s.roomClear) {
            pursuitReview(*game,path,out);
            pursuit=true;
        }
        if(s.room==south && s.rooms[C::East].cleared && !s.moveDestination())break;
    }
    require(out.empty() || pursuit,"west encounter on the travel route");
    const auto climb=std::vector<int>{C::Road,C::Stairs,C::Deck};
    require(s.room==south && !s.dead && !s.godMode && CanyonMap::route(s,C::East)==climb,"earned return trip");
    const int clears=s.stats.rooms;
    const auto hp=s.player.totalHealth();
    game->perform(dw::Action::Quit);
    if(!out.empty()) {
        std::filesystem::create_directories(out);
        std::filesystem::copy_file(path,out/"route.save",std::filesystem::copy_options::overwrite_existing);
    }
    game=std::make_unique<Game>(path);
    require(game->paused && game->run && !game->run->godMode && game->run->player.totalHealth()==hp &&
            CanyonMap::route(*game->run,C::East)==climb,"reopen earned climb");
    game->enableCanyonExpedition(true);
    game->perform(dw::Action::Resume);
    auto renderer=std::make_unique<Renderer>();
    auto frame=[&](const char *name=nullptr) {
        game->update(Tick);
        BeginDrawing();
        const auto action=renderer->draw(*game);
        if(name && !out.empty())CanyonCliffCapture::frame(out/name);else EndDrawing();
        game->perform(action);
        require(game->error.empty(),"map input "+game->error);
    };
    auto event=[](unsigned type,int code,int y=0) {PlayAutomationEvent({0,type,{code,y,0,0}});};
    auto &live=*game->run;
    auto &map=game->canyonMap;
    const auto width=GetScreenWidth(),height=GetScreenHeight();
    const auto view=CanyonMap::viewport(width,height);
    const CanyonMap::Survey survey(live.arena);
    game->updateCamera(10);
    frame();
    for(int to:{int(C::East),south}) {
        event(2,KEY_M);frame();event(1,KEY_M);frame();
        require(map.open && map.selected==live.room && !map.reveal,"open at current pin");
        const auto p=survey.screen(live.arena.rooms[to].center,view);
        event(7,int(p.x),int(p.y));frame();
        event(6,MOUSE_BUTTON_LEFT);frame();event(5,MOUSE_BUTTON_LEFT);
        frame(to==C::East?"climb.png":"descent.png");
        require(map.selected==to && CanyonMap::route(live,to)==(to==C::East?climb:std::vector<int>{C::Chute}),
                "select projected destination");
        event(2,KEY_ENTER);frame();event(1,KEY_ENTER);frame();
        require(!map.open && map.walkTo==to,"start travel");
        bool saved=false;
        for(int i=0;i<5000 && map.walkTo>=0;++i) {
            game->update(Tick);
            if(saved || out.empty())continue;
            const auto p=live.player.position;
            const bool span=to==C::East;
            const bool onWood=span ? std::abs(p.x+4)<.2f && std::abs(p.z)<1.64f && p.y>2.85f :
                                    std::abs(p.x-C::Offset)<1.6f && std::abs(p.z-C::Ledge-.8f)<.2f;
            if(onWood) {
                spanReview(*game,path,out,span?"span":"chute");
                saved=true;
            }
        }
        require(out.empty() || saved,"both sections of the elevated route");
        require(map.walkTo<0 && live.room==to && live.roomClear && live.stats.rooms==clears &&
                !live.dead && !live.godMode && game->error.empty(),"complete travel without repeating encounters");
        std::cout<<"PASS travel to room "<<to+1<<" using "<<(to==C::East?"stairs and deck":"chute")
                 <<" with "<<clears<<" clears and "<<live.player.totalHealth()<<" half-hearts"<<std::endl;
        if(to==C::East) {
            // ffc1a9f itinerary(here,here) contains one site. Use the actual
            // button from off-centre on a cleared cap with no passage to draw.
            const auto center=live.arena.rooms[to].center;
            event(2,KEY_W);
            for(int i=0;i<16;++i)game->update(Tick);
            event(1,KEY_W);frame();
            require(distance(live.player.position,center)>.8f,"leave current pin");
            event(2,KEY_M);frame();event(1,KEY_M);frame();
            require(map.open && map.selected==to && CanyonMap::route(live,to).empty() &&
                    CanyonMap::canTravel(live,to,{}),"current pin travel enabled");
            const auto ride=CanyonMap::controls(live.arena,width,height).ride();
            event(7,int(ride.x+ride.width/2),int(ride.y+ride.height/2));frame();
            event(6,MOUSE_BUTTON_LEFT);frame();event(5,MOUSE_BUTTON_LEFT);frame();
            require(!map.open && map.walkTo==to,"start current pin travel");
            for(int i=0;i<150 && map.walkTo>=0;++i)game->update(Tick);
            require(map.walkTo<0 && !live.moveDestination() && live.room==to &&
                    distance(live.player.position,center)<.1f && live.stats.rooms==clears &&
                    live.player.totalHealth()==hp,"return to current pin");
            std::cout<<"PASS current pin via Travel Here after walking on the deck"<<std::endl;
        }
    }
}

inline void inspectRailYard(const Arena &arena) {
    const auto &yard=*arena.rails;
    const auto scene=buildCanyonAppearance(arena);
    // Compare only the yard cuts. Both meshes must include bank stitching,
    // the selected cliff extensions and any independent secret pits.
    auto withoutYard = arena;
    withoutYard.rails.reset();
    const auto source = buildCanyonAppearance(withoutYard);
    auto expected=source.triangles.begin();
    for(const auto &face:scene.triangles)if(face.rock) {
        while(expected!=source.triangles.end()&&!expected->rock)++expected;
        require(expected!=source.triangles.end()&&expected->gain==face.gain,"source cliff material");
        for(size_t i=0;i<3;++i)
            require(distance(face.vertices[i],expected->vertices[i])==0,"unchanged cliff above rail pit");
        ++expected;
    }
    require(std::none_of(expected,source.triangles.end(),[](auto &f){return f.rock;}),"all cliff facets");
    int visible=0;
    for(const auto &pit:yard.pits) {
        auto p=mul(add(pit.min,pit.max),.5f);
        p.y=.85f;
        require(arena.blocked(p,.48f),"rail pit collision");
        if(arena.canyon->basin()->height(p.x,p.z)>.1f)continue;
        ++visible;
        require(std::abs(scene.height(p.x,p.z)-pit.min.y)<.001f,"visible ground cut to rail pit");
    }
    int samples=0,mouth=0;
    for(const auto &path:yard.paths)for(float t=0;t<=path.length();t+=.1f) {
        auto pose=path.sample(t);
        const auto p=pose.position;
        for(float offset:{-.77f,0.f,.77f}) {
            const auto at=add(p,mul({-pose.direction.z,0,pose.direction.x},offset));
            ++samples;
            if(arena.canyon->height(at.x,at.z)>.05f) {
                ++mouth;
                require(std::min(path.length()-t,t)<1.5f,"rail buried outside an entrance");
            }
        }
        // Sample the tie width independently of the segment projection.
        for(const auto &d:scene.decorations)
            if(d.excluded==CanyonDecoration::Exclusion::None)
                require(planarDistance(d.position,p)>=.77f+.5f*d.span,"decoration on tracks");
    }
    std::cout<<"YARD "<<yard.layout<<" pits "<<yard.pits.size()<<" open centres "<<visible<<" samples "<<samples
             <<" in rock at entrances "<<mouth<<std::endl;
}

inline void checkMineApproach(const Arena &arena, int seed) {
    using Mine = CanyonMineApproach;
    const auto &view = *arena.canyon->basin();
    const auto stops = Mine::plan(arena, view, {}, {});
    require(stops.size() <= 2, "mine approach is limited to timbers and a pan");
    if (seed == 10 || seed == 19)
        require(stops.size() == 2, "expected timber and pan sites on the bare approach");
    for (size_t i = 0; i < stops.size(); ++i) {
        const auto &s = stops[i];
        const auto &room = arena.rooms.at(s.room);
        const auto &link = arena.passages.at(s.link);
        require(s.stage == (i == 0 ? Mine::Stage::Timbers : Mine::Stage::Pan) &&
                room.kind != RoomKind::Boss && !room.secret &&
                !link.secret && !link.locked && (link.rooms[0] == s.room || link.rooms[1] == s.room),
                "mine equipment must follow a public approach outside the yard");
        const float radius = Mine::radius(s.stage);
        const auto road = view.surface.roadSample(s.position);
        require(planarDistance(s.position, room.center) >= 5 + radius &&
                road.distance >= road.width + radius && !view.nearWater(s.position) &&
                std::abs(view.height(s.position.x,s.position.z)) < .01f,
                "mine gear needs a dry shoulder");
        const auto back = rotateY({0,0,-1}, s.yaw);
        const auto face = add(s.position, mul(back, radius + 1.35f));
        const auto ridge = add(face, mul(back, 1.5f));
        require(view.height(face.x, face.z) > .09f && view.height(ridge.x, ridge.z) > 1.1f,
                "mine equipment must face out from a nearby cliff");
        for (size_t j = 0; j < i; ++j)
            require(planarDistance(s.position, stops[j].position) >= 12, "mining groups overlap");
    }
    if (seed != 10) return;
    auto openGround = view;
    for (auto &face : openGround.triangles)
        for (auto &point : face.vertices)
            point.y = 0;
    require(Mine::plan(arena, openGround, {}, {}).empty(), "an open clearing must remain free of mine equipment");
    auto closed = arena;
    const auto &approach = closed.rooms[stops.front().room];
    const std::array<Box,1> full{approach.bounds};
    require(Mine::plan(closed,view,{},full).empty(), "no space for the timbers must cancel the sequence");
    for (int id : closed.rooms.back().passages)
        closed.passages[id].secret = true;
    require(Mine::plan(closed,view,{},{}).empty(), "mine gear must never indicate a hidden entrance");
    closed.passages = arena.passages;
    closed.rails.reset();
    require(Mine::plan(closed,view,{},{}).empty(), "ordinary floors have no mine clues");
}

// Exercise the actual generated arenas and restored networks independently of
// the combat pilot. Skip earlier fights only in this geometry check.
inline void railReview(const std::filesystem::path &directory,const std::filesystem::path &out) {
    if(!out.empty())std::filesystem::create_directories(out);
    for(auto [seed,floor]:std::array<std::pair<int,int>,6>{{{10,3},{19,3},{38,3},{44,4},{57,3},{58,4}}}) {
        const auto key=std::to_string(seed);
        Game game(directory/(key+".save"));
        game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game.rememberBalancePreset();
        game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game.seedText=key;
        game.enableCanyonExpedition(false);
        auto &s=*game.run;
        while(s.floor+1<floor) {
            s.room=s.finalRoom();s.roomClear=true;s.floorExitRequested=true;
            const int count=game.exhibition->overrides->roomsOnFloor(s.expedition,s.floor+1);
            require(s.advanceFloor(count,game.exhibition->population()),"rail floor generation");
        }
        const auto &a=s.arena;
        require(a.isCanyonFloor()&&a.rails&&a.profile.bossRails,"expected rail yard "+key);
        checkMineApproach(a,seed);
        s.jumpDebug(s.finalRoom());
        const auto &room=a.rooms.at(s.finalRoom());
        const auto &yard=*a.rails;
        const auto &layout=*a.profile.bossRails;
        auto size=sub(yard.bounds.max,yard.bounds.min),full=sub(room.bounds.max,room.bounds.min);
        std::cout<<"FIT "<<key<<" floor "<<floor<<" room "<<s.room+1<<" area "<<full.x<<" x "<<full.z
                 <<" yard "<<size.x<<" x "<<size.z<<" scale "<<size.x/full.x<<","<<size.z/full.z<<std::endl;
        require(yard.paths.size()==layout.routes.size()&&yard.doors.size()==layout.doors.size(),"route count");
        if(seed==10||seed==44)
            require(distance(size,full)==0,"already clear layout was rescaled");
        for(size_t i=0;i<yard.paths.size();++i) {
            const auto &route=yard.paths[i];
            require(route.entry==layout.routes[i].entry&&route.exit==layout.routes[i].exit&&
                    distance(route.points.front(),yard.doors.at(route.entry))<.001f&&
                    distance(route.points.back(),yard.doors.at(route.exit))<.001f,"cart portals");
        }
        for(const auto &[x,z]:layout.rockCells) {
            if(std::any_of(layout.cells.begin(),layout.cells.end(),[&](const auto &c){return c.x==x&&c.z==z;}))
                continue;
            const auto centre=add(yard.bounds.min,{(x+.5f)*yard.cellSize.x,0,(z+.5f)*yard.cellSize.z});
            require(std::any_of(a.breakables.begin(),a.breakables.end(),[&](const auto &rock) {
                return rock.room==s.room&&rock.kind==BreakableKind::CrackedRock&&
                       planarDistance(rock.rewardPosition,centre)<.001f&&
                       planarDistance(mul(add(rock.bounds.min,rock.bounds.max),.5f),centre)<.001f;
            }),"rail rock outside its authored cell");
        }
        const auto bytes=encodeExpedition(s,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub);
        auto summary=s.summary();
        summary.mechanicsFingerprint=game.campaign.data().pending->mechanicsFingerprint;
        auto restored=decodeExpedition(bytes,summary,s.content);
        require(restored.run->arena.rails&&
                encodeExpedition(*restored.run,restored.applied,restored.draft,restored.next,restored.hub)==bytes,
                "rail checkpoint "+key);
        if(!out.empty()) {
            auto renderer=std::make_unique<Renderer>();
            game.updateCamera(10);
            const auto offset=sub(game.camera.position,game.camera.target);
            game.camera.target=room.center;
            game.camera.position=add(room.center,offset);
            game.camera.fovy=39;
            BeginDrawing();
            renderer->draw(game);
            CanyonCliffCapture::frame(out/("yard-"+key+".png"));
        }
        inspectRailYard(a);
    }
}

// Compare the actual room entry with simple reactions on independent copies.
// No aiming, shooting, path correction or invincibility is applied in the probes.
inline void entryPressure(const Simulation &s,int seed,float damageBeforeEntry) {
    auto firstHit=[&](int direction,bool dodge) {
        auto copy=std::make_unique<Simulation>(s);
        const int limit=direction<0?180:60;
        for(int tick=1;tick<=limit&&!copy->roomClear&&!copy->dead;++tick) {
            Input input{};
            // Release the controls for 250 ms, then hold a single movement key
            // or diagonal. The separate dodge trial taps Space once at 250 ms.
            if(direction>=0 && tick>15) {
                const float angle=direction*Pi/4;
                input.movement={std::cos(angle),0,std::sin(angle)};
                input.dodge=dodge&&tick==16;
            }
            copy->step(input);
            require(copy->room==s.room,"escaped a sealed encounter during entry probe");
            if(copy->stats.damageTaken>s.stats.damageTaken || copy->dead)return tick;
        }
        return 0;
    };
    const int idle=firstHit(-1,false);
    int walk=0,roll=0;
    for(int dir=0;dir<8;++dir) {
        if(!firstHit(dir,false))++walk;
        if(!firstHit(dir,true))++roll;
    }
    std::cout<<"ENTRY "<<seed<<' '<<s.floor+1<<' '<<s.room+1<<' '<<s.player.totalHealth()
             <<' '<<s.roomThreats()<<' '<<(s.room==s.finalRoom())<<' '<<s.items.size()
             <<' '<<(s.stats.damageTaken-damageBeforeEntry)<<' '<<idle<<' '<<walk<<' '<<roll
             <<' '<<s.player.dodgeCooldown<<' '<<s.player.hurt<<std::endl;
}

inline void play(const std::filesystem::path &path,int seed,std::vector<FloorTape> &tapes,bool replay,
                 const std::filesystem::path &out,bool pressure=false) {
    Game game(path);
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText=std::to_string(seed);
    game.enableCanyonExpedition(false);
    require(!game.debug&&game.run&&!game.run->godMode&&game.run->player.totalHealth()==6,"starting hearts");
    const auto levels=game.run->expedition.floorCount;
    if(!replay)tapes.resize(levels);
    require(int(tapes.size())==levels,"recording length");
    // Record asset coverage from real encounters, including mid-fight
    // transformations and summons. Each observation is tied to a replay tick.
    std::unique_ptr<EnemyModels> cast;
    CampfireModel fireplace;
    if(replay) {
        cast=std::make_unique<EnemyModels>();
        cast->setCanyonPresentation(true,nullptr,game.run->content.get());
    }
    std::unique_ptr<Renderer> renderer;
    if(replay&&!out.empty()) {
        std::filesystem::create_directories(out);
        renderer=std::make_unique<Renderer>();
    }
    auto capture=[&](std::string name) {
        game.updateCamera(10);
        BeginDrawing();
        renderer->draw(game);
        CanyonCliffCapture::frame(out/(name+".png"));
    };
    int fights=0,visits=0;
    for(int depth=0;depth<levels;++depth) {
        const auto label="floor-"+std::to_string(depth+1);
        auto &s=*game.run;
        auto &tape=tapes.at(depth);
        std::cout<<(replay?"REPLAY ":"RECORD ")<<seed<<" "<<label<<" hp "<<s.player.totalHealth()
                 <<" boss "<<s.arena.profile.bossMonster.type<<std::endl;
        require(!s.godMode&&!s.dead&&s.floor==depth&&s.roomClear,"starting room");
        if(seed==42&&depth==1) {
            // Original second-floor room 5 failure. A throw at the survey
            // lip was rejected at frame zero even with a clear inward arc.
            constexpr Vector3 start{4.92257f,.85f,38.3799f},end{.918235f,.85f,33.5111f};
            require(s.arena.roomAt(start)==4&&!s.arena.flightClear(start,end,.4f,4)&&
                    thrownStepClear(s.arena,start,end,.4f,4),"throw from the Outer Washes lip");
        }
        if(replay&&s.arena.rails)inspectRailYard(s.arena);
        if(seed==10&&depth==2)require(s.arena.rails&&s.arena.rails->pits.size()==12,"rail yard regression");
        auto checkpointFight=[&](const std::string &name) {
            // A copy of the earned encounter, never a warp or an
            // edited loadout. Keep recording and replay immutable.
            auto checkpoint=*game.run;
            // Match Game::checkpoint before encoding. A pending
            // write would change the save on a paused close.
            checkpoint.checkpointNeeded=false;
            const auto bytes=encodeExpedition(checkpoint,game.balancePreset,game.balanceDraft,
                                              game.nextBalancePreset,game.activeHub);
            auto summary=checkpoint.summary();
            summary.mechanicsFingerprint=game.campaign.data().pending->mechanicsFingerprint;
            if(renderer) {
                auto battle=out/(name+".save");
                std::filesystem::copy_file(path,battle,std::filesystem::copy_options::overwrite_existing);
                CampaignStore(battle).checkpoint(summary,bytes);
            }
            auto restored=decodeExpedition(bytes,summary,checkpoint.content);
            const auto &copy=*restored.run;
            require(copy.room==checkpoint.room && !copy.roomClear && copy.arena.isCanyonFloor() &&
                    encodeExpedition(copy,restored.applied,restored.draft,restored.next,restored.hub)==bytes,
                    "active checkpoint "+name);
        };
        if(!replay)record(s,tape,!depth&&seed==42);
        else {
            if(renderer&&depth>0)std::filesystem::copy_file(path,out/(label+".save"),
                                                           std::filesystem::copy_options::overwrite_existing);
            int bossTicks=0;
            int volleyStart=0,volleyFrame=-1;
            std::map<int,int> orbitSamples,combatTicks;
            std::set<EntityId> splitChildren;
            std::set<std::string> seenViews;
            std::set<std::tuple<int,EntityId,MonsterId>> seen;
            int warned=0,overCover=0;
            bool rode=false,fled=false,exposed=false,capturedThrow=false,capturedCopper=false;
            EntityId secondShell=0;
            int splitTick=0,shellSamples=0;
            std::unique_ptr<Game> resumed;
            std::string reviewName;
            int measured=0,repeatTicks=0;
            for(const auto &c:tape.commands) {
                const auto damage=s.stats.damageTaken;
                c.apply(s);
                if(resumed) {
                    c.apply(*resumed->run);
                    ++repeatTicks;
                    require(!resumed->run->dead && resumed->run->room==s.room &&
                            resumed->run->roomClear==s.roomClear &&
                            resumed->run->player.totalHealth()==s.player.totalHealth() &&
                            distance(resumed->run->player.position,s.player.position)<.00001f,
                            "reloaded input diverged at "+reviewName+" tick "+std::to_string(repeatTicks));
                    if(s.roomClear) {
                        require(encodeExpedition(*resumed->run,resumed->balancePreset,resumed->balanceDraft,
                                                 resumed->nextBalancePreset,resumed->activeHub)==
                                encodeExpedition(s,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub),
                                "reloaded clear state "+reviewName);
                        std::cout<<"CLEAR "<<seed<<' '<<reviewName<<" ticks "<<repeatTicks
                                 <<" hp "<<s.player.totalHealth()<<" equal save"<<std::endl;
                        resumed.reset();
                    }
                }
                if(c.action==Action::Step&&!s.roomClear) {
                    const int tick=++combatTicks[s.room];
                    if(pressure && tick==1) {
                        ++measured;
                        entryPressure(s,seed,damage);
                        const bool hard=(seed==2&&depth==5&&s.room==6)||(seed==15&&depth==7&&s.room==7);
                        const bool late=seed==42&&depth>=4&&s.room==s.finalRoom();
                        const bool retry=seed==42&&depth==4&&(s.room==1||s.room==7);
                        const bool ambush=seed==42&&depth==6&&s.room==4;
                        if(hard||late||retry||ambush) {
                            reviewName=label+"-entry-"+std::to_string(s.room+1);
                            checkpointFight(reviewName);
                            capture(reviewName);
                            const auto copy=path.parent_path()/(reviewName+".save");
                            std::filesystem::copy_file(out/(reviewName+".save"),copy);
                            resumed=std::make_unique<Game>(copy);
                            require(resumed->paused&&resumed->run&&!resumed->run->godMode,"resume "+reviewName);
                            resumed->enableCanyonExpedition(true);
                            resumed->perform(dw::Action::Resume);
                            require(!resumed->paused&&!resumed->run->roomClear,"active "+reviewName);
                            repeatTicks=0;
                            if(ambush) {
                                // Keep the accepted inputs and checkpoint intact. Only
                                // the idle branch advances to the first half-heart hit.
                                auto idle=std::make_unique<Simulation>(*resumed->run);
                                for(int i=1;i<=32;++i) {
                                    idle->step({});
                                    require(idle->dead==(i==32),"riverside ambush first idle hit");
                                    if(i==15||i==31) {
                                        game.run.swap(idle);
                                        capture(reviewName+"-idle-"+std::to_string(i));
                                        game.run.swap(idle);
                                    }
                                }
                            }
                        }
                    }
                    if(seed==5 && ((depth==2 && (s.room==6 || s.room==7)) || (depth==4 && s.room==1))) {
                        const auto name=label+(depth==4?"-brood":s.room==6?"-walker":"-dash");
                        if(tick==101) {
                            checkpointFight(name);
                            if(renderer)capture(name);
                        }
                    }
                    // Keep the walk and inputs in the campaign. Each capture
                    // is a copy of the active encounter at its recorded tick.
                    if(renderer) {
                        auto sample=[&](const char *name,int at) {
                            if(tick==at+1) {
                                checkpointFight(label+name);
                                capture(label+name);
                            }
                        };
                        // One actor can share its room with a later spawn of the same kind.
                        // Follow the same entity through the entire attack or regrowth.
                        struct ActorView { int seed,depth,room,tick; MonsterId kind; EntityId id; const char *name; };
                        static constexpr ActorView riders[]{
                            {42,1,5,36,monsterId(10,0),7,"-outlaw"},
                            {5,4,2,1037,monsterId(40,2),1,"-rockwind"},
                            {10,2,6,733,monsterId(54,0),10,"-wildfire"},
                            {10,2,6,817,monsterId(54,0),10,"-scorch"},
                            {10,2,7,2236,monsterId(16,0),14,"-fugitive"},
                            {13,5,8,8,monsterId(38,0),20,"-kestrel"},
                            {13,5,8,20,monsterId(38,0),20,"-stoop"},
                            {13,5,8,323,monsterId(60,0),21,"-watchlight"},
                            {13,5,8,388,monsterId(60,0),21,"-lookout"},
                            {3,2,6,1816,monsterId(22,1),19,"-spout"},
                            {3,2,6,2466,monsterId(22,1),19,"-porter"},
                            {879,2,7,2669,monsterId(22,0),18,"-beekeeper"},
                            {879,2,7,2681,monsterId(22,0),18,"-runaway"},
                            {15,3,6,2492,monsterId(25,3),11,"-dragonwing"},
                            {15,3,6,1829,monsterId(300,0),12,"-closed"},
                            {15,3,6,2055,monsterId(300,0),12,"-unfurl"},
                            {15,3,6,2070,monsterId(300,0),12,"-crown"},
                            {15,7,2,76,monsterId(57,1),2,"-motherlode"},
                            {15,7,2,105,monsterId(57,1),2,"-scattershot"},
                            // Last frame before the split, both children at
                            // birth and the second child five ticks later.
                            {15,7,2,274,monsterId(57,1),2,"-boulder"},
                            {15,7,2,275,monsterId(40,0),260,"-pebbles"},
                            {15,7,2,280,monsterId(40,0),261,"-rolling"},
                            // The low-health route now ends both fights earlier.
                            // Follow the last visible volley and the bird's dive.
                            {15,8,2,780,monsterId(53,1),5,"-shadowcoat"},
                            {15,8,2,781,monsterId(53,1),5,"-countershot"},
                            {15,8,6,192,monsterId(38,3),15,"-rustwing"},
                            {15,8,6,198,monsterId(38,3),15,"-diveview"},
                            {1,2,5,3173,monsterId(205,0),5,"-hive"},
                            {1,2,5,3432,monsterId(205,0),5,"-buzzing"},
                            {1,2,5,3440,monsterId(205,0),5,"-releasebag"},
                            {1,4,7,66,monsterId(16,2),21,"-crateback"},
                            {41,7,7,440,monsterId(29,3),20,"-snowbound"},
                            {41,7,7,540,monsterId(29,3),20,"-snowdrop"},
                            {81,3,7,512,monsterId(29,0),22,"-cottontail"},
                            {81,3,7,528,monsterId(29,0),22,"-dustdown"},
                            {81,4,7,197,monsterId(35,0),17,"-falconer"},
                            {81,4,7,152,monsterId(35,1),31,"-tether"},
                            {69,2,7,435,monsterId(823,0),36,"-slate"},
                            {69,2,7,629,monsterId(823,0),36,"-upheaval"},
                            {82,3,8,1329,monsterId(827,0),17,"-ivorymask"},
                            {82,3,8,1281,monsterId(827,0),17,"-tilt"},
                            {14,3,6,254,monsterId(874,0),17,"-greenglaze"},
                            {83,2,8,3440,monsterId(16,1),29,"-leather"},
                        };
                        auto rider=[&](const ActorView &view) {
                            if(view.seed!=seed||view.depth!=depth+1||view.room!=s.room+1||view.tick!=tick-1)return;
                            const auto *e=s.findEnemy(view.id);
                            require(e&&e->alive&&e->monster==view.kind,"missing actor "+std::string(view.name));
                            if(seed==15&&view.kind.type==53)
                                require(e->mirror && e->mirror->shootFrame==(view.tick==780?0:3) &&
                                        e->mirror->volleys==(view.tick==780?11:12),"mirror volley");
                            if(seed==15&&view.kind.type==38)
                                require(e->baby && e->baby->attackFrame==(view.tick==192?5:8),"bird dive");
                            if(seed==81) {
                                const auto height=e->position.y+e->lift;
                                const std::string name=view.name;
                                if(name=="-cottontail")require(height>2,"rabbit airborne");
                                if(name=="-dustdown")require(height<.86f,"rabbit landed");
                                if(name=="-tether"||name=="-falconer") {
                                    const auto *other=s.findEnemy(e->id==17?31:17);
                                    require(other&&other->alive,"paired flight");
                                    const auto separation=planarDistance(e->position,other->position);
                                    require(name=="-tether"?separation>4:separation<.1f,"bird and handler pose");
                                }
                            }
                            std::cout<<"TRAIL "<<view.name<<" floor "<<depth+1<<" room "<<s.room+1
                                     <<" tick "<<tick-1<<" actor "<<e->id<<" type "<<monsterIdText(e->monster)
                                     <<" state "<<int(e->state)<<" flash "<<(e->flash>0)
                                     <<" height "<<std::lround((e->position.y+e->lift)*100)
                                     <<" roll "<<(e->guts&&e->guts->charging)
                                     <<" attack "<<(e->baby?e->baby->attackFrame:e->evader?e->evader->attackFrame:
                                                    e->memBrain?int(e->memBrain->attackFrame):e->mirror?e->mirror->shootFrame:-1)
                                     <<" reveal "<<(e->mushroom?std::lround(e->mushroom->opening*100):0)<<std::endl;
                            sample(view.name,view.tick);
                        };
                        for(const auto &view:riders)rider(view);
                        if(seed==5 && depth==3 && s.room==1) {
                            const auto *e=s.findEnemy(1);
                            if(e && e->alive && e->guts && e->guts->charging && e->flash<=0 &&
                               seenViews.insert("-rockrush").second)
                                rider({5,4,2,tick-1,monsterId(40,2),1,"-rockrush"});
                        }
                        if(seed==43 && depth==5 && s.room==5 && tick>30) {
                            // Walking to the encounter can change its timing.
                            // Require the original buffalo both walking and
                            // in the same attack phase as the reference.
                            const auto *e=s.findEnemy(7);
                            if(e && e->alive && e->memBrain && e->flash<=0) {
                                const float frame=e->memBrain->attackFrame;
                                const char *name=frame<0?"-longhorn":frame>=58?"-bullrush":nullptr;
                                if(name && seenViews.insert(name).second)
                                    rider({43,6,6,tick-1,monsterId(223,0),7,name});
                            }
                        }
                        if(seed==43 && depth==3 && s.room==7) {
                            // The approach changes when the carrier splits.
                            // Track the same second sibling 65 and 120 ticks
                            // after both children actually appear.
                            if(!secondShell) {
                                int siblings=0;
                                for(const auto &e:s.enemies)if(e.alive && e.monster==monsterId(32,0)) {
                                    if(++siblings==2){secondShell=e.id;splitTick=tick;break;}
                                }
                            }
                            const int age=tick-splitTick;
                            if(secondShell && (age==65 || age==120)) {
                                rider({43,4,8,tick-1,monsterId(32,0),secondShell,
                                       age==65?"-twinshells":"-ironshell"});
                                ++shellSamples;
                            }
                        }
                        static constexpr ActorView growths[]{
                            {2,3,2,496,monsterId(88,1),2,"-scuttle"},
                            {2,3,2,523,monsterId(88,1),2,"-swell"},
                            {2,3,2,538,monsterId(88,1),2,"-lob"},
                            {2,4,8,486,monsterId(30,0),21,"-bud"},
                            {2,4,8,510,monsterId(30,0),21,"-bloom"},
                            {2,4,8,524,monsterId(30,0),21,"-scatter"},
                            {2,4,8,586,monsterId(30,0),21,"-wilt"},
                            {3,2,5,1843,monsterId(30,1),12,"-acid"},
                            {3,2,5,1855,monsterId(30,1),12,"-spray"},
                            {10,2,2,1177,monsterId(30,2),164,"-rattle"},
                            {10,2,2,1223,monsterId(30,2),164,"-nest"},
                            {10,2,2,1537,monsterId(30,2),164,"-shrink"},
                        };
                        for(const auto &view:growths) {
                            if(view.seed!=seed||view.depth!=depth+1||view.room!=s.room+1||view.tick!=tick-1)continue;
                            const auto *e=s.findEnemy(view.id);
                            require(e&&e->alive&&e->monster==view.kind&&e->sack,"missing growth "+std::string(view.name));
                            const auto &state=*e->sack;
                            std::cout<<"GROWTH "<<view.name<<" floor "<<depth+1<<" room "<<s.room+1
                                     <<" tick "<<tick-1<<" actor "<<e->id<<" type "<<monsterIdText(e->monster)
                                     <<" percent "<<std::lround(100*e->hp/e->maxHp)<<" frame "<<state.frame
                                     <<" shake "<<state.shake<<" fired "<<state.fired<<" attacks "<<state.attacks
                                     <<" moving "<<(length(e->velocity)>1)<<std::endl;
                            sample(view.name,view.tick);
                        }
                        static constexpr ActorView freight[]{
                            {38,3,12,5030,monsterId(292,0,0),793,"-delivery"},
                            {38,3,12,5064,monsterId(292,0,0),793,"-freight"},
                            {38,3,12,6518,monsterId(33,0,0),904,"-brazier"},
                            {38,3,12,6526,monsterId(33,0,0),904,"-crosswind"},
                            {38,3,12,6535,monsterId(33,0,0),904,"-lastglow"},
                            {38,3,12,6575,monsterId(33,0,0),904,"-doused"},
                            {38,3,12,6590,monsterId(33,0,0),904,"-ashes"},
                            {10,3,11,2271,monsterId(33,0,0),3420,"-kiln"},
                            {10,3,11,4772,monsterId(33,0,0),4035,"-firecart"},
                            {10,3,11,4034,monsterId(292,0,0),3837,"-shipment"},
                            // Same coal five and 45 ticks after its birth.
                            {879,4,5,262,monsterId(33,11,3),126,"-cinderfall"},
                            {879,4,5,302,monsterId(33,11,3),126,"-charcoal"},
                            {15,2,5,684,monsterId(33,11,1),213,"-spark"},
                            {15,2,5,744,monsterId(33,11,1),213,"-smolder"},
                            {15,2,5,1001,monsterId(33,11,1),213,"-cooling"},
                        };
                        for(const auto &view:freight) {
                            if(view.seed!=seed||view.depth!=depth+1||view.room!=s.room+1||view.tick!=tick-1)continue;
                            const auto *e=s.findEnemy(view.id);
                            require(e&&e->alive&&e->monster==view.kind&&e->environment&&
                                    bool(e->railCarrier)==(e->monster.variant==0),"missing cargo "+std::string(view.name));
                            if(seed==38 && view.kind.type==33) {
                                const bool spent=view.tick>=6566;
                                require(e->environment->spent==spent && e->hp==(spent?1:5) && e->flash<=0,
                                        "cart flame "+std::string(view.name));
                            }
                            std::cout<<"FREIGHT "<<view.name<<" floor "<<depth+1<<" room "<<s.room+1
                                     <<" tick "<<tick-1<<" actor "<<e->id<<" type "<<monsterIdText(e->monster)
                                     <<" cart "<<e->railCarrier<<" hp "<<e->hp<<" spent "<<e->environment->spent
                                     <<" lift "<<e->lift<<" flash "<<(e->flash>0)<<std::endl;
                            sample(view.name,view.tick);
                        }
                        // The winning route now passes the crate intact. Replay a short
                        // alternate input on a copy, then resume the unmodified campaign.
                        if(seed==38 && depth==2 && s.room==11 && tick-1==5024) {
                            auto original=std::make_unique<Simulation>(s);
                            game.run.swap(original);
                            Input fire{};
                            fire.fire=true;
                            fire.aim=add(s.player.position,rotateY({9,0,0},6*Pi/4));
                            for(int step=0;step<=51;++step) {
                                if(step)game.run->step(fire);
                                if(step!=0 && step!=42 && step!=51)continue;
                                const auto *crate=game.run->findEnemy(793);
                                const char *name=step==0?"-bend":step==42?"-impact":"-damaged";
                                const int hp=step==0?4:step==42?3:2;
                                require(!game.run->dead && !game.run->roomClear && crate && crate->alive &&
                                        crate->railCarrier && crate->monster==monsterId(292,0,0) &&
                                        crate->environment && !crate->environment->spent && crate->hp==hp &&
                                        (crate->flash>0)==(step==42),"crate hit "+std::string(name));
                                std::cout<<"FREIGHT "<<name<<" alternate input "<<step<<" actor "<<crate->id
                                         <<" hp "<<crate->hp<<" flash "<<(crate->flash>0)<<std::endl;
                                sample(name,tick-1);
                            }
                            game.run.swap(original);
                        }
                        static constexpr ActorView leaps[]{
                            {38,4,2,116,monsterId(34,0),2,"-crouch"},
                            {38,4,2,137,monsterId(34,0),2,"-bound"},
                            {15,6,2,286,monsterId(34,0),2,"-skyward"},
                            {15,6,2,316,monsterId(34,0),2,"-touchdown"},
                            {15,6,2,322,monsterId(34,0),2,"-landed"},
                            {42,5,6,34,monsterId(29,1),11,"-web"},
                            {42,5,6,58,monsterId(29,1),11,"-pounce"},
                            {42,5,6,89,monsterId(29,1),11,"-scuttleback"},
                            {42,7,7,211,monsterId(855,0),17,"-stampede"},
                            {42,7,7,239,monsterId(855,0),17,"-thunder"},
                            {42,7,7,276,monsterId(855,0),17,"-graze"},
                            {38,4,2,238,monsterId(87,0),1,"-pitcher"},
                            {38,4,2,255,monsterId(87,0),1,"-hoist"},
                            {38,4,2,267,monsterId(87,0),1,"-toss"},
                            {38,4,2,461,monsterId(87,0),1,"-returning"},
                            {15,4,8,473,monsterId(87,0),22,"-lastcast"},
                            {15,4,8,1246,monsterId(238,0),21,"-flask"},
                            {15,4,8,1261,monsterId(238,0),21,"-sluice"},
                        };
                        for(const auto &view:leaps) {
                            if(view.seed!=seed||view.depth!=depth+1||view.room!=s.room+1||view.tick!=tick-1)continue;
                            const auto *e=s.findEnemy(view.id);
                            require(e&&e->alive&&e->monster==view.kind,"missing actor "+std::string(view.name));
                            if(seed==38 && view.kind.type==34) {
                                const bool airborne=view.tick==137;
                                require(e->state==(airborne?EnemyState::Jumping:EnemyState::Windup) &&
                                        (airborne?e->position.y>2:e->position.y<.86f) && e->flash<=0,
                                        "jump phase "+std::string(view.name));
                            }
                            if(seed==38 && view.kind.type==87) {
                                const int frame=view.tick==238?-1:view.tick==255?4:view.tick==267?10:6;
                                require((e->lob?int(e->lob->attackFrame):-1)==frame &&
                                        (e->lob && e->lob->fired)==(frame>=5) && e->flash<=0,
                                        "throw phase "+std::string(view.name));
                            }
                            if(view.kind.type==855)
                                require(e->state==(view.tick==276?EnemyState::Ready:EnemyState::Charging) &&
                                        e->flash<=0,"buffalo charge "+std::string(view.name));
                            std::cout<<"LEAP "<<view.name<<" floor "<<depth+1<<" room "<<s.room+1
                                     <<" tick "<<tick-1<<" actor "<<e->id<<" type "<<monsterIdText(e->monster)
                                     <<" state "<<int(e->state)<<" height "<<e->position.y
                                     <<" arc "<<(e->targetHop?e->targetHop->arc:0)
                                     <<" frame "<<(e->lob?e->lob->attackFrame:-1)
                                     <<" fired "<<(e->lob&&e->lob->fired)<<" flash "<<(e->flash>0)<<std::endl;
                            sample(view.name,view.tick);
                        }
                        static constexpr ActorView shells[]{
                            {2,6,7,82,monsterId(278,0),20,"-mask"},
                            // The body and spider only share the birth tick on
                            // this route. Follow the spider until the next hit.
                            {2,6,7,180,monsterId(279,0),563,"-sunder"},
                            {2,6,7,180,monsterId(280,0),562,"-parting"},
                            {2,6,7,183,monsterId(279,0),563,"-chase"},
                            {10,6,2,64,monsterId(278,0),1,"-cloak"},
                            {10,6,2,114,monsterId(280,0),324,"-twins"},
                            {13,5,6,126,monsterId(279,0),1669,"-skitter"},
                            {42,3,8,1101,monsterId(27,0),29,"-shut"},
                            {42,3,8,965,monsterId(27,0),29,"-crank"},
                            {42,3,8,993,monsterId(27,0),29,"-expose"},
                            {42,3,8,1005,monsterId(27,0),29,"-salvo"},
                            {42,3,8,1065,monsterId(27,0),29,"-latch"},
                            {879,8,7,-1,monsterId(27,1),19,"-copper"},
                            {10,5,5,355,monsterId(247,0),5,"-roll"},
                            {10,5,5,449,monsterId(247,0),5,"-five"},
                            {10,5,5,465,monsterId(247,0),5,"-fanout"},
                            {3,4,7,623,monsterId(859,0),23,"-hover"},
                            {3,4,7,1048,monsterId(859,0),23,"-levitate"},
                            {3,4,7,1060,monsterId(859,0),23,"-midair"},
                        };
                        for(const auto &view:shells) {
                            if(view.seed!=seed||view.depth!=depth+1||view.room!=s.room+1)continue;
                            if(view.tick>=0 && view.tick!=tick-1)continue;
                            const auto *e=s.findEnemy(view.id);
                            // Use the exposed frame, since the player's approach
                            // changes the time of this attack.
                            if(view.tick<0) {
                                if(capturedCopper || !e || !e->alive || !e->host || !e->host->exposed ||
                                   e->host->frame!=22)continue;
                                capturedCopper=true;
                            }
                            require(e&&e->alive&&e->monster==view.kind&&(e->host||e->brain||e->blackGlobin||e->headless),
                                    "missing shell actor "+std::string(view.name));
                            std::cout<<"SHELL "<<view.name<<" floor "<<depth+1<<" room "<<s.room+1
                                     <<" tick "<<tick-1<<" actor "<<e->id<<" type "<<monsterIdText(e->monster)
                                     <<" frame "<<(e->host?e->host->frame:-1)<<" exposed "<<(e->host&&e->host->exposed)
                                     <<" fired "<<(e->host&&e->host->fired)<<" flash "<<(e->flash>0)<<std::endl;
                            sample(view.name,tick-1);
                        }
                        static constexpr ActorView critters[]{
                            {879,8,2,991,monsterId(56,0),1,"-rise"},
                            {879,8,2,1025,monsterId(56,0),1,"-puff"},
                            {879,8,2,1039,monsterId(56,0),1,"-trio"},
                            {879,8,2,1075,monsterId(56,0),1,"-dive"},
                            {879,8,2,1091,monsterId(56,0),1,"-below"},
                            {879,4,6,279,monsterId(26,0),20,"-glide"},
                            {879,4,6,301,monsterId(26,0),20,"-talon"},
                            {879,4,6,313,monsterId(26,0),20,"-soar"},
                            {42,7,8,87,monsterId(26,1),21,"-scarlet"},
                            {42,3,5,400,monsterId(26,2),16,"-violet"},
                            {42,3,5,411,monsterId(26,2),16,"-curve"},
                            {42,3,5,74,monsterId(31,0),17,"-haul"},
                            {42,3,5,86,monsterId(31,0),17,"-drop"},
                            {879,5,5,153,monsterId(243,0),6,"-double"},
                            {879,5,5,165,monsterId(243,0),6,"-splitshot"},
                        };
                        for(const auto &view:critters) {
                            if(view.seed!=seed||view.depth!=depth+1||view.room!=s.room+1||view.tick!=tick-1)continue;
                            const auto *e=s.findEnemy(view.id);
                            require(e&&e->alive&&e->monster==view.kind&&(e->lump||e->maw||e->spitty),
                                    "missing ranged actor "+std::string(view.name));
                            const auto &a=*e;
                            const int frame=a.lump?a.lump->frame:a.maw?a.maw->cast.attackFrame:a.spitty->attackFrame;
                            const bool released=a.lump?a.lump->fired:a.maw?a.maw->cast.fired:a.spitty->fired;
                            const auto aim=a.spitty&&frame>=0?a.spitty->attackDirection:a.facing;
                            std::cout<<"QUILL "<<view.name<<" floor "<<depth+1<<" room "<<s.room+1
                                     <<" tick "<<tick-1<<" actor "<<a.id<<" type "<<monsterIdText(a.monster)
                                     <<" frame "<<frame<<" fired "<<released<<" phase "<<(a.lump?int(a.lump->phase):0)
                                     <<" aim "<<std::lround(aim.x*100)<<","<<std::lround(aim.z*100)<<std::endl;
                            sample(view.name,view.tick);
                        }
                        // Capture both sides of timed changes on the earned
                        // route, including the moment a plate stops a hazard.
                        struct StoneView { int seed,depth,room,tick; MonsterId kind; const char *name; };
                        static constexpr StoneView stones[]{
                            {10,3,7,4488,monsterId(202,10),"-diagonal"},
                            {10,3,7,4512,monsterId(202,10),"-axes"},
                            {10,4,7,936,monsterId(236,0),"-still"},
                            {10,4,7,1040,monsterId(236,0),"-draw"},
                            {10,6,7,777,monsterId(42,1),"-arc"},
                            {42,6,5,1396,monsterId(42,0),"-watch"},
                            {13,3,6,705,monsterId(804,0,2),"-quake"},
                            {13,3,6,735,monsterId(804,0,2),"-wave"},
                            {879,3,8,309,monsterId(202,0),"-fixed"},
                            {879,3,8,612,monsterId(202,0),"-spent"},
                            {879,4,5,1013,monsterId(42,2),"-fan"},
                            {879,7,7,249,monsterId(203,0),"-ember"},
                            {879,7,7,258,monsterId(203,0),"-flare"},
                        };
                        for(const auto &view:stones) {
                            if(view.seed!=seed||view.depth!=depth+1||view.room!=s.room+1||view.tick!=tick-1)continue;
                            const auto it=std::find_if(s.enemies.begin(),s.enemies.end(),[&](const auto &e){
                                return e.alive&&e.monster==view.kind;
                            });
                            require(it!=s.enemies.end(),"missing stone hazard "+std::string(view.name));
                            std::cout<<"STONE "<<view.name<<" floor "<<depth+1<<" room "<<s.room+1
                                     <<" tick "<<tick-1<<" actor "<<it->id<<" type "<<monsterIdText(it->monster)
                                     <<" volley "<<it->statueVolley<<" disabled "<<it->statueDisabled
                                     <<" windup "<<(it->state==EnemyState::Windup)<<" pull "<<it->statuePullActive
                                     <<" lifted "<<(it->lift>.5f)<<std::endl;
                            sample(view.name,view.tick);
                        }
                        // Save the first close view of each event on the earned route.
                        // Sample outbound and returning bodies independently of their owner.
                        if(seed==5 || seed==10 || seed==42) {
                            for(const auto &actor:s.enemies) {
                                if(!actor.alive || planarDistance(actor.position,s.player.position)>9)continue;
                                const auto id=actor.monster;
                                auto show=[&](const char *name,const char *series="SCENE ") {
                                    if(!seenViews.insert(name).second)return;
                                    std::cout<<series<<name<<" floor "<<depth+1<<" room "<<s.room+1
                                             <<" tick "<<tick-1<<" actor "<<actor.id<<" type "<<id.type<<"."<<id.variant
                                             <<" separation "<<planarDistance(actor.position,s.player.position)<<std::endl;
                                    checkpointFight(label+name);
                                    capture(label+name);
                                };
                                if(actor.flash<=0) {
                                    auto keep=[&](const char *name){show(name,"ARMOR ");};
                                    if(seed==5 && depth==4 && s.room==1) {
                                        if(id==monsterId(41,1))keep("-runner");
                                        if(id==monsterId(41,2)&&actor.knight&&actor.knight->charging)keep("-hinge");
                                    }
                                    if(seed==42 && depth==4 && s.room==7) {
                                        if(id==monsterId(41)&&actor.knight&&actor.knight->charging)keep("-guard");
                                        if(id==monsterId(840)&&tick>=950)keep("-pair");
                                    }
                                    if(seed==5 && depth==3 && s.room==1 && actor.leech&&actor.leech->charging)
                                        keep(id.variant?"-rust":"-swoop");
                                    if(seed==10 && depth==5 && s.room==1) {
                                        if(id==monsterId(55,2))keep("-escort");
                                        if(id==monsterId(96)&&tick>110)keep("-satellite");
                                    }
                                    if(seed==42 && depth==6 && s.room==6 && actor.adultLeech) {
                                        if(actor.adultLeech->visibility>=.99f)keep("-adult");
                                    }
                                }
                                if(seed==5 && depth==2) {
                                    if(id==monsterId(15,1))show("-pitch");
                                    if(id==monsterId(15)&&actor.state==EnemyState::Windup)show("-spurs");
                                    if(actor.rockSpider&&actor.rockSpider->phase==RockSpiderPhase::Skitter)show("-shale");
                                    if(actor.strider && actor.strider->frame>0)show("-stride");
                                }
                                if(seed==5 && depth==3) {
                                    if(id==monsterId(220)&&actor.slide&&actor.slide->phase==1&&actor.slide->frame>=28)show("-husk");
                                    if(id==monsterId(39)&&actor.vis&&!actor.vis->fired&&actor.vis->attackFrame>=21)show("-lamp");
                                    if(id==monsterId(39)&&actor.vis&&actor.vis->fired)show("-beam");
                                }
                                if(seed==10 && depth==3) {
                                    if(id==monsterId(220,1))show("-tar");
                                    if(id==monsterId(15,1)&&tick>500)show("-hatch");
                                }
                                if(seed==10 && depth==4 && s.room==5) {
                                    if(id==monsterId(39,2)&&actor.vis&&!actor.vis->fired&&actor.vis->attackFrame>=14)show("-signal");
                                    if(actor.returningBody) {
                                        if(actor.returningBody->frame==5)show("-outbound");
                                        if(actor.returningBody->frame==33)show("-return");
                                    }
                                }
                            }
                        }
                        if(seed==5 && depth==1 && s.room==1) {
                            sample("-blaze",58);
                            sample("-embers",112);
                        }
                        if(seed==5 && depth==4 && s.room==7)sample("-dust",80);
                        if(seed==42 && depth==3 && s.room==11) {
                            sample("-ink",356);
                            sample("-swarm",1260);
                        }
                        if((seed==10 && depth==2)||(seed==5 && depth==3)) {
                            for(const auto &foe:s.enemies) {
                                if(!foe.alive || foe.friendly || foe.state!=EnemyState::Windup)continue;
                                if(foe.monster!=monsterId(seed==10?227:277))continue;
                                if(!capturedThrow) {
                                    const auto name=label+(seed==10?"-throw":"-burst");
                                    checkpointFight(name);
                                    capture(name);
                                    std::cout<<"THROW "<<seed<<" floor "<<depth+1<<" room "<<s.room+1
                                             <<" first windup "<<tick-1<<std::endl;
                                    capturedThrow=true;
                                }
                            }
                        }
                        if(seed==5 && depth==3 && s.room==5)sample("-powder",100);
                        if(seed==10 && depth==2 && s.room==1)sample("-bundle",120);
                        if(seed==10 && depth==2 && s.room==4)sample("-flank",120);
                        if(seed==10 && depth==3 && s.room==4)sample("-herd",120);
                        if(seed==10 && depth==3 && s.room==6)sample("-flood",240);
                        if(seed==879 && depth==7 && s.room==1) {
                            sample("-carrier",110);
                            sample("-shed",164);
                        }
                    }
                    const bool orbit=seed==5 && depth==2 && (s.room==5 || s.room==6);
                    const bool gate=seed==5 && depth==3 && s.room==1;
                    if(orbit||gate) {
                        const auto name=label+(gate?"-gate":s.room==5?"-orbit":"-orbit-west");
                        if(tick==1)checkpointFight(name);
                        if(renderer&&tick==(orbit?(s.room==5?101:601):1))capture(name);
                    }
                    for(const auto &e:s.enemies)if(e.alive&&!e.friendly) {
                        if(seen.emplace(s.room,e.id,e.monster).second) {
                            // The stone ring is drawn by the environment pass.
                            // It does not go through EnemyModels::appearance.
                            const bool camp=CampfireModel::supports(e);
                            if(camp)require(fireplace.prepare()&&fireplace.ready(),"missing fireplace");
                            const auto choice=cast->appearance(e);
                            if(choice)require(cast->prepare(e)&&cast->ready(e),"missing actor "+std::string(choice->asset));
                            const auto *d=s.content->monster(e.monster);
                            std::cout<<"BODY\t"<<seed<<"\t"<<depth+1<<"\t"<<s.room+1<<"\t"<<tick-1<<"\t"<<e.id
                                     <<"\t"<<e.monster.type<<"."<<e.monster.variant<<"."<<e.monster.subtype
                                     <<"\t"<<(camp?"campfire":choice?choice->asset:"procedural")<<"\t"<<(d?d->name:"component")<<"\n";
                        }
                        if(e.willo) {
                            const Vector3 ground{e.position.x,.85f,e.position.z};
                            require(s.arena.roomAt(ground)==s.room &&
                                    !s.arena.flightBlocked(e.position,e.radius,s.room),"orbit crossed survey or cliff");
                            ++orbitSamples[s.room];
                            warned+=e.willo->warning;
                            overCover+=e.position.y>1.1f;
                        }
                        if(gate&&e.monster==monsterId(217)) {
                            const int owner=s.arena.roomAt(e.position);
                            require(owner<0||owner==s.room,"split child in foreign encounter");
                            if(splitChildren.insert(e.id).second) {
                                require(owner==s.room && !s.arena.blocked(e.position,e.radius),"split across seal");
                                std::cout<<"BIRTH "<<e.id<<" room "<<owner+1<<" tick "<<tick
                                         <<" x "<<e.position.x<<" z "<<e.position.z<<std::endl;
                                if(splitChildren.size()==2) {
                                    checkpointFight(label+"-split");
                                    if(renderer)capture(label+"-split");
                                }
                            }
                        }
                    }
                }
                if(s.room==s.finalRoom()&&!s.roomClear) {
                    if(++bossTicks==1)checkpointFight(label+"-boss");
                    if(!renderer)continue;
                    if(bossTicks==150)capture(label+"-boss");
                    // Track the same volley in the opening fight, including the
                    // recovery frames the controller still calls Windup.
                    if(seed==42 && depth==0 && volleyFrame<65) {
                        const auto *boar=s.boss();
                        if(boar && boar->monstro && boar->monstro->action==MonstroAction::Spit &&
                           boar->monstro->frame>volleyFrame) {
                            const auto &r=*boar->monstro;
                            if(!r.frame)volleyStart=bossTicks;
                            require(!game.visualSettings.visualHelpers && boar->state==EnemyState::Windup &&
                                    r.fired==(r.frame>=21) && bossTicks-volleyStart==2*r.frame,"volley timing");
                            volleyFrame=r.frame;
                            if(r.frame==0||r.frame==10||r.frame==20||r.frame==21||r.frame==35||r.frame==65) {
                                const auto shots=std::count_if(s.projectiles.begin(),s.projectiles.end(),
                                    [](const Projectile &p){return p.alive && p.hostile;});
                                std::cout<<"VOLLEY tick "<<bossTicks<<" frame "<<r.frame<<" fired "<<r.fired
                                         <<" live shots "<<shots<<std::endl;
                                const auto name=label+"-volley-"+std::to_string(r.frame);
                                capture(name);
                                if(r.frame==10||r.frame==35) {
                                    game.visualSettings.visualHelpers=true;
                                    capture(name+"-helpers");
                                    game.visualSettings.visualHelpers=false;
                                }
                            }
                        }
                    }
                    for(const auto &e:s.enemies)if(e.alive&&e.kind==EnemyKind::Boss) {
                        if(e.monster.type==906&&e.state!=EnemyState::Teleporting&&
                           planarDistance(s.player.position,e.position)<8) {
                            if(!e.phase&&!rode){rode=true;capture(label+"-riding");}
                            if(e.phase&&!fled){fled=true;capture(label+"-fleeing");}
                        }
                        if(e.segmentedEncounter&&!e.segmentHead&&e.segmentArmor<=0&&!exposed&&e.flash<=0&&
                           planarDistance(s.player.position,e.position)<9) {
                            exposed=true;capture(label+"-exposed");
                        }
                    }
                }
            }
            if(pressure)require(measured==tape.fights && !resumed,"every entry measured and save cleared");
            if(renderer && seed==42 && depth==0)require(volleyFrame==65,"complete opening volley");
            if(renderer && seed==879 && depth==7)require(capturedCopper,"exposed copper checkpoint");
            if(renderer && seed==43 && depth==3)require(shellSamples==2,"both shell checkpoints");
            if(renderer && seed==43 && depth==5)
                require(seenViews.contains("-bullrush") && seenViews.contains("-longhorn"),"both buffalo checkpoints");
            if(renderer && seed==5 && depth==3)
                require(seenViews.contains("-rockrush"),"charging wheel checkpoint");
            if(seed==5 && depth==2) {
                std::cout<<"ORBIT room 6 samples "<<orbitSamples[5]<<" room 7 samples "<<orbitSamples[6]
                         <<" over cover "<<overCover<<" warning "<<warned<<std::endl;
                require(orbitSamples[5]>0&&orbitSamples[6]>0&&overCover>0&&warned>0,"two active orbit fights");
            }
            if(seed==5 && depth==3)require(splitChildren.size()==2,"both children born at sealed passage");
        }
        const auto bytes=encodeExpedition(s,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub);
        if(!replay)tape.snapshot=bytes;
        else require(tape.snapshot==bytes,"replay diverged before exit "+label);
        const auto money=s.money(),spent=s.moneySpent;
        fights+=tape.fights;
        visits+=tape.visits;
        std::cout<<"EXIT "<<label<<" fights "<<tape.fights<<" visits "<<tape.visits<<" commands "<<tape.commands.size()
                 <<" dodges "<<tape.dodges<<" items "<<s.items.size()<<" hp "<<s.player.totalHealth()
                 <<" funds "<<money<<" snapshot "<<bytes.size()<<std::endl;
        game.update(Tick);
        PlayAutomationEvent({0,2,{KEY_E,0,0,0}});game.update(Tick);
        PlayAutomationEvent({0,1,{KEY_E,0,0,0}});game.update(Tick);
        if(depth+1==levels) {
            const auto &campaign=game.campaign.data();
            require(!game.run&&game.screen==Screen::Summary&&game.lastSummary.reason==EndReason::Victory&&
                    game.lastSummary.floor==levels-1&&game.lastSummary.moneySpent==spent&&
                    !campaign.pending&&campaign.liveExpedition.empty()&&campaign.history.size()==1&&
                    campaign.world.money==money,"one victory and bank transaction");
            if(renderer)capture("victory");
        } else require(game.run&&game.run->floor==depth+1&&!game.run->godMode&&game.error.empty(),"descent "+game.error);
    }
    if(seed==42)require(fights==49&&visits==84,"seed 42 coverage");
    if(seed==5)require(fights==36&&visits==61,"seed 5 coverage");
    if(seed==10)require(fights==43&&visits==72,"seed 10 coverage");
    std::cout<<"PASS "<<(replay?"replay":"record")<<" seed "<<seed<<" floors "<<levels
             <<" fights "<<fights<<" visits "<<visits<<std::endl;
}
// A second input sequence from an earned save. The parent has just begun
// its release animation. Leave the canonical run untouched.
inline void hatch(const std::filesystem::path &directory,const std::filesystem::path &out) {
    std::filesystem::create_directories(directory);
    const auto source=out/"floor-2-nest.save";
    const auto path=directory/"nest.save";
    std::filesystem::copy_file(source,path);
    Game game(path);
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    require(game.run&&game.paused&&!game.debug&&!game.run->godMode&&game.run->expedition.seed==10&&
            game.run->floor==1&&game.run->room==1,"seed 10 nest start");
    game.paused=false;
    Renderer renderer;
    auto &s=*game.run;
    constexpr int release=24, landing=release+46;
    constexpr int opening=release-16, airborne=release+22;
    EntityId spider=0;
    for(int tick=0;tick<=landing;++tick) {
        if(tick>0) {
            Input input;
            if(tick<=5)input.movement=rotateY({1,0,0},Pi/4);
            s.step(input);
        }
        const auto *parent=s.findEnemy(164);
        require(!s.dead&&!s.roomClear&&parent&&parent->alive&&parent->monster==monsterId(30,2)&&
                parent->sack&&parent->sack->attacks==(tick>=release?1:0),"nest branch diverged");
        const auto &state=*parent->sack;
        if(tick==release) {
            require(state.fired&&!state.shake&&state.frame==s.content->sack(parent->monster)->eventFrame,
                    "release clock");
            for(const auto &e:s.enemies)if(e.alive&&e.thrownOffspring&&
                planarDistance(e.thrownOffspring->origin,parent->position)<.001f) {
                require(!spider&&e.monster==monsterId(85),"one new spider");
                spider=e.id;
            }
            require(spider!=0,"missing spider");
        }
        const auto *child=spider?s.findEnemy(spider):nullptr;
        if(spider)require(child&&child->alive&&(tick<landing?bool(child->thrownOffspring):
                          !child->thrownOffspring&&child->spider&&std::abs(child->position.y-.85f)<.001f),
                          "throw and controller handoff");
        const char *key=tick==opening?"open":tick==release?"launch":tick==airborne?"airborne":tick==landing?"land":nullptr;
        if(!key)continue;
        if(tick==opening)require(!state.shake&&!state.fired&&state.frame>=0,"pre-release frame");
        if(tick==airborne)require(child&&child->position.y>6,"spider above the clearing");
        auto copy=s;
        copy.checkpointNeeded=false;
        const auto bytes=encodeExpedition(copy,game.balancePreset,game.balanceDraft,game.nextBalancePreset,game.activeHub);
        auto summary=s.summary();
        summary.mechanicsFingerprint=game.campaign.data().pending->mechanicsFingerprint;
        const auto base=out/(std::string("floor-2-")+key);
        auto save=base;
        save+=".save";
        std::filesystem::copy_file(source,save,std::filesystem::copy_options::overwrite_existing);
        CampaignStore(save).checkpoint(summary,bytes);
        auto restored=decodeExpedition(bytes,summary,s.content);
        require(encodeExpedition(*restored.run,restored.applied,restored.draft,restored.next,restored.hub)==bytes,
                "hatch save round trip");
        game.updateCamera(10);
        BeginDrawing();
        renderer.draw(game);
        CanyonCliffCapture::frame(base.string()+".png");
        std::cout<<"NEST "<<key<<" tick "<<tick<<" hp "<<s.player.totalHealth()<<" threats "<<s.roomThreats()
                 <<" parent "<<parent->id<<" frame "<<state.frame<<" attacks "<<state.attacks
                 <<" spider "<<spider<<" airborne "<<bool(child&&child->thrownOffspring)<<std::endl;
    }
    std::cout<<"PASS earned nest, one birth, throw, landing and resume"<<std::endl;
}
// A visual fixture only. Skip the earlier fights so the reviewer can start
// on the lower landing. The campaign walks and earned saves stay separate.
inline void stairLanding(const std::filesystem::path &dir,const std::filesystem::path &out,bool river=false) {
    std::filesystem::create_directories(out);
    auto game=std::make_unique<Game>(dir/"landing.save");
    game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    const float scale=river?.75f:1.5f;
    const int tiles=river?5:10;
    const int floor=river?0:3;
    game->balanceDraft.roomSizeScale=scale;
    game->balanceDraft.roomMinHalfTiles=game->balanceDraft.roomMaxHalfTiles=tiles;
    game->rememberBalancePreset();
    game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game->seedText=river?"61":"15";
    game->enableCanyonExpedition(false);
    auto &s=*game->run;
    for(int depth=0;depth<floor;++depth) {
        s.jumpDebug(s.finalRoom());
        s.clearRoomDebug();
        s.floorExitRequested=true;
        require(s.advanceFloor(),"stair preview descent");
    }
    constexpr int link=CanyonCrossing::Stairs;
    const auto &stair=s.arena.passages.at(link);
    require(s.floor==floor && s.arena.roomCount()==(river?9:12) && s.roomSizeScale==scale &&
            s.roomMinHalfTiles==tiles && s.roomMaxHalfTiles==tiles && stair.rooms[0]==(river?4:1),"stair preview layout");
    if(river)require(s.arena.canyon->riverKind==CanyonRiverKind::Boundary,"boundary stair preview");
    s.jumpDebug(stair.rooms[0]);
    if(!s.roomClear)s.clearRoomDebug();
    auto walk=[&](Vector3 target) {
        s.walkWithoutInteraction(target);
        for(int tick=0;s.moveDestination()&&s.roomClear&&tick<3000;++tick)s.step({});
    };
    const auto foot=s.arena.doorApproach(link,0),top=s.arena.doorApproach(link,1);
    walk(foot);
    require(s.roomClear && !s.godMode && distance(s.player.position,foot)<.08f,"walk to lower landing");
    s.developmentOverrideProfile=game->currentOverrides().json();
    s.checkpointNeeded=false;
    const auto bytes=encodeExpedition(s,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub);
    auto summary=s.summary();
    summary.mechanicsFingerprint=game->campaign.data().pending->mechanicsFingerprint;
    game->campaign.checkpoint(summary,bytes);
    const auto file=out/"landing.save";
    std::filesystem::copy_file(dir/"landing.save",file,std::filesystem::copy_options::overwrite_existing);
    auto reopened=std::make_unique<Game>(file);
    require(reopened->paused && reopened->run && reopened->run->floor==floor &&
            !reopened->run->godMode && distance(reopened->run->player.position,foot)<.08f,"resume on landing");
    auto renderer=std::make_unique<Renderer>();
    auto frame=[&](const char *name) {
        game->updateCamera(10);
        BeginDrawing();
        renderer->draw(*game);
        CanyonCliffCapture::frame(out/name);
    };
    frame("approach.png");
    require(!s.arena.path(s.player.position,top,.48f).empty(),"stair obstructed");
    walk(top);
    require(!s.roomClear && s.room==CanyonCrossing::West && !stair.open() && !s.dead,
            "upper encounter starts and seals");
    frame("ascent.png");
    std::cout<<"PASS test setup, landing save, ascent and upper encounter"<<std::endl;
}

// Check the actual on-disk files after all recordings have finished. The
// in-fight round trips above only cover the encoded state before packaging.
inline void checkPreviews(const std::filesystem::path &dir,const std::filesystem::path &root,
                          const std::filesystem::path &manifest) {
    std::ifstream input(manifest);
    require(bool(input),"open preview list");
    std::filesystem::create_directories(dir);
    std::set<std::string> seen;
    std::string key;
    while(input>>key) {
        const auto first=key.find('-'),second=key.find('-',first+1);
        require(first!=std::string::npos && second!=std::string::npos &&
                key.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-_")==std::string::npos &&
                seen.insert(key).second,"invalid or duplicate preview "+key);
        const auto seed=key.substr(0,first),stage=key.substr(first+1,second-first-1);
        auto source=root/("canyon-play-"+seed)/("floor-"+key.substr(first+1)+".save");
        const auto scene=key.substr(second+1);
        if(scene=="start")source=root/("canyon-play-"+seed)/("floor-"+stage+".save");
        if(key=="42-1-drift")source=root/"canyon-play-air"/"wind.save";
        if(key=="42-1-camp")source=root/"canyon-play-camp"/"camp.save";
        const auto copy=dir/(key+".save");
        std::filesystem::copy_file(source,copy);
        auto game=std::make_unique<Game>(copy);
        require(game->paused && game->run && game->run->arena.isCanyonFloor() &&
                !game->run->dead && !game->run->godMode &&
                std::to_string(game->run->expedition.seed)==seed &&
                std::to_string(game->run->floor+1)==stage,"wrong preview "+key);
        auto &s=*game->run;
        if(scene=="start")require(s.room==0&&s.roomClear,"late floor entrance "+key);
        if(scene.starts_with("entry-"))
            require(!s.roomClear&&std::to_string(s.room+1)==scene.substr(6),"active fight "+key);
        std::cout<<"RESUME "<<key<<" room "<<s.room+1<<" hp "<<s.player.totalHealth()
                 <<" threats "<<s.roomThreats()<<std::endl;
    }
    require(input.eof()&&!seen.empty(),"reading preview list");
    std::cout<<"PASS reopened "<<seen.size()<<" canyon previews"<<std::endl;
}
inline void run(const std::filesystem::path &dir,int seed,const std::filesystem::path &out,bool pressure=false) {
    require(!pressure||!out.empty(),"pressure review needs an output folder");
    std::vector<FloorTape> tapes;
    play(dir/"record.save",seed,tapes,false,{});
    play(dir/"replay.save",seed,tapes,true,out,pressure);
}
}
