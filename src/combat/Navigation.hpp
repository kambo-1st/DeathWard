#pragma once
#include "world/Dungeon.hpp"

namespace dw {
class Simulation;
bool canExamineStory(const Simulation &run);
// A local, half-unit grid for approaches between the ordinary floor samples.
std::vector<Vector3> localRoomPath(const Arena &arena,int room,Vector3 from,Vector3 target,float radius);
}
