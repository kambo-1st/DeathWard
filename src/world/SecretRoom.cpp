#include "world/SourceSecretRoom.hpp"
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
