#pragma once
#include "world/SourceHeartRockRoom.hpp"
#include "world/SourceRoomSelection.hpp"
namespace dw {
struct SecretSlot {int ordinal,x,y,type,variant,subtype;};
// Installed special-room STB7.8.0. Coordinates are content metadata, not room shape.
inline constexpr std::array<SecretSlot,12> SecretSlots{{
    {0,0,0,3000,0,0},{1,6,0,1940,0,0},{2,12,0,3000,0,0},
    {3,5,1,1940,0,0},{4,6,1,17,0,0},{5,7,1,1940,0,0},
    {6,6,2,1940,0,0},{7,4,4,5,20,0},{8,6,4,5,20,0},
    {9,8,4,5,20,0},{10,0,6,3000,0,0},{11,12,6,3000,0,0}}};
inline constexpr std::array<size_t,4> SecretWebSlots{{1,3,5,6}};
inline float secretCellSize(const RoomLayout &site){return site.sourcePropCellOverride>0?site.sourcePropCellOverride:sourceHeartCellSize(site);}
inline Vector3 secretCell(const RoomLayout &site,int x,int y){auto p=add(site.center,{(x-6)*secretCellSize(site),0,(y-3)*secretCellSize(site)});p.y=.85f;return p;}
inline Box secretPit(const RoomLayout &site,const SecretSlot &slot){const auto p=secretCell(site,slot.x,slot.y);const float h=secretCellSize(site)*.5f;return {{p.x-h,-2.4f,p.z-h},{p.x+h,0,p.z+h}};}
inline Box secretKeeperBounds(const RoomLayout &site){const auto p=secretCell(site,6,1);return {{p.x-.48f,0,p.z-.48f},{p.x+.48f,1.55f,p.z+.48f}};}
// Native player steering retains sqrt(.775); Slow adds sqrt(.75) friction.
// Preserve accepted immediate stopping, using the native steady walking ratio.
inline float sourceWebWalkingRatio(float speed=1){const float d=std::clamp(speed,0.f,2.f)*.25f+.75f;const float q=std::sqrt(.775f)*(std::sqrt(.8f)+(1-std::sqrt(.8f))*d*d),r=std::sqrt(.75f);return r*(1-q)/(1-r*q);}
inline bool secretWebContact(const RoomLayout &site,const SecretSlot &slot,Vector3 p){const auto c=secretCell(site,slot.x,slot.y);return std::max(std::abs(p.x-c.x),std::abs(p.z-c.z))<secretCellSize(site)*.525f;}
}
