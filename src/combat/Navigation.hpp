#pragma once
#include "world/Dungeon.hpp"

namespace dw {
class Simulation;
// Extra terrain checks for click movement, including early turns between waypoints.
bool playerWalkClear(const Arena &arena,Vector3 from,Vector3 to);
std::vector<Vector3> playerWalkPath(const Arena &arena,int room,Vector3 from,Vector3 target);
bool canExamineStory(const Simulation &run);
// A local, half-unit grid for approaches between the ordinary floor samples.
std::vector<Vector3> localRoomPath(const Arena &arena,int room,Vector3 from,Vector3 target,float radius);
}
