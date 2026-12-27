#include "raylib.h"
#include "raymath.h"
#include "core/Game.hpp"
#include "platform/Assets.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/PedestalGeometry.hpp"
#include "combat/ChestGeometry.hpp"
#include <fstream>
#include <filesystem>
#include <iostream>
#include <iomanip>
#include <map>
#include <set>
#include <chrono>
using namespace dw;
namespace fs=std::filesystem;
auto setup(int seed,const fs::path& out){
 fs::create_directories(out);
 auto game=std::make_unique<Game>(out/"campaign.save");
 game->retainTrialState=true;
 game->loadBalancePreset(sourceAssetDirectory()/"gds/preset.json");
 game->rememberBalancePreset();
 game->visualSettings=loadVisualSettings(sourceAssetDirectory()/"gds/visual.cfg");
 game->seedText=std::to_string(seed);game->enableCanyonExpedition(true,std::nullopt,nullptr);
 if(!game->error.empty()||!game->run||game->run->expedition.seed!=uint64_t(seed))throw std::runtime_error("unexpected level "+game->error);
 auto &g=*game;auto &m=*g.run->arena.canyon->basin();auto &cs=g.visualSettings.creekStyles;
 if(!cs.collapsedCanyon || !cs.abandonedSettlement || cs.openVistas || cs.windExposedPlateau || g.visualSettings.backgroundCliffLift!=8 || m.crossing->relief || m.landscape.roomRelief!=0) throw std::runtime_error("wrong defaults");
 return game;
}
