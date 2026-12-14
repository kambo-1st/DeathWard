#include "world/Dungeon.hpp"
#include "world/CanyonLandings.hpp"

namespace dw {
const char *roomServiceName(RoomService) { return "Rest Stop"; }
void Arena::allocateServices() {
    Random rng(visualSeed^0x5345525649434553ULL);
    std::vector<int> sites;
    int combat=0;
    for(int i=1;i<roomCount()-1;++i) {
        const auto &r=rooms[size_t(i)];combat+=r.kind==RoomKind::Combat;
        if(isCanyonFloor()&&(r.center.y>2.85f||r.secret||
           std::any_of(keys.begin(),keys.end(),[&](const auto &key){return key.room==i;})))continue;
        if(i!=2&&i!=3&&r.story==StoryRoom::None&&(r.kind==RoomKind::Combat||r.kind==RoomKind::Empty))sites.push_back(i);
    }
    for(size_t i=0;i<sites.size();++i)std::swap(sites[i],sites[i+rng.bounded(uint32_t(sites.size()-i))]);
    // Prefer side branches, without moving any story site or adding graph nodes.
    std::stable_sort(sites.begin(),sites.end(),[&](int a,int b){return rooms[size_t(a)].passages.size()<rooms[size_t(b)].passages.size();});
    // Preserve the historical shuffle/draw count and quiet-room sites; all custom services are retired.
    std::vector<RoomService> kinds{RoomService::None,RoomService::None};
    if(profile.floor>=3)kinds.push_back(RoomService::None);
    for(size_t i=0;i<kinds.size();++i)std::swap(kinds[i],kinds[i+rng.bounded(uint32_t(kinds.size()-i))]);
    int count=0;
    for(int index:sites) {
        auto &r=rooms[size_t(index)];
        if(r.kind==RoomKind::Combat&&combat<=3)continue;
        combat-=r.kind==RoomKind::Combat;r.service=kinds[size_t(count++)];
        r.vacantServiceSite=r.service==RoomService::None;
        r.kind=r.vacantServiceSite?RoomKind::Empty:RoomKind::Service;
        if(count>=(roomCount()>=12?2:1))break;
    }
}
void Arena::dressFloor() {
    if(!profile.active())return;
    if((profile.variant==FloorVariant::Scorched||profile.variant==FloorVariant::Flooded)&&canyon) {
        const bool wet=profile.variant==FloorVariant::Flooded;
        auto &patches=wet?dampPatches:scorchPatches;
        Random ash(visualSeed^(wet?0x464c4f4f444544ULL:0x53434f5243484544ULL));
        for(int index=1;index<roomCount()-1;++index) {
            auto &room=rooms[size_t(index)];
            if(room.kind!=RoomKind::Combat||room.story!=StoryRoom::None||room.wholeSourceContents||room.sourceCombatTemplate>=0||room.sourceObstacleTemplate>=0)continue;
            room.flooded=wet;
            for(int n=0;n<(wet?7:4);++n)for(int attempt=0;attempt<80;++attempt) {
                const Vector3 p{ash.real(room.bounds.min.x+3,room.bounds.max.x-3),.035f,
                    ash.real(room.bounds.min.z+3,room.bounds.max.z-3)};
                const float radius=ash.real(.8f,1.5f);bool safe=true;
                for(int edge=0;edge<12;++edge) {
                    const auto q=add(p,rotateY({radius,0,0},float(edge)*Pi/6));
                    if(roomAt(q)!=index||blocked(q,.1f)||std::abs(canyon->height(q.x,q.z))>.02f||
                       canyon->roadSample(q).distance<canyon->roadSample(q).width+.5f||
                       canyon->riverSample(q).distance<canyon->riverSample(q).width+.5f)safe=false;
                }
                if(!safe||std::abs(canyon->height(p.x,p.z))>.02f)continue;
                patches.push_back({p,radius,ash.real(0,2*Pi)});break;
            }
        }
    }
    if(profile.band<2)return;
    Random rng(visualSeed^0x464c4f4f52445253ULL);
    for(int index=1;index<roomCount()-1;++index) {
        const auto &room=rooms[size_t(index)];
        if(room.kind!=RoomKind::Combat||room.story!=StoryRoom::None||room.wholeSourceContents||room.sourceCombatTemplate>=0||room.sourceObstacleTemplate>=0)continue;
        std::vector<Vector3> routes{room.entry,room.exit,room.objective};
        for(int link:room.passages)routes.push_back(doorApproach(link,passages[size_t(link)].rooms[0]==index?0:1));
        // Small reused railway-work remnants, physically separate from the narrative props.
        for(int n=0;n<(profile.band==2?3:1);++n)for(int attempt=0;attempt<120;++attempt) {
            Vector3 p{rng.real(room.bounds.min.x+3,room.bounds.max.x-3),.85f,
                      rng.real(room.bounds.min.z+3,room.bounds.max.z-3)};
            const bool rail=n%2==0;
            Box box{{p.x-1.1f,0,p.z-.55f},{p.x+1.1f,rail?.16f:.8f,p.z+.55f}};
            if(!rail && obstructsCanyonLanding(*this,index,box))continue;
            bool safe=true;
            for(auto end:routes)if(segmentBox(room.center,end,box,1.8f).hit)safe=false;
            for(const auto &key:keys)if(sphereBox(key.position,2,box))safe=false;
            for(float x=box.min.x-.6f;x<=box.max.x+.61f;x+=.5f)for(float z=box.min.z-.6f;z<=box.max.z+.61f;z+=.5f) {
                const Vector3 q{x,.85f,z};
                if(roomAt(q)!=index||blocked(q,.6f))safe=false;
                if(canyon&&(std::abs(canyon->height(x,z))>.02f||
                    canyon->roadSample(q).distance<canyon->roadSample(q).width+1||
                    canyon->riverSample(q).distance<canyon->riverSample(q).width+1))safe=false;
            }
            for(const auto &prop:floorProps)if(sphereBox(p,2,prop.bounds))safe=false;
            if(!safe)continue;
            floorProps.push_back({rail?StoryPropKind::Rail:StoryPropKind::Timber,box});
            rebuildWalls();
            for(auto end:routes)if(path(room.center,end,.48f).empty())safe=false;
            if(!safe){floorProps.pop_back();rebuildWalls();continue;}
            break;
        }
    }
}
void Arena::prepareBossArena() {
    if(!profile.active()||theme!=MissionTheme::Canyon)return;
    const bool simpleBoss=profile.bossMonster==monsterId(20)||profile.bossMonster==monsterId(67);
    // The opening source reward is centered. Later story exits can occupy that
    // spot; retain the separate reward approach when Monstro replaces a custom boss.
    if(simpleBoss&&!blocked(rooms.back().center,1.1f)&&distance(rooms.back().center,exit)>=4&&
       distance(rooms.back().center,rooms.back().objective)>=4){rooms.back().reward=rooms.back().center;return;}
    if(profile.bossRails){rooms.back().reward=rooms.back().center;return;}
    const int index=roomCount()-1;
    const auto &room=rooms.back();
    // Two low, fragile rocks offer a charge counter. They sit inside the outer
    // dodge loop, away from the entrance, exit, evidence and broad cardinal paths.
    Random rng(visualSeed^0x424f5353434f5645ULL);
    const int turn=int(rng.bounded(4));
    for(int n=0;!simpleBoss&&n<2;++n) {
        Vector3 offset=rotateY({5.2f,0,n?5.2f:-5.2f},float(turn)*Pi/2);
        auto p=add(room.center,offset);
        if(blocked(p,1.8f)||distance(p,room.objective)<3||distance(p,room.entry)<6)continue;
        Breakable prop;prop.id=0x424f53530000ULL+uint64_t(n);prop.room=index;
        prop.kind=BreakableKind::CrackedRock;
        prop.health=prop.kind==BreakableKind::PowderBarrel?30:1;prop.paid=true;
        prop.bounds={{p.x-.8f,0,p.z-.8f},{p.x+.8f,1.1f,p.z+.8f}};
        prop.rewardPosition=p;
        breakables.push_back(prop);
    }
    rebuildWalls();
    // The optional boss reward has its own approach, separate from evidence and
    // the floor exit. Its position remains stable after cover is destroyed.
    auto &bossRoom=rooms.back();bossRoom.reward=bossRoom.center;
    for(int n=0;n<16;++n) {
        const auto p=add(bossRoom.center,rotateY({4.5f,0,0},float(n)*Pi/8));
        if(blocked(p,1.1f)||distance(p,bossRoom.objective)<4||distance(p,exit)<4||
           !clear(bossRoom.center,p,.48f))continue;
        bossRoom.reward=p;break;
    }
}
} // namespace dw
