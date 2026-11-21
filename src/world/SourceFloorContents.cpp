#include "world/Dungeon.hpp"
#include "world/SourceFloorPool.hpp"
#include "world/SourceRoomSelection.hpp"
#include "world/SourceHeartRockRoom.hpp"
#include "world/DungGeometry.hpp"
#include "combat/SourceRoomRewards.hpp"
#include "content/Mechanics.hpp"

namespace dw {
namespace {
Vector3 cellPoint(const RoomLayout &room,const SourceFloorSlot &slot,const SourceFloorRecord &record,float cell) {
    return add(room.center,{(slot.x-(record.width-1)*.5f)*cell,0,(slot.y-(record.height-1)*.5f)*cell});
}
bool grid(const SourceFloorSlot &s){return s.type==1000||s.type==1500;}
bool actor(const SourceFloorSlot &s){return s.type==10||s.type==14||s.type==18||s.type==249||s.type==244||s.type==1400;}
float radius(const SourceFloorSlot &s) {
    const auto *d=defaultMechanics()->monster(monsterId(s.type==1400?33:s.type,s.variant,s.subtype));
    return d?d->radius:.48f;
}
bool flying(const SourceFloorSlot &s) {
    const auto *d=defaultMechanics()->monster(monsterId(s.type,s.variant,s.subtype));
    return actor(s)&&d&&d->flying;
}
// Fit against finished canyon terrain before weighted selection. Retain source
// cells and scale the complete record uniformly. No individual slot relocation.
float fittingCell(Arena &arena,int index,const SourceFloorRecord &record) {
    const auto &room=arena.rooms[size_t(index)];const auto size=sub(room.bounds.max,room.bounds.min);
    const auto baseWalls=arena.walls;const float initial=std::min(size.x*.86f/record.width,size.z*.86f/record.height);
    float result=0;
    for(int percent=100;percent>0;--percent) {
        const float cell=initial*percent/100;
        if(cell<(record.shape==1?1.05f:.95f))break; // Retain the accepted large flying-room minimum; routes are tested below.
        arena.walls=baseWalls;bool fits=true;
        for(const auto &slot:sourceFloorSlots(record)) {
            const auto at=cellPoint(room,slot,record,cell);
            const float r=slot.type==1500?dungClearanceRadius(cell):slot.type==1000?cell*.70710678f:actor(slot)?std::max(flying(slot)?.45f:.8f,radius(slot)):.48f;
            if(arena.roomAt(at)!=index||arena.blocked(at,r)){fits=false;break;}
            for(int link:room.passages) {
                const auto &p=arena.passages[size_t(link)];const int side=p.rooms[0]==index?0:1;
                if(sphereBox(at,r,p.gates[size_t(side)])||planarDistance(at,arena.doorApproach(link,side))<r+2.5f){fits=false;break;}
            }
            if(!fits)break;
        }
        if(!fits)continue;
        for(const auto &slot:sourceFloorSlots(record))if(grid(slot)) {
            const auto at=cellPoint(room,slot,record,cell);const float half=cell*.5f;
            Box bounds{{at.x-half,0,at.z-half},{at.x+half,1.35f,at.z+half}};
            if(slot.type==1500)bounds=dungBounds(bounds);
            arena.walls.push_back(bounds);
        }
        for(const auto &slot:sourceFloorSlots(record))if(!grid(slot)) {
            const auto at=cellPoint(room,slot,record,cell);
            // Pickup pockets may require dynamite, but never intersect a solid.
            // Ordinary enemies must have a physical route to a doorway.
            const float r=actor(slot)?radius(slot):.48f;
            if(flying(slot)) {
                // Wide dung can overlap a fly's ground projection. Use the
                // established flight mask; keep player doorway routes below.
                if(arena.flightBlocked(at,r,index)||!arena.flightClear(room.entry,at,r,index)){fits=false;break;}
            } else if(arena.blocked(at,r)||(actor(slot)&&arena.path(room.entry,at,.48f).empty())){fits=false;break;}
        }
        if(fits)for(int link:room.passages) {
            const auto &p=arena.passages[size_t(link)];const int side=p.rooms[0]==index?0:1;
            if(arena.path(room.entry,arena.doorApproach(link,side),.48f).empty()){fits=false;break;}
        }
        if(fits){result=cell;break;}
    }
    arena.walls=baseWalls;return result;
}
}
void Arena::prepareSourceFloorContents(uint64_t seed) {
    std::vector<int> order;
    for(int i=1;i<roomCount()-1;++i)if(rooms[size_t(i)].wholeSourceContents)order.push_back(i);
    std::stable_sort(order.begin(),order.end(),[&](int a,int b){return rooms[size_t(a)].depth<rooms[size_t(b)].depth;});
    std::vector<float> weights;for(const auto &r:SourceFloorPool)weights.push_back(r.weight);
    for(int index:order) {
        auto &room=rooms[size_t(index)];auto query=sourceBasementFirstFloorQuery(0);
        // Shapes/dimensions describe the source contents, not the retained
        // canyon outline. Numeric filtering/weights use an any-shape query and
        // cardinal door projection; actual complete placement decides fit.
        query.shape=13;
        for(int link:room.passages) {
            const auto &p=passages[size_t(link)];const auto delta=sub(rooms[size_t(p.rooms[p.rooms[0]==index?1:0])].center,room.center);
            query.doors|=1<<(std::abs(delta.x)>std::abs(delta.z)?(delta.x<0?0:2):(delta.z<0?1:3));
        }
        std::array<float,SourceFloorPool.size()> cells{};auto compatible=weights;
        for(size_t i=0;i<SourceFloorPool.size();++i) {
            const auto &record=SourceFloorPool[i];
            // Preserve DeathWard's room roles. This bounded role/terrain mask
            // and initial descriptor seed are adaptations, not a native floor.
            if(record.combat==(room.kind==RoomKind::Combat)&&sourceRoomEligible(record,query))cells[i]=fittingCell(*this,index,record);
            if(cells[i]==0)compatible[i]=0;
        }
        Random descriptor(seed^0x57484f4c45524f4fULL^(uint64_t(index+1)*0x9e3779b97f4a7c15ULL));
        uint32_t selectionSeed=uint32_t(descriptor.next());if(!selectionSeed)selectionSeed=1;
        const int choice=sourceRoomSelect(SourceFloorPool,compatible,query,selectionSeed);
        room.heartSpawns.clear();room.chestSpawns.clear();room.coinSpawns.clear();room.keySpawns.clear();room.bombSpawns.clear();
        room.sourceRoomSelectionSeed=selectionSeed;room.sourceRoomSpawnSeed=sourceRoomDescriptorSeeds(selectionSeed).spawn;
        if(choice<0) {
            // A testing resize is never blocked and never spawns half a record
            // or an unrelated replacement encounter. Reservation stays active.
            room.kind=RoomKind::Empty;room.sourceCombatTemplate=room.sourceObstacleTemplate=room.sourceHeartTemplate=-1;
            continue;
        }
        weights[size_t(choice)]=compatible[size_t(choice)];const auto &record=SourceFloorPool[size_t(choice)];
        room.sourceHeartTemplate=room.sourceCombatTemplate=room.sourceObstacleTemplate=record.variant;
        room.sourcePropCellOverride=cells[size_t(choice)];room.kind=record.combat?RoomKind::Combat:RoomKind::Empty;
        uint32_t state=room.sourceRoomSpawnSeed;
        for(const auto &slot:sourceFloorSlots(record)) {
            sourceRoomSpawnRandom(state); // One draw for every original singleton stack, including actors/grid.
            if(slot.type!=5)continue;
            const auto at=cellPoint(room,slot,record,room.sourcePropCellOverride);
            const int subtype=slot.subtype==0?sourceOrdinaryPickup(state,slot.variant,{}).subtype:slot.subtype;
            if(slot.variant==10)room.heartSpawns.push_back({at,state,slot.x,slot.y,slot.subtype,subtype});
            else if(slot.variant==50||slot.variant==60)room.chestSpawns.push_back({at,state,slot.x,slot.y,slot.ordinal,slot.variant==60});
            else {
                RoomCoinSpawn spawn{at,state,slot.x,slot.y,slot.ordinal,slot.subtype,subtype};
                if(slot.variant==20)room.coinSpawns.push_back(spawn);
                else if(slot.variant==30)room.keySpawns.push_back(spawn);
                else if(slot.variant==40)room.bombSpawns.push_back(spawn);
            }
        }
    }
}
}
