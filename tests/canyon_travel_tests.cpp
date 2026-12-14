#include "combat/Simulation.hpp"
#include "canyon_motion_checks.hpp"
#include "canyon_road_checks.hpp"
#include "canyon_test_route.hpp"
#include "world/FlightNavigation.hpp"
#include "world/CanyonLandings.hpp"
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using namespace dw;
using canyonTest::nextLink;
void check(bool ok,const std::string &message) {
    if(!ok)throw std::runtime_error(message);
}
void riverClearance() {
    int total=0,selected=0;
    for(int count=9;count<=15;++count)for(int seed=1;seed<=240;++seed) {
        int bank=-1;
        ++total;
        for(int percent:{75,110,111,150}) {
            FloorDimensions d;
            d.smallerRooms=true;
            d.minHalfTiles=percent==75?5:percent==150?10:7;
            d.maxHalfTiles=percent==75?5:percent==150?10:9;
            d.roomSizeScale=percent/100.f;
            const auto plan=canyonPlan::generate(seed,count,d);
            const int candidate=plan.ford?plan.ford->bank:-1;
            if(percent==75)bank=candidate;
            check(bank==candidate,"river changed with room size");
            if(!plan.ford)continue;
            selected+=percent==75;
            const auto &f=*plan.ford;
            const auto &b=plan.sites[bank];
            auto clear=[&](double x,double z,double w,double h) {
                check(std::abs(f.x-x)>=19+w || std::abs(f.z-z)>=4.7+h,"river overlaps another site");
                check(std::abs(b.x-x)>=b.width+w+4 || std::abs(b.z-z)>=b.height+h+4,"bank overlaps another site");
            };
            clear(0,0,24,6.15);
            for(int i=0;i<count;++i) {
                const auto &s=plan.sites[i];
                if(i!=bank && i!=f.north && s.depth>=0)clear(s.x,s.z,s.width,s.height);
            }
        }
    }
    check(selected>0 && selected<total,"expected both rivers and dry routes");
    std::cout<<"PASS "<<selected<<" rivers among "<<total<<" layouts at four sizes"<<std::endl;
}
void riverTravel(bool emit=false) {
    using namespace canyonRoad;
    constexpr float radius=pedestalGeometry::PlayerRadius;
    int total=0,shoreDetails=0;
    for(auto [seed,count]:{std::pair{8,9},{16,9},{93,10},{16,11},{5,12},{5,13},{42,14},{6,15}}) {
        int bank=-1;
        double span=0;
        for(int percent:{75,110,111,150}) {
            if(emit)std::cout<<"ford "<<seed<<'-'<<count<<'-'<<percent<<'\n';
            else std::cout<<"RIVER "<<seed<<" rooms "<<count<<" size "<<percent<<std::flush;
            FloorDimensions d;
            d.canyonJunction=d.canyonCrossing=d.smallerRooms=true;
            d.canyonRooms=count;
            d.minHalfTiles=percent==75?5:percent==150?10:7;
            d.maxHalfTiles=percent==75?5:percent==150?10:9;
            d.roomSizeScale=percent/100.f;
            Arena a(seed,MissionTheme::Canyon,true,false,StoryRoom::None,count,d);
            a.applyRoomLockPolicy();
            a.rebuildWalls();
            const auto &basin=*a.canyon->basin();
            const auto &f=basin.ford.value();
            canyonMotion::samples(a,emit);
            if(emit)continue;
            check(bank<0 || bank==f.bank,"resize changed bank");
            bank=f.bank;
            const int id=a.rooms[bank].passages.at(0);
            auto &link=a.passages[id];
            check(a.rooms[bank].passages.size()==1 && f.connects(link.rooms[0],link.rooms[1]),"wrong link");
            const auto mid=Vector3{float(f.x),.85f,float(f.z)};
            if(seed==42 && count==14 && percent==150) {
                // ffc1a9f moveGround leaves the last west post diagonally.
                // A second sweep of the chord used to reject step 71.
                auto p=add(mid,{0,0,5});
                for(int i=0;i<80;++i)p=a.move(p,{-.0625f,0,-.125f},radius);
                check(distance(p,add(mid,{-2.682749f,0,-5.010267f}))<.0002f,"west rail exit changed");
            }
            const auto &terrain=*a.canyon;
            const auto sample=terrain.riverSample(mid);
            check(std::abs(sample.width-4.7f)<.0001f && sample.distance<.0001f &&
                  std::abs(sample.along-17)<.0001f && !terrain.waterBlocked(mid),"deck over river");
            auto dry=[&](Vector3 p){check(!terrain.waterBlocked(p),"spawned content in open water");};
            for(const auto &item:a.keys)dry(item.position);
            for(const auto &prop:a.floorProps)dry(mul(add(prop.bounds.min,prop.bounds.max),.5f));
            for(const auto &item:a.breakables)dry(mul(add(item.bounds.min,item.bounds.max),.5f));
            // canyon.js thicket() deliberately allows bank dressing on
            // the outer 0.30 of the sheet. No gameplay object gets that
            // exemption, and the 4.4-wide inner strip must stay bare.
            for(const auto &item:basin.decorations) {
                if(item.excluded!=CanyonDecoration::Exclusion::None)continue;
                const auto p=item.position;
                check(std::abs(p.x-f.x)>=18 || std::abs(p.z-f.z)>=4.4,"scenery in river channel");
                if(terrain.waterBlocked(p)) {
                    check(std::abs(p.z-f.z)<=4.7,"bank detail outside sheet");
                    ++shoreDetails;
                }
            }
            for(float body:{radius,.65f}) {
                check(!a.blocked(mid,body),"blocked deck");
                check(terrain.waterClear(add(mid,{0,0,-8}),add(mid,{0,0,8}),body),"blocked bridge span");
                for(int sign:{-1,1}) {
                    const auto p=add(mid,{sign*5.f,0,0});
                    check(terrain.waterBlocked(p) && !terrain.waterClear(add(p,{0,0,-8}),add(p,{0,0,8}),body)
                          && !a.clear(add(p,{0,0,-8}),add(p,{0,0,8}),body),"bypassed river");
                    check(!a.blocked(add(mid,{sign*1.95f,0,0}),body),"narrowed bridge");
                    check(a.blocked(add(mid,{sign*2.15f,0,0}),body),"accessible water");
                    // Exercise the movement solver as well as the point and
                    // segment queries. A long step must stop at either rail.
                    const auto edge=a.move(mid,{sign*12.f,0,0},body);
                    const auto reach=sign*(edge.x-mid.x);
                    check(reach>=1.9f && reach<=f.HalfRoad+.01 && !terrain.waterBlocked(edge),
                          "sideways step left the deck or stopped short of its edge");
                    const auto back=a.move(edge,sub(mid,edge),body);
                    check(distance(back,mid)<.01f,"stuck against the bridge rail");
                }
            }
            const auto one=walk(a,id,0,false),two=walk(a,id,1,false);
            check(std::abs(one-two)<.01 && (!span||std::abs(one-span)<.01),"changed length");
            span=one;
            for(int room:{f.north,f.bank}) {
                a.sealRoom(room);
                for(int side:{0,1}) {
                    const auto p=a.doorApproach(id,side),q=a.doorApproach(id,1-side);
                    check(!a.blocked(p,radius) && !a.blocked(q,radius) && a.path(p,q,radius).empty(),
                          "combat seal failed at river crossing");
                }
            }
            a.sealRoom(-1);
            check(std::abs(walk(a,id,0,false)-one)<.01,"bridge did not reopen after combat");
            link.locked=true;
            a.rebuildWalls();
            for(int side:{0,1}) {
                const auto p=a.doorApproach(id,side),q=a.doorApproach(id,1-side);
                check(a.path(p,q,radius).empty(),"locked bridge bypass");
            }
            std::cout<<" link "<<f.north<<" -> "<<bank<<" gap "<<span<<" lock OK"<<std::endl;
            ++total;
        }
    }
    if(emit)return;
    std::cout<<"PASS "<<total<<" bridges, "<<3*total<<" walks, "<<4*total<<" rail returns, "
             <<4*total<<" combat seals, "<<2*total<<" locked routes, "
             <<shoreDetails<<" source shoreline details"<<std::endl;
}
std::string location(Vector3 p) {
    return std::to_string(p.x)+","+std::to_string(p.y)+","+std::to_string(p.z);
}
void edgeThrow(Arena arena) {
    // Drop the survey edge just beside the start in four directions on
    // real terrain. All physical walls, gates and bodies remain present.
    constexpr float radius=.4f;
    const auto start=arena.rooms.front().center;
    const auto bounds=arena.rooms.front().bounds;
    auto &area=arena.rooms.front().bounds;
    check(arena.roomAt(start)==0 && !arena.flightBlocked(start,radius,0),"free start");
    for(Vector3 dir:{Vector3{1,0,0},{-1,0,0},{0,0,1},{0,0,-1}}) {
        area=bounds;
        if(dir.x>0)area.max.x=start.x+.05f;
        if(dir.x<0)area.min.x=start.x-.05f;
        if(dir.z>0)area.max.z=start.z+.05f;
        if(dir.z<0)area.min.z=start.z-.05f;
        const auto inward=sub(start,mul(dir,.8f)),outward=add(start,mul(dir,.02f));
        check(arena.flightBlocked(start,radius,0)&&!arena.flightClear(start,inward,radius,0),"standard flight unchanged");
        check(thrownStepClear(arena,start,start,radius,0)&&thrownStepClear(arena,start,inward,radius,0),"inward throw");
        check(!thrownStepClear(arena,start,outward,radius,0)&&!thrownStepClear(arena,inward,start,radius,0),"no outward throw");
        check(!thrownStepClear(arena,add(start,dir),start,radius,0),"no throw from outside");
        auto &walls=arena.flightCollisionPrepared?arena.flightWalls:arena.walls;
        walls.push_back({sub(inward,{.1f,1,.1f}),add(inward,{.1f,1,.1f})});
        check(!thrownStepClear(arena,start,inward,radius,0),"solid walls stop inward throws");
        walls.pop_back();
    }
    arena.canyon.reset();
    check(!thrownStepClear(arena,start,start,radius,0),"other arenas retain original bounds");
}
Simulation canyon(int seed,float scale,int minimum,int maximum) {
    return Simulation(seed,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,0,
                 ExpeditionPacing::Compact,defaultMechanics(),scale,minimum,maximum,.26f,
                 true,1,true,true,true,true,true,true,1,1,MonstroTuning{},DukeTuning{},
                 false,25,RoomPropsTuning{},true,true,false,true,true,true,9);
}
void walkIntoFires(int seed) {
    auto s=canyon(seed,1.1f,7,9);
    s.multiplyInitialRoomEnemies(4);
    int fires=0;
    for(int room=0;room<s.arena.roomCount();++room) {
        for(const auto &fire:s.roomEnemies(room)) {
            if(fire.monster!=monsterId(33))continue;
            check(fire.alive && fire.environment && !fire.environment->spent && !fire.railCarrier,"floor fire");
            ++fires;
            for(bool spent:{false,true}) {
                auto run=std::make_unique<Simulation>(s);
                run->jumpDebug(room,false);
                // Other hits during the approach can leave the player invulnerable
                // on arrival. Preserve the room, player, path and one original fire.
                std::erase_if(run->enemies,[&](const auto &other){return other.id!=fire.id;});
                check(run->enemies.size()==1 && !run->godMode,"isolated fire");
                run->enemies.front().environment->spent=spent;
                check(planarDistance(run->player.position,fire.position)>3,"start outside fire");
                const int hp=run->player.hp;
                run->walkWithoutInteraction(fire.position);
                for(int tick=0;run->moveDestination() && tick<1500;++tick)run->step({});
                check(planarDistance(run->player.position,fire.position)<.1f,"walk to fire");
                check(hp-run->player.hp==(spent?0:1),"fire contact while walking");
                std::cout<<"WALK seed "<<seed<<" room "<<room+1<<" fire "<<fire.id
                         <<(spent?" spent":" lit")<<" half-hearts "<<hp<<" -> "<<run->player.hp<<'\n';
            }
        }
    }
    check(fires==7,"expected seven generated fires");
}
void travel(int seed,float scale,int minimum,int maximum,bool recordLayout=false) {
    auto s=canyon(seed,scale,minimum,maximum);
    s.multiplyInitialRoomEnemies(1);
    if(seed==42 && minimum==7)edgeThrow(s.arena);
    // This is a physical reachability test. Only the fight is skipped.
    // No warps, free keys, unlocked passages or artificial room entries.
    s.godMode=true;
    int passages=0,locks=0,picked=0,visited=0;
    for(;;) {
        auto &a=s.arena;
        const int level=s.floor;
        const auto context="seed "+std::to_string(seed)+" floor "+std::to_string(level+1)+" scale "+std::to_string(scale);
        std::cout<<"WALK "<<context<<" rooms "<<a.roomCount()<<" boss "<<a.profile.bossMonster.type<<std::endl;
        check(a.visualSeed==s.expedition.floorSeed(level)&&a.roomCount()==s.expedition.roomsOnFloor(level),"schedule");
        if(recordLayout) {
            // Record the public graph before paying any locks. The neighbouring
            // size must actually resize the entrance while retaining these IDs.
            const auto &bounds=a.rooms.front().bounds;
            std::cout<<"LAYOUT "<<bounds.max.x-bounds.min.x<<" "<<bounds.max.z-bounds.min.z
                     <<" "<<a.visualSeed<<" "<<a.profile.bossMonster.type;
            for(const auto &room:a.rooms)if(!room.secret)
                std::cout<<' '<<static_cast<int>(room.kind);
            for(const auto &p:a.passages)if(!p.secret)
                std::cout<<' '<<p.rooms[0]<<(p.locked?'L':'-')<<p.rooms[1];
            std::cout<<std::endl;
        }
        if(seed==15 && level==3 && scale==1.5f && minimum==10 && maximum==10) {
            const Box old{{-15.962663f,0,-12.448848f},{-14.125163f,1.155f,-10.611348f}};
            check(obstructsCanyonLanding(a,1,old),"original pile should overlap the west stair");
            auto pile=std::find_if(a.breakables.begin(),a.breakables.end(),[](const auto &p){
                return p.room==1 && p.kind==BreakableKind::Dung && p.solid();
            });
            check(pile!=a.breakables.end() && !obstructsCanyonLanding(a,1,pile->bounds),
                  "keep a solid pile in the same room and leave the stair open");
            std::cout<<"PILE "<<pile->id<<" room "<<pile->room<<" from "<<location(pile->bounds.min)
                     <<" to "<<location(pile->bounds.max)<<std::endl;
        }
        auto walk=[&](Vector3 target,int room,std::string what) {
            const int from=s.room;
            const auto start=s.player.position;
            s.walkWithoutInteraction(target);
            int steps=0;
            while(s.moveDestination()&&s.roomClear&&steps<3500){s.step({});++steps;}
            const auto p=s.player.position;
            if(s.room!=room || (s.roomClear&&planarDistance(p,target)>.6f)) {
                std::cout<<"MISS "<<context<<" "<<what<<" "<<from<<" -> "<<room<<" got "<<s.room
                         <<" at "<<location(p)<<" from "<<location(start)<<" wanted "<<location(target)
                         <<" steps "<<steps<<" blocked "<<a.blocked(target,.48f)<<" "<<s.message<<std::endl;
                throw std::runtime_error("physical walk");
            }
        };
        for(int n=0;s.room!=s.finalRoom()&&n<100;++n) {
            check(s.roomClear,"starting room is clear");
            for(const auto &key:a.keys)if(key.room==s.room&&!key.collected) {
                walk(key.position,s.room,"key");
                check(key.collected,"guaranteed key pickup");
                ++picked;
            }
            int link=nextLink(s,false);
            if(link<0)link=nextLink(s,true);
            check(link>=0,"unreachable public room");
            const auto &p=a.passages[link];
            const int side=p.rooms[0]==s.room?0:1,target=p.rooms[1-side];
            walk(a.doorApproach(link,side),s.room,"approach "+std::to_string(link));
            if(p.locked) {
                const int before=s.keys;
                check(s.useDoor(link,side)&&!p.locked&&s.keys==before-1,"once-only payment");
                ++locks;
            }
            walk(a.doorApproach(link,1-side),target,"cross "+std::to_string(link));
            ++passages;
            if(!s.roomClear) {
                check(!p.open(),"active encounter seals the route");
                s.clearRoomDebug();
                check(p.open(),"clear reopens the route");
            }
        }
        check(s.canUseFloorExit(),"boss reached");
        for(size_t i=0;i<s.rooms.size();++i)if(!a.rooms[i].secret) {
            check(s.rooms[i].visited&&s.rooms[i].cleared,"all public rooms visited");
            ++visited;
        }
        walk(a.exit,s.finalRoom(),"exit");
        s.interact();
        if(s.lastFloor()){check(s.finished,"last floor");break;}
        check(s.advanceFloor(),"physical descent");
    }
    std::cout<<"PASS "<<seed<<" scale "<<scale<<" floors "<<s.expedition.floorCount<<" visited "<<visited
             <<" crossings "<<passages<<" locked "<<locks<<" keys "<<picked<<std::endl;
}
}
int main(int argc,char **argv) {
    if(argc==2 && std::string(argv[1])=="--fires") {
        try {
            for(int seed:{5,81})walkIntoFires(seed);
            std::cout<<"PASS 14 lit and 14 spent fireplace approaches\n";
            return 0;
        } catch(const std::exception &e) {
            std::cerr<<"FAIL "<<e.what()<<'\n';
            return 1;
        }
    }
    if(argc==2 && (std::string(argv[1])=="--ford" || std::string(argv[1])=="--ford-motion")) {
        try {
            const bool emit=std::string(argv[1])=="--ford-motion";
            if(!emit)riverClearance();
            riverTravel(emit);
            return 0;
        }
        catch(const std::exception &e) {std::cerr<<" FAIL "<<e.what()<<std::endl;return 1;}
    }
    if(argc==2 && std::string(argv[1])=="--roads") { canyonRoad::dump(); return 0; }
    if(argc==2 && std::string(argv[1])=="--motion") { canyonMotion::samples(true); return 0; }
    if((argc==5 || argc==6) && std::string(argv[1])=="--walk") {
        try {
            const int seed=std::stoi(argv[2]),percent=std::stoi(argv[3]),span=std::stoi(argv[4]);
            const int maximum=argc==6?std::stoi(argv[5]):span;
            if((span || maximum) && (span<10||maximum>20||span>maximum||span%2||maximum%2))
                throw std::invalid_argument("0 or an ordered range of even tile spans from 10 to 20");
            travel(seed,percent/100.f,span/2,maximum/2,argc==6);
            return 0;
        } catch(const std::exception &e) {
            std::cerr<<"FAIL "<<argv[2]<<" "<<argv[3]<<" "<<e.what()<<std::endl;
            return 1;
        }
    }
    canyonMotion::samples(false);
    int rejected=0;
    // Covers each native expedition length, from four through eight floors.
    for(int seed:{3,13,2,42,879}) {
        for(int percent:{110,75,150})try {
            travel(seed,percent/100.f,percent==75?5:percent==150?10:7,percent==75?5:percent==150?10:9);
        } catch(const std::exception &e) {
            ++rejected;
            std::cerr<<"FAIL "<<seed<<" "<<percent<<" "<<e.what()<<std::endl;
        }
    }
    // At 20 tiles and 150%, a pile on floor four used to fill the gap
    // between the room's lower approach and the first west stair.
    try { travel(15,1.5f,10,10); }
    catch(const std::exception &e) {
        ++rejected;
        std::cerr<<"FAIL 15 150 "<<e.what()<<std::endl;
    }
    return rejected?1:0;
}
