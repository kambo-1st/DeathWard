#include "core/Game.hpp"
#include <iostream>
int main(int argc,char **argv){try{
 if(argc!=2)throw std::runtime_error("Expected isolated save path");
 SetTraceLogLevel(LOG_WARNING);SetConfigFlags(FLAG_WINDOW_HIDDEN);InitWindow(1440,900,"Preparing boss playtest");
 dw::Game g(argv[1]);g.seedText="42";g.reviewRoomIndex=8;
 g.visualSettings=dw::loadVisualSettings("/home/kambo/.local/share/deathward/visual.cfg");
 g.nextBalancePreset=dw::BalancePreset::load("/home/kambo/.local/share/deathward/reviews/first-floor-d02/campaign.save.balance/export.json",dw::defaultMechanics()->fingerprint());
 g.launch(true);
 if(!g.run||!g.error.empty())throw std::runtime_error(g.error);
 if(g.run->room!=g.run->finalRoom()||!g.run->boss()||!g.run->boss()->monstro||g.run->player.hp!=6||g.run->godMode||g.cameraZoomPercent()!=165)throw std::runtime_error("Unexpected playtest setup");
 g.paused=true;g.close();
 std::cout<<"READY seed=42 floor="<<g.run->floor+1<<" room="<<g.run->room+1<<" boss=Monstro health=6 god=0 zoom=165 vegetation="<<g.visualSettings.vegetation<<" helpers="<<g.visualSettings.visualHelpers<<std::endl;
 CloseWindow();return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}}
