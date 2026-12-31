#pragma once
#include <filesystem>
#include "combat/Simulation.hpp"

namespace dw::act1 {
// Reverse search over the current public connections. Each walk uses the
// game's far door approach, including elevated approaches.
inline std::vector<int> route(const Simulation &s,int goal) {
    std::vector<int> via(s.rooms.size(),-1),queue{goal};
    for(size_t n=0;n<queue.size();++n) {
        const int here=queue[n];
        for(int link:s.arena.rooms[here].passages) {
            const auto &p=s.arena.passages[link];
            const int next=p.rooms[p.rooms[0]==here?1:0];
            if(p.locked||p.secret||next==goal||via[next]>=0)continue;
            via[next]=link;
            queue.push_back(next);
        }
    }
    return via;
}

int runCase(const std::filesystem::path &config);
} // namespace dw::act1
