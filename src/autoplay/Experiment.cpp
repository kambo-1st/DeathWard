#include "autoplay/Trials.hpp"
#include "autoplay/Report.hpp"
#include "core/Game.hpp"
#include "platform/Assets.hpp"
#include "ExpeditionBuild.hpp"
#include <fstream>
#include <iostream>
#include <set>
#include <map>
#include <cstdio>
#ifdef _WIN32
#include <share.h>
#else
#include <sys/file.h>
#endif
#ifdef __linux__
#include <cerrno>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace dw::autoplay {
namespace {
void require(bool ok,const std::string &message) {
    if(!ok)throw std::invalid_argument(message);
}
void save(const fs::path &path,const Json &data) {
    std::ofstream out;
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out.open(path);
    out<<data.dump(2)<<'\n';
    out.close();
}
Json read(const fs::path &path) {
    std::ifstream in(path);
    require(bool(in),"Cannot read "+path.string());
    return Json::parse(in);
}
std::vector<uint64_t> seeds(const Json &list) {
    require(list.is_array() && !list.empty(),"Expected a nonempty seed list");
    std::set<uint64_t> seen;
    std::vector<uint64_t> result;
    for(const auto &value:list) {
        require(value.is_number_unsigned(),"Seeds must be unsigned integers");
        auto seed=value.get<uint64_t>();
        require(seen.insert(seed).second,"Duplicate experiment seed");
        result.push_back(seed);
    }
    return result;
}
struct Job {
    uint64_t world;
    Profile player;
};
struct Plan {
    std::vector<Job> jobs;
    std::array<OverrideProfile,2> presets;
    Json config,inputs;
    bool compareRewards=false;
    int floors=1;
    explicit Plan(const fs::path &path):config(read(path)) {
        require(config.is_object() && config.at("version").is_number_unsigned(),"Expected a versioned experiment");
        compareRewards=config.at("version")==2 && config.value("comparison","")=="reward_choice";
        if(config.contains("floors")) {
            const auto &amount=config.at("floors");
            require(amount.is_number_unsigned() || amount=="all","Use a floor count or all");
            floors=parseFloorLimit(amount=="all"?"all":amount.dump());
        }
        const auto fields=config.size()-config.count("floors");
        require((fields==7 && config.at("version")==1) || (fields==8 && compareRewards),
                "Expected a version 1 preset experiment or a version 2 reward_choice experiment");
        const auto dir=path.parent_path();
        inputs={{"plan",config},{"profiles",Json::array()}};
        const auto worlds=seeds(config.at("worlds")),behaviors=seeds(config.at("behavior_seeds"));
        const auto &names=config.at("players");
        require(names.is_array() && !names.empty() && names.size()<=32,"Expected 1 to 32 player profiles");
        require(worlds.size()*behaviors.size()*names.size()<=10000,"Too many pairs (maximum 10000)");
        std::set<std::string> seen;
        std::vector<Profile> players;
        for(const auto &item:names) {
            ProfileOptions options;
            auto name=item.get<std::string>();
            options.selection=name=="beginner"||name=="average"||name=="expert"?name:(dir/name).string();
            options.set("--autoplay-risk",config.at("risk").get<std::string>());
            auto player=options.resolve(true).front();
            require(seen.insert(player.name).second,"Use distinct player names");
            inputs["profiles"].push_back(Json::parse(player.json()));
            players.push_back(player);
        }
        for(auto world:worlds)for(auto behavior:behaviors)for(auto player:players) {
            player.behaviorSeed=behavior;
            jobs.push_back({world,player});
        }
        for(int i=0;i<2;++i) {
            const auto key=i?"candidate":"baseline";
            const auto path=dir/config.at(key).get<std::string>();
            presets[i]=OverrideProfile::load(path);
            inputs[key]=read(path);
        }
        if(compareRewards) {
            require(inputs["baseline"]==inputs["candidate"],"Reward comparisons require identical preset files");
            require(presets[0].balance && !presets[0].balance->sourceTreasureUpgrade,
                    "Reward comparisons require the two-offer treasure menu");
        }
    }
};

Json point(Vector3 v){return Json::array({v.x,v.y,v.z});}
Json box(const Box &b){return Json::array({point(b.min),point(b.max)});}

// Measurement only. These values include undiscovered locations and never enter
// the controller. Health is intentionally separate from spawn identity.
struct Start {
    Json map=Json::array(),population=Json::array(),health=Json::array(),player;
    std::vector<float> heights;

    explicit Start(const Simulation &s) {
        const auto &a=s.arena;
        player={s.room,point(s.player.position),s.player.totalHealth(),s.keys,s.money(),s.dynamite};
        for(int i=0;i<a.roomCount();++i) {
            const auto &room=a.rooms[i];
            map.push_back({i,int(room.kind),int(room.service),room.shape,room.secret,room.superSecret,
                           box(room.bounds),point(room.center),point(room.entry),point(room.exit),point(room.objective)});
            for(const auto &e:s.roomEnemies(i)) {
                population.push_back({i,int(e.kind),int(e.bossKind),monsterIdText(e.monster),point(e.position)});
                health.push_back(e.maxHp);
            }
            for(const auto &e:s.rooms[i].pendingSpawns)
                population.push_back({i,"pending",monsterIdText(e.id),point(e.position)});
        }
        for(const auto &p:a.passages)
            map.push_back({p.rooms,p.locked,p.secret,point(p.from),point(p.to),box(p.floor)});
        for(const auto &b:a.obstacles)map.push_back({"obstacle",box(b)});
        for(const auto &b:a.movementBodies)map.push_back({"body",box(b)});
        if(const auto &c=a.canyon) {
            heights=c->heights;
            map.push_back({c->x,c->z,c->width,c->depth,c->step,int(c->riverKind)});
            for(const auto &r:c->river)map.push_back({"water",point(r.position),r.width});
            for(const auto &trail:c->trails) {
                map.push_back("trail");
                for(auto v:trail)map.push_back(point(v));
            }
        }
    }
    Json compare(const Start &b) const {
        return {{"layout",map==b.map && heights==b.heights},{"population",population==b.population},
                {"player",player==b.player},{"initial_hp_equal",health==b.health}};
    }
};

// Attribute each fixed step to the room it started in, even on a descent.
struct RoomStats {
    bool boss=false;
    int entries=0,ticks=0,combat=0,deaths=0,charges=0;
    uint64_t spent=0;
    float lost=0;
};
Json trial(const Job &job,const fs::path &root,const fs::path &dir,const fs::path &preset,
           const OverrideProfile &settings,Budget &budget,std::optional<Start> &start,int floors) {
    auto game=startTrial(dir,preset,&settings,job.world);
    const auto &s=*game->run;
    start.emplace(s);
    std::map<std::pair<int,int>,RoomStats> rooms;
    auto location=std::pair{s.floor,s.room};
    auto enter=[&] {
        auto &r=rooms[location];
        ++r.entries;
        r.boss=s.arena.rooms[s.room].kind==RoomKind::Boss;
    };
    enter();
    const auto shots=s.stats.shots;
    const auto &bot=game->pilot;
    int combat=0,charges=0;
    uint64_t spent=0;
    float lost=0;
    budget.rest();
    play(*game,budget,job.player,floors,[&](const Game &) {
        auto &r=rooms.at(location);
        ++r.ticks;
        r.combat+=bot.combatTicks-combat;
        r.lost+=bot.healthLost-lost;
        r.charges+=bot.chargesPlaced-charges;
        r.spent+=bot.coinsSpent-spent;
        combat=bot.combatTicks;
        lost=bot.healthLost;
        charges=bot.chargesPlaced;
        spent=bot.coinsSpent;
        const auto next=std::pair{s.floor,s.room};
        if(location!=next && (bot.active() || location.first==s.floor)) {
            location=next;
            enter();
        }
    });
    if(s.dead)++rooms.at(location).deaths;
    Json choices=Json::array();
    for(const auto &event:bot.choices) {
        const auto &k=event.controls;
        choices.push_back({{"tick",event.tick},{"floor",event.floor},{"room",event.room},{"health",event.health},{"key",event.key},
            {"offers",{itemKeyText(event.offers[0]),itemKeyText(event.offers[1])}},
            {"input",{k.w,k.a,k.s,k.d,k.cursor.x,k.cursor.y,k.rightMouse,k.space,k.e,k.place,k.active}}});
    }
    Json visits=Json::array();
    bool boss=false;
    for(const auto &[site,r]:rooms) {
        boss|=r.boss;
        visits.push_back({{"floor",site.first+1},{"room",site.second+1},{"boss",r.boss},{"entries",r.entries},{"deaths",r.deaths},
            {"ticks",r.ticks},{"combat",r.combat},{"lost",r.lost},{"spent",r.spent},{"charges",r.charges}});
    }
    return {{"outcome",bot.result},{"ticks",bot.ticks},{"combat",combat},{"lost",lost},{"healed",bot.healed},
        {"charges",charges},{"spent",spent},{"boss",boss},{"visits",visits},{"clears",bot.clears},
        {"shots",s.stats.shots-shots},{"dodges",bot.dodges},{"health",s.player.totalHealth()},
        {"crossings",bot.crossings},{"active_uses",bot.activations},{"second_choices",bot.secondChoices},
        {"choices",choices},{"menus",choices.size()},{"end_room",location.second+1},{"end_floor",location.first+1},
        {"floors_completed",bot.floorsCompleted},{"floor_target",bot.floorLimit},{"expedition_floors",s.expedition.floorCount},
        {"initial_hp",start->health},{"population",start->population},{"start",start->player},
        {"trace",bot.file.lexically_relative(root).generic_string()},
        {"profile",bot.profileFile.lexically_relative(root).generic_string()}};
}

bool identical(const fs::path &a,const fs::path &b) {
    std::ifstream x(a,std::ios::binary),y(b,std::ios::binary);
    x.exceptions(std::ios::badbit);
    y.exceptions(std::ios::badbit);
    if(!x || !y)throw std::runtime_error("Cannot compare traces");
    using Cursor=std::istreambuf_iterator<char>;
    return std::equal(Cursor(x),Cursor(),Cursor(y),Cursor());
}

// The trace includes post-tick health and inventory. On the first different
// menu key, compare pre-grant observations and controls instead of the grant.
bool checkChoices(Json &pair,const fs::path &a,const fs::path &b) {
    const auto &left=pair.at("A").at("choices"),&right=pair.at("B").at("choices");
    for(size_t i=0;i<left.size();++i) {
        if(i>=right.size())return false;
        auto x=left.at(i),y=right.at(i);
        const int chosen=y.at("key");
        if(x.at("key")!=1 || (chosen!=1 && chosen!=2))return false;
        x.erase("key");
        y.erase("key");
        if(x!=y)return false;
        if(chosen==1)continue;
        const int tick=x.at("tick");
        pair["split_tick"]=tick;
        pair["split_room"]=x.at("room");
        pair["split_floor"]=x.at("floor");
        std::ifstream first(a),second(b);
        std::string l,r;
        // Header, then ticks 1 through tick-1.
        for(int line=0;line<tick;++line)
            if(!std::getline(first,l) || !std::getline(second,r) || l!=r)return false;
        return true;
    }
    return left.size()==right.size() && identical(a,b);
}

Json runPair(const Job &job,const fs::path &root,const fs::path &folder,const fs::path &preset,
             const Plan &plan,Budget &budget,bool control) {
    Json pair={{"world",job.world},{"player",job.player.name},{"behavior",job.player.behaviorSeed}};
    std::array<std::optional<Start>,2> starts;
    for(size_t side=0;side<2;++side) {
        const std::string key=side?"B":"A";
        try {
            auto attempt=job;
            if(plan.compareRewards)attempt.player.adaptiveRewards=side==1;
            pair[key]=trial(attempt,root,folder/key,preset,plan.presets[side],budget,starts[side],plan.floors);
        } catch(const std::exception &error) {
            pair[key]={{"outcome","Technical failure"},{"error",error.what()}};
            pair["failed"]=true;
        }
        budget.rest(true);
    }
    if(starts[0] && starts[1])pair["start"]=starts[0]->compare(*starts[1]);
    if((control || plan.compareRewards) && !pair.contains("failed")) {
        const auto path=[&](const char *key){return root/pair.at(key).at("trace").get<std::string>();};
        const auto &match=pair.at("start");
        const bool sameStart=match.at("layout")==true && match.at("population")==true &&
            match.at("player")==true && match.at("initial_hp_equal")==true;
        const bool ok=sameStart && (plan.compareRewards?checkChoices(pair,path("A"),path("B")):identical(path("A"),path("B")));
        pair[plan.compareRewards?"matched_until_choice":"identical"]=ok;
        if(!ok)pair["failed"]=true;
    }
    return pair;
}

// Processes isolate game globals, saves and RNGs. Every pair belongs to one
// worker. Changing worker count never changes the order in the final report.
template<class Work> void distribute(unsigned workers,Work work) {
    if(workers==1){work(0);return;}
#ifdef __linux__
    std::vector<pid_t> children;
    std::cout.flush();
    for(unsigned i=1;i<workers;++i) {
        const auto pid=fork();
        if(pid<0)break;
        if(!pid) {
            try {work(i);_exit(0);}
            catch(const std::exception &error){std::cerr<<error.what()<<std::endl;_exit(1);}
        }
        children.push_back(pid);
    }
    std::exception_ptr failure;
    try {
        work(0);
        for(unsigned i=unsigned(children.size())+1;i<workers;++i)work(i);
    } catch(...) {failure=std::current_exception();}
    bool ok=true;
    for(const auto pid:children) {
        int status=0;
        pid_t result;
        do {result=waitpid(pid,&status,0);}while(result<0 && errno==EINTR);
        if(result!=pid || !WIFEXITED(status) || WEXITSTATUS(status))ok=false;
    }
    if(failure)std::rethrow_exception(failure);
    if(!ok)std::cerr<<"A worker failed. Missing pairs will be flagged."<<std::endl;
#else
    throw std::invalid_argument("Multiple experiment workers require Linux");
#endif
}
} // namespace

void initExperiment(const fs::path &directory,const fs::path &preset,const fs::path &overrides) {
    std::optional<OverrideProfile> input;
    if(!overrides.empty())input=OverrideProfile::load(overrides);
    require(fs::create_directories(directory),"Choose a new directory for the experiment");
    auto game=startTrial(directory/"setup",preset,input?&*input:nullptr,42);
    auto profile=game->currentOverrides();
    profile.save(directory/"A.json");
    const auto key="regular_health_multiplier";
    profile.setValue(key,std::max(5.,profile.value(key)*.9));
    profile.save(directory/"B.json");
    save(directory/"experiment.json",{{"version",1},{"baseline","A.json"},{"candidate","B.json"},
        {"worlds",{42,72}},{"players",{"beginner","average","expert"}},{"risk","balanced"},{"behavior_seeds",{1}}});
    std::cout<<"Edit the two presets and "<<directory/"experiment.json"<<std::endl;
}

namespace {
// An OS lock is released even after a crash. Linux children keep the same
// open description until the last worker exits.
struct ExperimentLock {
    std::unique_ptr<FILE,decltype(&std::fclose)> handle{nullptr,&std::fclose};
    explicit ExperimentLock(const fs::path &root) {
        const auto lock=root/".running";
#ifdef _WIN32
        handle.reset(_wfsopen(lock.c_str(),L"ab",_SH_DENYRW));
#else
        handle.reset(std::fopen(lock.c_str(),"ab"));
        if(handle && flock(fileno(handle.get()),LOCK_EX|LOCK_NB)!=0)handle.reset();
#endif
        require(bool(handle),"Experiment already active or directory is not writable");
    }
};

void publish(const fs::path &file,const Json &data) {
    auto part=file;
    part+=".part";
    save(part,data);
    fs::rename(part,file);
}

// Detect partial writes and accidental edits to completed pair artifacts.
uint64_t checksum(const fs::path &path) {
    std::ifstream in(path,std::ios::binary);
    require(bool(in),"Missing trial artifact");
    uint64_t value=14695981039346656037ULL;
    char data[16384];
    do {
        in.read(data,sizeof data);
        for(std::streamsize i=0;i<in.gcount();++i)
            value=(value^static_cast<unsigned char>(data[i]))*1099511628211ULL;
    } while(in);
    require(in.eof() && !in.bad(),"Incomplete artifact");
    return value;
}
Json receipts(const fs::path &dir,const Json &pair) {
    Json result;
    result["record"]=checksum(dir/"result.json");
    for(auto key:{"A","B"})for(auto name:{"profile","trace"}) {
        const auto relative=fs::path(pair.at(key).at(name).get<std::string>());
        const auto file=dir.parent_path()/relative;
        require(file.parent_path()==dir/key/"autoplay","Unexpected pair file path");
        result[key][name]=checksum(file);
    }
    return result;
}
bool completePair(const fs::path &dir,const Job &job) {
    if(!fs::is_regular_file(dir/"complete.json"))return false;
    try {
        const auto pair=read(dir/"result.json");
        return !pair.contains("failed") && pair.at("world")==job.world && pair.at("behavior")==job.player.behaviorSeed &&
               pair.at("player")==job.player.name && read(dir/"complete.json")==receipts(dir,pair);
    } catch(const std::exception &) {return false;}
}
Json frozenInputs(const fs::path &root,const Json &config) {
    Json settings={{"A",read(root/"A.json")},{"B",read(root/"B.json")},{"profiles",Json::array()}};
    for(size_t i=0;i<config.at("players").size();++i)
        settings["profiles"].push_back(read(root/("player-"+std::to_string(i+1)+".json")));
    return settings;
}
fs::path interrupted(const fs::path &output,const Json &source) {
    fs::path newest;
    if(!fs::exists(output))return {};
    for(const auto &item:fs::directory_iterator(output)) {
        const auto &dir=item.path();
        if(!dir.filename().string().starts_with("experiment-") || dir<=newest || item.is_symlink() ||
           !item.is_directory() || fs::exists(dir/"report.html") || !fs::exists(dir/"manifest.json"))continue;
        const auto manifest=read(dir/"manifest.json");
        if(manifest.value("build","")==ExpeditionBuild && manifest.contains("source") && manifest.at("source")==source)
            newest=dir;
    }
    return newest;
}
} // namespace

int experiment(const fs::path &path,const fs::path &output,unsigned cpu,unsigned workers,const fs::path &resume) {
#ifndef __linux__
    require(workers==1,"Multiple experiment workers require Linux");
#endif
    const auto preset=sourceAssetDirectory()/"gds/preset.json";
    std::optional<Plan> requested;
    Json source;
    fs::path root;
    if(resume.empty()) {
        requested.emplace(path);
        source={{"file",fs::absolute(path).lexically_normal().generic_string()},{"inputs",requested->inputs},
                {"base",read(preset)}};
        root=interrupted(fs::absolute(output),source);
    } else root=fs::absolute(resume).lexically_normal();
    const bool continuing=!root.empty();
    if(!continuing) {
        const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
        root=fs::absolute(output)/("experiment-"+std::to_string(stamp));
        require(fs::create_directories(root),"Output directory already exists");
    }
    ExperimentLock lock(root);
    Json manifest;
    if(continuing) {
        manifest=read(root/"manifest.json");
        require(manifest.at("build")==ExpeditionBuild && manifest.contains("frozen"),
                "Resume requires a checkpoint made by this game build");
        const auto &config=manifest.at("config");
        require(config==read(root/"experiment.json") && manifest.at("frozen")==frozenInputs(root,config),
                "Frozen experiment settings changed. Restore the originals or run a fresh plan.");
        requested.emplace(root/"experiment.json");
        require(requested->jobs.size()==manifest.at("pairs"),"Incorrect job count");
    }
    auto &plan=*requested;
    workers=std::min(workers,unsigned(plan.jobs.size()));
    if(!continuing) {
        Budget setup(cpu);
        auto config=plan.config;
        for(size_t i=0;i<2;++i) {
            const std::string side=i?"B":"A";
            auto game=startTrial(root/"setup"/side,preset,&plan.presets[i],plan.jobs.front().world);
            plan.presets[i]=game->currentOverrides();
            plan.presets[i].save(root/(side+".json"));
            config[i?"candidate":"baseline"]=side+".json";
            setup.rest(true);
        }
        for(size_t i=0;i<config.at("players").size();++i) {
            const auto file="player-"+std::to_string(i+1)+".json";
            save(root/file,Json::parse(plan.jobs.at(i).player.json()));
            config.at("players").at(i)=file;
        }
        save(root/"experiment.json",config);
        manifest={{"build",ExpeditionBuild},{"content",ContentVersion},{"config",config},
            {"mechanics",plan.presets[0].balance->mechanicsFingerprint},{"changes",plan.presets[1].changesFrom(plan.presets[0])},
            {"control",!plan.compareRewards && plan.presets[0]==plan.presets[1]},{"workers",workers},{"cpu_percent",cpu},{"pairs",plan.jobs.size()},
            {"source",source},{"frozen",frozenInputs(root,config)}};
        publish(root/"manifest.json",manifest);
    }
    const bool control=manifest.at("control").get<bool>();
    auto folder=[&](size_t i){return root/("pair-"+std::to_string(i+1));};
    std::vector<size_t> pending;
    for(size_t i=0;i<plan.jobs.size();++i)
        if(!continuing || !completePair(folder(i),plan.jobs[i]))pending.push_back(i);
    std::cout<<"Headless experiment, "<<workers<<" worker(s), "<<cpu<<"% of one core each. Output "<<root<<std::endl;
    if(continuing) {
        std::cout<<"Resume kept "<<plan.jobs.size()-pending.size()<<" pairs, "<<pending.size()<<" pending"<<std::endl;
        if(pending.empty() && fs::is_regular_file(root/"report.html") && fs::is_regular_file(root/"pairs.csv") &&
           fs::is_regular_file(root/"rooms.csv"))return 0;
        const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
        const auto archive=root/("recovery-"+std::to_string(stamp));
        require(fs::create_directory(archive),"Cannot create recovery directory");
        for(const auto file:{"report.html","pairs.csv","rooms.csv"})
            if(fs::exists(root/file))fs::rename(root/file,archive/file);
        for(auto index:pending) {
            const auto dir=folder(index);
            if(fs::exists(dir))fs::rename(dir,archive/dir.filename());
        }
        save(archive/"resume.json",{{"pending_indices",pending},{"workers",workers},{"cpu_percent",cpu}});
    }
    distribute(workers,[&](unsigned worker) {
        Budget budget(cpu);
        for(size_t k=worker;k<pending.size();k+=workers) {
            const size_t i=pending[k];
            const auto &job=plan.jobs[i];
            auto dir=folder(i);
            require(fs::create_directory(dir),"Cannot create pair directory");
            auto result=runPair(job,root,dir,preset,plan,budget,control);
            publish(dir/"result.json",result);
            if(!result.contains("failed"))publish(dir/"complete.json",receipts(dir,result));
            std::cout<<"Pair "<<i+1<<"/"<<plan.jobs.size()<<" world "<<job.world<<" "<<job.player.name
                     <<" behavior "<<job.player.behaviorSeed<<" "<<result["A"]["outcome"]
                     <<" / "<<result["B"]["outcome"]<<std::endl;
        }
    });
    Json pairs=Json::array();
    size_t errors=0;
    for(size_t i=0;i<plan.jobs.size();++i) {
        Json pair;
        try {pair=read(folder(i)/"result.json");}
        catch(const std::exception &) {
            const auto &job=plan.jobs[i];
            const Json missing={{"outcome","Technical failure"},{"error","No complete pair record"}};
            pair={{"world",job.world},{"player",job.player.name},{"behavior",job.player.behaviorSeed},
                  {"failed",true},{"A",missing},{"B",missing}};
        }
        if(pair.contains("failed"))++errors;
        pairs.push_back(std::move(pair));
    }
    writeReport(root,manifest,pairs);
    std::cout<<pairs.size()<<" pairs, "<<errors<<" validation or technical failures. Report "<<root/"report.html"<<std::endl;
    return errors?1:0;
}
} // namespace dw::autoplay
