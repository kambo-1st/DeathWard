#pragma once
#include "platform/Assets.hpp"
#include <charconv>
#include <fstream>
#include <stdexcept>
#include <string>

namespace dw {
struct ExhibitionConfig { std::string seed; int enemyCopies=2; };
inline ExhibitionConfig exhibitionConfig() {
    std::ifstream file(sourceAssetDirectory()/"gds/demo.cfg");
    std::string magic,seed;int version=0,copies=2;uint64_t value=0;
    if(!(file>>magic>>version>>seed)||magic!="ROUGHSHOD_GDS"||version!=2)
        throw std::runtime_error("Missing or invalid GDS demo configuration");
    const auto parsed=std::from_chars(seed.data(),seed.data()+seed.size(),value);
    if(parsed.ec!=std::errc{}||parsed.ptr!=seed.data()+seed.size())
        throw std::runtime_error("GDS seed must be an unsigned whole number");
    if(!(file>>copies)||copies<1||copies>4)
        throw std::runtime_error("GDS enemy copies must be between 1 and 4");
    file>>std::ws;
    if(!file.eof())throw std::runtime_error("Unexpected GDS configuration data");
    return {seed,copies};
}
inline std::string exhibitionSeed() { return exhibitionConfig().seed; }
inline float exhibitionAttractDelay() {
    std::ifstream file(sourceAssetDirectory()/"gds/attract.cfg");
    if(!file)return 60;
    std::string magic;int version=0,seconds=0;
    if(!(file>>magic>>version>>seconds)||magic!="ROUGHSHOD_ATTRACT"||version!=1||seconds<0||seconds>3600)
        throw std::runtime_error("Invalid GDS attract configuration (0 disables; 1-3600 seconds)");
    file>>std::ws;
    if(!file.eof())throw std::runtime_error("Unexpected GDS attract configuration data");
    return float(seconds);
}
}
