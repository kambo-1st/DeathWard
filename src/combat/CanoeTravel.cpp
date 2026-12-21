#include "combat/Simulation.hpp"
#include "combat/CanoeBoarding.hpp"
#include "world/CanyonAppearance.hpp"

namespace dw {
namespace {
// Room contents are populated after the river survey. If a rock occupies
// the marked spot, step to a free patch on the same bank, within one stride.
Vector3 footing(const Arena &arena,const CanoeRoute::Landing &stop) {
    if(!arena.blocked(stop.shore,.48f))return stop.shore;
    for(float radius:{.4f,.8f,1.2f})for(int i=0;i<12;++i) {
        const float angle=i*Pi/6;
        const auto q=add(stop.shore,{radius*std::cos(angle),0,radius*std::sin(angle)});
        if(arena.roomAt(q)==stop.room && !arena.blocked(q,.48f) &&
           arena.canyon->height(q.x,q.z)>=CanyonTerrain::WaterLevel)return q;
    }
    return stop.shore; // Still blocked, so the prompt explains the obstruction.
}

std::string destination(const Arena &arena,int room) {
    int number=1;
    for(int i=0;i<room;++i)number+=arena.roomShownOnMap(i);
    return "ROOM "+std::to_string(number);
}

// The canoe can discover a new room. A shared passage still enforces its locks and seals.
std::string restriction(const Simulation &s,const CanoeRoute &route,int to) {
    if(!s.roomClear)return "CLEAR THE ROOM TO BOARD";
    if(s.carriedBomb() || s.player.dodge>0 || s.player.launch || s.player.pullTime>0)
        return "CANOE / WAIT TO BOARD";
    if(route.passage>=0) {
        const auto &p=s.arena.passages[route.passage];
        if(p.sealed[0] || p.sealed[1] || p.concealed())return "CANOE / PASSAGE SEALED";
        if(p.locked && !s.goldenKey && s.keys<s.keyedDoorCost)
            return "CANOE / NEED "+std::to_string(s.keyedDoorCost)+(s.keyedDoorCost==1?" KEY":" KEYS");
    }
    const auto &landing=route.stops[to];
    const auto shore=footing(s.arena,landing);
    if(s.arena.blocked(shore,.48f) || s.arena.roomAt(shore)!=landing.room)
        return "CANOE / LANDING BLOCKED";
    return {};
}
int nearestCanoe(const Simulation &s) {
    const auto &arena=s.arena;
    if(!arena.isCanyonFloor() || s.canoeTrip || s.dead || s.finished)return -1;
    const auto &routes=arena.canyon->basin()->canoes;
    float nearest=2.3f;
    int index=-1;
    for(size_t i=0;i<routes.size();++i) {
        const int from=routes[i].side(s.room);
        if(from<0)continue;
        const auto &stop=routes[i].stops[from];
        if(distance(s.player.position,stop.shore)>nearest+1.2f)continue;
        const auto shore=footing(arena,stop);
        const float d=distance(s.player.position,shore);
        if(d<=nearest && arena.clear(s.player.position,shore,.48f)) {
            nearest=d;
            index=int(i);
        }
    }
    return index;
}
}

int Simulation::nearbyCanoe() const { return nearestCanoe(*this); }

CanoeOffer canoeOffer(const Simulation &s) {
    CanoeOffer offer;
    offer.route=nearestCanoe(s);
    if(offer.route<0)return offer;
    const auto &route=s.arena.canyon->basin()->canoes[offer.route];
    const int to=1-route.side(s.room);
    offer.restriction=restriction(s,route,to);
    if(offer.restriction.empty()) {
        offer.destination=route.stops[to].room;
        if(route.passage>=0 && s.arena.passages[route.passage].locked && !s.goldenKey)
            offer.cost=s.keyedDoorCost;
    }
    return offer;
}

std::string Simulation::canoePrompt() const {
    if(canoeTrip) {
        const auto &route=arena.canyon->basin()->canoes[canoeTrip->route];
        return "ON THE RIVER / "+destination(arena,route.stops[1-canoeTrip->from].room);
    }
    const auto offer=canoeOffer(*this);
    if(offer.route<0)return {};
    if(!offer.restriction.empty())return offer.restriction;
    auto prompt="E / CANOE TO "+destination(arena,offer.destination);
    if(offer.cost)prompt+=" / "+std::to_string(offer.cost)+(offer.cost==1?" KEY":" KEYS");
    return prompt;
}

bool Simulation::boardCanoe() {
    const int index=nearbyCanoe();
    if(index<0)return false;
    const auto &route=arena.canyon->basin()->canoes[index];
    const int from=route.side(room);
    if(!restriction(*this,route,1-from).empty())return true;
    if(route.passage>=0 && arena.passages[route.passage].locked) {
        if(keyedDoorCost<0 || keyedDoorCost>5)return true;
        if(!goldenKey)keys-=keyedDoorCost;
        arena.passages[route.passage].locked=false;
        arena.rebuildWalls();
        audioCues.push(AudioCueKind::Door,player.position);
    }
    cancelMove();
    if(nativePlayerMovement)nativePlayerMovement->reset();
    player.velocity={};
    player.shootPose=0;
    canoeTrip=CanoeTrip{index,from,0,player.position};
    checkpointNeeded=true;
    return true;
}

bool Simulation::validCanoeTrip() const {
    if(!canoeTrip)return true;
    const auto &trip=*canoeTrip;
    if(!arena.isCanyonFloor() || size_t(trip.route)>=arena.canyon->basin()->canoes.size())return false;
    const auto &route=arena.canyon->basin()->canoes[trip.route];
    return (trip.from==0 || trip.from==1) && route.side(room)==trip.from && roomClear &&
           trip.elapsed>=0 && trip.elapsed<route.duration() &&
           distance(trip.departure,footing(arena,route.stops[trip.from]))<=2.3f &&
           (route.passage<0 || arena.passages[route.passage].open());
}

void Simulation::advanceCanoe(float dt) {
    // A single room transition. Do not feed deep-water positions through
    // normal walking, door triggers, combat, or pickup collection midstream.
    auto &trip=*canoeTrip;
    const auto &route=arena.canyon->basin()->canoes[trip.route];
    const auto &landing=route.stops[1-trip.from];
    trip.elapsed+=dt;
    stats.duration+=dt;
    const auto pose=route.pose(trip.from,trip.elapsed);
    const auto aboard=add(pose.position,{0,1.02f,0});
    player.facing=pose.forward;
    player.position=aboard;
    const float remaining=route.duration()-trip.elapsed;
    if(remaining<=0) {
        player.position=footing(arena,landing);
        player.facing=unit(horizontal(sub(arena.rooms[landing.room].center,player.position)));
        player.aim=add(player.position,player.facing);
        cancelMove();
        enterRoom(landing.room);
        return;
    }
    const float transfer=std::min(trip.elapsed,remaining)/CanoeRoute::BoardTime;
    if(transfer<1) {
        const auto bank=trip.elapsed<remaining?trip.departure:footing(arena,landing);
        player.position=add(bank,mul(sub(aboard,bank),transfer));
        player.position.y+=.36f*std::sin(Pi*transfer);
    }
    player.aim=add(player.position,pose.forward);
}
}
