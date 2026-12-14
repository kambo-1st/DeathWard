// Standalone survey against the same game and object files as the replay tests.
#include "core/Game.hpp"
#include "platform/Assets.hpp"
#include <iostream>

using namespace dw;

static bool inspect(Arena &arena,int seed,const RailLayout &layout) {
    arena.profile.bossRails=std::make_shared<RailLayout>(layout);
    arena.prepareRailArena();
    const auto &yard=*arena.rails;
    const auto bounds=arena.rooms.back().bounds;
    float scale=(yard.bounds.max.x-yard.bounds.min.x)/(bounds.max.x-bounds.min.x);
    int raised=0,samples=0;
    for(const auto &path:yard.paths)for(float t=1.5f;t<=path.length()-1.5f;t+=.05f) {
        const auto pose=path.sample(t);
        const Vector3 side{-pose.direction.z,0,pose.direction.x};
        for(float offset:{-.77f,-.55f,-.275f,0.f,.275f,.55f,.77f}) {
            const auto p=add(pose.position,mul(side,offset));
            ++samples;
            if(arena.canyon->height(p.x,p.z)>.05f)++raised;
        }
    }
    std::cout<<"LAYOUT "<<seed<<" "<<layout.key<<" "<<layout.halfTurns<<" "<<scale<<" "
             <<yard.paths.size()<<" "<<samples<<" "<<raised<<std::endl;
    return raised==0&&samples>0&&yard.paths.size()==layout.routes.size();
}

int main(int argc,char **argv) {
    if(argc!=2)return 2;
    SetTraceLogLevel(LOG_ERROR);
    int failures=0;
    for(auto [seed,floor]:std::array<std::pair<int,int>,6>{{{10,3},{19,3},{38,3},{44,4},{57,3},{58,4}}}) {
        const auto path=std::filesystem::path(argv[1])/(std::to_string(seed)+".save");
        if(std::filesystem::exists(path))throw std::runtime_error("Need a fresh test directory");
        Game game(path);
        game.loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
        game.rememberBalancePreset();
        game.visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        game.seedText=std::to_string(seed);
        game.enableCanyonExpedition(false);
        auto &s=*game.run;
        while(s.floor+1<floor) {
            s.room=s.finalRoom();s.roomClear=true;s.floorExitRequested=true;
            const int count=game.exhibition->overrides->roomsOnFloor(s.expedition,s.floor+1);
            if(!s.advanceFloor(count,game.exhibition->population()))throw std::runtime_error("descent failed");
        }
        if(!s.arena.isCanyonFloor()||!s.arena.rails)throw std::runtime_error("expected a rail yard");
        for(const auto &[key,layout]:s.content->railLayouts()) {
            for(int turn:{0,1}) {
                auto copy=s.arena;
                if(!inspect(copy,seed,turn?layout.reversed():layout))++failures;
            }
        }
    }
    std::cout<<"FAILURES "<<failures<<std::endl;
    return failures?1:0;
}
