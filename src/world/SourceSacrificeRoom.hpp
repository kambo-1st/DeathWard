#pragma once
#include "world/SourceSecretRoom.hpp"
namespace dw {
// Installed special-room STB13.7.0, original singleton order. These are content
// coordinates only: the retained canyon shape and connections are not replaced.
inline constexpr std::array<SecretSlot,9> SacrificeSlots{{
    {0,0,0,4500,1,0},{1,1,0,1002,0,0},{2,0,1,1002,0,0},
    {3,11,1,1000,0,0},{4,6,3,1930,0,0},{5,1,5,1940,0,0},
    {6,12,5,1002,0,0},{7,11,6,1002,0,0},{8,12,6,1300,0,0}}};
inline constexpr auto SacrificeWebSlot=SacrificeSlots[5];
// Uniform source positions, including the independently triggered yellow plate.
inline Box sacrificeRockBounds(const RoomLayout &site,int x=11,int y=1) {
    const auto p=secretCell(site,x,y);const auto h=secretCellSize(site)*.5f;
    return {{p.x-h,0,p.z-h},{p.x+h,1.35f,p.z+h}};
}
}
