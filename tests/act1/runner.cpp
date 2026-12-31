#include "route.hpp"
#include "combat/Navigation.hpp"
#include "core/Game.hpp"
#include "world/SaveSlots.hpp"
#include "ExpeditionBuild.hpp"
#include <nlohmann/json.hpp>
#include <bit>
#include <fstream>
#include <iostream>

namespace dw::act1 {
namespace {
namespace fs=std::filesystem;
using Json=nlohmann::json;
using Stage=ArrivalStage;
using Lead=WitnessAccount;
struct Stop { std::string status,reason; };
void require(bool ok,const std::string &reason) {
    if(!ok)throw Stop{"progression",reason};
}
Json xyz(Vector3 p) {return {p.x,p.y,p.z};}

// Include playable surfaces and collision, even when the graph is unchanged.
// Hash scalar values only, so padding and allocation addresses cannot leak in.
uint64_t geometry(const Arena &arena) {
    uint64_t value=14695981039346656037ULL;
    auto add=[&](uint64_t n){value=(value^n)*1099511628211ULL;};
    auto scalar=[&](float v){add(std::bit_cast<uint32_t>(v));};
    auto point=[&](Vector3 p){scalar(p.x);scalar(p.y);scalar(p.z);};
    for(auto boxes:{&arena.floors,&arena.walls,&arena.obstacles,&arena.movementBodies}) {
        add(boxes->size());
        for(const auto &box:*boxes){point(box.min);point(box.max);}
    }
    if(const auto &c=arena.canyon) {
        scalar(c->x);scalar(c->z);scalar(c->step);add(c->width);add(c->depth);
        for(float h:c->heights)scalar(h);
        for(float h:c->boundaryHeights)scalar(h);
        for(const auto &p:c->river){point(p.position);scalar(p.width);}
    }
    return value;
}

constexpr const char *names[]={"","rourke","eleanor","mercer"};
constexpr Stage gates[]={Stage::None,Stage::Station,Stage::EleanorReady,Stage::MercerReady,Stage::Departed};

// Keep the generated route alongside the inputs. Room numbers in the files
// are one-based, like Session traces. Never compare a room ID across maps alone.
Json layout(const Simulation &s) {
    Json map={{"seed",s.expedition.floorSeed(s.floor)},{"exit",xyz(s.arena.exit)}};
    for(const auto &room:s.arena.rooms)
        map["rooms"].push_back({{"center",xyz(room.center)},{"bounds",{xyz(room.bounds.min),xyz(room.bounds.max)}},
            {"objective",xyz(room.objective)},{"story",int(room.story)},{"kind",int(room.kind)}});
    int i=0;
    for(const auto &p:s.arena.passages) {
        map["links"].push_back({{"rooms",{p.rooms[0]+1,p.rooms[1]+1}},{"locked",p.locked},{"secret",p.secret},
            {"approaches",{xyz(s.arena.doorApproach(i,0)),xyz(s.arena.doorApproach(i,1))}}});
        ++i;
    }
    return map;
}

struct Attempt {
    Game &g;
    const Json &config;
    fs::path slot;
    std::ofstream events;
    int limit,stallLimit,ticks=0,idle=0;
    Vector3 anchor{};
    std::string actor,phase="fort";
    Json completed=Json::array(),decisions=Json::array();
    Json location() const {
        Json row={{"ticks",ticks},{"actor",actor},{"phase",phase},{"stage",int(g.arrivalStage())}};
        if(g.run) {
            const auto &s=*g.run;
            row.update({{"floor",s.floor+1},{"room",s.room+1},{"position",xyz(s.player.position)},
                        {"health",s.player.totalHealth()},{"notes",s.evidence.size()}});
        } else row["position"]=xyz(g.town.player.position);
        return row;
    }
    void event(const std::string &name,Json data=Json::object()) {
        auto row=location();
        row["event"]=name;
        row.update(data);
        events<<row.dump()<<std::endl;
        if(!events)throw std::runtime_error("Cannot record events");
    }
    void checkGame() {
        if(!g.error.empty())throw Stop{"error",g.error};
        if(g.run&&(g.run->godMode||g.run->debugScenario||!g.run->developmentOverrideProfile.empty()))
            throw Stop{"error","Unexpected assisted expedition"};
    }
    void step(bool hub=false,bool interact=false) {
        const int cost=hub?6:1;
        if(ticks+cost>limit)throw Stop{"timeout","Case tick limit"};
        ticks+=cost;
        if(hub)g.update(.1f);
        else {
            Input input;
            input.interact=interact;
            g.advanceRun(Tick,input);
        }
        checkGame();
        if(ticks%600<cost)event("heartbeat");
    }
    void movement(Vector3 current,bool moving,int elapsed=1) {
        if(!moving||distance(anchor,current)>.25f) {idle=0;anchor=current;}
        else if((idle+=elapsed)>=stallLimit)throw Stop{"stuck","Movement requested without displacement"};
    }
    void talk() {
        auto marker=g.questMarker();
        require(bool(marker),"Missing Fort marker");
        event("quest",{{"action",marker->action}});
        g.perform(Action::QuestAction);
        movement(g.town.player.position,false);
        for(int i=0;i<2000&&!g.questDialogueOpen();++i) {
            step(true);
            if(!g.questDialogueOpen())movement(g.town.player.position,true,6);
        }
        if(!g.questDialogueOpen())throw Stop{"timeout","Walk to Fort marker"};
        for(int i=0;i<32&&g.questDialogueOpen();++i) {
            if(g.atDocument()) {
                const std::string choice=config.at("report");
                g.perform(choice=="amend"?Action::AmendReport:Action::DraftReport);
                g.perform(Action::SignReport);
                require(g.arrivalStage()==Stage::Boarding&&g.campaign.data().world.flags.contains(
                    choice=="amend"?"report.amended":"report.draft"),"Report signature");
                decisions.push_back(choice);
                event("signed",{{"choice",choice}});
            } else g.perform(Action::QuestNext);
            checkGame();
        }
        require(!g.questDialogueOpen(),"Fort dialogue loop");
        for(int i=0;i<80&&g.sleeping();++i)step(true);
        require(!g.sleeping(),"Fort wakeup");
    }
    void travel(int goal,Vector3 target,bool inspect) {
        auto &s=*g.run;
        require(goal>=0&&goal<s.arena.roomCount(),"Invalid room goal");
        const auto via=route(s,goal);
        int last=-1,changes=0;
        movement(s.player.position,false);
        for(;;) {
            if(s.dead)throw Stop{"death","Player killed"};
            if(s.room!=last) {
                last=s.room;
                phase="travel";
                event("room",{{"goal",goal+1}});
                if(++changes>int(s.rooms.size())*3)throw Stop{"stuck","Repeated room crossings"};
            }
            if(!s.roomClear||g.pilot.active()) {
                phase="combat";
                if(!g.pilot.active()) {
                    s.stopClickMovement();
                    g.pilot.start(s,slot,true);
                    if(!g.pilot.driving)throw Stop{"error",g.pilot.result};
                    g.pilot.collectAfterFight=true;
                    Json enemies=Json::array();
                    for(const auto &e:s.enemies)if(e.alive)
                        enemies.push_back({{"type",e.monster.type},{"variant",e.monster.variant},{"boss",int(e.bossKind)}});
                    event("fight",{{"trace",g.pilot.file.filename().string()},{"enemies",enemies}});
                }
                const auto hp=s.player.totalHealth();
                const auto damage=s.stats.damageDealt;
                step();
                if(hp!=s.player.totalHealth())event("health");
                if(s.dead)throw Stop{"death","Player killed"};
                const auto &c=g.pilot.controls;
                movement(s.player.position,(c.w||c.a||c.s||c.d)&&damage==s.stats.damageDealt);
                if(!g.pilot.driving) {
                    const auto &reason=g.pilot.result;
                    if(reason=="Time limit")throw Stop{"timeout",reason};
                    if(reason=="Route stalled")throw Stop{"stuck",reason};
                    if(reason=="Trace write failed")throw Stop{"error",reason};
                    if(!s.roomClear||reason!="Encounter cleared")throw Stop{"controller",reason};
                    event("cleared");
                }
                continue;
            }
            phase=inspect?"inspection":"exit";
            if(inspect?canExamineStory(s):s.room==goal&&distance(s.player.position,target)<.7f) {
                s.stopClickMovement();
                return;
            }
            phase="travel";
            if(!s.moveDestination()) {
                auto point=target;
                if(s.room!=goal) {
                    const int link=via.at(s.room);
                    if(link<0)throw Stop{"navigation","No unlocked public route"};
                    point=s.arena.doorApproach(link,s.arena.passages[link].rooms[0]==s.room?1:0);
                }
                event("walk",{{"goal",goal+1},{"target",xyz(point)}});
                s.walkWithoutInteraction(point);
                if(!s.moveDestination())throw Stop{"navigation","No click path to target"};
            }
            step();
            movement(s.player.position,true);
        }
    }
    void ride(int lead) {
        actor=names[lead];
        phase="fort";
        const auto history=g.campaign.data().history.size();
        const auto seed=config.at("seed").get<uint64_t>();
        g.seedText=std::to_string(seed);
        event("start");
        require(g.arrivalStage()==gates[lead],"Unexpected chapter gate");
        for(int i=0;i<6&&!g.run;++i)talk();
        require(g.run&&g.hubCanyon()&&g.signalJourney()&&g.run->expedition.account==Lead(lead)&&
                g.run->expedition.seed==seed&&g.run->evidence.empty(),"Wrong expedition departure");
        const int floors=g.run->expedition.floorCount;
        size_t notes=0;
        for(int f=0;f<floors;++f) {
            phase="floor";
            require(g.run&&g.run->floor==f&&g.run->evidence.size()==notes,"Descent did not advance");
            auto &s=*g.run;
            const int site=s.storyRoomIndex(),boss=s.finalRoom();
            event("layout",{{"map",layout(s)},{"geometry",geometry(s.arena)},{"floors",floors}});
            const auto planned=s.expedition.storyAt(f,Journey::Signal);
            require((planned!=StoryRoom::None)==(site>=0),"Missing or unexpected story site");
            if(site>=0) {
                require(s.arena.rooms.at(site).story==planned,"Wrong story site");
                travel(site,s.arena.rooms.at(site).objective,true);
                step(false,true);
                require(s.storyOpen==planned,"Inspection failed");
                if(s.awaitingOilOrder()) {
                    const std::string oil=config.at("oil");
                    g.perform(oil=="save"?Action::SaveOil:Action::SpendOil);
                    g.perform(Action::ConfirmOil);
                    require(s.oilOrder==(oil=="save"?OilOrder::Saved:OilOrder::Armed),"Oil order failed");
                    decisions.push_back(oil);
                    event("oil",{{"choice",oil}});
                }
                ++notes;
                require(s.storySeen()&&s.evidence.size()==notes,"Inspection did not add one note");
                event("note",{{"site",storyRoomName(planned)}});
                g.perform(Action::CloseJournal);
                checkGame();
            }
            travel(boss,s.arena.exit,false);
            require(s.canUseFloorExit()&&s.rooms.at(boss).bossPaid,"Unpaid or blocked exit");
            event("exit");
            step(false,true); // May replace or destroy the simulation.
        }
        phase="return";
        const auto &data=g.campaign.data();
        require(!g.run&&notes==4&&g.lastSummary.rescued&&data.history.size()==history+1&&
                data.world.completed==lead,"Expedition settlement");
        g.perform(Action::Hub);
        checkGame();
        require(!g.run&&!data.pending&&g.journalEntries().size()==4*size_t(lead),"Fort journal");
        returnToFort(lead);
    }
    void returnToFort(int lead) {
        for(int i=0;i<6&&g.arrivalStage()!=gates[lead+1];++i)talk();
        require(g.arrivalStage()==gates[lead+1],"Next gate did not unlock");
        if(lead==3) {
            for(int i=0;i<80;++i)step(true);
            require(g.canBrowseTales()&&g.departureSeconds>=6&&decisions.size()==2&&
                g.campaign.data().world.flags.contains("wheel.oil_spent")==(config.at("oil")=="spend"),"Departure or choices");
        } else fs::copy_file(slot,slot.parent_path()/(std::string(names[lead+1])+".fixture"));
        completed.push_back(actor);
        event("complete");
    }
};

void headless() {
    if(IsWindowReady()||IsAudioDeviceReady())throw std::runtime_error("Unexpected window or audio");
}
} // namespace

int runCase(const fs::path &path) try {
    SetTraceLogLevel(LOG_ERROR);
    headless();
    const auto config=Json::parse(std::ifstream(path));
    const auto root=path.parent_path(),dir=root/"run";
    const std::string hero=config.at("hero");
    const int first=hero=="campaign"||hero=="rourke"?1:hero=="eleanor"?2:hero=="mercer"?3:0;
    if(!first||config.at("version")!=1||!config.at("seed").is_number_unsigned()||
       (config.at("oil")!="save"&&config.at("oil")!="spend")||
       (config.at("report")!="amend"&&config.at("report")!="draft"))
        throw std::runtime_error("Invalid case");
    if(!fs::create_directory(dir))throw std::runtime_error("Need a fresh case directory");
    const SaveSlots slots(dir);
    const auto slot=slots.path(0);
    if(first==1)slots.start(0,Journey::Signal);
    else fs::copy_file(root/"start.save",slot);
    auto game=std::make_unique<Game>(slot,HubKind::Redstone);
    auto &g=*game;
    g.debug=false;
    Attempt a{g,config,slot,std::ofstream(root/"events.jsonl"),config.at("max_ticks"),config.at("stuck_ticks")};
    a.actor=names[first];
    Json result;
    std::string status="complete",reason;
    try {
        a.checkGame();
        if(g.run||g.campaign.data().pending||g.arrivalStage()!=gates[first])
            throw Stop{"error","Invalid Fort starting checkpoint"};
        for(int lead=first;lead<=(hero=="campaign"?3:first);++lead)a.ride(lead);
    } catch(const Stop &stop) {
        status=stop.status;
        reason=stop.reason;
    } catch(const std::exception &error) {
        status="error";
        reason=error.what();
    }
    result=a.location();
    const auto history=g.campaign.data().history.size();
    g.close();
    if(status=="death"&&(g.lastSummary.reason!=EndReason::Death||g.lastSummary.rescued||
                         g.campaign.data().history.size()!=history+1)) {
        status="progression";
        reason="Death settlement";
    }
    if(!g.error.empty()) {status="error";reason=g.error;}
    headless();
    result.update({{"status",status},{"reason",reason},{"completed",a.completed},
                   {"decisions",a.decisions},{"build",ExpeditionBuild}});
    std::ofstream out(root/"result.json");
    out<<result.dump(2)<<std::endl;
    if(!out)throw std::runtime_error("Cannot record result");
    return 0;
} catch(const std::exception &error) {
    std::cerr<<error.what()<<std::endl;
    return 1;
}
} // namespace dw::act1
