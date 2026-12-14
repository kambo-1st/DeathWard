#pragma once
#include "combat/Simulation.hpp"
#include "world/CanyonCrossing.hpp"
#include <queue>

namespace canyonTest {
using namespace dw;
// Walk the open network before spending keys. The chute is a directed edge.
inline int nextLink(const Simulation &s,bool locked) {
    std::queue<int> queue;
    std::vector<int> via(s.rooms.size(),-1);
    via[s.room]=-2;queue.push(s.room);
    while(!queue.empty()) {
        const auto room=queue.front();queue.pop();
        for(int i:s.arena.rooms[room].passages) {
            const auto &p=s.arena.passages[i];
            if(p.secret || (!locked&&p.locked) || !CanyonCrossing::permits(i,room))continue;
            int next=p.rooms[p.rooms[0]==room?1:0];
            if(via[next]!=-1)continue;
            via[next]=room==s.room?i:via[room];
            if(next!=s.finalRoom()&&!s.rooms[next].visited)return via[next];
            queue.push(next);
        }
    }
    if(!locked)for(size_t i=0;i<s.rooms.size();++i)
        if(!s.arena.rooms[i].secret&&int(i)!=s.finalRoom()&&!s.rooms[i].visited)return -1;
    return via[s.finalRoom()];
}

}
