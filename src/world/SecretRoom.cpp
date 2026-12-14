#include "world/SourceSecretRoom.hpp"
#include "world/CanyonSurvey.hpp"
#include "world/SourceSacrificeRoom.hpp"
#include "combat/SourceRoomRewards.hpp"
namespace dw {
void Arena::prepareSecretContents() {
    auto &site=rooms.at(size_t(secretRoom));
    const float initial=sourceHeartCellSize(site);
    const int link=site.passages.front(),side=passages[size_t(link)].rooms[0]==secretRoom?0:1;
    const auto landing=doorApproach(link,side);
    // Entire arrangement fits as one unit. A rejected candidate leaves accepted
    // access alone; it cannot move a pit/coin independently or block testing resize.
    for(int percent=100;percent>0;--percent) {
        const float cell=initial*percent/100;if(cell<1.1f)break;
        site.sourcePropCellOverride=cell;bool fits=true;
        for(const auto &slot:SecretSlots) {
            const auto p=secretCell(site,slot.x,slot.y);
            const float r=slot.type==3000?cell*.707107f+.25f:slot.type==17?.8f:.5f;
            if(roomAt(p)!=secretRoom||blocked(p,r)){fits=false;break;}
            if((slot.type==3000||slot.type==17)&&planarDistance(p,landing)<r+1.3f){fits=false;break;}
        }
        if(!fits)continue;
        site.sourceSecretTemplate=8;
        for(const auto &slot:SecretSlots)if(slot.type==3000)secretPits.push_back(secretPit(site,slot));
        // Entry and all three pickup cells must remain reachable with the keeper
        // and all four pits present, using the actual finished terrain/navigation.
        for(int x:{4,6,8})if(path(landing,secretCell(site,x,4),.48f).empty())fits=false;
        if(!fits){secretPits.clear();site.sourceSecretTemplate=-1;continue;}
        // Bounded recorded-content allocation with a DW descriptor seed. This is
        // not the captured floor's native selection order or its fixed RNG seed.
        Random rng(visualSeed^0x5345435245543038ULL^uint64_t(secretRoom));
        site.sourceRoomSelectionSeed=uint32_t(rng.next());if(!site.sourceRoomSelectionSeed)site.sourceRoomSelectionSeed=1;
        site.sourceRoomSpawnSeed=sourceRoomDescriptorSeeds(site.sourceRoomSelectionSeed).spawn;
        auto state=site.sourceRoomSpawnSeed;
        for(const auto &slot:SecretSlots) {
            sourceRoomSpawnRandom(state); // Includes every grid and keeper slot.
            if(slot.type!=5)continue;
            const auto resolved=sourceOrdinaryPickup(state,20);
            site.coinSpawns.push_back({secretCell(site,slot.x,slot.y),state,slot.x,slot.y,slot.ordinal,0,resolved.subtype});
        }
        return;
    }
    site.sourceSecretTemplate=-1;site.sourcePropCellOverride=0;
}
}

namespace dw {
void Arena::prepareSuperSecretMachine() {
    auto &site=rooms.at(size_t(superSecretRoom));
    const float initial=sourceHeartCellSize(site);
    const int link=site.passages.front(),side=passages[size_t(link)].rooms[0]==superSecretRoom?0:1;
    const auto landing=doorApproach(link,side);
    // Recorded8.14.20: beggar6.4 at(4,3), blood machine6.2 at(8,3).
    // Both original positions and singleton RNG steps share one content fit.
    for(int percent=100;percent>0;--percent) {
        const float cell=initial*percent/100;if(cell<1.1f)break;
        site.sourcePropCellOverride=cell;bool fits=true;
        for(const int x:{4,8}) {
            const auto at=secretCell(site,x,3);
            if(roomAt(at)!=superSecretRoom||blocked(at,1.15f)||planarDistance(at,landing)<2.5f)fits=false;
            for(const auto &gate:passages[size_t(link)].gates)if(sphereBox(at,2.2f,gate))fits=false;
            if(path(landing,at,.48f).empty())fits=false;
        }
        if(!fits)continue;
        Random rng(visualSeed^0x5355504552303134ULL^uint64_t(superSecretRoom));
        site.sourceRoomSelectionSeed=uint32_t(rng.next());if(!site.sourceRoomSelectionSeed)site.sourceRoomSelectionSeed=1;
        site.sourceRoomSpawnSeed=sourceRoomDescriptorSeeds(site.sourceRoomSelectionSeed).spawn;
        auto state=site.sourceRoomSpawnSeed;
        sourceRoomSpawnRandom(state); // Ordinal0 coin beggar.
        site.coinBeggarSpawn=RoomMachineSpawn{secretCell(site,4,3),state,4,3,0};
        sourceRoomSpawnRandom(state); // Ordinal1 blood machine.
        site.bloodMachineSpawn=RoomMachineSpawn{secretCell(site,8,3),state,8,3,1};
        return;
    }
    site.sourcePropCellOverride=0; // Access-only omission, never block resizing.
}
}

namespace dw {
Box Arena::surfaceMapBounds() const {
    if(secretRoom<0&&superSecretRoom<0)return bounds;
    Box result=rooms.front().bounds;
    for(const auto &site:rooms)if(!site.secret) {
        result.min.x=std::min(result.min.x,site.bounds.min.x);result.min.z=std::min(result.min.z,site.bounds.min.z);
        result.max.x=std::max(result.max.x,site.bounds.max.x);result.max.z=std::max(result.max.z,site.bounds.max.z);
    }
    return result;
}
void Arena::detachSecretRooms() {
    const auto surface=surfaceMapBounds();
    float pocketOffset=110;
    for(const auto &site:rooms)if(site.secret)pocketOffset=std::max(pocketOffset,(site.bounds.max.z-site.bounds.min.z)*.5f+80);
    for(int index:{secretRoom,superSecretRoom})if(index>=0) {
        auto &site=rooms[size_t(index)];
        const int link=site.passages.front();auto &portal=passages[size_t(link)];
        const int insideSide=portal.rooms[0]==index?0:1,outside=1-insideSide;
        auto &oldLinks=rooms[size_t(portal.rooms[size_t(outside)])].passages;
        std::erase(oldLinks,link);
        std::vector<int> hosts;
        for(int i=0;i<roomCount();++i)if(!(isCanyonFloor()&&rooms[size_t(i)].center.y>2.85f)&&!rooms[size_t(i)].secret&&rooms[size_t(i)].kind!=RoomKind::Boss&&
            (rooms[size_t(i)].kind==RoomKind::Combat||rooms[size_t(i)].kind==RoomKind::Empty))hosts.push_back(i);
        Random choose(visualSeed^0x4d494e45484f5354ULL^uint64_t(index));
        const int host=hosts.at(choose.bounded(uint32_t(hosts.size())));
        portal.rooms[size_t(outside)]=host;rooms[size_t(host)].passages.push_back(link);
        // A tall floor can show far beyond its eastmost clearing on the
        // terrain export. Keep the whole mine pocket outside that frame.
        float pocketX=surface.max.x+220;
        if(isCanyonFloor()) {
            const CanyonSurvey survey(*this);
            const float edge=survey.camera.target.x+survey.width*.5f;
            const float half=(site.bounds.max.x-site.bounds.min.x)*.5f;
            pocketX=std::max(surface.max.x+60,edge+half+20);
        }
        const Vector3 wanted{std::ceil(pocketX/10)*10,.85f,
            std::floor((surface.min.z+surface.max.z)/20)*10+(site.superSecret?pocketOffset:-pocketOffset)};
        const auto shift=sub(wanted,site.center);
        auto moveBox=[&](Box &box){box.min=add(box.min,shift);box.max=add(box.max,shift);};
        moveBox(site.bounds);for(auto &box:site.floors)moveBox(box);for(auto &box:site.obstacles)moveBox(box);
        site.center=wanted;site.objective=add(site.objective,shift);site.reward=add(site.reward,shift);site.bossSpawn=add(site.bossSpawn,shift);
        site.entry=site.exit=site.center;
        portal.from=rooms[size_t(portal.rooms[0])].center;portal.to=rooms[size_t(portal.rooms[1])].center;
        portal.floor={portal.from,portal.from};portal.gates={};portal.sealed={};
        bounds.min.x=std::min(bounds.min.x,site.bounds.min.x);bounds.min.z=std::min(bounds.min.z,site.bounds.min.z);
        bounds.max.x=std::max(bounds.max.x,site.bounds.max.x);bounds.max.z=std::max(bounds.max.z,site.bounds.max.z);
    }
}
void Arena::prepareMinePortals() {
    for(size_t link=0;link<passages.size();++link) {
        auto &portal=passages[link];if(!portal.secret)continue;
        bool ready=true;
        for(int side=0;side<2;++side) {
            const int index=portal.rooms[size_t(side)];const auto &site=rooms[size_t(index)];
            struct Site {Vector3 at,facing;float fit;};
            std::vector<Site> candidates;
            for(auto [x,z]:floorCells) {
                const Vector3 floor{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
                if(!canyon||roomAt(floor)!=index||blocked(floor,.6f)||planarDistance(floor,site.center)<5)continue;
                // Fit to the actual ground/cliff contour, not an empty floor tile.
                // The visible cliff retains this same contour. Timber straddles
                // it; only the approach needs a player's full clearance.
                auto facing=unit(sub(site.center,floor));
                auto edge=[&](Vector3 start,Vector3 inward)->std::optional<Vector3>{
                    if(canyon->height(start.x,start.z)>CanyonTerrain::WalkableHeight)return {};
                    float low=0,high=0;
                    for(high=.2f;high<=8;high+=.2f) {
                        const auto p=add(start,mul(inward,-high));
                        if(canyon->height(p.x,p.z)>CanyonTerrain::WalkableHeight)break;
                        low=high;
                    }
                    if(high>8)return {};
                    for(int i=0;i<12;++i) {
                        const float mid=(low+high)*.5f;const auto p=add(start,mul(inward,-mid));
                        if(canyon->height(p.x,p.z)>CanyonTerrain::WalkableHeight)high=mid;else low=mid;
                    }
                    return add(start,mul(inward,-low));
                };
                auto contour=edge(floor,facing);if(!contour)continue;
                // Align with the local wall instead of pointing the frame at the
                // room centre. Reject sharp corners that cannot seat both posts.
                for(int pass=0;pass<2;++pass) {
                    const Vector3 right{facing.z,0,-facing.x};
                    const auto front=add(*contour,mul(facing,2));
                    const auto left=edge(add(front,mul(right,-1.15f)),facing),rightEdge=edge(add(front,mul(right,1.15f)),facing);
                    if(!left||!rightEdge)break;
                    const auto tangent=unit(sub(*rightEdge,*left));
                    auto normal=Vector3{-tangent.z,0,tangent.x};if(dot(normal,facing)<0)normal=mul(normal,-1);
                    facing=normal;contour=edge(front,facing);if(!contour)break;
                }
                if(!contour)continue;
                const Vector3 right{facing.z,0,-facing.x};
                float nearest=-1000,farthest=1000;bool fits=true;
                for(float offset:{-1.25f,-.65f,0.f,.65f,1.25f}) {
                    const auto hit=edge(add(add(*contour,mul(right,offset)),mul(facing,2)),facing);
                    if(!hit){fits=false;break;}
                    const float d=dot(sub(*hit,*contour),facing);nearest=std::max(nearest,d);farthest=std::min(farthest,d);
                }
                if(!fits||nearest-farthest>.32f)continue;
                const auto at=add(*contour,mul(facing,nearest+.10f));
                const auto behind=add(at,mul(facing,-1));
                if(canyon->height(behind.x,behind.z,true)<=CanyonTerrain::WalkableHeight)continue; // Boundary cliff, not loose cover.
                if(at.x<site.bounds.min.x||at.x>site.bounds.max.x||at.z<site.bounds.min.z||at.z>site.bounds.max.z||reservedSupplyCache(at,3))continue;
                if(planarDistance(at,site.center)<5||planarDistance(at,site.objective)<3.5f)continue;
                if(std::any_of(keys.begin(),keys.end(),[&](const auto &k){return k.room==index&&planarDistance(k.position,at)<4;}))continue;
                bool occupied=false;
                auto pickups=[&](const auto &list){for(const auto &p:list)if(planarDistance(at,p.preferred)<4)occupied=true;};
                pickups(site.heartSpawns);pickups(site.coinSpawns);pickups(site.chestSpawns);pickups(site.keySpawns);pickups(site.bombSpawns);
                for(int other:site.passages)if(other!=int(link)) {
                    const auto &p=passages[size_t(other)];
                    if(p.secret&&!p.portalReady)continue;
                    const int end=p.rooms[0]==index?0:1;
                    if(planarDistance(at,doorPosition(other,end))<6)occupied=true;
                }
                if(occupied)continue;
                const auto approach=add(at,mul(facing,2.4f));
                if(blocked(approach,.6f)||path(site.center,approach,.48f).empty())continue;
                if(std::any_of(candidates.begin(),candidates.end(),[&](const Site &p){return planarDistance(p.at,at)<1;}))continue;
                candidates.push_back({at,facing,nearest-farthest});
            }
            if(candidates.empty()){ready=false;break;}
            // Prefer a continuous cliff face; the exact bomb spot stays seeded.
            std::stable_sort(candidates.begin(),candidates.end(),[](const Site &a,const Site &b){return a.fit<b.fit;});
            candidates.resize(std::min(candidates.size(),size_t(12)));
            Random choose(visualSeed^0x4d494e4553504f54ULL^(uint64_t(link)*2+uint64_t(side)));
            const auto selected=candidates[choose.bounded(uint32_t(candidates.size()))];const auto at=selected.at;
            (side==0?portal.from:portal.to)=at;
            portal.mineFacing[size_t(side)]=selected.facing;
            portal.gates[size_t(side)]={{at.x-.55f,0,at.z-.55f},{at.x+.55f,1,at.z+.55f}};
        }
        portal.portalReady=ready;
    }
}
}

namespace dw {
void Arena::prepareSacrificeAccess() {
    for(int i=1;i<roomCount()-1;++i) {
        auto &site=rooms[size_t(i)];
        if(site.secret||site.kind!=RoomKind::Empty||site.story!=StoryRoom::None||site.passages.empty()||
           std::any_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==i;}))continue;
        if(std::any_of(site.passages.begin(),site.passages.end(),[&](int link){return passages[size_t(link)].locked;}))continue;
        sacrificeRoom=i;site.sacrifice=true;
        Random rng(visualSeed^0x5341435249464943ULL^uint64_t(i));
        site.sacrificeSeed=uint32_t(rng.next());if(!site.sacrificeSeed)site.sacrificeSeed=1;
        // Explicit DW grid-seed adapter. Never claim the recorded native seed/floor order.
        return;
    }
}
void Arena::prepareSacrificeContents() {
    auto &site=rooms.at(size_t(sacrificeRoom));
    const float initial=sourceHeartCellSize(site);
    const auto before=breakables.size();
    for(int percent=100;percent>0;--percent) {
        const float cell=initial*percent/100;if(cell<1.1f)break;
        site.sourcePropCellOverride=cell;bool fits=true;
        // Reserve one uniform placement for ALL original slots, including the
        // behavior dependencies not enabled yet. Never scatter individual props
        // onto arbitrary reachable cells to make a rejected layout appear to fit.
        for(const auto &slot:SacrificeSlots) {
            const auto p=secretCell(site,slot.x,slot.y);
            const float radius=slot.type==1930?2.2f:cell*.707107f+.15f;
            if(roomAt(p)!=sacrificeRoom||blocked(p,radius)){fits=false;break;}
            for(int link:site.passages) {
                const int side=passages[size_t(link)].rooms[0]==sacrificeRoom?0:1;
                if(planarDistance(p,doorApproach(link,side))<radius+1.2f||sphereBox(p,radius+1.2f,passages[size_t(link)].gates[size_t(side)]))fits=false;
            }
        }
        if(!fits)continue;
        Random rng(visualSeed^0x534143524f4f4d37ULL^uint64_t(sacrificeRoom));
        const auto selection=uint32_t(rng.next());
        auto state=sourceRoomDescriptorSeeds(selection?selection:1).spawn;
        const auto spawn=state;
        for(const auto &slot:SacrificeSlots) {
            sourceRoomSpawnRandom(state); // Preserve ordinal even for deferred slots.
            if(slot.type!=1000&&slot.type!=1002&&slot.type!=1300)continue;
            Breakable rock;rock.room=sacrificeRoom;
            rock.kind=slot.type==1000?BreakableKind::CrackedRock:slot.type==1002?BreakableKind::BasementAltRock:BreakableKind::SourceTnt;
            if(slot.type==1300)rock.health=rock.initialHealth=4;
            rock.sourceGridIndex=(slot.y+1)*15+slot.x+1;
            rock.id=0x534143000000ULL+uint64_t(sacrificeRoom)*256+uint64_t(rock.sourceGridIndex);
            rock.bounds=sacrificeRockBounds(site,slot.x,slot.y);rock.rewardPosition=secretCell(site,slot.x,slot.y);
            rock.lootSeed=state;rock.paid=true; // Suppress the unrelated custom coin producer.
            breakables.push_back(rock);
        }
        rebuildWalls();
        const auto web=secretCell(site,SacrificeWebSlot.x,SacrificeWebSlot.y);
        for(int link:site.passages) {
            const int side=passages[size_t(link)].rooms[0]==sacrificeRoom?0:1;
            const auto entry=doorApproach(link,side);
            if(path(entry,site.center,.48f).empty()||path(entry,web,.48f).empty())fits=false;
        }
        if(!fits){breakables.resize(before);rebuildWalls();continue;}
        site.sourceRoomSelectionSeed=selection?selection:1;site.sourceRoomSpawnSeed=spawn;
        // Slot0 uses its original ordinal seed. Preserve unsupported selections
        // without rerolling; only their plate is omitted, not the accepted props.
        auto plateSeed=spawn;sourceRoomSpawnRandom(plateSeed);
        site.yellowPlate.seed=plateSeed;
        site.yellowPlate.outcome=sourceYellowPlate(plateSeed);
        if(supportedYellowPlate(site.yellowPlate.outcome))site.yellowPlate.phase=YellowPlateState::Phase::Idle;
        site.sacrificeSurroundings=true;return;
    }
    site.sourcePropCellOverride=0; // Keep the accepted central interaction if this slice cannot fit.
}
}
