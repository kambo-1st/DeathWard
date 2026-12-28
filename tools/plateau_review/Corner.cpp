#include "core/Game.hpp"
#include "platform/Assets.hpp"
#include "world/plateau/Surface.hpp"
#include <iostream>
using namespace dw;
namespace fs=std::filesystem;
int main(int argc,char** argv){
    if(argc!=3)return 1;
    auto save=fs::absolute(argv[1])/"campaign.save";
    if(fs::exists(save))return 2;
    fs::create_directories(save.parent_path());
    const Vector3 feet{-54.296f,.863654f,5.90835f};
    const auto preset=OverrideProfile::load(fs::absolute(argv[2]));
    for(int pass=0;pass<2;++pass){
        auto game=std::make_unique<Game>(save);
        game->retainTrialState=true;
        game->developerMap=true;
        game->seedText="9";
        game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
        if(bool(game->run)!=bool(pass))throw std::runtime_error("Checkpoint "+game->error);
        game->enableCanyonExpedition(true,std::nullopt,pass?nullptr:&preset);
        auto& s=*game->run;
        auto& a=s.arena;
        auto* routes=highRoutes::get(a);
        if(!routes||routes->links.size()!=1||!routes->lifted(1))return 3;
        if(!pass){
            s.jumpDebug(5,false);
            if(!s.roomClear)s.clearRoomDebug();
            s.player.position=feet;
            s.player.position.y=routes->ground(feet)+.85f;
            s.player.velocity={};
            game->updateCamera(1);
        }
        auto p=s.player.position;
        std::cout<<(pass?"Resumed":"Started")<<" seed "<<s.expedition.seed<<" at "<<p.x<<" "<<p.y<<" "<<p.z<<" blocked "<<a.blocked(p,.48f)<<"\n";
        if(s.expedition.seed!=9||distance(p,feet)>.01f||a.blocked(p,.48f))return 4;
        if(!pass)game->close();
    }
}
