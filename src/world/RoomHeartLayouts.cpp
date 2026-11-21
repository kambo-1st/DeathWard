#include "world/SourceRecordedShop.hpp"
#include "world/SourceFullFlyRoom.hpp"
#include "world/SourcePropRooms.hpp"
#include "world/Dungeon.hpp"
#include "world/DungGeometry.hpp"
#include "world/SourceRoomHeartsData.hpp"
#include "world/SourceRoomSelection.hpp"
#include "world/SourceHeartRockRoom.hpp"
#include "world/SourceHeartRockRoomData.hpp"
#include "world/SourceCombatRockRooms.hpp"
#include "world/SourceChestRockRoomData.hpp"
#include "world/SourceCoinRockRoomData.hpp"
#include "world/SourceKeyRockRoomData.hpp"
#include "world/SourceBombRockRoomData.hpp"
#include "combat/SourceRoomRewards.hpp"
#include <span>
#include <stdexcept>
namespace dw {
namespace {
Vector3 heartCell(const RoomLayout &layout,int x,int y) {
    return sourceHeartCell(layout,x,y);
}
}
void Arena::prepareRoomHeartLayouts(uint64_t seed,int mode,int propLayouts) {
    if(mode<0||mode>2)throw std::invalid_argument("Invalid room-heart layout mode");
    if((!mode&&propLayouts!=2)||profile.floor!=0||!profile.active()||theme!=MissionTheme::Canyon)return;
    // The recorded boss content is selected only for the existing opening-floor
    // Duke choice. SOURCE/PROPS and boss choice already have staged persistence.
    if(mode==1&&propLayouts==1&&profile.bossMonster==monsterId(67)) {
        auto &boss=rooms.back();
        boss.sourceCombatTemplate=boss.sourceObstacleTemplate=RecordedDukeRoom;
    }
    if(std::any_of(rooms.begin(),rooms.end(),[](const auto &r){return r.wholeSourceContents;}))return;
    std::vector<int> eligible;
    for(int i=1;i<roomCount()-1;++i) {
        const auto &layout=rooms[size_t(i)];
        if(!layout.sacrifice&&!layout.secret&&!layout.vacantServiceSite&&(layout.kind==RoomKind::Combat||layout.kind==RoomKind::Empty)&&layout.story==StoryRoom::None&&
           layout.sourceCombatTemplate<0)eligible.push_back(i);
    }
    std::stable_sort(eligible.begin(),eligible.end(),[&](int a,int b){return rooms[size_t(a)].depth<rooms[size_t(b)].depth;});
    std::vector<float> weights;weights.reserve(BasementHeartLayouts.size());
    for(const auto &source:BasementHeartLayouts)weights.push_back(source.weight);
    for(int index:eligible) {
        if(!mode)break;
        auto &layout=rooms[size_t(index)];
        Random rng(seed^0x524f4f4d48454152ULL^(uint64_t(index+1)*0x9e3779b97f4a7c15ULL));
        auto append=[&](int x,int y,int sourceSubtype,int subtype,uint32_t seed) {
            layout.heartSpawns.push_back({heartCell(layout,x,y),seed,x,y,sourceSubtype,subtype});
        };
        if(mode==2) {
            // Explicit testing override: pair coordinates from 1.215.0, fixed
            // full/half instead of source subtype0 resolution. No frequency claim.
            layout.sourceHeartTemplate=215;append(5,3,0,1,0);append(7,3,0,2,0);
        } else {
            auto query=sourceBasementFirstFloorQuery(0);
            for(int p:layout.passages) {
                const auto &passage=passages[size_t(p)];
                const int other=passage.rooms[passage.rooms[0]==index?1:0];
                const auto direction=sub(rooms[size_t(other)].center,layout.center);
                // Explicit canyon-to-source axis adapter; geometry is retained.
                const int door=std::abs(direction.x)>std::abs(direction.z)?(direction.x<0?0:2):(direction.z<0?1:3);
                query.doors|=1<<door;
            }
            uint32_t selectionSeed=uint32_t(rng.next());if(!selectionSeed)selectionSeed=1;
            const int selectedIndex=sourceRoomSelect(BasementHeartLayouts,weights,query,selectionSeed);
            if(selectedIndex<0)continue; // No compatible template: never reroll into hearts.
            const auto &selected=BasementHeartLayouts[size_t(selectedIndex)];
            const bool completeChest=selected.variant==SourceChestRockRoom&&index!=2&&index!=3&&
                std::none_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==index;});
            const bool completeGoldenChest=selected.variant==87&&index!=2&&index!=3&&
                std::none_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==index;});
            const bool completeCoins=selected.variant==SourceCoinRockRoom&&index!=2&&index!=3&&
                std::none_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==index;});
            const bool completeKeys=selected.variant==SourceKeyRockRoom&&index!=2&&index!=3&&
                std::none_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==index;});
            const bool completeBombs=selected.variant==SourceBombRockRoom&&index!=2&&index!=3&&
                std::none_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==index;});
            layout.sourceHeartTemplate=selected.variant;
            layout.sourceRoomSelectionSeed=selectionSeed;
            layout.sourceRoomSpawnSeed=sourceRoomDescriptorSeeds(selectionSeed).spawn;
            // Native Room::Init advances once for EVERY source spawn stack,
            // including omitted obstacles/enemies. Native InitSeeds derives the
            // spawn seed from the SAME seed passed to room selection, not the
            // selector's local RNG endpoint or a second independent DW draw.
            // The initial selection seed and floor order remain DW adapters.
            uint32_t spawnState=layout.sourceRoomSpawnSeed;
            int nextSlot=0;
            for(int ordinal=0;ordinal<selected.spawnCount;++ordinal) {
                const float unit=sourceRoomSpawnRandom(spawnState);
                if(completeChest&&ordinal==Basement31ChestOrdinal) {
                    const auto cell=Basement31ChestCell;
                    layout.chestSpawns.push_back({heartCell(layout,cell[0],cell[1]),spawnState,cell[0],cell[1],ordinal});
                }
                if(completeGoldenChest&&ordinal==0)layout.chestSpawns.push_back({heartCell(layout,6,3),spawnState,6,3,ordinal,true});
                if(completeCoins)for(const auto &slot:Basement30Coins)if(slot.ordinal==ordinal) {
                    const int subtype=slot.subtype==0?sourceOrdinaryPickup(spawnState,20,{}).subtype:slot.subtype;
                    layout.coinSpawns.push_back({heartCell(layout,slot.x,slot.y),spawnState,slot.x,slot.y,ordinal,slot.subtype,subtype});
                }
                if(completeKeys)for(const auto &slot:Basement214Keys)if(slot.ordinal==ordinal) {
                    const int subtype=slot.subtype==0?sourceOrdinaryPickup(spawnState,30,{}).subtype:slot.subtype;
                    layout.keySpawns.push_back({heartCell(layout,slot.x,slot.y),spawnState,slot.x,slot.y,ordinal,slot.subtype,subtype});
                }
                if(completeBombs)for(const auto &slot:Basement32Bombs)if(slot.ordinal==ordinal) {
                    const int subtype=slot.subtype==0?sourceOrdinaryPickup(spawnState,40,{}).subtype:slot.subtype;
                    layout.bombSpawns.push_back({heartCell(layout,slot.x,slot.y),spawnState,slot.x,slot.y,ordinal,slot.subtype,subtype});
                }
                if(nextSlot>=selected.slotCount)continue;
                const auto &slot=BasementHeartSlots[size_t(selected.firstSlot+nextSlot)];
                if(slot.ordinal!=ordinal)continue;
                ++nextSlot;
                const int choiceIndex=sourceRoomSpawnChoice(BasementHeartChoices,slot.firstChoice,slot.choiceCount,unit);
                if(choiceIndex<0)continue;
                const auto &choice=BasementHeartChoices[size_t(choiceIndex)];
                if(choice.type!=5||choice.variant!=10)continue;
                const uint32_t seed=spawnState;
                const int subtype=choice.subtype==0?sourceOrdinaryPickup(seed,10,{}).subtype:choice.subtype;
                // Retain unsupported outcomes in the layout for inspection;
                // only selected full/half red actors are admitted below.
                append(slot.x,slot.y,choice.subtype,subtype,seed);
            }
            if(completeGoldenChest){layout.sourceObstacleTemplate=87;layout.kind=RoomKind::Empty;}
            if(completeChest) {
                layout.sourceObstacleTemplate=SourceChestRockRoom;
                layout.kind=RoomKind::Empty;
            }
            if(completeKeys) {
                layout.sourceObstacleTemplate=SourceKeyRockRoom;
                layout.kind=RoomKind::Empty;
            }
            if(completeBombs) {
                layout.sourceObstacleTemplate=SourceBombRockRoom;
                layout.kind=RoomKind::Empty;
            }
            if(completeCoins) {
                layout.sourceObstacleTemplate=SourceCoinRockRoom;
                layout.kind=RoomKind::Empty;
            }
        }
        if(mode==1&&layout.sourceHeartTemplate==91) {
            layout.sourceObstacleTemplate=91;
            // The source record contains only rocks and pickups, no enemies.
            layout.kind=RoomKind::Empty;
        }
        if(mode==1&&sourceCombatRockRoom(layout.sourceHeartTemplate)&&index!=2&&index!=3&&
           std::none_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==index;})) {
            // Complete selected enemy/rock record. Legacy miners/altar
            // rooms and mandatory key sites retain their existing composition;
            // their selected metadata and RNG sequence are never rerolled.
            layout.sourceCombatTemplate=layout.sourceObstacleTemplate=layout.sourceHeartTemplate;
            layout.kind=RoomKind::Combat;
        }
        if(mode==1&&propLayouts&&sourcePropRoom(layout.sourceHeartTemplate)&&sourcePropRoom(layout.sourceHeartTemplate)->type==1&&index!=2&&index!=3&&
           std::none_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==index;})) {
            layout.sourceCombatTemplate=layout.sourceObstacleTemplate=layout.sourceHeartTemplate;
            layout.kind=layout.sourceHeartTemplate==26?RoomKind::Empty:RoomKind::Combat;
        }
        if(mode==2)break;
    }
    // D14a.2 bounded recorded encounter allocation. Source704 is shape5,
    // outside the13x7 native-selection pool. Do not falsify its shape or add
    // a second source selection roll. Preserve all already complete rooms.
    if(mode==1&&propLayouts!=2)for(auto it=eligible.rbegin();it!=eligible.rend();++it) {
        const int index=*it;auto &layout=rooms[size_t(index)];
        if(index==2||index==3||layout.sourceCombatTemplate>=0||layout.sourceObstacleTemplate>=0||
           !layout.heartSpawns.empty()||std::any_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==index;}))continue;
        layout.sourceHeartTemplate=layout.sourceCombatTemplate=layout.sourceObstacleTemplate=FullFlyRoomTemplate;
        layout.kind=RoomKind::Combat;
        // The fixed content layer uses its own reproducible DW descriptor seed.
        Random allocation(seed^0x46554c4c464c5900ULL^uint64_t(index));
        layout.sourceRoomSelectionSeed=uint32_t(allocation.next());
        if(!layout.sourceRoomSelectionSeed)layout.sourceRoomSelectionSeed=1;
        layout.sourceRoomSpawnSeed=sourceRoomDescriptorSeeds(layout.sourceRoomSelectionSeed).spawn;
        break;
    }
    // Source414 is shape8/26x14, outside the native13x7 selector pool.
    // Add one complete recorded arrangement to a remaining compatible site.
    // Testing resize may remove this encounter; it never truncates its roster.
    if(mode==1&&propLayouts==1)for(auto it=eligible.rbegin();it!=eligible.rend();++it) {
        const int index=*it;auto &layout=rooms[size_t(index)];
        if(layout.kind!=RoomKind::Combat||index==2||index==3||layout.sourceCombatTemplate>=0||layout.sourceObstacleTemplate>=0||
           !layout.heartSpawns.empty()||std::any_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==index;}))continue;
        const auto &source=*sourcePropRoom(414);const float cell=sourcePropCellSize(layout,source);
        if(cell<.95f)continue; // Adjacent .45-radius actors must have physical clearance.
        bool fits=true;
        for(const auto &slot:source.entries) {
            const auto at=sourcePropCell(layout,source,slot.x,slot.y);
            const float radius=slot.type==1500?dungClearanceRadius(cell):.45f;
            for(int p:layout.passages) {
                const auto &passage=passages[size_t(p)];const int side=passage.rooms[0]==index?0:1;
                if(sphereBox(at,radius,passage.gates[size_t(side)])||distance(at,doorApproach(p,side))<radius+2.5f)fits=false;
            }
        }
        if(!fits)continue;
        layout.sourceCombatTemplate=layout.sourceObstacleTemplate=414;
        layout.kind=RoomKind::Combat;
        // Keep original heart metadata/seeds until the terrain fit succeeds.
        break;
    }
    if(propLayouts==2)for(int index:eligible) {
        if(index==2||index==3||std::any_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==index;}))continue;
        auto &layout=rooms[size_t(index)];
        layout.sourceHeartTemplate=layout.sourceCombatTemplate=layout.sourceObstacleTemplate=PropReviewRoom;
        layout.kind=RoomKind::Empty;
        layout.heartSpawns.clear();layout.chestSpawns.clear();layout.coinSpawns.clear();layout.keySpawns.clear();layout.bombSpawns.clear();
        if(!layout.sourceRoomSpawnSeed)layout.sourceRoomSpawnSeed=uint32_t(seed)^uint32_t(index+1)*2654435761u;
        if(!layout.sourceRoomSpawnSeed)layout.sourceRoomSpawnSeed=1;
        break;
    }
}
bool Arena::fitRecordedPropRoom() {
    bool retained=true;
    for(int index=0;index<roomCount();++index) {
        auto &layout=rooms[size_t(index)];
        if(layout.sourceShopTemplate==0) {
            const float initial=recordedShopCellSize(layout);bool accepted=false;
            const auto originalWalls=walls;
            for(int percent=100;percent>0;--percent) {
                const float cell=initial*percent/100;if(cell<1.05f)break;
                layout.sourcePropCellOverride=cell;walls=originalWalls;bool fits=true;
                const float half=recordedShopRockHalf(layout);
                for(const auto &slot:RecordedShopSlots)if(slot.type==1000) {
                    const auto at=recordedShopCell(layout,slot.x,slot.y);
                    if(blocked(at,half+.3f)||roomAt(at)!=index){fits=false;break;}
                    for(int p:layout.passages)for(const auto &gate:passages[size_t(p)].gates)if(sphereBox(at,half+1.f,gate))fits=false;
                    if(!fits)break;
                    walls.push_back({{at.x-half,0,at.z-half},{at.x+half,1.35f,at.z+half}});
                }
                if(fits)for(int x:{5,7}) {
                    const auto at=recordedShopCell(layout,x,4);
                    if(blocked(at,.55f)||roomAt(at)!=index||path(layout.entry,at,.48f).empty()){fits=false;break;}
                }
                if(fits){accepted=true;break;}
            }
            walls=originalWalls;
            if(!accepted){layout.sourceShopTemplate=-1;layout.sourcePropCellOverride=0;retained=false;}
            continue;
        }
        const int variant=layout.sourceCombatTemplate;
        if(variant!=414&&variant!=RecordedDukeRoom)continue;
        const auto &source=*sourcePropRoom(variant);
        bool accepted=false;
        const float initial=sourcePropCellSize(layout,source);
        // Fit the complete arrangement uniformly. Native cell identities/order
        // stay unchanged; all physical bodies and doorway landings must fit.
        for(int percent=100;percent>0;--percent) {
            const float cell=initial*percent/100;if(cell<.95f)break;
            layout.sourcePropCellOverride=cell;bool fits=true;
            for(const auto &slot:source.entries) {
                const auto at=sourcePropCell(layout,source,slot.x,slot.y);
                // Duke gets a conservative2-unit terrain margin around its1.615-unit body.
                const float radius=slot.type==1500?dungClearanceRadius(cell):slot.type==1000?cell*.7071067812f:slot.type==67?2.f:.45f;
                if(roomAt(at)!=index||blocked(at,radius)){fits=false;break;}
                for(int p:layout.passages) {
                    const auto &passage=passages[size_t(p)];const int side=passage.rooms[0]==index?0:1;
                    if(sphereBox(at,radius,passage.gates[size_t(side)])||distance(at,doorApproach(p,side))<radius+2.5f)fits=false;
                }
                if(!fits)break;
            }
            if(fits&&variant==RecordedDukeRoom) {
                // Keep the retained floor exit and central reward approach free.
                for(const auto &slot:source.entries)if(slot.type>=1000) {
                    const auto at=sourcePropCell(layout,source,slot.x,slot.y);
                    const float clearance=(slot.type==1500?dungClearanceRadius(cell):cell*.7071067812f)+.8f;
                    if(planarDistance(at,layout.exit)<clearance||planarDistance(at,layout.center)<clearance)fits=false;
                }
            }
            if(!fits)continue;
            layout.sourceHeartTemplate=variant;
            Random allocation(visualSeed^(variant==RecordedDukeRoom?0x44554b45524f4f4dULL:0x4d49584544464c59ULL)^uint64_t(index));
            layout.sourceRoomSelectionSeed=uint32_t(allocation.next());
            if(!layout.sourceRoomSelectionSeed)layout.sourceRoomSelectionSeed=1;
            layout.sourceRoomSpawnSeed=sourceRoomDescriptorSeeds(layout.sourceRoomSelectionSeed).spawn;
            accepted=true;break;
        }
        if(accepted)continue;
        // Ordinary content and its original metadata/seeds remain available.
        // Caller restores the omitted procedural terrain before dressing/spawning.
        layout.sourceCombatTemplate=layout.sourceObstacleTemplate=-1;layout.sourcePropCellOverride=0;
        retained=false;
    }
    return retained;
}
void Arena::prepareSourceHeartRocks() {
    for(int index=0;index<roomCount();++index) {
        const auto &layout=rooms[size_t(index)];
        if(layout.sourceShopTemplate==0) {
            const float half=recordedShopRockHalf(layout);
            for(const auto &slot:RecordedShopSlots)if(slot.type==1000) {
                const auto at=recordedShopCell(layout,slot.x,slot.y);
                Breakable rock;rock.room=index;rock.kind=BreakableKind::CrackedRock;
                rock.sourceGridIndex=(slot.y+1)*15+slot.x+1;
                rock.id=0x535243000000ULL+uint64_t(index)*256+uint64_t(rock.sourceGridIndex);
                rock.bounds={{at.x-half,0,at.z-half},{at.x+half,1.35f,at.z+half}};
                rock.rewardPosition=at;rock.paid=true;rock.health=rock.initialHealth=1;
                rock.lootSeed=recordedShopSlotSeed(layout,slot.ordinal);breakables.push_back(rock);
            }
            rebuildWalls();continue;
        }
        if(const auto *source=sourcePropRoom(layout.sourceObstacleTemplate)) {
            const float half=sourcePropCellSize(layout,*source)*.5f;
            for(const auto &slot:source->entries)if(slot.type==1000||slot.type==1500) {
                const auto at=sourcePropCell(layout,*source,slot.x,slot.y);
                Breakable prop;prop.room=index;prop.kind=slot.type==1500?BreakableKind::Dung:BreakableKind::CrackedRock;
                prop.sourceGridIndex=(slot.y+1)*(source->width+2)+slot.x+1;
                // Large source grids need a separate namespace/stride; preserve old IDs.
                prop.id=(source->width>13?0x535244000000ULL+uint64_t(index)*512:0x535243000000ULL+uint64_t(index)*256)+uint64_t(prop.sourceGridIndex);
                prop.bounds={{at.x-half,0,at.z-half},{at.x+half,slot.type==1500?1.1f:1.35f,at.z+half}};
                if(prop.kind==BreakableKind::Dung)prop.bounds=dungBounds(prop.bounds);
                prop.rewardPosition=at;prop.paid=slot.type!=1500;
                prop.health=prop.initialHealth=slot.type==1500?4:1;
                prop.lootSeed=propSlotSeed(layout.sourceRoomSpawnSeed,slot.ordinal);
                breakables.push_back(prop);
            }
            rebuildWalls();continue;
        }
        std::span<const std::array<int,2>> rocks;
        if(layout.sourceObstacleTemplate==91)rocks=Basement91Rocks;
        else if(layout.sourceObstacleTemplate==SourceChestRockRoom)rocks=Basement31Rocks;
        else if(layout.sourceObstacleTemplate==SourceKeyRockRoom)rocks=Basement214Rocks;
        else if(layout.sourceObstacleTemplate==SourceBombRockRoom)rocks=Basement32Rocks;
        else if(layout.sourceObstacleTemplate==SourceCoinRockRoom)rocks=Basement30Rocks;
        else if(const auto *source=sourceCombatRockRoom(layout.sourceObstacleTemplate))rocks=source->rocks;
        else continue;
        const float half=sourceHeartCellSize(layout)*.5f;
        for(const auto &cell:rocks) {
            const auto at=sourceHeartCell(layout,cell[0],cell[1]);
            Breakable rock;rock.room=index;rock.kind=BreakableKind::CrackedRock;
            rock.sourceGridIndex=(cell[1]+1)*15+cell[0]+1;
            rock.id=0x535243000000ULL+uint64_t(index)*256+uint64_t(rock.sourceGridIndex);
            rock.bounds={{at.x-half,0,at.z-half},{at.x+half,1.35f,at.z+half}};
            rock.rewardPosition=at;rock.paid=true; // No unrelated custom rock-coin producer.
            breakables.push_back(rock);
        }
        rebuildWalls();
        // Mandatory DW keys are not part of this source record. Keep them on
        // an accessible floor tile outside its enclosed optional pickups.
        for(auto &key:keys)if(key.room==index&&(blocked(key.position,.48f)||path(layout.entry,key.position,.48f).empty())) {
            float best=std::numeric_limits<float>::infinity();Vector3 selected=layout.entry;
            for(const auto &tile:floorCells) {
                const Vector3 at{(tile.first+.5f)*FloorTile,.85f,(tile.second+.5f)*FloorTile};
                const float score=planarDistance(at,layout.entry);
                if(score<best&&roomAt(at)==index&&!blocked(at,.6f)&&!path(layout.entry,at,.48f).empty()) {best=score;selected=at;}
            }
            key.position=selected;
        }
    }
}
} // namespace dw
