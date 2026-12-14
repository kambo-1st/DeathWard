// Linux audit of newly populated rooms. These are dry generations only.
// The normal-damage replay remains the authority for fights and summons.
#include "core/Game.hpp"
#include "platform/Assets.hpp"
#include "render/Renderer.hpp"
#include <iostream>

using namespace dw;
static void inspectTracks(const Arena &arena,int seed,int depth) {
    if(!arena.rails)return;
    const auto &yard=*arena.rails;
    int points=0,overlap=0,center=0;
    float highest=0,longest=0;
    for(const auto &path:yard.paths)for(float t=0;t<=path.length();t+=.1f) {
        const auto pose=path.sample(t);
        const float gap=std::min(path.length()-t,t);
        for(float offset:{-.77f,0.f,.77f}) {
            const auto at=add(pose.position,mul({-pose.direction.z,0,pose.direction.x},offset));
            ++points;
            const float height=arena.canyon->height(at.x,at.z);
            if(gap<1.5f||height<=.05f)continue;
            ++overlap;
            if(offset==0)++center;
            highest=std::max(highest,height);
            longest=std::max(longest,gap);
        }
    }
    std::cout<<"TRACKS "<<seed<<" "<<depth<<" "<<yard.layout<<" "<<points<<" "<<overlap
             <<" "<<center<<" "<<highest<<" "<<longest<<std::endl;
}
static void survey(std::filesystem::path path,int seed) {
    if(std::filesystem::exists(path))throw std::runtime_error("Need a fresh test directory");
    Game game(path);
    game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
    game.rememberBalancePreset();
    game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
    game.seedText=std::to_string(seed);
    game.enableCanyonExpedition(false);
    auto &s=*game.run;
    EnemyModels models;
    int count=0;
    for(;;) {
        models.setCanyonPresentation(true,nullptr,s.content.get());
        if(!s.arena.isCanyonFloor())throw std::runtime_error("Expected a canyon floor");
        inspectTracks(s.arena,seed,s.floor+1);
        for(int room=0;room<s.arena.roomCount();++room) {
            for(const auto &e:s.roomEnemies(room)) {
                if(!e.alive||e.friendly)continue;
                const auto choice=models.appearance(e);
                const auto *m=s.content->monster(e.monster);
                std::cout<<"NEW\t"<<seed<<'\t'<<s.floor+1<<'\t'<<room+1<<'\t'<<e.id<<'\t'
                         <<e.monster.type<<'.'<<e.monster.variant<<'.'<<e.monster.subtype<<'\t'
                         <<(CampfireModel::supports(e)?"campfire":choice?choice->asset:"procedural")
                         <<'\t'<<(m?m->name:"component")<<"\n";
                ++count;
            }
        }
        if(s.lastFloor())break;
        s.room=s.finalRoom();s.roomClear=true;s.floorExitRequested=true;
        const int n=game.exhibition->overrides->roomsOnFloor(s.expedition,s.floor+1);
        if(!s.advanceFloor(n,game.exhibition->population()))throw std::runtime_error("descent refused");
    }
    std::cout<<"SEED "<<seed<<" "<<s.floor+1<<" "<<count<<std::endl;
}
int main(int argc,char **argv) {
    if(argc!=4)return 2;
    int failed=0;
    SetTraceLogLevel(LOG_ERROR);
    for(int seed=std::stoi(argv[2]);seed<=std::stoi(argv[3]);++seed) {
        try {
            auto dir=std::filesystem::path(argv[1])/std::to_string(seed);
            std::filesystem::create_directories(dir);
            survey(dir/"campaign.save",seed);
        } catch(const std::exception &e) {
            std::cout<<"FAIL "<<seed<<" "<<e.what()<<std::endl;
            ++failed;
        }
    }
    return failed?1:0;
}
