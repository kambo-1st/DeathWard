#include "combat/Simulation.hpp"
#include "combat/Navigation.hpp"
#include "world/BlindBend.hpp"
#include "world/ArrivalQuest.hpp"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
using namespace dw;
namespace {
void check(bool ok,const std::string &why) {if(!ok)throw std::runtime_error(why);}
void signalFloors() {
    WorldState world;
    world.flags={"journey.started","journey.signal"};
    constexpr int sites[5][4]={{1,2,3,4},{1,2,4,5},{1,3,5,6},{1,3,5,7},{1,3,6,8}};
    const StoryRoom pages[]={StoryRoom::SignalCamp,StoryRoom::BlindBend,StoryRoom::SignalCutting,StoryRoom::SignalMast};
    std::set<int> lengths;
    for(int seed=1;seed<256 && lengths.size()<5;++seed) {
        const ExpeditionPlan plan(seed,false,WitnessAccount::Rourke);
        if(!lengths.insert(plan.floorCount).second)continue;
        Simulation s(seed,1,world,MissionTheme::Canyon,true,false,plan.account,0,plan.pacing,defaultMechanics(),
                     1.1f,7,9,1,true,1,true,true,true,true,true,true,1,1,{},{},true,25,{},true,true,true,true,false,false,plan.roomsOnFloor(0));
        s.godMode=true;
        int n=0;
        std::set<int> bands;
        for(int floor=0;floor<plan.floorCount;++floor) {
            const auto context=" seed "+std::to_string(seed)+" floor "+std::to_string(floor+1);
            const auto expected=sites[plan.floorCount-4][n]==floor+1?pages[n]:StoryRoom::None;
            const auto &a=s.arena;
            const int site=s.storyRoomIndex(),boss=s.finalRoom();
            check(s.floor==floor && a.roomCount()==plan.roomsOnFloor(floor)&&a.shopRoom>0,"growth and shop"+context);
            bands.insert(a.profile.band);
            check(plan.storyAt(floor,Journey::Signal)==expected && (site>=0)==(expected!=StoryRoom::None),"schedule"+context);
            const auto reachable=[&](int goal) {
                std::set<int> seen{0};
                for(int pass=0;pass<a.roomCount();++pass)for(auto &link:a.passages)
                    if(!link.locked&&!link.secret&&(seen.contains(link.rooms[0])||seen.contains(link.rooms[1])))
                        seen.insert(link.rooms.begin(),link.rooms.end());
                return seen.contains(goal);
            };
            check(reachable(boss)&&(site<0||reachable(site)),"free public path"+context);
            s.jumpDebug(boss);
            if(s.lastFloor()&&(plan.floorCount==4||plan.floorCount==8)) {
                if(plan.floorCount==8)s.tunePlayer(24,500);
                const auto shots=s.stats.shots;
                for(int tick=0;tick<7200&&!s.roomClear;++tick) {
                    Input fire;
                    for(const auto &enemy:s.enemies)if(enemy.alive) {
                        fire.fire=true;
                        fire.aim=enemy.position;
                        const auto d=horizontal(sub(enemy.position,s.player.position));
                        if(length(d)>6)fire.movement=unit(d);
                        break;
                    }
                    s.step(fire);
                }
                check(s.roomClear&&s.bossKilled&&s.stats.shots>shots&&s.rooms[boss].bossPaid&&!s.storySeen(),
                      "shooting the guardian pays once without inspection"+context);
            } else s.clearRoomDebug();
            // The four-floor sample takes the ordinary rewards first. The
            // other lengths leave them for later and use the same clue gates.
            if(plan.floorCount==4) {
                check(s.rewardAvailable(boss),"boss payout"+context);
                if(s.hasSourceBoss(boss)) {
                    Input pickup;pickup.moveTarget=s.rewardPosition(boss);s.step(pickup);
                    for(int t=0;t<2000&&!s.rooms[boss].rewardTaken;++t)s.step({});
                } else {
                    s.player.position=s.rewardPosition(boss);s.interact();
                    check(s.rewardOpen&&s.offers.size()==2,"choice before examination"+context);
                    s.chooseReward(0);s.chooseReward(1);
                }
                check(s.rooms[boss].rewardTaken&&!s.rewardAvailable(boss)&&!s.rewardOpen,"single reward"+context);
            }
            s.player.position=a.exit;s.interact();
            if(site>=0) {
                check(!s.storySeen()&&!s.finished&&!s.floorExitRequested,"bypass held"+context);
                const auto &r=a.rooms[site];
                check(r.story==expected && (s.lastFloor()?site==boss:r.kind==RoomKind::Combat),"public room role"+context);
                if(site!=boss)s.jumpDebug(site);
                s.player.position=r.objective;
                if(!s.roomClear) {s.interact();check(!s.storySeen(),"uncleared"+context);s.clearRoomDebug();}
                if(expected==StoryRoom::BlindBend) {
                    const auto bend=BlindBend::read(a);
                    check(bool(bend),"pump exists"+context);
                    for(auto p:{bend->point(.75f,0),bend->stake(),add(bend->step,{0,.2f,0})}) {
                        s.player.position=p;s.interact();check(!s.storySeen()&&!canExamineStory(s),"outside step"+context);
                    }
                }
                if(s.lastFloor()) {
                    auto &paid=s.rooms[boss].bossPaid;
                    check(paid && distance(a.exit,r.objective)>5.4f && distance(s.rewardPosition(boss),r.objective)>5.2f,"paid boss and separate mast"+context);
                    paid=false;s.interact();check(!s.storySeen(),"unpaid mast"+context);paid=true;
                }
                s.player.position=add(r.objective,{2.7f,0,0});s.interact();
                check(!s.storySeen()&&!canExamineStory(s),"too far"+context);
                s.player.position=r.objective;
                check(!a.blocked(r.objective,.48f)&&s.canoePrompt().empty()&&canExamineStory(s),"usable objective"+context);
                const auto wallet=s.money();
                s.checkpointNeeded=false;
                s.interact();
                check(s.storyOpen==expected && s.checkpointNeeded && s.storySeen() && s.evidence.size()==size_t(++n),"read page"+context);
                s.storyOpen=StoryRoom::None;s.interact();s.storyOpen=StoryRoom::None;
                check(s.evidence.size()==size_t(n)&&!s.surveyRecovered&&!s.rescued&&s.money()==wallet,"once only"+context);
                if(expected==StoryRoom::BlindBend) {
                    const auto bend=BlindBend::read(a);
                    s.player.position=bend->approach();
                    Input move;move.moveTarget=r.objective;s.step(move);
                    for(int t=0;t<500&&s.storyOpen==StoryRoom::None;++t)s.step({});
                    check(s.storyOpen==expected&&bend->onStep(s.player.position)&&s.evidence.size()==size_t(n),
                          "click-to-step reread"+context);
                    s.storyOpen=StoryRoom::None;
                }
                if(site!=boss)s.jumpDebug(boss);
                s.player.position=a.exit;
                if(s.lastFloor()) {
                    auto &paid=s.rooms[boss].bossPaid;
                    paid=false;s.interact();check(!s.finished,"exit without payment"+context);paid=true;
                    s.dead=true;s.interact();check(!s.finished,"dead exit"+context);s.dead=false;
                    auto &page=s.evidence.front();
                    ++page.floorSeed;s.interact();check(!s.finished,"wrong seed exit"+context);--page.floorSeed;
                    std::swap(s.evidence[0],s.evidence[1]);s.interact();
                    check(!s.finished,"wrong page order"+context);
                    std::swap(s.evidence[0],s.evidence[1]);
                    auto cheated=std::make_unique<Simulation>(s);
                    cheated->finishDebug(true);
                    check(!cheated->summary().rescued,"debug victory rejected"+context);
                }
                s.interact();
            }
            if(s.lastFloor())check(n==4&&s.finished&&s.summary().rescued&&s.summary().bossKilled&&!s.floorExitRequested,
                                   "only the normal winning exit"+context);
            else check(s.advanceFloor()&&s.evidence.size()==size_t(n),"ordinary descent"+context);
        }
        check(bands.size()==4,"four escalating bands");
        std::cout<<"PASS Signal seed "<<seed<<" length "<<plan.floorCount<<std::endl;
    }
    check(lengths.size()==5,"all Signal lengths");
}
void plans() {
    std::set<int> counts;
    for(uint64_t seed=0;seed<256;++seed) {
        const ExpeditionPlan a(seed,false,WitnessAccount::Rourke),b(seed,false,WitnessAccount::Rourke);
        check(a.floorCount>=4&&a.floorCount<=8&&a.floorCount==b.floorCount,"seeded 4-8 floor count");
        counts.insert(a.floorCount);std::set<uint64_t> seeds;std::vector<StoryRoom> sites;
        for(int floor=0;floor<a.floorCount;++floor) {
            check(a.floorSeed(floor)==b.floorSeed(floor),"stable floor seeds");seeds.insert(a.floorSeed(floor));
            check(a.roomsOnFloor(floor)==b.roomsOnFloor(floor)&&a.roomsOnFloor(floor)>=9&&a.roomsOnFloor(floor)<=15,"seeded bounded room counts");
            if(floor)check(a.roomsOnFloor(floor)>=a.roomsOnFloor(floor-1),"floors grow monotonically");
            check(ExpeditionPlan(seed,false,WitnessAccount::Rourke,ExpeditionPacing::Classic).roomsOnFloor(floor)==15,"classic retains fifteen rooms on every floor");
            if(a.storyAt(floor)!=StoryRoom::None)sites.push_back(a.storyAt(floor));
        }
        check(a.roomsOnFloor(0)==9&&a.roomsOnFloor(a.floorCount-1)==15,"growing starts at nine and finishes at fifteen");
        check(seeds.size()==size_t(a.floorCount),"distinct floor seeds within a run");
        check(sites==std::vector{StoryRoom::SurveyCamp,StoryRoom::SplitRock,StoryRoom::RailwayCutting,StoryRoom::DryCreek},"four ordered story beats within full floors");
        check(ExpeditionPlan(seed,true).floorCount==1,"tutorial is the one-floor exception");
        check(ExpeditionPlan(seed,true).roomsOnFloor(0)==5,"tutorial retains five rooms");
    }
    check(counts.size()==5,"all expedition lengths occur");
    bool rejected=false;try{ExpeditionPlan(42).roomsOnFloor(-1);}catch(const std::out_of_range &){rejected=true;}
    check(rejected,"invalid floor index rejected");
    check(std::string(accountName(WitnessAccount::Cole)).find("ACCOUNT")!=std::string::npos,"Cole is also explicitly attributed");
}
void layouts() {
    std::set<uint64_t> samples{0,1,42,1866,8192};std::set<int> lengths;
    for(uint64_t seed=0;lengths.size()<5;++seed)
        if(lengths.insert(ExpeditionPlan(seed).floorCount).second)samples.insert(seed);
    for(uint64_t seed:samples) {
        const ExpeditionPlan plan(seed,false,WitnessAccount::Rourke);
        for(int floor=0;floor<plan.floorCount;++floor) {
            const auto site=plan.storyAt(floor);if(site==StoryRoom::None)continue;
            Arena arena(plan.floorSeed(floor),MissionTheme::Canyon,true,false,site,plan.roomsOnFloor(floor),plan.dimensionsOnFloor(floor),plan.profileOnFloor(floor));
            check(arena.roomCount()==plan.roomsOnFloor(floor)&&arena.shopRoom>=0,"story preserves scheduled room count and shop");
            int tagged=0,powers=0;
            for(const auto &room:arena.rooms) {
                if(room.kind==RoomKind::Power)++powers;
                if(room.story==StoryRoom::None)continue;
                ++tagged;
                check(room.kind!=RoomKind::Power&&room.kind!=RoomKind::Shop,"story does not replace reward rooms");
                check(!arena.blocked(room.objective,.48f)&&!arena.path(room.entry,room.objective,.48f).empty(),"story objective is reachable");
                for(const auto link:room.passages) {
                    const auto &p=arena.passages[size_t(link)];
                    const int index=int(&room-arena.rooms.data());
                    const int side=p.rooms[0]==index?0:1;
                    check(!arena.path(room.objective,arena.doorApproach(link,side),.48f).empty(),"dressing leaves all passage approaches reachable");
                }
                if(site==StoryRoom::DryCreek) {
                    check(distance(room.objective,arena.exit)>5.3f,"inspect and leave footprints do not overlap");
                    check(!arena.path(room.objective,arena.exit,.48f).empty(),"return lantern reachable");
                }
            }
            check(tagged==1&&powers>=1&&powers<=2,"one embedded story site; normal rewards retained");
            check(!arena.storyProps.empty(),"story dressing fits seed "+std::to_string(seed)+" floor "+std::to_string(floor)+" site "+std::to_string(int(site)));
            for(size_t i=0;i<arena.storyProps.size();++i)for(size_t j=i+1;j<arena.storyProps.size();++j) {
                const auto a=arena.storyProps[i].bounds,b=arena.storyProps[j].bounds;
                check(a.max.x<=b.min.x||a.min.x>=b.max.x||a.max.z<=b.min.z||a.min.z>=b.max.z,
                    "story dressing footprints do not overlap, including low rails");
            }
            if(site==StoryRoom::SplitRock)
                check(std::count_if(arena.storyProps.begin(),arena.storyProps.end(),[](const auto &p){return p.kind==StoryPropKind::SplitRock;})==2,"the split landmark has two halves");
            for(const auto &prop:arena.storyProps) {
                auto p=mul(add(prop.bounds.min,prop.bounds.max),.5f);p.y=.85f;
                check(arena.canyon->height(p.x,p.z)<=.06f,"dressing sits on flat terrain");
                const auto road=arena.canyon->roadSample(p);const auto river=arena.canyon->riverSample(p);
                check(road.distance>road.width&&river.distance>river.width,"dressing stays out of roads and rivers");
                if(prop.bounds.max.y>.45f)check(arena.blocked(p,.48f),"substantial props have collision");
            }
        }
    }
}
void inspect(Simulation &run) {
    const int site=run.storyRoomIndex();if(site<0)return;
    run.jumpDebug(site);run.clearRoomDebug();
    Input input;input.moveTarget=run.arena.rooms[size_t(site)].objective;run.step(input);
    for(int tick=0;tick<10000&&run.storyOpen==StoryRoom::None;++tick)run.step({});
    check(run.storyOpen!=StoryRoom::None&&run.storySeen(),"normal click-to-walk examines the site");
    const auto record=run.evidence.back();
    check(record.floor==run.floor&&record.floorSeed==run.expedition.floorSeed(run.floor)&&record.account==WitnessAccount::Rourke,"observation retains its provenance");
    const auto duration=run.stats.duration;const auto position=run.player.position;
    input.movement={1,0,0};input.fire=true;run.step(input);
    check(run.stats.duration==duration&&distance(position,run.player.position)==0,"reading freezes the simulation");
    run.storyOpen=StoryRoom::None;
    const auto count=run.evidence.size();run.interact();run.storyOpen=StoryRoom::None;
    check(run.evidence.size()==count,"rereading does not duplicate evidence");
}
void journey(const std::filesystem::path &path) {
    CampaignStore campaign(path);
    for(const auto *flag:{"redstone.arrived","redstone.evening_conductor","redstone.slept","redstone.morning_conductor","redstone.survey_requested","redstone.search_started","redstone.survey_recovered","redstone.survey_reported","redstone.rourke_heard","redstone.rourke_departed"})campaign.setFlag(flag,true);
    const auto before=campaign.data().world;
    Simulation run(42,campaign.data().nextRunId,before,MissionTheme::Canyon,true,false,WitnessAccount::Rourke);
    campaign.begin(42,run.summary().expedition);run.godMode=true;
    check(campaign.data().pending->account==WitnessAccount::Rourke&&
        campaign.data().pending->floorCount==run.expedition.floorCount,"the very first pending save records the account and plan");
    const int total=run.expedition.floorCount;
    for(int floor=0;floor<total;++floor) {
        check(run.floor==floor&&run.arena.roomCount()==run.expedition.roomsOnFloor(floor)&&!run.finished,"every floor remains a full ordinary dungeon");
        check(!run.rescued&&!run.altarDestroyed,"story has no inherited miner or altar goals");
        run.jumpDebug(run.finalRoom());run.clearRoomDebug();run.player.position=run.arena.exit;run.interact();
        if(run.storyRoomIndex()>=0)check(!run.floorExitRequested&&!run.finished,"unread required site gates the exit");
        inspect(run);
        // Debug travel heals by design, so set carry-over values after travel.
        run.jumpDebug(run.finalRoom());run.clearRoomDebug();
        run.tunePlayer(24,24); // Explicit legal carry-over capacity.
        run.grant(ItemId::Ricochet);run.player.hp=7;run.player.shotDamage=11;run.player.nextRound=4;
        run.moneyCollected+=13;run.moneySpent+=2;run.keys=3;run.dynamite=2;run.stats.shots+=9;
        run.player.position=run.arena.exit;run.interact();
        const auto hp=run.player.hp;const auto items=run.items;const auto wallet=run.money();const auto stats=run.stats;
        campaign.checkpoint(run.summary());
        CampaignStore saved(path);check(saved.data().pending->evidence==run.evidence&&saved.data().pending->floor==floor,"floor and evidence survive reload");
        if(floor+1<total) {
            check(run.floorExitRequested&&!run.finished&&!run.canReturn(),"intermediate exit continues the run");
            check(run.advanceFloor(),"advancing loads a floor");
            check(run.player.hp==hp&&run.player.shotDamage==11&&run.player.nextRound==4&&run.items==items,"health, damage, loaded round and build carry without healing");
            check(run.money()==wallet&&run.keys==3&&run.dynamite==2,"currency, keys and dynamite carry");
            check(run.stats.kills==stats.kills&&run.stats.duration==stats.duration&&run.stats.rooms==stats.rooms+1,"statistics span all floors");
            check(run.room==0&&run.roomClear&&run.enemies.empty()&&run.projectiles.empty()&&run.chains.empty()&&!run.rewardOpen&&!run.shopOpen&&!run.floorExitRequested,"fresh safe entrance without stale combat or modal state");
            check(run.powerUpsTaken==0,"new floor resets cache rewards");
            for(int index=0;index<run.arena.roomCount();++index)
                if(run.arena.rooms[size_t(index)].kind==RoomKind::Combat)
                    check(!run.roomEnemies(index).empty(),"each new combat room is prepopulated");
            for(const auto &room:run.rooms)for(const auto &enemy:room.residents)
                check(enemy.observedShots==run.stats.shots,"new mirror enemies do not react to shots from earlier floors");
            check(!run.advanceFloor(),"floor transitions cannot repeat without an exit request");
        } else check(run.finished&&run.canReturn()&&!run.advanceFloor(),"only last floor finishes the expedition");
    }
    check(run.evidence.size()==4,"all four observations recovered");
    const auto result=campaign.resolve(run.summary(),EndReason::Victory);
    check(ArrivalQuest::stage(campaign.data().world)==ArrivalStage::EleanorResponse,"complete account unlocks Eleanor");
    auto unchanged=campaign.data().world;
    unchanged.money=before.money;unchanged.completed=before.completed;unchanged.flags.erase("redstone.rourke_returned");
    check(CampaignStore::worldContext(before)==CampaignStore::worldContext(unchanged),"testimony never applies mine consequences");
    const auto completed=campaign.data().world.completed;
    campaign.resolve(run.summary(),EndReason::Victory);check(campaign.data().world.completed==completed,"resolution remains idempotent");
    CampaignStore reopened(path);check(reopened.data().history.back().evidence==run.evidence,"resolved journal persists");
    ArrivalQuest::advance(reopened,ArrivalStage::EleanorResponse);
    check(ArrivalQuest::stage(reopened.data().world)==ArrivalStage::AccountComplete,"Eleanor response saves without certifying an account");
    Simulation retry(1866,reopened.data().nextRunId,reopened.data().world,MissionTheme::Canyon,true,false,WitnessAccount::Rourke);
    reopened.begin(1866,retry.summary().expedition);inspect(retry);reopened.checkpoint(retry.summary());
    CampaignStore interrupted(path);check(interrupted.recover(),"an interrupted account can recover");
    check(interrupted.data().history.back().evidence==retry.evidence&&interrupted.data().world.completed==completed,"interruption retains observations without completing a run");
    Simulation cheat(7,interrupted.data().nextRunId,{},MissionTheme::Canyon,true,false,WitnessAccount::Rourke);
    interrupted.begin(7,cheat.summary().expedition);cheat.finishDebug(true);interrupted.resolve(cheat.summary(),EndReason::Victory);
    check(interrupted.data().world.completed==completed,"victory shortcut cannot invent four story observations");
}
void witnesses() {
    const auto dir=std::filesystem::path(DEATHWARD_ASSET_DIR)/"redstone";
    TownDocument scene;std::string error;check(scene.load(dir/"town.scene",error),error);
    HubWorld ground;check(ground.load(dir/"town.nav"),ground.error);
    ObjectAnimationSystem motion;motion.reset(scene);ground.setMovingSolids(motion.solids());
    TownCharacters residents;residents.reset(scene,ground);ArrivalQuest quest;quest.locate(scene,ground);
    WorldState world;
    for(const auto *flag:{"redstone.arrived","redstone.evening_conductor","redstone.slept","redstone.morning_conductor","redstone.survey_requested","redstone.search_started","redstone.survey_recovered","redstone.survey_reported"})world.flags.insert(flag);
    for(int stage:{8,11}) {
        if(stage==11)for(const auto *flag:{"redstone.rourke_heard","redstone.rourke_departed","redstone.rourke_returned"})world.flags.insert(flag);
        const auto marker=quest.marker(world,residents,ground);check(bool(marker),"witness marker exists");
        check(ground.walkable(marker->approach)&&ground.moveTo(marker->approach),"witness has a reachable approach: "+marker->action);
        for(int tick=0;tick<15000&&ground.destination();++tick)ground.step({},Tick);
        check(!ground.destination()&&distance(sub(ground.player.position,{0,.85f,0}),marker->approach)<=marker->radius,"player walks to the witness: "+marker->action);
    }
}
void saveCompatibility(const std::filesystem::path &path) {
    auto write=[&](int version,const std::string &payload) {
        uint64_t hash=14695981039346656037ULL;for(unsigned char c:payload)hash=(hash^c)*1099511628211ULL;
        // Match the real writer: Windows text mode changes checksummed LF bytes.
        std::ofstream out(path,std::ios::binary);out<<"DEATHWARD "<<version<<' '<<hash<<'\n'<<payload;
    };
    const std::string old="2 42 50 50 0 0 0 0 0 0 100\n6\n"
        "\"redstone.arrived\"\n\"redstone.evening_conductor\"\n\"redstone.slept\"\n"
        "\"redstone.morning_conductor\"\n\"redstone.survey_requested\"\n\"redstone.search_started\"\n"
        "\"Sheriff Cole\" \"alive\" 0\n\"Mary Bell\" \"alive\" 0\n"
        "\"Father Gabriel\" \"alive\" 0\n\"Silas Reed\" \"alive\" 0\n\"Dr. Whitmore\" \"alive\" 0\n1\n"
        "1 42 \"deathward-m1-53\" \"The Lost Survey\" \"\" 2 0 0 0 0 5 0 1\n"
        "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n0\n0\n0\n";
    write(4,old);CampaignStore legacy(path);
    check(legacy.data().pending->floorCount==1&&legacy.data().pending->account==WitnessAccount::None&&legacy.data().pending->pacing==ExpeditionPacing::Classic,"format-4 history retains its single-floor meaning and original layout");
    check(legacy.recover()&&ArrivalQuest::stage(legacy.data().world)==ArrivalStage::Report,"format-4 document recovery remains valid");
    CampaignStore migrated(path);check(migrated.data().history.back().surveyRecovered&&migrated.data().world.money==105,"current-format round trip retains old documents and money");
    migrated.begin(42,RourkeExpeditionTitle);
    CampaignStore beforeFirstCheckpoint(path);
    check(beforeFirstCheckpoint.recover()&&beforeFirstCheckpoint.data().world.prosperity==50&&
        !beforeFirstCheckpoint.data().world.flags.contains("something_followed"),"interruption immediately after launch cannot apply mine penalties");
    migrated=CampaignStore(path);
    Simulation run(42,migrated.data().nextRunId,migrated.data().world,MissionTheme::Canyon,true,false,WitnessAccount::Rourke);
    migrated.begin(42,run.summary().expedition);inspect(run);migrated.checkpoint(run.summary());
    std::ifstream in(path,std::ios::binary);std::string header;std::getline(in,header);
    const std::string payload((std::istreambuf_iterator<char>(in)),{});
    const auto &e=run.evidence.front();
    const std::string valid=std::to_string(int(e.room))+" 1 "+std::to_string(e.floor)+" "+std::to_string(e.floorSeed)+"\n";
    const auto at=payload.find(valid);check(at!=std::string::npos,"saved provenance record is present");
    for(const auto &invalid:{"1 4 0 42\n","1 1 8 42\n","4 1 0 42\n","1 1 0 43\n"}) {
        auto bad=payload;bad.replace(at,valid.size(),invalid);write(15,bad);
        bool rejected=false;try{CampaignStore corrupt(path);}catch(const std::exception &){rejected=true;}
        check(rejected,"invalid witness, floor, site or floor seed is rejected even with a valid checksum");
    }
    write(15,payload);check(CampaignStore(path).data().pending->evidence==run.evidence,"valid provenance reloads");
    // Formats 5–7 predate donation fields, equipment slots and live archives.
    // Reuse the old world prefix and write their actual summary layouts.
    const auto prefix=old.substr(0,old.find("1 42 \"deathward-"));
    for(int version:{7,6,5}) {
        std::ostringstream fixture;
        fixture<<prefix<<"1 42 \"deathward-m1-53\" \"Rourke's Account\" \"\" 2 0 0 0 0 0 0 0 0 "
               <<run.expedition.floorCount<<" 1";
        if(version>=6)fixture<<" "<<int(ExpeditionPacing::Compact);
        if(version>=7)fixture<<" \"old-mechanics\"";
        fixture<<"\n0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n0\n0\n1\n"<<valid<<"0\n";
        write(version,fixture.str());
        check(CampaignStore(path).data().pending->evidence==run.evidence,"old evidence survives migration");
    }
    CampaignStore previous(path);
    check(previous.data().pending->pacing==ExpeditionPacing::Classic&&previous.data().pending->evidence==run.evidence,"format-5 evidence survives and keeps original pacing");
    previous.recover();previous.begin(42,RourkeExpeditionTitle,ExpeditionPacing::Classic);
    check(CampaignStore(path).data().pending->pacing==ExpeditionPacing::Classic,"explicit Classic preset survives current-format save");
    Simulation classic(42,1,{},MissionTheme::Mine,true,false,WitnessAccount::None,0,ExpeditionPacing::Classic);
    classic.jumpDebug(classic.finalRoom());classic.clearRoomDebug();
    classic.player.position=classic.arena.exit;classic.interact();
    check(classic.advanceFloor()&&classic.arena.roomCount()==15&&classic.expedition.pacing==ExpeditionPacing::Classic,"Classic carries to subsequent floors");
}
}
int main() {
    const auto path=std::filesystem::temp_directory_path()/("deathward-expedition-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".save");
    try {signalFloors();plans();layouts();journey(path);witnesses();saveCompatibility(path);std::filesystem::remove(path);std::cout<<"PASS multi-floor plans, full room networks, embedded sites, build carry-over, evidence provenance, save migration/validation and witness approaches\n";}
    catch(const std::exception &e) {std::filesystem::remove(path);std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
