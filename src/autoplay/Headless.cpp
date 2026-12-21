#include "autoplay/Headless.hpp"
#include "core/Game.hpp"
#include "autoplay/Trials.hpp"
#include "platform/Assets.hpp"
#include "ExpeditionBuild.hpp"
#include <charconv>
#include <chrono>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <thread>

namespace dw::autoplay {
namespace {
struct Options {
    ProfileOptions players;
    uint64_t seed=72;
    int floors=0;
    unsigned runs=1, encounters=1, cpu=35;
    fs::path output, preset, overrides, experiment, resume, init;
    unsigned workers=1;
};

Options parse(int argc,char **argv) {
    Options opts;
    bool direct=false, encounters=false;
    for(int i=1;i<argc;++i) {
        const std::string arg=argv[i];
        if(arg!="--headless" && arg!="--mute" && arg!="--experiment" && arg!="--resume-experiment" && arg!="--init-experiment" &&
           arg!="--cpu-percent" && arg!="--output" && arg!="--workers" &&
           arg!="--balance-preset" && arg!="--overrides")direct=true;
        if(opts.floors && (arg=="--autoplay-floor" || arg=="--autoplay-floors"))
            throw std::invalid_argument("Choose one floor scope");
        if(arg=="--autoplay-floor"){opts.floors=1;continue;}
        if(arg=="--headless" || arg=="--autoplay" || arg=="--short-dev" ||
           arg=="--canyon-expedition" || arg=="--mute")continue;
        if(++i==argc || !*argv[i] || std::string_view(argv[i]).starts_with("--"))
            throw std::invalid_argument("Missing value or unsupported option "+arg);
        const std::string_view value=argv[i];
        auto number=[&](auto &target,uint64_t min,uint64_t max) {
            const auto end=value.data()+value.size();
            const auto result=std::from_chars(value.data(),end,target);
            if(result.ec!=std::errc{} || result.ptr!=end || target<min || target>max)
                throw std::invalid_argument("Invalid "+arg+" (expected "+std::to_string(min)+".."+std::to_string(max)+")");
        };
        if(arg=="--seed")number(opts.seed,0,std::numeric_limits<uint64_t>::max());
        else if(arg=="--runs")number(opts.runs,1,10000);
        else if(arg=="--encounters"){number(opts.encounters,1,100);encounters=true;}
        else if(arg=="--autoplay-floors")opts.floors=parseFloorLimit(value);
        else if(arg=="--cpu-percent")number(opts.cpu,1,100);
        else if(arg=="--experiment")opts.experiment=value;
        else if(arg=="--resume-experiment")opts.resume=value;
        else if(arg=="--init-experiment")opts.init=value;
        else if(arg=="--workers")number(opts.workers,1,4);
        else if(arg=="--output")opts.output=value;
        else if(arg=="--balance-preset")opts.preset=value;
        else if(arg=="--overrides")opts.overrides=value;
        else if(ProfileOptions::accepts(arg))opts.players.set(arg,value);
        else throw std::invalid_argument("Unsupported headless option "+arg);
    }
    if(!opts.resume.empty() && (!opts.output.empty() || !opts.experiment.empty()))
        throw std::invalid_argument("Resume uses the original experiment directory");
    const bool paired=!opts.resume.empty() || !opts.experiment.empty();
    if(direct && (paired || !opts.init.empty()))
        throw std::invalid_argument("Use the experiment JSON for seeds, risk and profiles");
    if(paired && (!opts.init.empty() || !opts.preset.empty() || !opts.overrides.empty()))
        throw std::invalid_argument("Use the experiment JSON to select both presets");
    if(!paired && opts.workers!=1)
        throw std::invalid_argument("--workers is only available with --experiment");
    if(!opts.init.empty() && (!opts.output.empty() || opts.cpu!=35))
        throw std::invalid_argument("The experiment setup only accepts preset inputs");
    if(opts.floors && encounters)
        throw std::invalid_argument("Choose a whole floor or a fixed encounter count");
    if(opts.seed>std::numeric_limits<uint64_t>::max()-(opts.runs-1))
        throw std::invalid_argument("Last seed exceeds the supported range");
    if(opts.output.empty())opts.output=CampaignStore::defaultPath().parent_path()/"autoplay";
    if(opts.preset.empty())opts.preset=sourceAssetDirectory()/"gds/preset.json";
    return opts;
}

} // namespace

// Pay for loading too, but never let real time change simulated inputs.
void Budget::rest(bool flush) {
    if(percent==100)return;
    const auto work=Clock::now()-since;
    if(!flush && work<std::chrono::milliseconds(8))return;
    std::this_thread::sleep_for(work*(100-percent)/percent);
    since=Clock::now();
}

std::unique_ptr<Game> startTrial(const fs::path &directory,const fs::path &preset,
                                 const OverrideProfile *overrides,uint64_t seed) {
    if(!fs::create_directories(directory))throw std::runtime_error("Cannot create isolated trial directory");
    auto game=std::make_unique<Game>(directory/"campaign.save");
    game->retainTrialState=true;
    game->loadBalancePreset(preset);
    game->rememberBalancePreset();
    game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game->seedText=std::to_string(seed);
    game->enableCanyonExpedition(true,std::nullopt,overrides);
    if(!game->error.empty())throw std::runtime_error(game->error);
    if(game->run->expedition.seed!=seed)throw std::runtime_error("Game started on a different world seed");
    return game;
}

void play(Game &game,Budget &budget,const Profile &player,int floors,
          const std::function<void(const Game &)> &afterStep) {
    game.pilot.profile=player;
    game.togglePilot(true,floors);
    const auto &bot=game.pilot;
    if(!bot.driving)throw std::runtime_error("Autoplay could not start. "+bot.result);
    while(bot.active()) {
        game.advanceRun(Tick,{});
        if(afterStep && game.run)afterStep(game);
        budget.rest();
    }
    if(!game.run || bot.result=="Trace write failed" || !game.error.empty())
        throw std::runtime_error("Trial failed. "+bot.result+" "+game.error);
}

namespace {
struct Results {
    uint64_t attempts=0, floors=0, victories=0, encounters=0, deaths=0, timeouts=0, blocked=0, other=0;
    uint64_t clears=0, ticks=0, shots=0, dodges=0;
    double lost=0;
    void add(const Session &bot,uint64_t fired) {
        ++attempts;
        floors+=bot.floorsCompleted;
        if(bot.result=="Expedition completed")++victories;
        else if(bot.result=="Encounter cleared")++encounters;
        else if(bot.result=="Defeated")++deaths;
        else if(bot.result=="Time limit")++timeouts;
        else if(bot.result=="No open route" || bot.result=="Route stalled" || bot.result=="Exit blocked")++blocked;
        else if(bot.result!="Floor completed")++other;
        clears+=bot.clears;
        ticks+=bot.combatTicks;
        lost+=bot.healthLost;
        shots+=fired;
        dodges+=bot.dodges;
    }
};

int batch(const Options &opts) {
    const auto profiles=opts.players.resolve(true);
    std::vector<Results> results(profiles.size());
    const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
    const auto root=fs::absolute(opts.output)/("batch-"+std::to_string(stamp));
    fs::create_directories(root.parent_path());
    if(!fs::create_directory(root))throw std::runtime_error("Output directory already exists");
    std::cout<<"Headless autoplay, one worker at "<<opts.cpu<<"% of one core. Output "<<root<<std::endl;
    std::ofstream summary;
    summary.exceptions(std::ios::failbit|std::ios::badbit);
    summary.open(root/"summary.csv");
    summary<<"seed,encounter,from_room,to_room,ticks,shots,damage_dealt,health,outcome,trace,build,start_floor,end_floor,clears,keys_found,doors_opened,health_gained,upgrades"
           <<",coins_found,coins_spent,wallet,purchases,dynamite_found,dynamite_placed,dynamite_left"
           <<",profile,risk,behavior_seed,profile_file,combat_ticks,decisions,dodges,health_lost,crossings,active_uses,second_choices,floor_target,floors_completed,expedition_floors"<<std::endl;
    std::optional<OverrideProfile> initial;
    if(!opts.overrides.empty())initial=OverrideProfile::load(opts.overrides);
    Budget budget(opts.cpu);
    for(unsigned i=0;i<opts.runs;++i)for(size_t index=0;index<profiles.size();++index) {
        const auto &profile=profiles[index];
        const auto seed=std::to_string(opts.seed+i);
        const auto dir=profiles.size()==1?root/seed:root/seed/profile.name;
        auto game=startTrial(dir,opts.preset,initial?&*initial:nullptr,opts.seed+i);
        if(i==0 && index==0) {
            std::ofstream settings(root/"overrides.json");
            settings<<game->currentOverrides().json();
            settings.close();
            if(!settings)throw std::runtime_error("Cannot write resolved settings");
        }
        budget.rest();
        for(unsigned n=1;n<=opts.encounters;++n) {
            const auto &run=*game->run;
            const auto from=run.room+1;
            const auto floor=run.floor+1;
            const auto shots=run.stats.shots;
            const auto damage=run.stats.damageDealt;
            auto player=profile;
            player.behaviorSeed+=n-1;
            play(*game,budget,player,opts.floors);
            const auto &bot=game->pilot;
            summary<<seed<<','<<n<<','<<from<<','<<run.room+1<<','<<bot.ticks<<','<<run.stats.shots-shots
                   <<','<<run.stats.damageDealt-damage<<','<<run.player.totalHealth()<<','<<bot.result<<','
                   <<bot.file.lexically_relative(root).generic_string()<<','<<ExpeditionBuild
                   <<','<<floor<<','<<run.floor+1<<','<<bot.clears<<','<<bot.keysFound<<','<<bot.doorsOpened
                   <<','<<bot.healed<<','<<bot.upgrades<<','<<bot.coinsFound<<','<<bot.coinsSpent<<','<<run.money()
                   <<','<<bot.purchases<<','<<bot.chargesFound<<','<<bot.chargesPlaced<<','<<run.dynamite
                   <<','<<profile.name<<','<<riskName(profile.risk)<<','<<bot.profile.behaviorSeed
                   <<','<<bot.profileFile.lexically_relative(root).generic_string()<<','<<bot.combatTicks
                   <<','<<bot.decisions<<','<<bot.dodges<<','<<bot.healthLost<<','<<bot.crossings
                   <<','<<bot.activations<<','<<bot.secondChoices<<','<<bot.floorLimit<<','<<bot.floorsCompleted
                   <<','<<run.expedition.floorCount<<std::endl;
            results[index].add(bot,run.stats.shots-shots);
            std::cout<<"Seed "<<seed<<(opts.floors?" floor ":" encounter ")<<(opts.floors?unsigned(floor):n);
            if(opts.floors>1)std::cout<<" cleared "<<bot.floorsCompleted<<"/"<<bot.floorLimit<<" now on floor "<<run.floor+1;
            std::cout<<" room "<<run.room+1<<" after "<<bot.ticks
                     <<" ticks. "<<bot.result<<" ("<<profile.name<<")"<<std::endl;
            if(bot.result!="Encounter cleared")break;
        }
        budget.rest(true);
    }
    std::ofstream totals;
    totals.exceptions(std::ios::failbit|std::ios::badbit);
    totals.open(root/"comparison.csv");
    totals<<"profile,risk,attempts,floors_completed,encounters_completed,deaths,timeouts,blocked,other_stops,clears,combat_seconds,health_lost,shots,dodges,expeditions_completed\n";
    for(size_t i=0;i<profiles.size();++i) {
        const auto &row=results[i];
        totals<<profiles[i].name<<','<<riskName(profiles[i].risk)<<','<<row.attempts<<','<<row.floors<<','<<row.encounters
              <<','<<row.deaths<<','<<row.timeouts<<','<<row.blocked<<','<<row.other<<','<<row.clears
              <<','<<row.ticks/60.<<','<<row.lost<<','<<row.shots<<','<<row.dodges<<','<<row.victories<<'\n';
    }
    totals.close();
    return 0;
}
} // namespace

int runHeadless(int argc,char **argv) {
    try {
        const auto opts=parse(argc,argv);
        if(!opts.init.empty()){initExperiment(opts.init,opts.preset,opts.overrides);return 0;}
        if(!opts.resume.empty() || !opts.experiment.empty())
            return experiment(opts.experiment,opts.output,opts.cpu,opts.workers,opts.resume);
        return batch(opts);
    } catch(const std::invalid_argument &e) {
        std::cerr<<e.what()<<"\nUsage: deathward --headless [--seed N] [--runs N] [--encounters N | --autoplay-floor | --autoplay-floors 1..8|all] "
                     "[--cpu-percent 1..100] [--output DIR] [--overrides FILE] [--balance-preset FILE] "
                     "[--autoplay-profile beginner|average|expert|all|FILE] [--behavior-seed N] "
                     "[--autoplay-risk cautious|balanced|bold]\n"
                     "  deathward --headless --init-experiment NEW_DIR [--overrides FILE] [--balance-preset FILE]\n"
                     "  deathward --headless --experiment FILE [--cpu-percent N] [--output DIR] [--workers N]\n"
                     "  deathward --headless --resume-experiment DIR [--cpu-percent N] [--workers N]\n";
        return 2;
    } catch(const std::exception &e) {
        std::cerr<<"Headless autoplay failed. "<<e.what()<<'\n';
        return 1;
    }
}
} // namespace dw::autoplay
