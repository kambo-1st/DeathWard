#include "combat/Simulation.hpp"
#include "world/PedestalGeometry.hpp"
#include "world/ShopCartGeometry.hpp"
#include <iostream>
#include <stdexcept>
using namespace dw;
namespace {
void check(bool value,const std::string &message) {if(!value)throw std::runtime_error(message);}
bool overlap(Box a,Box b) {return a.min.x<b.max.x&&a.max.x>b.min.x&&a.min.z<b.max.z&&a.max.z>b.min.z;}
// Use the same interaction points as Simulation::requestMove. A usable counter
// or pedestal needs a clear approach from the door and a way back out.
bool canUseFixture(const Arena &arena,const RoomLayout &room,Vector3 door) {
    constexpr float radius=pedestalGeometry::PlayerRadius;
    auto reachable=[&](Vector3 point) {
        return !arena.blocked(point,radius) && arena.sight(point,room.objective) &&
               !arena.path(door,point,radius).empty() && !arena.path(point,door,radius).empty();
    };
    if(room.kind==RoomKind::Shop) {
        for(float side:{-1.f,1.f})
            if(reachable(add(room.center,{0,0,side*(shopCartGeometry::HalfDepth+.6f)})))return true;
    } else {
        for(auto normal:pedestalGeometry::Normals)
            if(reachable(pedestalGeometry::approach(room.objective,normal,door.y)))return true;
    }
    return false;
}
void paths(Arena &arena) {
    for(const auto &room:arena.rooms) {
        const bool solid=room.kind==RoomKind::Shop || room.kind==RoomKind::Power;
        if(solid) {
            check(arena.blocked(room.objective,.48f)&&!room.passages.empty(),"solid shop or pedestal with an entrance");
        } else {
            check(!arena.blocked(room.center,.48f),"room center remains walkable");
            check(!arena.path(room.center,room.objective,.48f).empty(),"objective reachable");
        }
        for(int link:room.passages) {
            const auto &p=arena.passages[size_t(link)];const int side=p.rooms[0]==int(&room-arena.rooms.data())?0:1;
            const auto door=arena.doorApproach(link,side);
            if(solid)check(canUseFixture(arena,room,door),"shop or pedestal reachable from passage "+std::to_string(link));
            else check(!arena.path(room.objective,door,.48f).empty(),"door approach reachable");
        }
    }
    for(size_t i=0;i<arena.rooms.size();++i)for(size_t j=i+1;j<arena.rooms.size();++j)
        check(!overlap(arena.rooms[i].bounds,arena.rooms[j].bounds),"room envelopes never overlap");
    for(auto &p:arena.passages)p.locked=false;
    arena.rebuildWalls();
    for(size_t i=0;i<arena.passages.size();++i) {
        const auto &p=arena.passages[i];
        const auto from=arena.doorApproach(int(i),0),to=arena.doorApproach(int(i),1);
        const auto path=arena.path(from,to,.48f);
        check(!path.empty(),"corridor has a traversable route");
        Vector3 previous=from;
        for(auto step:path) {check(arena.clear(previous,step,.48f),"corridor route respects terrain and walls");previous=step;}
        for(size_t j=0;j<arena.rooms.size();++j)
            if(int(j)!=p.rooms[0]&&int(j)!=p.rooms[1])check(!overlap(p.floor,arena.rooms[j].bounds),"corridors do not cross unrelated rooms");
    }
}
}
int main() {
    uint64_t seed=0;
    try {
        std::set<CanyonRiverKind> riverKinds;bool road=false;
        for(auto pacing:{ExpeditionPacing::Growing,ExpeditionPacing::Classic,ExpeditionPacing::ShortCorridors,
                         ExpeditionPacing::SmallRooms,ExpeditionPacing::Compact})
            for(seed=0;seed<4;++seed)
                for(auto theme:{MissionTheme::Mine,MissionTheme::Canyon}) {
                    Simulation run(seed,1,{},theme,true,false,WitnessAccount::None,0,pacing);
                    if(pacing==ExpeditionPacing::Compact&&theme==MissionTheme::Canyon) {
                        riverKinds.insert(run.arena.canyon->riverKind);
                        road=road||!run.arena.canyon->road.empty();
                    }
                    paths(run.arena);
                    for(const auto &passage:run.arena.passages) {
                        const auto gate=sub(passage.gates[0].max,passage.gates[0].min);
                        check(std::abs(std::max(gate.x,gate.z)-8.f)<.001f,"larger rooms retain original eight-unit-wide gates/corridors");
                    }
                    const auto dims=run.expedition.dimensionsOnFloor(0);
                    for(int i=0;i<run.arena.roomCount();++i) {
                        const auto &room=run.arena.rooms[size_t(i)];
                        const auto width=sub(room.bounds.max,room.bounds.min);
                        if(dims.smallerRooms) {
                            if(room.kind==RoomKind::Boss)check(width.x>=32&&width.z>=32,"compact boss retains maneuvering room");
                            else check(width.x>=24&&width.x<=32&&width.z>=24&&width.z<=32,"larger ordinary opening rooms use 24-32 metre envelopes");
                        }
                        run.arena.sealRoom(i);
                        for(const auto &enemy:run.roomEnemies(i)) {
                            if(run.content->statue(enemy.monster)) {
                                auto bodies=std::move(run.arena.movementBodies);
                                const bool clear=!run.arena.blocked(enemy.position,enemy.radius);
                                run.arena.movementBodies=std::move(bodies);
                                check(clear,"stationary hazard spawns clear of scenery, excluding its own solid footprint");
                            } else {
                                const auto *definition=run.content->monster(enemy.monster);
                                const bool flying=definition&&definition->flying;
                                // Flying offspring may start over water or low cover. The
                                // walking mask is deliberately stricter than their own mask.
                                const bool blocked=flying?run.arena.flightBlocked(enemy.position,enemy.radius,i):
                                    run.arena.blocked(enemy.position,enemy.radius);
                                if(flying)check(enemy.position.y>=run.arena.flightHeight(enemy.position,enemy.radius)-.001f,
                                    "flying residents clear their supporting surface");
                                if(blocked)std::cerr<<"BLOCKED_RESIDENT pacing="<<int(pacing)<<" theme="<<int(theme)
                                    <<" room="<<i<<" monster="<<monsterIdText(enemy.monster)<<" position="
                                    <<enemy.position.x<<','<<enemy.position.y<<','<<enemy.position.z<<" radius="<<enemy.radius<<'\n';
                                check(!blocked,"smaller floor residents spawn clear of scenery");
                            }
                        }
                        run.arena.sealRoom(-1);
                    }
                    if(pacing==ExpeditionPacing::ShortCorridors) {
                        Arena original(seed,theme,true,false,StoryRoom::None,run.arena.roomCount(),{},run.arena.profile);
                        for(size_t i=0;i<original.rooms.size();++i) {
                            const auto &a=original.rooms[i],&b=run.arena.rooms[i];
                            check(distance(sub(a.bounds.max,a.bounds.min),sub(b.bounds.max,b.bounds.min))<.001f&&a.shape==b.shape,"corridor trial preserves room dimensions and shapes");
                            check(distance(sub(a.objective,a.center),sub(b.objective,b.center))<.001f,"corridor trial preserves relative objectives");
                        }
                    }
                }
        for(auto theme:{MissionTheme::Mine,MissionTheme::Canyon})for(float scale:{.75f,1.25f,1.5f})for(float route:{.25f,1.f,2.f}) {
            Simulation resized(1866,1,{},theme,true,false,WitnessAccount::None,0,ExpeditionPacing::Compact,defaultMechanics(),scale,7,9,route);
            check(resized.roomSizeScale==scale,"size setting reaches generation");paths(resized.arena);
            for(const auto &passage:resized.arena.passages) {
                const auto gate=sub(passage.gates[0].max,passage.gates[0].min);
                check(std::abs(std::max(gate.x,gate.z)-8.f)<.001f,"resizing never narrows corridor gates");
            }
            for(const auto &room:resized.arena.rooms)if(room.kind!=RoomKind::Boss) {
                const auto size=sub(room.bounds.max,room.bounds.min);
                const float lo=4*(theme==MissionTheme::Canyon?std::max(5.f,7*scale):float(std::max(5,int(std::lround(7*scale))))),
                            hi=4*(theme==MissionTheme::Canyon?9*scale:float(std::lround(9*scale)));
                check(size.x>=lo&&size.x<=hi&&size.z>=lo&&size.z<=hi,"chosen min/max applied before size multiplier");
            }
            check(std::abs(resized.player.walkingSpeed()-4.8f)<.001f,"room scale does not alter player pace");
        }
        for(auto theme:{MissionTheme::Mine,MissionTheme::Canyon})
            for(auto pacing:{ExpeditionPacing::Growing,ExpeditionPacing::Compact})
                for(auto routeSeed:{0ULL,1866ULL}) {
                    seed=routeSeed;
                    Simulation baseline(seed,1,{},theme,true,false,WitnessAccount::None,0,pacing);
                    float previousSpan=0;
                    for(float route:{.25f,.99f,1.f,1.01f,2.f}) {
                        Simulation changed(seed,1,{},theme,true,false,WitnessAccount::None,0,pacing,defaultMechanics(),1,0,0,route);
                        paths(changed.arena);
                        float span=0;
                        for(size_t i=0;i<changed.arena.rooms.size();++i) {
                            const auto &a=baseline.arena.rooms[i],&b=changed.arena.rooms[i];
                            check(distance(sub(a.bounds.max,a.bounds.min),sub(b.bounds.max,b.bounds.min))<.001f&&a.shape==b.shape,
                                  "route length preserves room sizes and shape selection");
                        }
                        for(const auto &p:changed.arena.passages) {
                            span+=distance(changed.arena.rooms[size_t(p.rooms[0])].center,changed.arena.rooms[size_t(p.rooms[1])].center);
                            const auto gate=sub(p.gates[0].max,p.gates[0].min);
                            check(std::abs(std::max(gate.x,gate.z)-8.f)<.001f,"route length preserves wide gates");
                        }
                        check(span>=previousSpan-.001f,"route length never reverses or switches spacing at 100 percent");
                        if(theme==MissionTheme::Canyon)check(span>previousSpan,"one-percent canyon route changes alter room separation");
                        previousSpan=span;
                    }
                }
        check(riverKinds.contains(CanyonRiverKind::Boundary)&&riverKinds.contains(CanyonRiverKind::Interior)&&road,
              "compact floors retain boundary rivers, interior rivers and dirt roads");
        for(auto pacing:{ExpeditionPacing::ShortCorridors,ExpeditionPacing::SmallRooms,ExpeditionPacing::Compact}) {
            ExpeditionPlan tutorial(42,true,WitnessAccount::None,pacing);
            Arena arena(42,MissionTheme::Canyon,true,true,StoryRoom::None,5,tutorial.dimensionsOnFloor(0));
            check(arena.roomCount()==5&&!tutorial.dimensionsOnFloor(0).smallerRooms,"tutorial retains five original room envelopes");paths(arena);
        }
        const auto compact=ExpeditionPlan(42,false,WitnessAccount::None,ExpeditionPacing::Compact).dimensionsOnFloor(0);
        Arena exhausted(42,MissionTheme::Mine,true,false,StoryRoom::None,15,compact);
        check(exhausted.roomCount()==15,"size-pair exhaustion terminates with valid repeated dimensions");paths(exhausted);
        for(auto story:{StoryRoom::SurveyCamp,StoryRoom::SplitRock,StoryRoom::RailwayCutting,StoryRoom::DryCreek}) {
            Arena arena(42,MissionTheme::Canyon,true,false,story,9,compact);
            check(!arena.storyProps.empty(),"compact story room retains landmark dressing");paths(arena);
        }
        for(bool click:{false,true}) {
            Simulation run(1,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,0,ExpeditionPacing::Growing);
            run.godMode=true;run.jumpDebug(run.finalRoom());run.clearRoomDebug();run.keys=3;
            const int link=run.arena.rooms.back().passages.front();
            const auto &p=run.arena.passages[size_t(link)];const int side=p.rooms[0]==run.room?0:1;
            const int next=p.rooms[size_t(1-side)];
            run.player.position=run.arena.doorApproach(link,side);
            run.arena.altar=run.arena.doorApproach(link,1-side);
            if(click) {Input input;input.doorTarget=std::pair{link,side};run.step(input);}
            else check(run.useDoor(link,side),"passage regression unlocks the door");
            for(int frame=0;frame<1200&&run.room!=next;++frame)run.step({});
            check(run.room==next&&!run.altarDestroyed,"explicit passage travel crosses the threshold without activating a nearby altar");
        }
        std::cout<<"PASS separate pacing trials, room/corridor collision, objectives, spawns, boss space, tutorial and size exhaustion\n";
    } catch(const std::exception &e) {std::cerr<<"FAIL seed "<<seed<<": "<<e.what()<<'\n';return 1;}
}
