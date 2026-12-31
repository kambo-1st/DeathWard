#include "combat/Simulation.hpp"
#include "combat/Navigation.hpp"
#include "world/plateau/Surface.hpp"
#include "overrides/OverrideProfile.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "platform/Assets.hpp"
#include <iostream>

using namespace dw;
using namespace dw::highRoutes;
namespace {
struct Example { int seed, rooms, elevated; float size, routes; };
constexpr std::array<Example,5> examples{{
    {9,9,100,1.1f,.26f},{45,13,150,.75f,1.5f},{1,15,100,.85f,.26f},
    {242,15,100,1.f,.26f},{39,15,150,1.1f,.5f}
}};
// Seed 9, on the low road from room 6 up to room 2. At the bend the
// native ledge and the plateau's lower shelf used to pinch down to sand.
void checkShelfJoin(const Arena& a,const Surface& m){
    auto height=[&](float x,float z){return m.bare->height(x,z);};
    for(int i=0;i<=24;++i){
        float t=i/24.f;
        float x=std::lerp(-59.65f,-57.35f,t);
        float z=std::lerp(7.5f,5.15f,t);
        float h=height(x,z);
        if(!(h>=2.f && h<=2.6f))throw std::runtime_error("Broken sandstone shelf");
    }
    const Vector3 road{-54.296f,.864f,5.90835f};
    if(a.canyon->blocked(road,.48f)||height(road.x,road.z)>.1f)
        throw std::runtime_error("Cliff encroaches on the low road");
    if(!m.bank({-57.35f,.85f,5.15f},.48f))
        throw std::runtime_error("Unblocked sandstone shelf");
}
// Walk the actual trail under the beams with the upper encounter sealed.
// Neither the player nor a projectile should transfer to the top layer.
bool checkUnderpass(Arena& a,const Link& l){
    const auto& r=l.parts.front();
    if(r.trail<0||r.trail>=int(a.canyon->trails.size()))return false;
    const auto& points=a.canyon->trails.at(r.trail);
    for(size_t i=1;i<points.size();++i){
        const auto p=points[i-1],q=points[i];
        const float u=r.across(p),v=r.across(q);
        if(u*v>0||std::abs(u-v)<.001f)continue;
        const auto hit=add(p,mul(sub(q,p),u/(u-v)));
        const float x=r.along(hit);
        if(x<2||x>r.length-2)continue;
        const auto up=r.point(x,0,.85f);
        if(up.y-hit.y<2.8f||a.blocked(up,.48f)||a.blocked(hit,.48f))return false;
        auto d=mul(unit(horizontal(sub(q,p))),2.6f);
        auto start=sub(hit,d),end=add(hit,d);
        a.sealRoom(l.from());
        bool pass=true;
        for(int j=0;j<2;++j){
            const auto next=a.move(start,horizontal(sub(end,start)),.48f);
            pass&=distance(next,end)<.1f && !a.trace(start,end,.08f).hit;
            std::swap(start,end);
        }
        a.sealRoom(-1);
        return pass;
    }
    return false;
}
void checkHops(Simulation& s,int room){
    const auto center=s.arena.rooms.at(room).center;
    const auto& surface=*s.arena.canyon->basin()->crossing;
    // The clear reward may occupy the exact center of this generated site.
    auto start=center;
    for(int i=0;i<16;++i){
        auto p=add(center,rotateY({3,0,0},i*Pi/8));
        p.y=.85f+surface.floor(p,CanyonCrossing::walkingPad(.6f)).value_or(0.f);
        if(p.y>2.85f&&!s.arena.blocked(p,.6f)){start=p;break;}
    }
    if(s.arena.blocked(start,.6f))throw std::runtime_error("No clear plateau start");
    for(int type:{29,54,34}){
        s.jumpDebug(room,false);
        s.enemies.clear();
        s.projectiles.clear();
        s.hazards.clear();
        s.debugScenario=true;
        s.godMode=false;
        s.roomClear=false;
        s.player.position=start;
        for(int i=0;i<16;++i){
            auto p=s.arena.move(start,rotateY({6,0,0},i*Pi/8),.48f);
            if(planarDistance(start,p)>4 && s.arena.sight(start,p)){s.player.position=p;break;}
        }
        if(planarDistance(start,s.player.position)<4)throw std::runtime_error("No open plateau approach");
        const auto id=s.spawnMonster(monsterId(type),start);
        bool flew=false,landed=false;
        for(int tick=0;tick<360&&!landed;++tick){
            s.step({});
            const auto* e=s.findEnemy(id);
            if(!e||!e->targetHop)throw std::runtime_error("Missing plateau hopper");
            auto supported=[&](Vector3 p){
                auto h=surface.floor(p,CanyonCrossing::walkingPad(e->radius));
                return h&&*h>2&&std::abs(p.y-.85f-*h)<.001f&&!s.arena.blocked(p,e->radius);
            };
            const auto& hop=*e->targetHop;
            if(!hop.airborne&&!supported(e->position))
                throw std::runtime_error("Unsupported plateau hopper, type "+std::to_string(type));
            if(hop.targetReady&&!supported(hop.destination))
                throw std::runtime_error("Unsupported plateau target");
            if(hop.initialized&&!supported(hop.lastGround))
                throw std::runtime_error("Invalid fallback on plateau");
            flew|=hop.airborne;
            landed=flew&&!hop.airborne&&(!e->leaper||e->leaper->bigLandings);
            if(landed&&e->leaper){
                const auto& leap=*s.content->leaper(e->monster);
                if(s.projectiles.size()!=size_t(leap.shots))throw std::runtime_error("Missing landing volley");
                for(const auto& shot:s.projectiles){
                    const auto h=surface.floor(shot.origin,0);
                    if(!h||std::abs(shot.origin.y-*h-leap.shotHeight)>.001f)
                        throw std::runtime_error("Landing volley below plateau");
                }
            }
        }
        if(!landed)throw std::runtime_error("No plateau landing, type "+std::to_string(type));
    }
}
std::unique_ptr<Simulation> generateFloor(int seed,FloorDimensions d,const BalancePreset& p,
                                          WitnessAccount rider=WitnessAccount::None,int floor=0){
    WorldState world;
    if(rider!=WitnessAccount::None)world.flags.insert("journey.signal");
    auto run=std::make_unique<Simulation>(seed,1,world,MissionTheme::Canyon,true,false,
        rider,floor,ExpeditionPacing::Compact,defaultMechanics(),
        d.roomSizeScale,7,9,d.routeLengthScale,p.sourceCombatRoom,p.roomHeartLayouts,p.coinClearRewards,
        p.sourceRoomLocks,p.sourceTreasureUpgrade,p.sourceShopHeart,p.sourceShopKey,
        p.sourceShopVariation,p.shopCollectiblePool,p.treasureCollectiblePool,p.monstro,
        p.duke,p.seededBosses,p.bossRewardItem,p.roomProps,p.sourceSecretRooms,
        p.sourceSuperSecretRooms,p.sourceSacrificeRooms,p.sourceFloorContents,true,true,d.canyonRooms,d.elevatedRoomPercent,d.landscape);
    return run;
}
// Post-combat click origins from the headless campaign. Rebuild the floor,
// resolve its current approach and walk it with the normal movement loop.
void checkClickTravel(const BalancePreset& defaults){
    using Lead=WitnessAccount;
    struct Walk {int seed,floor,room,goal; Lead rider; Vector3 start;};
    constexpr Walk walks[]{
        {4,0,5,8,Lead::Rourke,{-34.857117f,5.240881f,-25.781866f}}, // cover on a raised crossing
        {18,0,1,1,Lead::Eleanor,{-43.29180f,.85f,-38.00402f}},      // narrow approach to the camp
        {49,0,1,5,Lead::Rourke,{4.853769f,.85f,26.38527f}},          // lower room to upper landing
        {43,2,5,6,Lead::Rourke,{-27.832718f,.85f,24.315046f}},       // early turn beside a bank
    };
    for(auto [seed,floor,room,goal,rider,start]:walks){
        FloorDimensions d;
        d.roomSizeScale=defaults.roomSizeScale;
        d.canyonRooms=ExpeditionPlan(seed,false,rider).roomsOnFloor(floor);
        auto s=generateFloor(seed,d,BalancePreset{1,defaultMechanics()->fingerprint()},rider,floor);
        s->jumpDebug(room,false);
        s->clearRoomDebug();
        const auto& a=s->arena;
        if(a.roomAt(start)!=room||a.blocked(start,.48f))throw std::runtime_error("Invalid click origin "+std::to_string(seed));
        s->player.position=start;
        s->player.attributes.speed=defaults.playerSpeed;
        auto target=a.rooms[goal].objective;
        if(goal!=room){
            const auto& links=a.rooms[room].passages;
            auto link=std::find_if(links.begin(),links.end(),[&](int i){
                auto& p=a.passages[i];
                return p.rooms[0]==goal||p.rooms[1]==goal;
            });
            if(link==links.end())throw std::runtime_error("Missing travel passage");
            target=a.doorApproach(*link,a.passages[*link].rooms[1]==goal);
        }
        Input click;
        click.moveTarget=target;
        s->step(click);
        auto arrived=[&]{return room==goal?canExamineStory(*s):s->room==goal;};
        for(int i=0;i<1200&&s->moveDestination()&&!arrived();++i)s->step({});
        if(!arrived())throw std::runtime_error("Click failed on seed "+std::to_string(seed));
    }
}
}
int main(int argc,char** argv){
    bool survey=argc>1&&std::string(argv[1])=="survey";
    bool designs=argc>1&&std::string(argv[1])=="designs";
    bool compare=argc>1&&std::string(argv[1])=="disabled";
    auto profile=OverrideProfile::load(argc>1&&!survey&&!designs&&!compare?
        std::filesystem::path(argv[1]):sourceAssetDirectory()/"gds/preset.json");
    int errors=0;
    if(!profile.view)profile.view=profile.viewBaseline=OverrideView{};
    auto& p=*profile.balance;
    auto defaults=profile;
    for(auto& setting:overrideSettings()){
        std::string id=setting.id;
        if(!id.starts_with("canyon.plateau")&&!id.starts_with("canyon.bridge"))continue;
        defaults.setValue(id,setting.minimum==defaults.value(id)?setting.maximum:setting.minimum);
    }
    if(OverrideProfile::parse(defaults.json()).landscape!=defaults.landscape)return 2;
    const int first=designs?1:argc>2?atoi(argv[2]):9;
    const int last=designs?int(examples.size()):argc>3?atoi(argv[3]):first;
    for(int index=first;index<=last;++index){
      int seed=designs?examples[index-1].seed:index;
      try{
        FloorDimensions d;
        d.canyonRooms=argc>4?atoi(argv[4]):std::array{9,11,13,15,10,12,14}[(seed-1)%7];
        d.routeLengthScale=argc>4?p.routeLengthScale:std::array{.26f,.50f,1.f,1.5f}[(seed/4)%4];
        d.roomSizeScale=argc>4?p.roomSizeScale:std::array{.75f,1.f,1.1f,1.5f}[(seed-1)%4];
        d.elevatedRoomPercent=argc>4?profile.elevatedRoomPercent:std::array{75,100,150}[(seed-1)%3];
        d.landscape=profile.landscape;
        if(argc==1){
            d.roomSizeScale=1.1f;d.routeLengthScale=.26f;
            d.elevatedRoomPercent=100;d.canyonRooms=9;
        }
        auto& o=d.landscape.plateaus;
        if(designs){
            const auto& test=examples[index-1];
            d.canyonRooms=test.rooms;d.elevatedRoomPercent=test.elevated;
            d.roomSizeScale=test.size;d.routeLengthScale=test.routes;
            o=PlateauOptions{};
            o.allow.fill(false);o.allow[index-1]=true;
            if(index==3){o.maxSlope=30;o.height=110;o.maxLength=95;}
        }
        o.enabled=o.bridges=true;
        o.chance=o.bridgeChance=100;
        if(argc>5)for(int i=0;i<5;i++)o.allow[i]=argv[5][0]=='A'+i;
        d.smallerRooms=true;d.minHalfTiles=7;d.maxHalfTiles=9;
        d.canyonJunction=d.canyonCrossing=true;
        Arena layout;
        std::unique_ptr<Simulation> run;
        if(compare){
            o=PlateauOptions{};
            o.enabled=o.bridges=false;
            p.roomSizeScale=d.roomSizeScale;p.routeLengthScale=d.routeLengthScale;
            auto snapshot=[&]{
                auto s=generateFloor(seed,d,p);
                if(get(s->arena))throw std::runtime_error("Routes active while disabled");
                return encodeExpedition(*s,p,p,{},HubKind::BlackCreek);
            };
            const auto before=snapshot();
            o.bridges=true;o.chance=o.bridgeChance=100;o.height=110;
            o.automatic=false;o.limit=3;o.bridgeLimit=2;o.gap=0;o.maxLength=95;o.maxSlope=30;
            if(before!=snapshot())throw std::runtime_error("Disabled switches affected gameplay");
            std::cout<<seed<<" disabled ignores bridge and plateau tuning"<<std::endl;
            continue;
        }
        if(survey){
            layout.visualSeed=seed;layout.theme=MissionTheme::Canyon;
            buildCanyonJunction(layout,d);
            const auto prior=layout.passages.size();
            auto disabled=o;disabled.enabled=false;
            restore(layout,disabled,{});
            if(get(layout)||layout.passages.size()!=prior)throw std::runtime_error("disabled");
            restore(layout,o,{});
        }else{
            p.roomSizeScale=d.roomSizeScale;p.routeLengthScale=d.routeLengthScale;
            profile.canyonRooms=d.canyonRooms;profile.elevatedRoomPercent=d.elevatedRoomPercent;
            profile.landscape=d.landscape;
            run=generateFloor(seed,d,p);
            run->developmentOverrideProfile=profile.json();
        }
        auto& a=run?run->arena:layout;
        auto* m=get(a);
        std::cout<<seed<<" "<<a.roomCount()<<" "<<d.roomSizeScale<<" "<<d.routeLengthScale<<" "<<d.elevatedRoomPercent<<" ";
        int failures=0;
        if((argc==1||designs||argc>5)&&(!m||m->sites.empty()||m->links.empty()))
            throw std::runtime_error("Missing review crossing");
        if(m){
            if(argc==1 || (designs && index==1))checkShelfJoin(a,*m);
            if(int(m->sites.size())>o.sites(a.roomCount())||int(m->links.size())>o.spans(a.roomCount()))
                throw std::runtime_error("Exceeded floor limits");
            std::cout<<"sites "<<m->sites.size()<<" props "<<m->props.size();
            for(auto& site:m->sites){
                auto& r=a.rooms[site.id];
                std::cout<<" +"<<site.id+1;
                if(a.canyon->blocked(r.center,.48f)||a.roomAt(r.center)!=site.id){++failures;std::cout<<" center";}
                if(r.kind!=RoomKind::Combat||r.secret||r.superSecret||site.id==0)++failures;
                for(auto e:r.passages){
                    if(m->link(e))continue;
                    auto& door=a.passages[e];
                    int side=door.rooms[1]==site.id;
                    auto p=a.doorApproach(e,side);
                    if(a.canyon->blocked(p,.48f)){++failures;std::cout<<" gate"<<e;}
                    if(p.y<1.f)std::cout<<" low"<<e;
                }
            }
            for(auto& l:m->links){
                std::cout<<" "<<char('A'+int(l.design))<<l.from()+1<<"-"<<l.to()+1;
                std::vector<Vector3> way{l.landing(0,2.4f)};
                for(auto q:l.seats)way.push_back(add(q,{0,.85f,0}));
                way.push_back(l.landing(1,2.4f));
                if(l.length()>o.maxLength||!o.allow[int(l.design)]||a.canyon->trails.size()!=a.passages.size())++failures;
                if(l.design==Design::Trestle){
                    if(!checkUnderpass(a,l)){++failures;std::cout<<" underpass-failed";}
                    else std::cout<<" underpass-ok";
                }
                if(run&&a.path(way.front(),way.back(),.48f).empty()){++failures;std::cout<<" no-path";}
                for(int sign:{1,-1}){
                    auto pos=way.front();
                    for(size_t i=1;i<way.size();i++){
                        auto next=a.move(pos,horizontal(sub(way[i],pos)),.48f);
                        if(planarDistance(next,way[i])>.12f){
                            ++failures;std::cout<<" fail"<<sign<<"@"<<i<<"="<<planarDistance(next,way[i]);
                            break;
                        }
                        pos=next;
                    }
                    std::reverse(way.begin(),way.end());
                }
            }
        }
        if(run&&m){
            int gates=0,steps=0,actors=0;
            auto protect=[&](auto& list){
                for(auto& item:list){
                    if(m->blocked(item.position,.36f)){++failures;std::cout<<" occupant";}
                    ++actors;
                }
            };
            for(auto& r:run->rooms)protect(r.residents);
            protect(run->heartPickups);protect(run->moneyPickups);protect(run->keyPickups);
            protect(run->bombPickups);protect(run->chests);
            for(auto& site:m->sites){
                auto& r=a.rooms[site.id];
                run->jumpDebug(site.id,false);
                if(run->roomClear)continue;
                for(int e:r.passages){
                    auto& door=a.passages[e];
                    int side=door.rooms[1]==site.id;
                    auto b=door.gates[side];
                    auto q=mul(add(b.min,b.max),.5f);
                    auto delta=horizontal(sub(q,r.center));
                    if(auto* l=m->link(e))delta=l->outward(side);
                    else delta=b.max.x-b.min.x<b.max.z-b.min.z?Vector3{std::copysign(1.f,delta.x),0,0}:Vector3{0,0,std::copysign(1.f,delta.z)};
                    auto start=sub(q,mul(delta,2.4f));
                    auto end=add(q,mul(delta,2.4f));
                    auto height=[&](Vector3& p){
                        p.y=.85f+m->deck(p).value_or(m->ground(p));
                    };
                    if(auto* link=m->link(e))start.y=end.y=q.y=link->endpoint(side).y+.85f;
                    height(q);height(start);height(end);
                    if(!door.sealed[side]||!a.blocked(q,.48f)){++failures;std::cout<<" unsealed"<<e;}
                    if(!a.blocked(start,.48f)){
                        auto stop=a.move(start,mul(delta,5),.48f);
                        if(dot(sub(stop,q),delta)>.1f){++failures;std::cout<<" bypass"<<e;}
                        ++steps;
                    }
                    ++gates;
                }
                run->godMode=true;
                for(int tick=0;tick<6;tick++){
                    Input in;in.aim=r.center;in.fire=true;in.movement={1,0,0};in.dodge=tick==3;
                    run->step(in);
                }
                if(run->player.position.y<1.f){++failures;std::cout<<" drop";}
                run->clearRoomDebug();
                for(int e:r.passages)if(a.passages[e].sealed[a.passages[e].rooms[1]==site.id])++failures;
            }
            auto save=[&](const Simulation& s){return encodeExpedition(s,p,p,{},HubKind::BlackCreek);};
            auto bytes=save(*run);
            auto copy=decodeExpedition(bytes,run->summary(),run->content);
            const auto* after=get(copy.run->arena);
            if(!after||after->links.size()!=m->links.size()||after->props.size()!=m->props.size()||
               bytes!=save(*copy.run)){++failures;std::cout<<" restore";}
            std::cout<<" gates "<<gates<<" sweeps "<<steps<<" actors "<<actors;
            if(argc==1){
                checkHops(*run,m->sites.front().id);
                checkClickTravel(*defaults.balance);
            }
        }
        errors+=failures;
        std::cout<<" end "<<failures<<std::endl;
      }catch(const std::exception& e){std::cout<<" ERROR "<<seed<<" "<<e.what()<<std::endl;++errors;}
    }
    return errors?1:0;
}
