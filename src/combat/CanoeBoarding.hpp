#pragma once
#include <string>

namespace dw {
class Simulation;

// The same information as the contextual E prompt. A blocked crossing
// does not disclose where the boat goes.
struct CanoeOffer {
    int route=-1, destination=-1, cost=0;
    std::string restriction;
};
CanoeOffer canoeOffer(const Simulation &s);
}
