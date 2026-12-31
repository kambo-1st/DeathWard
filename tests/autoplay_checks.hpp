#pragma once
#include "core/Game.hpp"
#include "combat/CanoeBoarding.hpp"
#include "platform/Assets.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "render/Renderer.hpp"
#include "canyon_cliff_checks.hpp"
#include <iostream>
#include <set>
#include <sstream>

namespace dw::pilotChecks {
inline void check(bool valid,const std::string &message) {
    if(!valid)throw std::runtime_error("Autoplay "+message);
}
inline std::unique_ptr<Game> expedition(const std::filesystem::path &directory,int seed,
                                        const OverrideProfile *profile=nullptr) {
    auto g=std::make_unique<Game>(directory/"campaign.save");
    g->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    g->rememberBalancePreset();
    g->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    g->seedText=std::to_string(seed);
    g->enableCanyonExpedition(true,0,profile);
    return g;
}

inline void targeting() {
    using namespace autoplay;
    Threat body{{4,0,0},.4f,true,false,14};
    auto old=body;
    old.position.z=-.2f;
    // Two sightings 100 ms apart. A 12-unit/s shot should meet the
    // 2-unit/s runner about 0.68 units ahead of the second sighting.
    const auto lead=leadShot(body,{old},.1f,{}, {},12);
    check(lead && std::abs(lead->z-.6761f)<.002f,"lateral intercept from observations");
    const auto drift=leadShot(body,{old},.1f,{}, {0,0,1},12);
    check(drift && drift->z>0 && drift->z<lead->z,"compensate inherited movement");
    auto other=old;
    ++other.id;
    check(!leadShot(body,{other},.1f,{}, {},12) && !leadShot(body,{},.1f,{}, {},12) &&
          !leadShot(body,{body},.1f,{}, {},12),"no lead after disappearance, identity change or stop");
    other=old;
    other.position.z=-8;
    check(!leadShot(body,{other},.1f,{}, {},12),"reject discontinuous movement");
    body.clearShot=false;
    check(!leadShot(body,{old},.1f,{}, {},12),"no leading through cover");

    View v;
    v.fighting=true;
    v.reach=11;
    v.pace=5;
    v.interval=.3f;
    v.steps[0]={{1,0,0},true,true};
    v.steps[1]={{-1,0,0},true,true};
    v.targets={{{-4,0,0},.4f,true},{{8,0,0},.4f,true,false,12,true}};
    Controller bot;
    auto next=bot.decide(v,{},true);
    check(next.aim && next.aim->x==8 && next.direction.x>0,"pursue the visible spawner");
    v.targets.pop_back();
    next=bot.decide(v);
    check(next.aim && next.aim->x==-4 && next.direction.x>0,"shoot only the visible add during pursuit");
    v.targets.clear();
    check(!bot.decide(v).aim,"never fire at the last remembered location");
    for(int i=0;i<40;++i)bot.decide(v);
    v.targets={{{-4,0,0},.4f,true}};
    check(bot.decide(v).goal==Goal::Aim,"resume ordinary aim after a lost contact");
    v.targets.front().armored=true;
    v.targets.front().clearShot=false;
    v.objectives={{Goal::Supply,{2,0,0}}};
    check(bot.decide(v).goal==Goal::Supply,"seek visible charge against armor");
    v.carrying=true;
    next=bot.decide(v);
    check(next.goal==Goal::Throw && !next.place && next.aim && next.aim->x==-4,"throw with mouse");
    v.carrying=false;
    v.litCharge=Danger{{-1,0,0},{},4.5f};
    check(bot.decide(v).goal==Goal::Escape,"avoid thrown charge before resuming fire");

    View chase;
    chase.fighting=true;
    chase.reach=11;
    chase.targets={{{-3,0,0},.4f,true},{{8,0,0},.4f,true}};
    auto &fast=chase.targets.back();
    fast.fastChaser=true;
    const auto aimsAt=[&](float x) {
        const auto aim=Controller{}.decide(chase).aim;
        return aim && aim->x==x;
    };
    check(aimsAt(8),"fire at the closing spider first");
    fast.clearShot=false;
    check(aimsAt(-3),"do not prioritize through cover");
    fast.clearShot=true;
    fast.position.x=12;
    check(aimsAt(-3),"do not prioritize beyond reach");
    std::cout<<"PASS visible motion, drift, pursuit, armor and supplied bombs\n";
}

inline void dodging() {
    using namespace autoplay;
    View v;
    v.fighting=v.dodgeReady=true;
    v.pace=6;
    v.interval=.3f;
    v.reach=11;
    v.steps[0]={{1,0,0},true,true,true};
    v.steps[1]={{-1,0,0},true,true,true};
    v.litCharge=Danger{{-1,0,0},{},4};
    v.targets={{{-4,0,0},1.2f,true,true,12}};
    auto &boss=v.targets.front();
    boss.velocity={15,0,0};
    auto intent=Controller{}.decide(v);
    check(intent.goal==Goal::Escape && intent.dodge && intent.direction.x>0,
          "dodge an approaching boss away from the fuse");
    v.steps[0].dash=false;
    check(!Controller{}.decide(v).dodge,"do not roll through the charge or into a wall");
    v.steps[0].dash=true;
    boss.velocity={-15,0,0};
    check(!Controller{}.decide(v).dodge,"walk out when the boss moves away");
    v.litCharge.reset();
    v.canPlace=true;v.dynamite=1;v.fuse=2;v.blastRadius=4;
    boss.position.x=-2;
    boss.velocity={};
    intent=Controller{}.decide(v);
    check(intent.dodge && !intent.place,"evade contact before considering dynamite");

    // The left lane clears during the roll. A second shot crosses the
    // right landing just as protection ends.
    v.canPlace=false;
    boss.position={0,0,-10};
    v.dangers={{{0,0,-2},{0,0,12},.3f},
               {{-RollDistance,0,0},{-14,0,0},.3f},
               {{RollDistance,0,-3},{0,0,12},.3f}};
    intent=Controller{}.decide(v);
    check(intent.dodge && intent.direction.x<0,"prefer the clear landing");
    v.dodgeReady=false;
    check(!Controller{}.decide(v).dodge,"respect dodge cooldown");
    std::cout<<"PASS boss approach, dynamite escape and roll landing\n";
}

inline void visBeams() {
    using namespace autoplay;
    View v;
    v.fighting=v.dodgeReady=true;
    v.pace=5;v.interval=.4f;v.reach=11;
    v.steps[0]={{1,0,0},true,true};
    v.steps[1]={{0,0,1},true,true};
    v.steps[2]={{0,0,-1},true,true};
    v.targets={{{7,0,0},.7f,true}};
    v.dangers.push_back({{6,0,0},{},.35f,false,Vector3{-9,0,0},true});
    auto action=Controller{}.decide(v);
    check(action.aim && !action.dodge && std::abs(action.direction.z)>.9f,
          "walk out of a Vis warning while continuing to shoot");
    v.position.z=-.5f;
    check(Controller{}.decide(v).direction.z<0,"leave on the nearer side of the beam");
    v.dangers.front().charging=false;
    action=Controller{}.decide(v);
    check(action.dodge && std::abs(action.direction.z)>.9f,"roll clear of a live beam");
    v.dodgeReady=false;
    action=Controller{}.decide(v);
    check(!action.dodge && action.direction.z<0,"sidestep during dodge cooldown");
    v.dangers.front().beamEnd=Vector3{4,0,0};
    check(Controller{}.decide(v).goal==Goal::Aim,"do not extend a clipped beam through cover");
}

inline void homingShots() {
    using namespace autoplay;
    View v;
    v.fighting=v.dodgeReady=true;
    v.pace=6;v.interval=.3f;v.reach=11;
    v.steps[0]={{1,0,0},true,true,true};
    v.steps[1]={{-1,0,0},true,true,true};
    v.targets={{{-6,0,0},.55f,true}};
    // A straight shot passes wide. The purple shot can turn back, and
    // crosses the right roll while the player is still protected.
    v.dangers={{{3,0,-3},{0,0,20},.33f}};
    check(!Controller{}.decide(v).dodge,"let a wide straight shot pass");
    v.dangers.front().homing=true;
    auto action=Controller{}.decide(v);
    check(action.dodge && action.direction.x>0,"roll through a passing homing shot");
    v.steps[0].dash=false;
    check(!Controller{}.decide(v).dodge,"require an open interception lane");
    v.steps[0].dash=true;
    Profile delayed;
    delayed.dodgeDelayTicks=6;
    check(!Controller{}.decide(v,delayed).dodge,"do not plan a late interception");
    v.dangers.front().velocity.z=-20;
    check(!Controller{}.decide(v).dodge,"do not chase a departing shot");

    v.dangers.clear();
    v.canPlace=true;v.dynamite=1;v.fuse=2;v.blastRadius=4.5f;
    v.targets.front().position.x=-4;
    check(!Controller{}.decide(v).place,"save a charge against a lone ordinary target");
    v.targets.front().homingShooter=true;
    check(Controller{}.decide(v).place,"use a safe charge against a homing shooter");
    v.steps[0].escape=v.steps[1].escape=false;
    check(!Controller{}.decide(v).place,"require a walking escape");
    v.dodgeReady=false;
    v.steps[2]={{0,0,1},true,true};
    action=Controller{}.decide(v);
    check(!action.place && !action.dodge && action.direction.z>0,
          "strafe inside blast range while waiting for a safe placement");

    v.targets.clear();
    v.steps={};
    v.steps[0]={unit(Vector3{1,0,1}),true,true};
    v.steps[1]={{1,0,0},true,true};
    v.dodgeReady=true;
    v.litCharge=Danger{{-4,0,-3},{},4.5f};
    v.dangers={{{-2,0,-3.4f},{12,0,20},.33f,true}};
    action=Controller{}.decide(v);
    check(action.goal==Goal::Escape && action.dodge && action.direction.x==1,
          "cross the incoming shot while rolling away from the fuse");
    std::cout<<"PASS homing shots, interception timing and safe dynamite use\n";
}

inline void crowdMovement() {
    using namespace autoplay;
    View v;
    v.testimony=true;
    v.fighting=v.dodgeReady=true;
    v.pace=6;v.interval=.3f;v.reach=11;
    v.steps[0]={{1,0,0},true,true};
    v.steps[4]={{-1,0,0},true,true};
    v.targets={{{0,0,8},.4f,true},{{0,0,-3},.5f,true},{{RollDistance,0,0},.55f,true}};
    v.targets.front().fastChaser=true;
    v.targets[1].velocity={0,0,9};
    auto action=Controller{}.decide(v);
    check(action.aim && action.aim->z==-3,"aim at imminent contact before a distant pursuer");
    check(action.dodge && action.direction.x<0,"roll to the empty side of a crowd");
    v.steps[4].dash=false;
    v.dodgeReady=false;
    v.targets.pop_back();
    action=Controller{}.decide(v);
    check(!action.dodge && action.direction.x>0,"prefer a long lane over a short step into a corner");
    v.targets[1].clearShot=false;
    check(Controller{}.decide(v).aim->z==8,"do not shoot the approaching target through cover");
    v.targets[1].clearShot=true;
    v.targets[1].velocity={};
    check(Controller{}.decide(v).aim->z==8,"do not assume movement from proximity alone");
    v.litCharge=Danger{{-2,0,0},{},4};
    action=Controller{}.decide(v);
    check(action.goal==Goal::Escape && action.direction.x>0 && action.aim && action.aim->z==-3,
          "shoot the nearer pursuer while getting clear of dynamite");
    v.litCharge.reset();
    v.dodgeReady=true;
    v.targets[1].position.z=-5;
    v.targets[1].velocity.z=11;
    action=Controller{}.decide(v);
    check(!action.dodge && length(action.direction)>0,"move early without spending a roll on distant contact");
    Profile slow;
    slow.combatTicks=60;
    v.dodgeReady=false;
    check(length(Controller{}.decide(v,slow).direction)>0,"long key holds already cover the pursuit horizon");
    v.targets={{{6,0,0},.4f,true},{{6,0,1},.4f,true}};
    v.steps[4].dash=true;
    Controller duel;
    check(duel.decide(v,{},true).direction.x<0,"keep normal spacing when pursuing an ordinary group");
    v.targets[0].frontalArmor=true;
    check(duel.decide(v).direction.x<0 && duel.decide(v,{},true).direction.x>0,
          "close on a shielded group only during pursuit");
    v.targets[0].frontalArmor=false;
    v.fighting=false;
    duel.decide(v);
    v.fighting=true;
    check(duel.decide(v,{},true).direction.x<0,"forget the shield once the encounter ends");
    v.targets[0].spawner=v.targets[0].boss=true;
    duel.decide(v);
    v.targets[0].spawner=v.targets[0].boss=false;
    check(duel.decide(v,{},true).direction.x>0,"close on escorts after the boss leaves sight");
    std::cout<<"PASS crowd targeting, roll landing and exit space\n";
}

inline void profiles(const std::filesystem::path &directory) {
    using namespace autoplay;
    targeting();
    dodging();
    visBeams();
    homingShots();
    crowdMovement();
    ProfileOptions options;
    options.set("--autoplay-profile","all");
    const auto players=options.resolve(true);
    check(players.size()==3 && players[2]==Profile{},"default expert");
    options.set("--behavior-seed","123");
    options.set("--autoplay-risk","balanced");
    for(auto &p:options.resolve(true))check(p.risk==Risk::Balanced && p.behaviorSeed==123,"shared style and behavior seed");
    auto game=expedition(directory,72);
    auto &s=*game->run;
    const auto state=[&] {
        return encodeExpedition(s,game->balancePreset,game->balanceDraft,game->nextBalancePreset,game->activeHub);
    };
    const auto start=state();
    for(const auto &profile:players) {
        game->pilot.profile=profile;
        game->togglePilot();
        check(game->pilot.driving && Profile::load(game->pilot.profileFile)==profile,"profile export and reload");
        game->pilot.before(s,game->camera,1280,800);
        game->togglePilot();
        check(game->pilot.profile==profile && state()==start,"unchanged game and RNG before gameplay input");
    }
    const auto invalid=directory/"invalid.json";
    auto bad=players[0];bad.dodgeDelayTicks=bad.combatTicks;
    std::ofstream(invalid)<<bad.json();
    bool rejected=false;
    try {Profile::load(invalid);} catch(const std::invalid_argument &){rejected=true;}
    check(rejected,"impossible dodge delay rejected");
    auto travel=players.front();
    travel.canoes=Canoes::Prefer;
    travel.useActive=travel.adaptiveRewards=false;
    std::ofstream(invalid)<<travel.json();
    check(Profile::load(invalid)==travel,"travel and item options survive export");
    std::ofstream(invalid)<<R"({"version":2,"name":"expert","combat_ticks":7,"aim_spread_percent":0,"dodge_delay_ticks":0,"dodge_percent":100,"behavior_seed":1,"risk":"cautious","canoes":"auto","use_active":true,"adaptive_rewards":false})";
    const auto oldShop=Profile::load(invalid);
    check(!oldShop.adaptiveShop && !oldShop.adaptiveRewards,"old combined shopping and reward switch");
    std::ofstream(invalid)<<R"({"version":1,"name":"expert","combat_ticks":7,"aim_spread_percent":0,"dodge_delay_ticks":0,"dodge_percent":100,"behavior_seed":1,"risk":"cautious"})";
    check(Profile::load(invalid)==Profile{},"original player files still load");

    // Sample a fixed visible body and hazard. These tests never advance
    // gameplay, so all profiles observe exactly the same danger on each tick.
    s.roomClear=false;
    s.enemies.clear();
    auto &target=s.enemies.emplace_back();
    target.position=add(s.player.position,{-3,0,0});
    s.hazards.clear();
    s.dynamite=0;
    auto &fire=s.hazards.emplace_back();
    fire.kind=HazardKind::Fire;
    fire.position=s.player.position;
    fire.radius=.5f;
    const auto rng=s.combatRng.state;
    auto input=[&](Profile profile,bool attempt) {
        profile.dodgePercent=attempt?100:0;
        Session bot;
        bot.profile=profile;
        bot.start(s,directory/"fixture.save",true);
        int taps=0;
        const int delay=std::max(0,profile.combatTicks-Controller::TravelTicks);
        for(int i=0;i<delay+profile.combatTicks;++i) {
            bot.before(s,game->camera,1280,800);
            if(i<delay)check(!bot.controls.rightMouse && !bot.controls.space,"entry reaction");
            else check(bot.decisions==1 && bot.controls.rightMouse,"hold aim on a single decision");
            if(bot.controls.space) {
                ++taps;
                check(i==delay+profile.dodgeDelayTicks,"delayed Space");
            }
        }
        check(taps==int(attempt),"one Space edge or a missed dodge");
        const auto cursor=bot.controls.cursor;
        bot.replan(true);
        check(bot.profile==profile && !bot.controls.rightMouse && !bot.controls.space,"replan clears input and retains profile");
        bot.stop("Fixture");
        return std::pair{cursor.x,cursor.y};
    };
    for(auto profile:players) {
        const auto first=input(profile,true);
        check(first==input(profile,false),"aim independent of dodge");
        ++profile.behaviorSeed;
        check((first==input(profile,true))==(profile.aimSpreadPercent==0),"repeatable aim spread");
    }
    View v;v.fighting=v.dodgeReady=true;
    v.steps[0]={{1,0,0},true,true,false};
    v.dangers.push_back({{0,0,0},{},.5f});
    v.dangers[0].position={.9f,0,0};
    auto bold=players[2];bold.risk=Risk::Bold;
    check(Controller{}.decide(v,players[2]).dodge && !Controller{}.decide(v,bold).dodge,"independent risk override");
    check(s.combatRng.state==rng && !IsWindowReady() && !IsAudioDeviceReady(),"independent player randomness");

    // The adapter must distinguish a pursuer from its fleeing relative and
    // preserve a moving attack's velocity without exposing offscreen actors.
    s.hazards.clear();
    target.kind=EnemyKind::Monster;
    const auto sample=[&] {return observe(s,game->camera,1280,800).view;};
    {
        const auto account=s.expedition.account;
        s.expedition.account=WitnessAccount::Eleanor;
        auto &lob=s.projectiles.emplace_back();
        lob.hostile=true;
        lob.position=add(s.player.position,{-2,1,0});
        lob.velocity={2,-5,0};
        lob.gravity=50;
        lob.flightRetention=.9f;
        lob.blastRadius=6;
        lob.kind=ProjectileKind::Ipecac;
        const auto sight=sample();
        check(sight.dangers.size()==2 && sight.dangers.front().radius==lob.radius &&
              sight.dangers.back().radius==lob.blastRadius && sight.dangers.back().position.x>lob.position.x &&
              sight.dangers.back().position.y<lob.position.y,"forecast the blast where the green arc hits terrain");
        lob.kind=ProjectileKind::Bullet;
        check(sample().dangers.size()==1,"ordinary bullets only threaten their flight path");
        lob.kind=ProjectileKind::Ipecac;
        lob.position.x+=1000;
        check(sample().dangers.empty(),"do not forecast hidden lobs");
        s.projectiles.pop_back();
        s.expedition.account=account;
    }
    {
        target.kind=EnemyKind::Boss;
        target.monster=monsterId(67);
        target.duke.emplace();
        auto fight=sample();
        check(fight.targets.size()==1 && fight.targets[0].spawner,"recognize the visible Duke");
        fight.targets[0].boss=true;
        fight.targets[0].position={7,0,0};
        fight.targets[0].clearShot=true;
        fight.targets.push_back({{-3,0,0},.4f,true});
        fight.position={};
        fight.fighting=true;
        fight.reach=11;
        fight.canPlace=false;
        const auto choose=[&] {return Controller{}.decide(fight,{},true).aim;};
        auto aim=choose();
        check(aim && aim->x==7,"keep fire on the Duke despite a closer fly");
        fight.targets.front().clearShot=false;
        aim=choose();
        check(aim && aim->x==-3,"shoot a fly while the Duke is behind cover");
        fight.targets.back().clearShot=false;
        check(!choose(),"hold fire with both targets behind cover");
        target.duke.reset();
        target.kind=EnemyKind::Monster;
    }
    target.state=EnemyState::Windup;
    target.facing={1,0,0};
    for(int variant:{0,1,2,3}) {
        target.monster=monsterId(39,variant);
        const auto sight=sample();
        const size_t lanes=variant==2?0:variant==3?4:variant==1?2:1;
        check(sight.dangers.size()==lanes,"read visible Vis mouths and exclude Chubber");
        for(const auto &d:sight.dangers)
            check(d.beamEnd && d.charging,"recognize the warning before release");
    }
    const auto visible=target.position;
    target.position.x+=1000;
    check(sample().dangers.empty(),"no offscreen Vis prediction");
    auto &laser=s.hazards.emplace_back();
    laser.kind=HazardKind::Beam;
    laser.ownedBeam.emplace();
    laser.origin=add(s.player.position,{-60,0,0});
    laser.position=add(s.player.position,{60,0,0});
    laser.radius=.35f;
    const auto live=sample();
    check(live.dangers.size()==1 && live.dangers.front().beamEnd && !live.dangers.front().charging,
          "see the middle of a live beam with both ends offscreen");
    laser.fadeAge=0;
    check(sample().dangers.empty(),"ignore the harmless fade");
    s.hazards.clear();
    target.position=visible;
    target.state=EnemyState::Ready;
    std::cout<<"PASS Vis windup, sidestep, live beam, cover and fade\n";

    for(auto id:{monsterId(30),monsterId(30,1),monsterId(30,2),monsterId(88),monsterId(88,1),monsterId(88,2)}) {
        target.monster=id;
        const auto sight=sample();
        check(sight.targets.size()==1 && sight.targets.front().stationaryGrowth==(id.type==30),
              "distinguish stationary growths from their walking relatives");
    }
    View duelView;
    duelView.fighting=duelView.dodgeReady=true;
    duelView.pace=5;
    duelView.reach=11;
    duelView.interval=.3f;
    duelView.steps[0]={{1,0,0},true,true};
    duelView.steps[1]={{-1,0,0},true,true};
    duelView.targets={{{-5,0,0},.4f,true},{{7,0,0},.4f,true}};
    auto &growth=duelView.targets.back();
    growth.stationaryGrowth=true;
    auto focus=[&](bool pursuit=true){return Controller{}.decide(duelView,{},pursuit);};
    auto aimsLeft=[](const Intent &i){return i.aim && i.aim->x<0;};
    check(aimsLeft(focus(false)),"ordinary opening priority");
    auto action=focus();
    check(action.aim && action.aim->x==7 && action.direction.x>0,"close on a regenerating target");
    growth.clearShot=false;
    check(aimsLeft(focus()),"ignore covered growth");
    growth.clearShot=true;
    growth.position.x=14;
    check(aimsLeft(focus()),"keep shooting in-range threats");
    growth.position.x=.8f;
    action=focus();
    check(action.goal==Goal::Aim && !action.dodge,"hold close fire without a contact dodge");
    duelView.dangers.push_back({{1,0,0},{-10,0,0},.25f});
    check(focus().dodge,"still dodge incoming shots beside a growth");
    std::cout<<"PASS stationary growth recognition, pursuit and dodging\n";

    target.monster=monsterId(207);
    auto observed=sample();
    check(observed.targets.size()==1 && observed.targets.front().fastChaser,"recognize chasing spider");
    target.monster=monsterId(206);
    observed=sample();
    check(observed.targets.size()==1 && !observed.targets.front().fastChaser,"keep fleeing spider distinct");
    target.monster=monsterId(41);
    target.id=1;
    target.radius=.7f;
    s.player.dodgeCooldown=.6f;
    Session recovering;
    recovering.start(s,directory/"recovering.save",true);
    auto sighting=[&](float x) {
        target.position=add(s.player.position,{x,0,-.8f});
        for(int i=0;i<recovering.profile.combatTicks;++i) {
            recovering.before(s,game->camera,1280,800);
            ++recovering.ticks;
        }
        return recovering.sample.view;
    };
    auto velocity=[](const View &v) {
        check(v.targets.size()==1,"visible charger");
        return v.targets.front().velocity.x;
    };
    check(velocity(sighting(-4))==0,"a single sighting cannot predict a charge");
    auto lane=sighting(-2.25f);
    check(velocity(lane)>10,"estimate the approach from successive sightings");
    lane.steps={};
    lane.steps[0]={{1,0,0},true,true};
    lane.steps[1]={{0,0,1},true,true};
    const auto sidestep=Controller{}.decide(lane);
    check(!sidestep.dodge && sidestep.direction.z>0,"step out of the charge on cooldown");
    lane.targets.front().position=add(lane.position,{0,0,4});
    lane.targets.front().velocity={0,0,-12};
    lane.steps[1].heading={0,0,-1};
    check(Controller{}.decide(lane).direction.x>0,"leave the centreline of a head-on charge");
    check(velocity(sighting(-4))==0,"ignore a departing charger");
    s.player.dodgeCooldown=0;
    check(velocity(sighting(-2.25f))==0,"preserve the ready dodge policy");
    recovering.stop("Fixture");
    std::cout<<"PASS cooldown movement and observed charge direction\n";

    auto duel=[&](Vector3 offset,Vector3 facing,int elapsed) {
        target.position=add(s.player.position,offset);
        target.facing=facing;
        Session bot;
        bot.start(s,directory/"duel.save",true);
        bot.ticks=elapsed;
        bot.before(s,game->camera,1280,800);
        check(bot.sample.view.targets.size()==1 && bot.sample.view.targets.front().clearShot,
              "visible Knight in a clear lane");
        auto aim=bot.intent.aim;
        bot.stop("Fixture");
        return aim;
    };
    const Vector3 forward{1,0,0};
    constexpr int late=65*60;
    check(duel({-3,0,0},forward,0).has_value(),"leave opening combat unchanged");
    check(!duel({-3,0,0},forward,late),"save the round on a head-on approach");
    for(float side:{-1.f,1.f}) {
        const auto aim=duel({-3,0,side*1.5f},forward,late);
        check(aim && aim->x>s.player.position.x && (aim->z-s.player.position.z)*side>0,
              "shoot across the passing Knight from the exposed side");
    }
    const auto rear=duel({-3,0,0},{-1,0,0},late);
    check(rear && rear->x<s.player.position.x,"keep a close rear shot");
    std::cout<<"PASS late Knight duel, head-on, both sides and rear\n";

    target.monster=monsterId(39,22);
    target.returningBody.emplace();
    target.velocity={24,0,0};
    target.radius=1.3f;
    observed=sample();
    check(observed.targets.empty() && observed.dangers.size()==1 &&
          observed.dangers.front().velocity.x==24,"returning attack is a moving hazard");
    observed.steps[0]={{0,0,1},true,true};
    check(Controller{}.decide(observed).dodge,"evade incoming attack before contact");
    target.velocity.x=-24;
    check(!Controller{}.decide(sample()).dodge,"do not dodge a departing attack");
    target.position.x+=1000;
    check(sample().dangers.empty(),"offscreen attack stays hidden");
    std::cout<<"PASS profiles, reaction, dodge, aim, risk, exports and unchanged game state\n";
}

// This fixture supplies one injury and one appearing half-heart. The bot must
// wait for the real collision gate and skip paid stock and surplus red health.
inline void pickups(const std::filesystem::path &directory) {
    auto game=expedition(directory,715);
    auto &s=*game->run;
    const auto at=add(s.player.position,{-2.f,0,0});
    check(s.spawnHeartPickup(HeartKind::Red,at,1),"test heart");
    auto seesHeart=[&] {
        const auto observed=autoplay::observe(s,game->camera,1280,800);
        return std::any_of(observed.view.objectives.begin(),observed.view.objectives.end(),
                           [](auto &o){return o.goal==autoplay::Goal::Heal;});
    };
    check(!seesHeart(),"full health");
    s.player.hp-=1;
    auto &h=s.heartPickups.back();
    h.shopStock=true;check(!seesHeart(),"ignore shop stock");
    h.shopStock=false;h.upgradedShopSlot=0;check(!seesHeart(),"ignore upgraded shop stock");
    h.upgradedShopSlot=-1;h.timing.appear(1);
    check(seesHeart(),"visible free half-heart");
    game->togglePilot();
    for(int t=0;t<120 && s.player.hp<6;++t) {
        game->advanceRun(Tick,{});
        if(t<45)check(s.player.hp==5,"appearance timing");
    }
    check(s.player.hp==6 && game->pilot.healed==1 && game->pilot.driving,"ordinary half-heart collection");
    game->togglePilot();

    const int room=s.room;
    s.player.hp-=1;
    check(s.spawnHeartPickup(HeartKind::Red,s.player.position,1),"post-fight heart");
    game->pilot.start(s,directory/"collect.save",true);
    game->pilot.collectAfterFight=true;
    for(int t=0;t<600 && game->pilot.active();++t)game->advanceRun(Tick,{});
    check(s.player.hp==6 && s.room==room && game->pilot.result=="Encounter cleared" &&
          !game->pilot.active(),"collect free health and hand the route back");
}

// Without starting pickup detours, the closest trail is the quiet dead end
// from the original playtest. Backtrack once and keep exploring.
inline void deadEnd(const std::filesystem::path &directory) {
    auto game=expedition(directory,715);
    auto &s=*game->run;
    std::erase_if(s.arena.keys,[&](const auto &key){return key.room==s.room;});
    std::erase_if(s.moneyPickups,[&](const auto &coin){return s.arena.roomAt(coin.position)==s.room;});
    std::vector<int> rooms{s.room+1};
    game->pilot.profile.canoes=autoplay::Canoes::Off; // Keep exercising the foot-only dead end.
    game->togglePilot();
    for(int tick=0;tick<2000 && game->pilot.active() && s.roomClear;++tick) {
        game->advanceRun(Tick,{});
        if(rooms.back()!=s.room+1)rooms.push_back(s.room+1);
    }
    check(rooms.size()>=4 && rooms[1]==7 && rooms[2]==1 && rooms[3]!=7 && !s.roomClear,
          "leave the quiet dead end and reach a fight");
}

inline void locks(const std::filesystem::path &directory,OverrideProfile settings) {
    settings.setValue("source_room_locks",0);
    for(int cost:{1,5}) {
        settings.setValue("keyed_door_cost",cost);
        auto g=expedition(directory/std::to_string(cost),42,&settings);
        auto &s=*g->run;
        // Keep this a direct test of the fork after the starting key.
        std::erase_if(s.moneyPickups,[&](const auto &coin){return s.arena.roomAt(coin.position)==s.room;});
        const auto count=[&] {
            return std::count_if(s.arena.passages.begin(),s.arena.passages.end(),[](auto &p){return p.locked;});
        };
        const auto initial=count();
        check(initial>0 && s.keys==0 && !s.goldenKey,"genuine locked entrance");
        g->pilot.profile.canoes=autoplay::Canoes::Off;
        g->togglePilot(true,1);
        for(int tick=0;tick<2200 && g->pilot.active() && s.roomClear && !g->pilot.upgrades;++tick) {
            const auto before=count();
            const auto stock=s.keys;
            g->advanceRun(Tick,{});
            if(count()<before)
                check(g->pilot.controls.e && stock-s.keys==cost,"ordinary E spends the precise price");
        }
        check(g->pilot.keysFound==1,"starting key collected");
        if(cost==1)check(g->pilot.upgrades==1 && g->pilot.doorsOpened==1 && s.keys==0 &&
                         count()==initial-1 && !s.items.empty(),"one key, one unlock, one pickup");
        else check(g->pilot.doorsOpened==0 && count()==initial && s.keys==1 && !s.roomClear,
                   "leave the expensive lock alone and reach another fight");
    }
}

inline void economy(const std::filesystem::path &directory) {
    using namespace autoplay;
    View v;
    v.coins=5;
    v.health=2;
    v.objectives={{Goal::Buy,{1,0,0},false,Stock::Power,5},{Goal::Buy,{3,0,0},false,Stock::Heart,3}};
    check(Controller{}.decide(v).objective->stock==Stock::Heart,"urgent healing before a power");
    v.health=6;
    check(Controller{}.decide(v).objective->stock==Stock::Power,"affordable power");
    v.coins=2;
    check(!Controller{}.decide(v).objective,"unaffordable offers");
    v.objectives={{Goal::Buy,{1,0,0},false,Stock::Dynamite,2}};
    v.dynamite=1;
    check(!Controller{}.decide(v).objective,"preserve money when supplied");
    v.dynamite=0;
    check(Controller{}.decide(v).goal==Goal::Buy,"empty inventory");
    v={};
    v.fighting=v.canPlace=true;
    v.dynamite=1;v.fuse=1.5f;v.blastRadius=3;v.pace=6;
    v.targets={{{-2,0,0},.5f,true},{{-2,0,1},.5f,true}};
    v.steps[0]={{1,0,0},true,true,false};
    check(!Controller{}.decide(v).place,"no clear blast escape");
    v.steps[0].escape=true;
    Controller controller;
    check(controller.decide(v).place && !controller.decide(v).place,"one placement per fight");
    v.fuse=.4f;
    check(!Controller{}.decide(v).place,"short fuse");
    v.fuse=1.5f;v.dynamite=0;
    check(!Controller{}.decide(v).place,"no dynamite");

    // No grants, teleport, debug kit or forced stock. The first charge and
    // the sale use the ordinary controls from a generated start.
    auto game=expedition(directory,42);
    auto &s=*game->run;
    auto &bot=game->pilot;
    const auto price=s.shopPrice(s.shopUpgradePrice,s.shopUpgradeSlot);
    check(price>0 && price<s.shopUpgradePrice && s.money()==0,"discounted stock and empty wallet");
    // Keep the original route and purchase as controls. The new policy skips
    // this particular collectible because it supplies unidentified pills.
    bot.profile.canoes=Canoes::Off;
    bot.profile.adaptiveShop=false;
    game->togglePilot(true,1);
    std::set<int> chargedRooms;
    int safeBlasts=0;
    bool previous=false;
    while(bot.active() && !bot.purchases) {
        const auto money=s.money();
        const auto sticks=s.dynamite;
        const auto hp=s.player.totalHealth();
        const auto damage=s.stats.damageDealt;
        const auto shots=s.stats.shots;
        const auto last=s.player.position;
        const auto live=std::find_if(s.hazards.begin(),s.hazards.end(),[](auto &h){
            return h.kind==HazardKind::PlayerDynamite && h.alive;
        });
        const bool expires=live!=s.hazards.end() && live->age+Tick+.0001f>=live->delay;
        game->advanceRun(Tick,{});
        check(!s.godMode && game->error.empty() && !s.moveDestination(),"regular controls");
        if(bot.controls.place) {
            check(!previous && sticks==s.dynamite+1 && s.stats.shots==shots,"Q edge, paid charge, no shot");
            check(std::any_of(s.hazards.begin(),s.hazards.end(),[&](auto &h){
                return h.kind==HazardKind::PlayerDynamite && h.alive && planarDistance(last,h.position)<.3f;
            }),"charge at player feet");
            check(chargedRooms.insert(s.room).second,"only one charge per fight");
        }
        previous=bot.controls.place;
        if(expires && s.stats.damageDealt>damage && hp==s.player.totalHealth())++safeBlasts;
        if(s.shopUpgradeSold)
            check(bot.intent.goal==Goal::Buy && bot.intent.objective->price==price && money-s.money()==uint64_t(price),
                  "deliberate purchase at displayed discount");
    }
    check(!chargedRooms.empty() && bot.chargesPlaced==int(chargedRooms.size()) &&
          safeBlasts==bot.chargesPlaced,"successful blast and retreat on each placement");
    check(s.shopUpgradeSold && bot.purchases==1 && bot.coinsSpent==uint64_t(price) &&
          bot.coinsFound==s.money()+bot.coinsSpent,"purchase and wallet totals");
    check(!IsWindowReady() && !IsAudioDeviceReady(),"no graphics or audio device");
    std::cout<<"PASS autoplay shop, wallet, Q and escape. Seed 42 earned "<<bot.coinsFound
             <<" spent "<<bot.coinsSpent<<" remaining "<<s.money()<<std::endl;
}

inline void abilities(const std::filesystem::path &directory) {
    using namespace autoplay;
    auto game=expedition(directory/"river",715);
    auto &s=*game->run;
    auto &bot=game->pilot;
    const auto &basin=*s.arena.canyon->basin();
    const auto &boat=basin.canoes.front();
    const int far=boat.stops[1-boat.side(s.room)].room;
    check(boat.passage<0 && !s.rooms[far].visited && canoeOffer(s).route<0,"hidden river destination");
    game->togglePilot(true,1);
    bool bridge=false,boarded=false,landed=false;
    while(bot.active() && !bot.upgrades) {
        const auto offer=canoeOffer(s);
        const bool riding=s.canoeTrip.has_value();
        game->advanceRun(Tick,{});
        check(!s.moveDestination() && !s.godMode,"canoe uses ordinary movement");
        bridge|=basin.ford->onDeck(s.player.position);
        if(!riding && s.canoeTrip) {
            check(bridge && offer.destination==far && bot.controls.e && !boarded,"E once at the real prompt");
            boarded=true;
        }
        if(riding) {
            const auto &k=bot.controls;
            check(!k.w && !k.a && !k.s && !k.d && !k.rightMouse && !k.e && !k.space && !k.active && !k.place,
                  "neutral controls during crossing");
            if(!s.canoeTrip)landed=s.room==far && s.rooms[far].visited;
        }
        if(s.canoeTrip)check(!s.rooms[far].visited && s.validCanoeTrip(),"no early discovery");
    }
    check(boarded && landed && bot.crossings==1 && bot.upgrades==1 && s.activeItem &&
          s.activeItem->item==YumHeartKey,"walk, cross, collect the actual healing item");
    game->togglePilot();
    // Controlled health fixtures use the item acquired in the generated run.
    game->togglePilot(true,1);
    game->advanceRun(Tick,{});
    check(!bot.controls.active && s.activeItem->charge==YumHeartCharges,"no healing at full red health");
    s.player.hp-=2;
    for(int i=0;i<15 && !bot.activations;++i)game->advanceRun(Tick,{});
    check(bot.controls.active && bot.activations==1 && s.activeItem->charge==0 && s.player.hp==6,"ordinary heal and charge");
    game->advanceRun(Tick,{});
    check(!bot.controls.active && bot.activations==1,"one active edge");
    game->togglePilot();

    auto settings=game->currentOverrides();
    settings.setValue("source_treasure_upgrade",0);
    auto legacy=expedition(directory/"menu",7,&settings);
    legacy->togglePilot(true,1);
    while(legacy->pilot.active() && !legacy->pilot.upgrades)legacy->advanceRun(Tick,{});
    check(legacy->pilot.secondChoices==1 && legacy->run->itemStacks(ItemId::Lodestone)==1 &&
          !legacy->run->itemStacks(ItemId::Braid),"choose second menu item through shortcut");
    legacy->togglePilot();

    auto guard=expedition(directory/"ward",42);
    auto &battle=*guard->run;
    battle.grant(BookOfShadowsKey);
    guard->togglePilot(true,1);
    guard->advanceRun(Tick,{});
    check(!guard->pilot.controls.active && battle.activeItem->charge==BookOfShadowsCharges,"no shield in quiet room");
    while(guard->pilot.active() && !guard->pilot.activations)guard->advanceRun(Tick,{});
    check(guard->pilot.activations==1 && battle.bookProtectionRemaining>0,"shield used in a real encounter");
    guard->togglePilot();

    auto bag=expedition(directory/"trade",42);
    auto &shop=*bag->run;
    shop.grant(IvBagKey);
    shop.jumpDebug(shop.arena.shopRoom,false);
    shop.shopUpgradeItem=250;
    shop.moneyCollected=shop.shopPrice(shop.shopUpgradePrice,shop.shopUpgradeSlot)-1;
    shop.keys=1;
    shop.player.position=shop.arena.rooms[shop.room].objective;
    bag->camera.position=add(bag->camera.position,sub(shop.player.position,bag->camera.target));
    bag->camera.target=shop.player.position;
    const auto inspect=[&] {return observe(shop,bag->camera,1280,800).view;};
    shop.player.hp=4;
    check(inspect().ready==Tool::None,"refuse unsafe trade");
    shop.player.hp=6;
    auto v=inspect();
    auto disabled=Profile{};
    disabled.useActive=false;
    Controller trader;
    check(v.ready==Tool::Trade && !Controller{}.decide(v,disabled).activate &&
          trader.decide(v).activate && !trader.decide(v).activate,"one safe trade for a displayed shortfall");
    bag->togglePilot(true,1);
    bag->advanceRun(Tick,{});
    check(bag->pilot.activations==1 && shop.ivBagCooldown>0 && shop.player.hp==5,"real trade costs health");
    check(!IsWindowReady() && !IsAudioDeviceReady(),"windowless abilities");
    std::cout<<"PASS river-only discovery, ordinary E, neutral ride, healing, shield, trade and numbered reward\n";
}

// A genuine generated start. No direct travel, reward grants or free keys.
inline void route(const std::filesystem::path &directory,const std::filesystem::path &out) {
    pickups(directory/"pickups");
    deadEnd(directory/"dead-end");
    auto game=expedition(directory/"floor",715);
    locks(directory/"locks",game->currentOverrides());
    auto &run=*game->run;
    std::vector<int> route{run.room+1};
    game->togglePilot(true,1);
    auto &bot=game->pilot;
    bool paid=false;
    while(bot.active()) {
        const int room=run.room;
        const int floor=run.floor;
        const bool atExit=run.canUseFloorExit() && run.rooms[run.room].rewardTaken;
        game->advanceRun(Tick,{});
        check(!run.godMode && game->error.empty(),"legal travel");
        if(run.floor!=floor) {
            check(atExit,"boss reward taken before actual descent");
            break;
        }
        check(!run.moveDestination(),"WASD travel only");
        if(room!=run.room)route.push_back(run.room+1);
        if(run.canUseFloorExit() && run.rooms[run.room].rewardTaken)paid=true;
    }
    std::cout<<"Seed 715 route";
    for(int room:route)std::cout<<' '<<room;
    std::cout<<" / "<<bot.clears<<" clears / "<<bot.result<<std::endl;
    check(!bot.active() && bot.clears>0 && bot.keysFound>0 && bot.upgrades>0 && paid &&
          bot.result=="Floor completed" && run.floor==1 && !run.items.empty(),"floor, keys, upgrades and descent");
    for(size_t i=3;i<route.size();++i)
        check(route[i]!=route[i-2] || route[i-1]!=route[i-3],"repeated passage oscillation");
    if(!out.empty()) {
        std::filesystem::create_directories(out);
        std::filesystem::copy_file(bot.file,out/"715-floor.csv",std::filesystem::copy_options::overwrite_existing);
    }
    check(!IsWindowReady() && !IsAudioDeviceReady(),"no graphics or audio device");
}
inline void event(unsigned type,int first,int second=0) {
    PlayAutomationEvent({0,type,{first,second,0,0}});
}
inline void controls(const PlayerControls &k) {
    event(k.w?2:1,KEY_W);event(k.a?2:1,KEY_A);
    event(k.s?2:1,KEY_S);event(k.d?2:1,KEY_D);
    event(7,int(k.cursor.x),int(k.cursor.y));
    event(k.rightMouse?6:5,MOUSE_BUTTON_RIGHT);
    event(k.space?2:1,KEY_SPACE);
    event(k.e?2:1,KEY_E);
    event(k.place?2:1,KEY_Q);
    event(k.active?2:1,KEY_C);
}
inline void test(const std::filesystem::path &directory,const std::filesystem::path &out) {
    if(!out.empty())std::filesystem::create_directories(out);
    auto fresh=[&](int seed,const std::string &name) {
        auto g=expedition(directory/name,seed);
        g->update(0);
        check(g->run && !g->run->godMode && g->run->player.totalHealth()==6 && g->exhibition->inputReady,"normal start");
        return g;
    };
    auto renderer=std::make_unique<Renderer>();
    const Game::SceneryPicker pick=[&](const auto &s,const auto &camera,Ray ray) {
        return renderer->pickScenery(s,camera,ray);
    };
    auto capture=[&](Game &g,std::string name) {
        if(out.empty())return;
        BeginDrawing();
        renderer->draw(g);
        CanyonCliffCapture::frame(out/(name+".png"));
    };
    {
        auto g=fresh(42,"control");
        auto key=[&](int k) {
            event(2,k);g->update(Tick);event(1,k);g->update(Tick);
        };
        key(KEY_G);
        check(g->pilot.driving,"G takes control");
        key(KEY_ONE);
        check(g->pilot.waiting(),"freeze");
        const auto tick=g->pilot.ticks;
        g->update(.1f);
        check(g->pilot.ticks==tick,"hold");
        key(KEY_TWO);
        for(int i=0;i<12;++i)g->update(Tick);
        check(g->pilot.ticks==tick+autoplay::Controller::TravelTicks && g->pilot.waiting(),"single decision");
        key(KEY_THREE);check(!g->pilot.overlay,"hide");
        event(2,KEY_W);g->update(Tick);event(1,KEY_W);g->update(Tick);
        check(!g->pilot.active() && !g->run->moveDestination() && !g->pilot.controls.rightMouse,"manual handoff");
        key(KEY_FOUR);
        check(g->pilot.active() && !g->pilot.driving,"record only");
        key(KEY_FOUR);check(!g->pilot.active(),"stop recording");
        event(2,KEY_LEFT_CONTROL);key(KEY_G);event(1,KEY_LEFT_CONTROL);g->update(Tick);
        check(g->pilot.driving && g->pilot.floorLimit==1,"Ctrl+G keeps driving through a floor");
        key(KEY_G);check(!g->pilot.active(),"G takes back floor control");
        std::cout<<"PASS toggle, pause, step, overlay, handoff and manual recording\n";
    }
    bool fired=false,cleared=false;
    for(int seed:{42,72,317,715}) {
        const auto name=std::to_string(seed);
        auto g=fresh(seed,name);
        if(seed==715 && !out.empty() && std::filesystem::exists(out/"stairs.save")) {
            const auto copy=directory/"stair-test.save";
            std::filesystem::copy_file(out/"stairs.save",copy);
            g=std::make_unique<Game>(copy);
            g->enableCanyonExpedition(true,0);
            g->perform(Action::Resume);
            g->update(0);
        }
        auto &run=*g->run;
        auto &bot=g->pilot;
        if(seed==42) {
            autoplay::ProfileOptions options;
            options.set("--autoplay-profile","average");
            bot.profile=options.resolve(false).front();
        }
        g->togglePilot();
        check(bot.driving && !run.moveDestination(),"start with no click movement");
        int held=0,dodges=0;
        const auto firstRoom=run.room;
        for(int i=0;i<7300 && bot.active();++i) {
            if(seed==317 && i==12) {
                const float before=bot.sample.view.reach;
                auto p=g->currentOverrides();
                p.setValue("range_tiles",5.5);
                g->applyOverrides(p,g->overrideEditRevision(),true);
                g->advanceRun(Tick,{});
                check(bot.sample.view.reach!=before && bot.segment==1,"live range");
                p.setValue("room_size_scale",115);
                g->applyOverrides(p,g->overrideEditRevision());
                check(run.roomSizeScale==1.15f && bot.segment==2 && !bot.controls.w && !bot.controls.rightMouse &&
                      bot.sample.view.exits.empty() && !run.moveDestination(),"same seed rebuild");
            }
            g->advanceRun(Tick,{},out.empty()?Game::SceneryPicker{}:pick);
            check(!run.godMode && !run.moveDestination() && g->error.empty(),"legal keyboard travel only");
            if(bot.controls.rightMouse && ++held==9)capture(*g,name+"-fire");
            if(bot.controls.space)++dodges;
            if(i==32)capture(*g,name+"-walk");
        }
        std::cout<<"AUTOPLAY seed="<<seed<<" from="<<firstRoom+1<<" room="<<run.room+1
                 <<" ticks="<<bot.ticks<<" shots="<<run.stats.shots<<" dodges="<<dodges
                 <<" hp="<<run.player.totalHealth()<<" damage="<<run.stats.damageDealt
                 <<" outcome="<<bot.result<<std::endl;
        if(!out.empty())std::filesystem::copy_file(bot.file,out/(name+".csv"),std::filesystem::copy_options::overwrite_existing);
        check(!bot.active() && (bot.result=="Defeated" || bot.result=="Encounter cleared"),"complete one encounter "+name);
        fired|=held>0 && run.stats.shots>0;
        cleared|=run.roomClear;
        if(seed==72 || seed==42) {
            // Play back only virtual key/button states and screen coordinates through
            // raylib. No simulation input, world-space aim or target ID is replayed.
            auto human=fresh(seed,"keyboard-"+name);
            std::ifstream csv(bot.file);
            std::string line;
            std::getline(csv,line);
            int count=0;
            while(std::getline(csv,line)) {
                std::istringstream row(line);
                std::array<std::string,40> f{};
                for(auto &cell:f)std::getline(row,cell,',');
                if(f[2].empty())break;
                controls({f[11]=="1",f[12]=="1",f[13]=="1",f[14]=="1",
                          {std::stof(f[15]),std::stof(f[16])},f[17]=="1",f[18]=="1",f[22]=="1",f[28]=="1",f[39]=="1"});
                human->update(Tick,out.empty()?Game::SceneryPicker{}:pick);
                const auto &p=human->run->player;
                ++count;
                check(distance(p.position,{std::stof(f[3]),std::stof(f[4]),std::stof(f[5])})<.0001f &&
                      p.totalHealth()==std::stof(f[6]) && human->run->room+1==std::stoi(f[2]) &&
                      human->run->dynamite==std::stoi(f[29]) && human->run->money()==std::stoull(f[30]),
                      "keyboard and mouse diverged at "+std::to_string(count));
            }
            controls({});
            check(count==bot.ticks && run.stats.shots==human->run->stats.shots &&
                  run.stats.damageDealt==human->run->stats.damageDealt && run.roomClear==human->run->roomClear &&
                  !human->pilot.active(),"recorded buttons and cursor replay");
            std::cout<<"PASS keyboard and mouse replay "<<count<<" ticks\n";
        }
    }
    check(fired && cleared,"shooting and clear");
    renderer->unload();
}
} // namespace dw::pilotChecks
