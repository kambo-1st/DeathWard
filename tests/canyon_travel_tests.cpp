#include "combat/Simulation.hpp"
#include "combat/CanyonCampfire.hpp"
#include "canyon_motion_checks.hpp"
#include "canyon_road_checks.hpp"
#include "canyon_surface_coverage.hpp"
#include "canyon_test_route.hpp"
#include "world/FlightNavigation.hpp"
#include "world/CanyonLandings.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/plateau/Surface.hpp"
#include "render/CanyonMapInk.hpp"
#include "render/CanyonPassages.hpp"
#include "render/CanyonCreekBend.hpp"
#include "render/CanyonDryBasin.hpp"
#include "render/CanyonCollapse.hpp"
#include "render/CanyonTrailScenes.hpp"
#include "render/CanyonHomestead.hpp"
#include "platform/Assets.hpp"
#include "render/GroundSurface.hpp"
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

namespace {
using namespace dw;
using canyonTest::nextLink;
void check(bool ok,const std::string &message) {
    if(!ok)throw std::runtime_error(message);
}
constexpr std::pair<int,int> riverCases[]={{8,9},{14,9},{16,9},{93,10},{16,11},{5,12},{5,13},{42,14},{6,15}};
// Probe the final stitched faces on both sides of the winding channel.
// At seed 14 the bridge axis runs straight through the opposite headland.
// Faces below the water and mixed faces on the edge are not witnesses.
void bankMaterials(const CanyonAppearance &mesh) {
    size_t sandstone=0,sand=0;
    for(const auto &face:mesh.triangles) {
        const auto &[a,b,c]=face.vertices;
        const float high=std::max({a.y,b.y,c.y});
        // The tint survives carving and identifies the original cliff.
        if(high<.05f || high>1.4f || ColorIsEqual(face.tint,WHITE))continue;
        bool inner=true,outer=true;
        for(const auto &p:face.vertices) {
            const auto water=mesh.surface.riverSample(p);
            inner&=water.side>0 && water.side<water.width+2;
            outer&=water.side<0 && -water.side<water.width+5;
        }
        if(inner) {
            check(face.rock,"sand triangle on the raised river cliff");
            ++sandstone;
        }
        if(outer) {
            check(!face.rock,"cliff triangle on the low outer riverbank");
            ++sand;
        }
    }
    check(sandstone && sand,"missing bank material samples");
    std::cout<<"BANK sandstone "<<sandstone<<" sand "<<sand<<std::endl;
}
// Screenshots can miss a T-junction at a bank or a subpixel shelf. Count
// the actual directed edges of the entire survey, without snapping points.
void surveySeams(int seed,int count,int percent,bool river) {
    FloorDimensions d;
    d.canyonJunction=d.canyonCrossing=d.smallerRooms=true;
    d.canyonRooms=count;
    d.minHalfTiles=percent==75?5:percent==150?10:7;
    d.maxHalfTiles=percent==75?5:percent==150?10:9;
    d.roomSizeScale=percent/100.f;
    Arena arena(seed,MissionTheme::Canyon,river,false,StoryRoom::None,count,d);
    const auto &t=*arena.canyon;
    // Inspect the surface before separate cutouts for secret pits and rails.
    auto mesh=*t.basin();
    mesh.stitchBanks();
    check(mesh.ford.has_value()==river,"unexpected river state");
    if(t.riverKind==CanyonRiverKind::Boundary)bankMaterials(mesh);
    using Point=std::array<float,3>;
    struct Edge { Point a,b; bool forward; };
    std::vector<Edge> edges;
    edges.reserve(mesh.triangles.size()*3);
    size_t flat=0,unpaired=0,invalid=0;
    for(const auto &face:mesh.triangles) {
        const auto &[a,b,c]=face.vertices;
        const auto u=sub(b,a),v=sub(c,a);
        if(double(u.y)*v.z==double(u.z)*v.y && double(u.z)*v.x==double(u.x)*v.z &&
           double(u.x)*v.y==double(u.y)*v.x)++flat;
        for(int i=0;i<3;++i) {
            const auto &p=face.vertices[i],&q=face.vertices[(i+1)%3];
            check(std::isfinite(p.x+p.y+p.z),"nonfinite survey vertex");
            const Point first{p.x,p.y,p.z},second{q.x,q.y,q.z};
            edges.push_back({std::min(first,second),std::max(first,second),first<second});
        }
    }
    std::sort(edges.begin(),edges.end(),[](const Edge &a,const Edge &b){
        return a.a==b.a?a.b<b.b:a.a<b.a;
    });
    auto outside=[&](Point p) {
        // The source jitters grid corners by up to 0.34 world units.
        return p[0]<t.x+.4f || p[2]<t.z+.4f || p[0]>t.x+(t.width-1)*t.step-.4f ||
               p[2]>t.z+(t.depth-1)*t.step-.4f;
    };
    std::map<Point,Point> rim;
    for(size_t i=0,end;i<edges.size();i=end) {
        const auto &e=edges[i];
        end=i+1;
        while(end<edges.size() && edges[end].a==e.a && edges[end].b==e.b)++end;
        if(end-i==1) {
            if(!outside(e.a) || !outside(e.b))++unpaired;
            else if(!rim.emplace(e.forward?e.a:e.b,e.forward?e.b:e.a).second)++invalid;
        } else if(end-i!=2 || e.forward==edges[i+1].forward)++invalid;
    }
    const auto perimeter=rim.size();
    check(perimeter>=size_t(2*(t.width+t.depth-2)),"missing outer grid");
    const auto start=rim.begin()->first;
    auto p=start;
    do {
        const auto next=rim.at(p);
        rim.erase(p);
        p=next;
    } while(p!=start);
    std::cout<<seed<<' '<<count<<' '<<percent<<' '
             <<(!river?"dry":t.riverKind==CanyonRiverKind::Boundary?"boundary":"interior")
             <<' '<<mesh.triangles.size()<<' '<<perimeter<<' '<<unpaired<<' '<<invalid<<' '<<flat<<std::endl;
    check(rim.empty() && !unpaired && !invalid && !flat,"open, overlapping or collapsed terrain");
}
void riverSeams() {
    std::cout<<"seed rooms scale type faces perimeter unpaired invalid flat\n";
    for(auto [seed,count]:riverCases)for(int scale:{75,110,111,150})for(bool river:{false,true})
        surveySeams(seed,count,scale,river);
    // Rounding at distant shelves and a boundary river levelling a vertical face.
    surveySeams(10,9,75,false);
    surveySeams(34,12,75,false);
    surveySeams(81,10,119,true);
    surveySeams(93,15,150,true);
    surveySeams(132,12,111,true);
    surveySeams(134,14,99,true);
    std::cout<<"PASS 78 continuous surveys\n";
}
void riverTravel(std::ostream *samples) {
    constexpr float radius=pedestalGeometry::PlayerRadius;
    int coast=0,bends=0,deep=0,wade=0;
    for(auto [seed,count]:riverCases) {
        CanyonRiverKind kind=CanyonRiverKind::None;
        for(int percent:{75,110,111,150}) {
            std::cout<<"RIVER "<<seed<<" rooms "<<count<<" size "<<percent<<std::flush;
            FloorDimensions d;
            d.canyonJunction=d.canyonCrossing=d.smallerRooms=true;
            d.canyonRooms=count;
            d.minHalfTiles=percent==75?5:percent==150?10:7;
            d.maxHalfTiles=percent==75?5:percent==150?10:9;
            d.roomSizeScale=percent/100.f;
            Arena a(seed,MissionTheme::Canyon,true,false,StoryRoom::None,count,d);
            a.applyRoomLockPolicy();
            a.rebuildWalls();
            const auto &t=*a.canyon;
            const auto &mesh=*t.basin();
            check(mesh.ford.has_value(),"missing crossing");
            const auto &f=*mesh.ford;
            const auto &roof=mesh.spillwayCliff;
            check(roof.triangles.size()==roof.colors.size() && roof.colors.size()==roof.gains.size(),
                  "spillway lost sandstone materials");
            if(t.riverKind==CanyonRiverKind::Boundary)
                check(roof.triangles.empty(),"headland over an open river");
            for(const auto &face:roof.triangles)for(const auto &p:face) {
                if(mesh.insideSurvey(p))
                    check(p.y<=mesh.height(p.x,p.z)+.001f,"overhang raised a playable point");
            }
            // Recompute the native planner on the dry survey, independently
            // of the rendering and the final footbridge placement.
            Arena dry(seed,MissionTheme::Canyon,false,false,StoryRoom::None,count,d);
            check(!dry.canyon->basin()->ford && dry.canyon->river.empty(),"disabled river");
            for(int i=0;i<count;++i)check(distance(a.rooms[i].center,dry.rooms[i].center)==0,"river moved room");
            auto &ref=*dry.canyon;
            // The upstream extension behind the falls used to dig a round
            // pool into room 13. At 150% even its centre crosses the ridge.
            if(seed==6 && count==15 && percent>=110) {
                const auto &head=planarDistance(f.fall,t.river.front().position)<planarDistance(f.fall,t.river.back().position)
                    ?t.river.front():t.river.back();
                check(mesh.insideSurvey(head.position)==(percent==150),"changed waterfall end fixture");
                const Vector3 side{-f.flow.z,0,f.flow.x};
                int floor=0;
                for(float x=-6;x<=6;x+=.25f)for(float z=-5;z<=5;z+=.25f) {
                    auto p=add(sub(head.position,mul(f.flow,x)),mul(side,z));
                    if(!mesh.insideSurvey(p))continue;
                    const float h=ref.height(p.x,p.z);
                    check(std::abs(t.height(p.x,p.z)-h)<.001f && !t.waterBlocked(p),
                          "buried waterfall channel carved another clearing");
                    if(h<.01f)++floor;
                }
                check(floor>100 && t.height(f.fall.x,f.fall.z)<t.WaterLevel,"missing dry floor or plunge pool");
                auto centre=sub(head.position,mul(f.flow,2.f));
                centre.y=.85f;
                auto start=sub(centre,side),end=add(centre,side);
                check(!a.blocked(start,radius) && a.clear(start,end,radius),"invisible water behind falls");
                for(int i=0;i<32;++i)start=a.move(start,mul(side,1.f/16),radius);
                check(planarDistance(start,end)<.005f,"walking the restored river end");
            }
            planCanyonRiver(dry,ref);
            check(t.riverKind==ref.riverKind && t.riverRooms==ref.riverRooms &&
                  t.river.size()==ref.river.size() && !t.river.empty(),"wrong course");
            check(kind==CanyonRiverKind::None || kind==t.riverKind,"changed type on resize");
            kind=t.riverKind;
            for(size_t i=0;i<t.river.size();++i) {
                auto p=t.river[i].position;
                check(distance(p,ref.river[i].position)==0 && t.river[i].width==ref.river[i].width &&
                      t.river[i].along==ref.river[i].along,"native river changed");
                if(samples)*samples<<seed<<' '<<count<<' '<<percent<<' '<<i<<' '
                                    <<p.x<<' '<<p.z<<' '<<t.river[i].width<<' '<<t.river[i].along<<'\n';
                p.y=.85f;
                const float h=t.height(p.x,p.z);
                if(f.onDeck(p) || h>=t.WaterLevel || !mesh.nearWater(p))continue;
                if(h<t.WaterLevel-t.WadeDepth) {
                    check(t.waterBlocked(p) && !t.waterClear(p,p,0),"deep water accessible");
                    ++deep;
                } else {
                    check(!t.waterBlocked(p),"wading blocked");
                    ++wade;
                }
            }
            const bool boundary=kind==CanyonRiverKind::Boundary;
            check(f.landing()==boundary,"boundary bridge must lead to a loading platform");
            if(boundary) {
                for(int side:{-1,1})if(f.pier(side)) {
                    const auto berth=f.berth(side);
                    const auto corner=add(f.at(0,f.halfSpan+1.3f),{0,.85f,0});
                    check(a.roomAt(berth)==f.room && !a.blocked(berth,radius) && a.clear(corner,berth,radius),
                          "loading platform unreachable");
                    check(!mesh.insideSurvey(f.at(side*(f.PierEnd+2),f.halfSpan+1)),"opened outer bank bypass");
                }
                for(const auto &item:CanyonFord::cargo)
                    check(a.blocked(add(f.at(item.x,f.halfSpan+item.z),{0,.85f,0}),radius),"cargo has no collision");
            }
            if(boundary)++coast;
            else {++bends;check(t.riverRooms.size()==3 && t.riverRooms[1]==0,"three basins");}
            check(f.halfSpan>4 && length(f.flow)>.99f && length(f.across)>.99f,"degenerate crossing");
            auto point=[&](float x,float z){auto p=f.at(x,z);p.y=.85f;return p;};
            const auto mid=point(0,0);
            check(t.riverSample(mid).distance<.001f && !t.waterBlocked(mid),"deck away from course");
            auto safe=[&](Vector3 p){check(!t.waterBlocked(p),"content in deep water");};
            for(const auto &item:a.keys)safe(item.position);
            for(const auto &prop:a.floorProps)safe(mul(add(prop.bounds.min,prop.bounds.max),.5f));
            for(const auto &item:a.breakables)safe(mul(add(item.bounds.min,item.bounds.max),.5f));
            for(const auto &item:mesh.decorations)
                if(item.excluded==CanyonDecoration::Exclusion::None)safe(item.position);
            for(float sign:{-1.f,1.f}) {
                const auto p=point(0,sign*(f.halfSpan+.4f)),q=point(0,-sign*(f.halfSpan+.4f));
                check(!a.blocked(p,radius) && !a.blocked(q,radius) && a.clear(p,q,radius),"bridge approach");
                auto v=p;
                for(int i=0;i<128;++i)v=a.move(v,mul(sub(q,p),1.f/128),radius);
                check(planarDistance(v,q)<.005f,"walking the bridge");
                if(boundary) {
                    const auto from=point(sign*4,-f.halfSpan-2),to=point(sign*4,f.halfSpan+2);
                    check(!t.waterClear(from,to,radius) && !a.clear(from,to,radius),"bypassed deep river");
                }
            }
            std::cout<<(boundary?" boundary ":" bend ")<<f.room+1<<" OK"<<std::endl;
        }
    }
    check(coast && bends && deep && wade,"river coverage");
    std::cout<<"PASS "<<coast<<" boundary and "<<bends<<" interior crossings, "
             <<deep<<" deep samples, "<<wade<<" shallow samples"<<std::endl;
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
Simulation canyon(int seed,float scale,int minimum,int maximum,int count=9,CanyonLandscape landscape={}) {
    return Simulation(seed,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,0,
                 ExpeditionPacing::Compact,defaultMechanics(),scale,minimum,maximum,.26f,
                 true,1,true,true,true,true,true,true,1,1,MonstroTuning{},DukeTuning{},
                 false,25,RoomPropsTuning{},true,true,false,true,true,true,count,100,landscape);
}
void checkDryChannels(const Arena &a, const CanyonAppearance &view) {
    const CanyonPassages dry(a,view,PassageScenery::DryCreek);
    const auto &grid=view.surface;
    const auto checkSite=[&](Vector3 p,float radius) {
        const auto road=grid.roadSample(p);
        check(road.distance>road.width+radius+1,"wash touched the wagon road shoulder");
        if (!grid.river.empty()) {
            const auto river=grid.riverSample(p);
            check(river.distance>river.width+radius+.9f,"wash reached riverbank");
        }
        for (const auto &room : a.rooms) {
            const auto half=mul(sub(room.bounds.max,room.bounds.min),.5f);
            check(std::abs(p.x-room.center.x)>half.x*.5f+radius ||
                  std::abs(p.z-room.center.z)>half.z*.5f+radius,"wash reached room centre");
        }
        for (float x=-radius; x<=radius; x+=.4f)
            for (float z=-radius; z<=radius; z+=.4f)
                check(!view.nearWater(add(p,{x,0,z})),"wash touched wet terrain");
    };
    check(dry.detail.patches.size()<=3,"too many washes");
    std::vector<bool> used(a.roomCount());
    for (const auto &patch : dry.detail.patches) {
        const auto &pass=a.passages.at(patch.link);
        check(std::find(grid.roadPassages.begin(),grid.roadPassages.end(),int(patch.link))
              ==grid.roadPassages.end(),"wash on road link");
        for (int id : pass.rooms) {
            check(!used[id],"two creeks joined the same room");
            used[id]=true;
            const auto &box=a.rooms[id].bounds;
            check(std::any_of(dry.detail.deposits.begin(),dry.detail.deposits.end(),[&](const GroundDeposit &d) {
                const auto p=d.centre;
                return p.x>box.min.x+1 && p.x<box.max.x-1 && p.z>box.min.z+1 && p.z<box.max.z-1;
            }),"wash ended outside room");
        }
        for (const auto &stone : patch.stones) checkSite(stone.position,stone.span*.5f);
    }
    for (const auto &d : dry.detail.deposits) checkSite(d.centre,d.radius);
}

// Put a short crossing directly into an otherwise usable channel. A failed
// attempt must leave no pieces behind when the next link is tried.
void checkObstructedChannel(const Arena &a, CanyonAppearance view) {
    const CanyonPassages normal(a,view,PassageScenery::CreeksAndSlides);
    check(normal.detail.layers.positive!=Sediment::None,"expected unobstructed channel");
    const auto link=normal.detail.patches.front().link;
    const auto &path=a.passages[link];
    const auto mid=horizontal(mul(add(path.from,path.to),.5f));
    const auto &marks=normal.detail.deposits;
    const auto p=std::min_element(marks.begin(),marks.end(),[&](const auto &l,const auto &r) {
        return planarDistance(l.centre,mid)<planarDistance(r.centre,mid);
    })->centre;
    auto reject=[&] {
        CanyonTrailDetail trial;
        check(!trial.addPath(a,view,link,Sediment::Clay) && trial.deposits.empty() && trial.patches.empty(),
              "obstructed channel left sediment or gravel on the route");
    };
    auto &grid=view.surface;
    const auto offset=add(p,{7.5f,0,0});
    grid.road={{sub(offset,{0,0,2}),1.4f,0},{add(offset,{0,0,2}),1.4f,4}};
    CreekStyles custom;
    custom.placement.extraGap=5;
    check(CanyonTrailDetail{}.addPath(a,view,link,Sediment::Clay) &&
          !CanyonTrailDetail{}.addPath(a,view,link,Sediment::Clay,custom),
          "extra margin rejects a close parallel road");
    grid.road={{sub(p,{2,0,0}),1.4f,0},{add(p,{2,0,0}),1.4f,4}};
    reject();
    grid.road.clear();
    const int x=int((p.x-grid.x)/grid.step), z=int((p.z-grid.z)/grid.step);
    view.waterCells.at(z*(grid.width-1)+x)=1;
    reject();
}

void checkWindArch(const Arena &a,const CanyonAppearance &view,const CanyonPassages &paths,bool reference) {
    CreekStyles off;
    off.placement.windArch=false;
    const CanyonPassages plain(a,view,PassageScenery::CreeksAndSlides,off);
    check(!plain.windArch && plain.detail.patches.size()==paths.detail.patches.size() &&
          plain.detail.deposits.size()==paths.detail.deposits.size(),"wind arch switch changed existing trails");
    if (reference) {
        check(paths.windArch && paths.windArch->link==4 && paths.windArch->left==1 &&
              paths.windArch->right==1 && planarDistance(paths.windArch->centre,{-21.78f,0,22.52f})<.001f,
              "selected seed 42 wind arch moved or stretched");
        check(!CanyonPassages(a,view,PassageScenery::Original).windArch,"arch on Original");
    }
    if (!paths.windArch) return;
    const auto &site=*paths.windArch;
    const auto &edge=a.passages.at(site.link);
    check(!edge.secret && edge.from.y<1 && edge.to.y<1,"arch on secret or elevated passage");
    for (const auto &patch:paths.detail.patches)
        check(patch.link!=site.link,"arch on a creek or slide");
    auto roof=site.mesh();
    check(roof.triangles.size()==504,"unexpected wind arch silhouette");
    bool buried[2]{};
    for (const auto &face:roof.triangles) for (auto p:face) {
        check(!view.nearWater(p),"arch reaches water");
        if (p.y<view.height(p.x,p.z)-.1f)
            buried[dot(sub(p,site.centre),site.across)>0]=true;
        p.y=.85f;
        for (const auto &link:a.passages) for (const auto &gate:link.gates)
            check(!sphereBox(p,.4f,gate),"arch over encounter seal");
    }
    check(buried[0] && buried[1],"unsupported arch leg");
    bool spansRoad=false;
    for (int z=-16;z<=16;++z) for (int x=-28;x<=28;++x) {
        const auto p=site.point(.25f*x,.25f*z);
        if (!view.insideSurvey(p)) continue;
        for (const auto &[u,v,w]:roof.triangles) {
            const auto hit=GetRayCollisionTriangle({p,{0,1,0}},u,v,w);
            if (!hit.hit) continue;
            check(hit.point.y>2.5f,"low wind arch over walkable ground");
            if (!x && !z) spansRoad=true;
        }
    }
    check(spansRoad,"arch does not cross passage");
}
void checkDryBasin(const Arena &a, const CanyonAppearance &view, const CanyonTrailDetail &trails,
                   int seed, int scale) {
    CreekStyles styles;
    check(!CanyonDryBasin::plan(a,view,trails,styles),"basin must be opt-in");
    styles.dryRiverBasin=true;
    check(!CanyonDryBasin::plan(a,view,{},styles),"basin without a dry creek");
    auto basin=CanyonDryBasin::plan(a,view,trails,styles);
    if (scale==110 && (seed==42 || seed==72))
        check(basin && basin->room==(seed==42 ? 1 : 5),"missing reviewed dry basin");
    if (scale==110 && seed==8) check(!basin,"basin in a through bend or river room");
    if (!basin) return;
    const auto &r=a.rooms.at(basin->room);
    check(basin->room>0 && r.kind==RoomKind::Combat && !r.secret && !r.flooded && r.center.y<1,
          "basin in protected room");
    int mouths=0;
    for (const auto &patch:trails.patches) if (patch.creek) {
        const auto &edge=a.passages.at(patch.link);
        for (int end:{0,1}) if (edge.rooms[end]==basin->room) {
            ++mouths;
            const auto &tip=trails.deposits.at(patch.channelStart+(end ? patch.channelSamples-1 : 0));
            check(patch.link==basin->link && planarDistance(tip.centre,basin->bed.at(0).centre)<tip.radius,
                  "detached dry basin");
            for (const auto &d:basin->bed)
                check(d.strength*tip.strength>0 && d.mask==GroundMask::Soil,"basin changed creek material");
        }
    }
    check(mouths==1 && !basin->gravel.empty(),"basin interrupted the continuous creek");
    auto clear=[&](Vector3 p,float radius) {
        check(CanyonTrailDetail::clearGround(a,view,p,radius,0,true) && view.supports(p,radius,.045f),
              "basin outside supported dry edge");
        for (const auto &edge:a.passages) for (const auto &gate:edge.gates)
            check(planarDistance(p,Vector3Clamp(p,gate.min,gate.max))>=radius+.84f,"basin on a gate");
    };
    for (size_t i=0;i<basin->bed.size();++i) {
        const auto &d=basin->bed[i];
        clear(d.centre,d.radius);
        check(!i || std::any_of(basin->bed.begin(),basin->bed.begin()+i,[&](const auto &other) {
            return planarDistance(d.centre,other.centre)<.8f*(d.radius+other.radius);
        }),"isolated mud patch");
    }
    for (const auto &stone:basin->gravel) clear(stone.position,stone.span*.6f);
    auto again=CanyonDryBasin::plan(a,view,trails,styles);
    check(again && again->room==basin->room && again->gravel.size()==basin->gravel.size() &&
          distance(again->gravel.front().position,basin->gravel.front().position)==0,"basin rerolled");
}
void checkCreekBend(const Arena &a, const CanyonAppearance &view, int seed, int scale) {
    constexpr auto mixed=PassageScenery::CreeksAndSlides;
    CreekStyles styles;
    CanyonPassages paths(a,view,mixed,styles);
    auto &d=paths.detail;
    const auto old=d.deposits;
    const auto sites=d.patches.size();
    styles.continuousCreeks=false;
    check(!CanyonCreekBend::extend(a,view,paths,styles),"disabled creek extension");
    styles.continuousCreeks=true;
    const bool joined=CanyonCreekBend::extend(a,view,paths,styles);
    checkDryBasin(a,view,d,seed,scale);
    if (scale==110 && (seed==42 || seed==26))
        check(joined && d.patches.back().link==(seed==42 ? 8u : 7u),"reviewed creek bend");
    if (scale==110 && seed==72) check(!joined,"no suitable second passage");
    check(d.patches.size()==sites+size_t(joined),"at most one extra passage");
    const auto first=sites ? d.patches.front().channelSamples : 0;
    for (size_t i=0;i<old.size();++i) {
        const auto &p=old[i], &q=d.deposits.at(i);
        check(distance(p.centre,q.centre)==0 && p.radius==q.radius && p.mask==q.mask &&
              (p.strength==q.strength || (joined && i<first && q.strength>=0 && q.strength<p.strength)),
              "creek switch moved a trail or changed a lake or landslide");
    }
    if (!joined) {
        check(d.deposits.size()==old.size(),"unusable creek left a partial bend");
        return;
    }
    const auto &extension=d.patches.back();
    const auto &edge=a.passages[extension.link];
    check(!edge.secret && (!paths.windArch || paths.windArch->link!=extension.link) &&
          extension.creek && !extension.stones.empty(),"invalid creek extension");
    const auto extra=d.deposits.size()-extension.channelSamples;
    check(extra>old.size(),"missing bend");
    if (scale==110 && (seed==42 || seed==26))
        check(extra-old.size()==(seed==42 ? 74u : 58u),"approved sweeping bend missing");
    for(size_t i=old.size();i<d.deposits.size();++i) {
        const auto &q=d.deposits[i];
        check(q.strength>=0 && CanyonTrailDetail::clearGround(a,view,q.centre,q.radius,0,true),
              "creek crossed a road, water or protected floor");
        if (i>old.size() && i<extra)
            check(planarDistance(q.centre,d.deposits[i-1].centre)<=q.radius,"disconnected creek bend");
    }
    auto touches=[&](size_t endpoint,size_t begin,size_t end) {
        const auto &tip=d.deposits[endpoint];
        for(size_t i=begin;i<end;++i) {
            const auto &q=d.deposits[i];
            if(q.strength>0 && planarDistance(tip.centre,q.centre)<tip.radius+q.radius) return true;
        }
        return false;
    };
    check(touches(old.size(),0,first) && touches(extra-1,extra,d.deposits.size()),"open creek end");
    for (int limit:{0,1,2,3}) {
        styles.placement.creekLimit=limit;
        CanyonPassages trial(a,view,mixed,styles);
        const auto base=trial.detail.patches.size();
        bool extended=CanyonCreekBend::extend(a,view,trial,styles);
        if (!limit) check(!extended,"zero creek limit");
        if (limit==1) check(extended,"one creek can span two passages");
        if (!extended) continue;
        const auto link=trial.detail.patches.back().link;
        int shared=0;
        for (size_t i=0;i<base;++i) {
            const auto &patch=trial.detail.patches[i];
            check(patch.link!=link,"bend crossed another trail");
            if(patch.creek)
                for(int r:a.passages[patch.link].rooms)for(int other:a.passages[link].rooms)
                    shared+=r==other;
        }
        check(shared==1,"joined unrelated creeks");
    }
}
void checkTrailScenes(const Arena &arena, const CanyonAppearance &view, int seed, int scale) {
    CanyonPassages paths(arena,view,PassageScenery::CreeksAndSlides);
    CanyonCreekBend::extend(arena,view,paths,{});
    const auto &trails=paths.detail;
    for (const auto &patch : trails.patches) if (patch.creek) {
        check(patch.channelSamples>1 && patch.channelStart+patch.channelSamples<=trails.deposits.size(),
              "invalid painted channel span");
        for (size_t j=patch.channelStart;j<patch.channelStart+patch.channelSamples;++j) {
            const auto &d=trails.deposits[j];
            check(d.mask==GroundMask::Soil && (j==patch.channelStart ||
                  planarDistance(d.centre,trails.deposits[j-1].centre)<3.5f),"channel crossed a lake or another path");
        }
    }
    const auto sites=CanyonTrailScenes::plan(arena,view,trails,{});
    if (seed==42 && scale==110)
        check(sites.wreck && sites.snag && sites.station,"seed 42 has both bare shoulders and a shallow bank");
    if (seed==72 && scale==110)
        check(!sites.station,"keep the special room and bridge approach free of washing equipment");
    if (sites.station) {
        const auto &s=*sites.station;
        const auto &room=arena.rooms.at(s.room);
        check(!room.secret && (room.kind==RoomKind::Combat || room.kind==RoomKind::Empty) && view.ford,
              "washing station requires an ordinary riverbank");
        const auto water=rotateY({1,0,0},s.table.yaw);
        const auto towards=sub(s.shore,s.table.position);
        check(dot(unit(towards),water)>.999f && length(towards)<2.3f &&
              dot(sub(s.box.position,s.table.position),water)<-1,"table drains to water and box stays inland");
        for (float side : {-.32f,0.f,.32f}) {
            const auto w=add(s.shore,rotateY({.26f,0,side},s.table.yaw));
            const float depth=CanyonTerrain::WaterLevel-view.height(w.x,w.z);
            check(depth>0 && depth<=CanyonTerrain::WadeDepth,"outlet faces deep or missing water");
        }
        for (float x : {-.556f,.556f}) for (float z : {-.378f,.378f}) {
            auto foot=add(s.table.position,rotateY(mul({x,0,z},s.table.scale),s.table.yaw));
            check(std::abs(view.height(foot.x,foot.z))<.0121f,"unsupported screening table leg");
        }
        for (const auto &piece : {s.table,s.box,s.pan}) {
            const auto p=piece.position;
            const auto road=view.surface.roadSample(p);
            check(std::abs(view.height(p.x,p.z))<.004f && road.distance>road.width &&
                  !view.ford->excludesPlant(p,1.f),"station touches water, tracks, waterfall or bridge");
            for (const auto &boat : view.canoes)
                for (const auto &stop : boat.stops)
                    check(planarDistance(p,stop.shore)>3.f,"station at a canoe landing");
        }
    }
    if (seed==42 && scale==110)
        check(sites.camp.has_value(),"seed 42 has a sheltered camp site before plant placement");
    if (sites.camp) {
        const auto &camp=*sites.camp;
        const auto &where=arena.rooms.at(camp.room);
        check(camp.room>0 && !where.secret && (where.kind==RoomKind::Combat || where.kind==RoomKind::Empty) &&
              (!view.camp || arena.roomAt(view.camp->contact())!=camp.room),
              "sleeper must have an ordinary room away from the campfire");
        const auto yaw=camp.bed.yaw-Pi*.5f;
        auto at=[&](float x,float z){return add(camp.bed.position,rotateY({x,0,z},yaw));};
        auto height=[&](float x,float z){const auto p=at(x,z);return view.height(p.x,p.z);};
        check(height(0,-3.3f)>1.64f && height(1.25f,-3.3f)>.84f && height(-1.25f,-3.3f)>.84f &&
              height(3.8f*camp.side,-.2f)>.84f && height(3.8f*camp.side,-1.7f)>.84f,
              "cot requires shelter behind and to one side");
        for (float z:{1.f,2.f,3.f}) {
            auto step=add(at(-1.36f*camp.side,z),{0,.85f,0});
            check(arena.roomAt(step)==camp.room && !arena.blocked(step,.52f),"camp approach is blocked");
        }
        for (bool bed:{true,false}) {
            const auto &piece=bed?camp.bed:camp.seat;
            const auto road=view.surface.roadSample(piece.position);
            check(!view.nearWater(piece.position) && road.distance>road.width+.5f,
                  "camp must be off the road and dry");
            for (float x:{-1.f,0.f,1.f}) for (float z:{-1.f,1.f}) {
                const auto foot=bed ? Vector3{z*.539f,0,x*1.536f} : Vector3{x*1.32f,0,z*.091f};
                const auto p=add(piece.position,rotateY(mul(foot,piece.scale),piece.yaw));
                check(std::abs(view.height(p.x,p.z))<.003f,"unsupported camp prop");
            }
        }
        if (sites.station)
            check(planarDistance(sites.station->table.position,camp.bed.position)>=10,"camp crowds washing station");
    }
    if (sites.watering) {
        const auto &stop=*sites.watering;
        const auto &where=arena.rooms.at(stop.room);
        check(!where.secret && (where.kind==RoomKind::Combat || where.kind==RoomKind::Empty),
              "watering stop in protected room");
        check(view.surface.roadSample(stop.road).distance<.001f &&
              planarDistance(stop.road,stop.trough.position)<6.f,"watering stop too far from the wagon road");
        check(view.height(stop.bank.x,stop.bank.z)<CanyonTerrain::WaterLevel &&
              planarDistance(stop.bank,stop.trough.position)<8.001f,"watering stop lacks nearby water");
        const auto side=rotateY({1,0,0},stop.trough.yaw);
        const auto offset=sub(stop.post.position,stop.trough.position);
        check(std::abs(std::abs(dot(side,offset))-1.27f)<.001f &&
              std::abs(dot(side,rotateY({1,0,0},stop.post.yaw)))<.001f,"rail should run beside drinking space");
        for (float z:{1.f,1.8f,2.6f}) {
            const auto step=add(stop.trough.position,rotateY({0,.85f,z},stop.trough.yaw));
            check(arena.roomAt(step)==stop.room && !arena.blocked(step,.56f),"no space for a horse");
            if (z==2.6f)
                check(arena.clear(step,add(stop.road,{0,.85f,0}),.5f),"road approach to watering stop blocked");
        }
        for (bool rail:{false,true}) {
            const auto &piece=rail?stop.post:stop.trough;
            for (float x:{-1.f,1.f}) for (float z:{-1.f,1.f}) {
                const Vector3 base{x*(rail?.99f:.89f),0,z*(rail?.08f:.32f)};
                auto p=add(piece.position,rotateY(mul(base,piece.scale),piece.yaw));
                const auto track=view.surface.roadSample(p);
                check(std::abs(view.height(p.x,p.z))<.004f && track.distance>track.width &&
                      !view.ford->excludesPlant(p,.5f),"unsupported or obstructing a crossing");
            }
        }
    }
    if (seed==38 && scale==110) {
        check(sites.watering.has_value(),"road and river meet at a usable stop on seed 38");
        auto missing=view;
        missing.surface.road.clear();
        check(!CanyonTrailScenes::plan(arena,missing,trails,{}).watering,"watering stop without a road");
        missing.surface.road=view.surface.road;
        missing.surface.river.clear();
        check(!CanyonTrailScenes::plan(arena,missing,trails,{}).watering,"watering stop without water");
    }
    if (seed==14 && scale==110)
        check(!sites.wreck && !sites.snag,"do not force a scene on an unsuitable floor");
    for (const auto &site : {sites.wreck,sites.snag}) if (site)
        for (const auto &piece : {site->main,site->cargo}) {
            const auto p=piece.position;
            const auto road=view.surface.roadSample(p);
            check(road.distance>road.width && !view.nearWater(p) && std::abs(view.height(p.x,p.z))<.01f,
                  "prop on the wagon road, in water or above the ground");
            for (const auto &r : arena.rooms)
                if (r.secret || r.kind==RoomKind::Boss)
                    check(!sphereBox(add(p,{0,.85f,0}),.25f,r.bounds),"trail scene in a hidden or boss room");
        }
    if (sites.wreck)
        check(view.surface.roadSample(sites.wreck->bend).distance<.01f,"wreck unrelated to painted road");
    if (sites.snag) {
        const auto &site=*sites.snag;
        check(std::any_of(trails.deposits.begin(),trails.deposits.end(),[&](const auto &d) {
            return distance(site.bend,d.centre)<.001f && planarDistance(site.cargo.position,d.centre)>1.f &&
                   planarDistance(site.cargo.position,d.centre)<d.radius+.55f;
        }),"barrel must sit at the edge of a dry creek");
    }
    const std::array<Box,1> blocked{{{{-1000,-1,-1000},{1000,3,1000}}}};
    const auto none=CanyonTrailScenes::plan(arena,view,trails,blocked);
    check(!none.wreck && !none.snag && !none.station && !none.camp && !none.watering,"blocked shoulder left partial props");
    if (seed==42 && scale==110) {
        auto straight=view;
        straight.surface.road={{{-50,0,0},1.4f,0},{{0,0,0},1.4f,50},{{50,0,0},1.4f,100}};
        const auto empty=CanyonTrailScenes::plan(arena,straight,{},{});
        check(!empty.wreck && !empty.snag,"straight road and no creek must stay empty");
        straight.surface.river.clear();
        check(!CanyonTrailScenes::plan(arena,straight,trails,{}).station,"no washing station without a river");
    }
}
// Exercise the same floor roll used by the live View control. Comparing the
// actual anchors catches a second random draw even if the counts still match.
void checkVistaDistribution(const Arena &arena,const CanyonAppearance &view,
                            const std::vector<CanyonVista> &sites) {
    VistaSettings options;
    check(sites.size()<=size_t(options.limit),"exceeded vista limit");
    const int roll=CanyonVista::floorRoll(arena.visualSeed);
    check(roll>=1 && roll<=100,"invalid vista roll");
    for(int chance:{0,roll-1}) {
        options.chance=chance;
        check(CanyonVista::plan(arena,view,options).empty(),"opened below the floor roll");
    }
    options.chance=roll;
    const auto atRoll=CanyonVista::plan(arena,view,options);
    check(atRoll.size()==sites.size(),"changed count at the floor roll");
    auto same=[](const CanyonVista &a,const CanyonVista &b) {
        return a.kind==b.kind && a.room==b.room && distance(a.lip,b.lip)==0 &&
               distance(a.outward,b.outward)==0 && a.phase==b.phase;
    };
    for(size_t i=0;i<sites.size();++i) {
        const auto &site=sites[i];
        const auto &room=arena.rooms.at(site.room);
        check(same(site,atRoll[i]),"rerolled a landscape");
        check(site.room>0 && !room.secret && room.center.y<=1.f &&
              (room.kind==RoomKind::Combat || room.kind==RoomKind::Empty) &&
              site.solid(view) && site.clear(arena,view.surface),"unsafe vista site");
        check(!arena.blocked(site.world({0,.85f,-2.5f}),.55f),"blocked vista approach");
        if(i)check(site.kind!=sites.front().kind && site.separate(sites.front()),
                   "duplicate or overlapping landscapes");
    }
    // A cap of one or a single enabled kind always follows the independent
    // planner, even on a floor where choosing a pair moves the first lip.
    options.join=false;
    const auto independent=CanyonVista::plan(arena,view,options);
    if(sites.size()==2 && sites[0].valley) {
        check(sites[1].valley && sites[0].valley->safe(arena,view) &&
              sites[0].bed()==sites[1].bed(),"invalid paired site");
    } else {
        check(sites.size()==independent.size(),"pair search lost an independent vista");
        for(size_t i=0;i<sites.size();++i)
            check(same(sites[i],independent[i]),"pair fallback moved an overlook");
    }
    options.join=true;
    options.limit=1;
    const auto one=CanyonVista::plan(arena,view,options);
    check(one.size()==std::min(size_t(1),independent.size()) &&
          (one.empty() || (same(one.front(),independent.front()) && !one.front().valley)),
          "cap changed first independent vista");
    options.limit=2;
    options.enabled.fill(false);
    check(CanyonVista::plan(arena,view,options).empty(),"closed selection exposed a valley");
    if(!independent.empty()) {
        options.enabled[size_t(independent.front().kind)]=true;
        const auto single=CanyonVista::plan(arena,view,options);
        check(single.size()==1 && same(single.front(),independent.front()),"single scene repeated or moved");
    }
}

// Optional longer seed scan. The default suite uses the same checks on its
// existing fixtures. Output one row per floor, including enclosed ones.
void vistaDistribution(int first,int last) {
    check(first>0 && first<=last && last<=1000000,"expected an inclusive seed range from 1 to 1000000");
    constexpr const char *names[]={"cabin","ranch","mine","oasis","canyon"};
    std::cout<<"seed,scale,min_half_tiles,max_half_tiles,roll,count,room1,scene1,x1,z1,dx1,dz1,room2,scene2,x2,z2,dx2,dz2\n";
    for(int seed=first;seed<=last;++seed) {
        for(auto [scale,lo,hi]:{std::array<int,3>{110,7,9},{75,7,9},{100,7,9},{125,7,9},
                                {150,7,9},{75,5,5},{150,10,10}}) {
            try {
                const auto sim=canyon(seed,scale*.01f,lo,hi);
                const auto &a=sim.arena;
                const auto &v=*a.canyon->basin();
                const auto sites=CanyonVista::plan(a,v,{});
                checkVistaDistribution(a,v,sites);
                std::cout<<seed<<','<<scale<<','<<lo<<','<<hi<<','<<CanyonVista::floorRoll(a.visualSeed)
                         <<','<<sites.size();
                for(const auto &site:sites)
                    std::cout<<','<<site.room+1<<','<<names[size_t(site.kind)]<<','<<site.lip.x<<','<<site.lip.z
                             <<','<<site.outward.x<<','<<site.outward.z;
                for(size_t i=sites.size();i<2;++i)std::cout<<",,,,,,";
                std::cout<<'\n';
            } catch(const std::exception &e) {
                std::cerr<<"seed "<<seed<<" scale "<<scale<<" range "<<lo<<"-"<<hi<<" ";
                throw;
            }
        }
    }
}

// The original paired valleys need both of their outer clearings at ground level.
Simulation vistaFixture(int seed,float scale,int minimum,int maximum) {
    CanyonLandscape landscape;
    landscape.plateaus.enabled=false;
    return canyon(seed,scale,minimum,maximum,9,landscape);
}
void connectedValleys() {
    using Yard=CanyonHomestead;
    VistaSettings options;
    options.scale=VistaScale::Wide;
    for(int seed:{43,100,87,42,72}) {
        const auto sim=vistaFixture(seed,1.1f,7,9);
        const auto &a=sim.arena;
        const auto &view=*a.canyon->basin();
        options.join=false;
        const auto old=CanyonVista::plan(a,view,options);
        options.join=true;
        const auto sites=CanyonVista::plan(a,view,options);
        check(old.size()==sites.size(),"a valley join changed the number of openings");
        for(size_t i=0;i<sites.size();++i) {
            const auto &site=sites[i];
            check(!old[i].valley && site.kind==old[i].kind && site.room==old[i].room &&
                  distance(site.lip,old[i].lip)==0 && site.scale==old[i].scale &&
                  site.bed()==old[i].bed(),"a shared valley changed an existing site");
            check(site.valley.has_value()==(seed==43 || seed==100),"wrong shared valley eligibility");
            check(site.openBanks==!site.valley,"independent cut through a shared valley");
        }
        if(sites.size()!=2 || !sites.front().valley)continue;
        const auto &link=*sites.front().valley;
        check(link.safe(a,view) && link.river==(seed==43),"unsafe terrain or water mismatch");
        for(float d=0;d<link.length;d+=.25f) {
            const auto p=link.position(d);
            const auto &site=sites[sites[1].covers(p)?1:0];
            const auto q=site.local(p);
            auto hit=site.contact(view,q.x,q.z);
            check(hit.hit && std::abs(hit.point.y-site.bed())<.05f,"break across shared valley floor");
        }
        if(link.river) {
            const auto &from=sites[link.source],&to=sites[1-link.source];
            check(from.span()==1.125f && to.span()==1.125f && from.bed()==CanyonVista::Floor,
                  "wide valley should give more room at the same depth");
            const auto rows=Yard::riverRows(from,to);
            const auto path=Yard::joinedCourse(rows,6.1f*from.span(),1.9f*to.span());
            check(path.back().along>link.length+35,"shared stream misses an overlook");
            for(size_t i=1;i<rows.size();++i) {
                const auto &l=rows[i-1],&r=rows[i];
                auto forward=sub(r.p,l.p);
                check(length(forward)<1.25f && Vector3CrossProduct(forward,r.half).y>0 &&
                      Vector3CrossProduct(forward,l.half).y>0,"folded stream");
                if(!link.covers(r.p))continue;
                const auto &site=to.covers(r.p)?to:from;
                const auto q=site.local(r.p);
                auto hit=site.contact(view,q.x,q.z);
                check(hit.hit && std::abs(hit.point.y-site.bed())<.05f,"dry gap in shared stream");
            }
        }
        auto shut=options;
        shut.limit=1;
        const auto single=CanyonVista::plan(a,view,shut);
        check(single.size()==1 && !single[0].valley,"valley left behind at one vista");
        shut.limit=2;
        shut.enabled.fill(false);
        shut.enabled[size_t(VistaKind::Mine)]=shut.enabled[size_t(VistaKind::Canyon)]=true;
        const auto split=CanyonVista::plan(a,view,shut);
        check(split.size()==2 && !split[0].valley && !split[1].valley,"joined unequal valley depths");
    }
}

void preferredVistaPairs() {
    // Default plateaus, bridges and room sizing. The independent planner
    // has one opening on 10 and 55, and two unrelated ones on 56.
    for(int seed:{10,55,56}) {
        const auto sim=canyon(seed,1.1f,7,9);
        const auto &a=sim.arena;
        const auto &view=*a.canyon->basin();
        VistaSettings settings;
        settings.join=false;
        const auto old=CanyonVista::plan(a,view,settings);
        check(old.size()==(seed==56 ? 2 : 1) && !old.front().valley,"independent controls changed");
        const auto sites=CanyonVista::plan(a,view,{});
        checkVistaDistribution(a,view,sites);
        check(sites.size()==2 && sites[0].valley && sites[1].valley &&
              sites[0].room!=sites[1].room && !sites[0].openBanks && !sites[1].openBanks,
              "failed to prefer a connected pair");
        const auto &link=*sites[0].valley;
        check(link.river && sites[0].hasWater() && sites[1].hasWater(),"paired creek missing");
        auto floorAt=[&](Vector3 p) {
            const auto &site=sites[sites[1].covers(p)?1:0];
            const auto q=site.local(p);
            auto hit=site.contact(view,q.x,q.z);
            check(hit.hit && std::abs(hit.point.y-site.bed())<.05f,"break across shared valley floor");
        };
        for(float d=0;d<link.length;d+=.25f)floorAt(link.position(d));
        const auto rows=CanyonHomestead::riverRows(sites[link.source],sites[1-link.source]);
        for(size_t i=1;i<rows.size();++i) {
            const auto &l=rows[i-1],&r=rows[i];
            const auto forward=sub(r.p,l.p);
            check(length(forward)<1.25f && Vector3CrossProduct(forward,r.half).y>0 &&
                  Vector3CrossProduct(forward,l.half).y>0,"folded stream at a paired vista");
            if(link.covers(r.p))floorAt(r.p);
        }
        settings.join=true;
        settings.enabled={false,false,true,false,true};
        auto incompatible=CanyonVista::plan(a,view,settings);
        check(incompatible.size()==old.size() && !incompatible[0].valley,
              "joined mine and deep canyon at unequal depths");
    }
}

void openVistas() {
    for(int seed:{34,72}) {
        const auto sim=canyon(seed,1.1f,7,9);
        const auto &a=sim.arena;
        const auto *routes=highRoutes::get(a);
        check(routes && routes->lifted(5),"missing default plateau in room 6");
        const auto sites=CanyonVista::plan(a,*a.canyon->basin(),{});
        if(seed==34) {
            check(routes->links.size()==1 && sites.size()==1 && sites.front().room==4,
                  "default bridge and vista should coexist with the plateau");
            const auto &view=*a.canyon->basin();
            VistaSettings compact;
            compact.openBanks=false;
            const auto prior=CanyonVista::plan(a,view,compact);
            const auto &site=sites.front();
            check(prior.size()==1 && prior.front().kind==site.kind && prior.front().room==site.room &&
                  distance(prior.front().lip,site.lip)==0 && distance(prior.front().outward,site.outward)==0 &&
                  prior.front().bed()==site.bed(),"widening moved a single overlook");
            const auto &old=prior.front();
            check(!old.openBanks && old.halfWidth()==24 && old.reach()==41 && site.openBanks &&
                  site.clear(a,view.surface) && site.solid(view),"unsafe or irreversible larger cut");
            int before=0,after=0;
            for(float z=1;z<site.reach();z+=.5f)for(float x=-site.halfWidth();x<site.halfWidth();x+=.5f) {
                const auto p=site.world({x,5,z});
                before+=old.height(p)<.5f*site.bed();
                after+=site.height(p)<.5f*site.bed();
            }
            std::cout<<"single vista "<<before<<" -> "<<after<<" samples below half depth, "
                     <<site.halfWidth()*2<<" by "<<site.reach()<<std::endl;
            check(after>before*1.1f,"single vista still feels enclosed at half depth");
        } else
            check(sites.empty() && routes->links.empty(),"raised room must not retain its ground-level vista");
    }
    connectedValleys();
    preferredVistaPairs();
    // Opposite windings must agree on every new ledge crossing. A gap
    // between sectors would expose the hidden plane beneath the wash.
    const Vector3 a{0,CanyonVista::Floor,0},b{10,.55f,0};
    auto edges=[&](PitTriangle input) {
        std::vector<std::pair<float,float>> hits;
        double area=0;
        CanyonVista::strata(input,[&](const PitTriangle &face,Color tint){
            const auto [u,v,w]=face;
            area+=std::abs((v.x-u.x)*(w.z-u.z)-(v.z-u.z)*(w.x-u.x))*.5;
            for(auto p:face) {
                check(std::isfinite(p.y) && p.y>=CanyonVista::Floor && p.y<=b.y,"bad vista shelf");
                if(p.z==0) hits.push_back({p.x,p.y});
                if(tint.g==255) check(p.y==CanyonVista::Floor,"sloping sand");
            }
        });
        check(std::abs(area-10)<.0001,"gap or overlap in rock layers");
        std::sort(hits.begin(),hits.end());
        hits.erase(std::unique(hits.begin(),hits.end()),hits.end());
        return hits;
    };
    const auto left=edges({a,b,{2,-6,2}}), right=edges({b,a,{5,-4,-2}});
    check(left==right && left.size()>10,"unwelded canyon bands");
    using Yard=CanyonHomestead;
    const auto library=Yard::load(sourceAssetDirectory()/"western/homestead.mesh");
    check(library[Yard::Cabin].triangles.size()==5134 && library[Yard::Barn].triangles.size()==9910,
          "incomplete Frontier buildings");
    check(library[Yard::Windmill].triangles.size()==1913 && library[Yard::Rotor].triangles.size()==356,
          "incomplete Western wind pump");
    {
        const auto sim=vistaFixture(5,1.5f,10,10);
        const auto &a=sim.arena;
        const auto &v=*a.canyon->basin();
        VistaSettings settings;
        settings.join=false;
        const auto sites=CanyonVista::plan(a,v,settings);
        checkVistaDistribution(a,v,CanyonVista::plan(a,v,{}));
        check(sites.size()==2 && sites[0].separate(sites[1]) && sites[0].kind!=sites[1].kind,
              "lost a second independent overlook or repeated a landscape");
        settings.scale=VistaScale::Varied;
        const auto varied=CanyonVista::plan(a,v,settings);
        check(varied.size()==2 && varied[0].separate(varied[1]) &&
              varied[0].scale!=varied[1].scale && varied[0].scale!=VistaScale::Original &&
              varied[1].scale!=VistaScale::Original,"expected two independently sized vistas");
        settings.scale=VistaScale::Original;
        settings.limit=1;
        const auto one=CanyonVista::plan(a,v,settings);
        check(one.size()==1 && one[0].kind==sites[0].kind && distance(one[0].lip,sites[0].lip)==0,
              "limit changed primary overlook");
        settings.enabled.fill(false);
        check(CanyonVista::plan(a,v,settings).empty(),"disabled scenes still generated");
        settings.limit=2;
        settings.enabled[size_t(VistaKind::Mine)]=true;
        check(CanyonVista::plan(a,v,settings).size()==1,"repeated the same mine");
    }
    int openings=0, fallback=0, cabins=0, barns=0;
    for (int seed:{2,42,72,34,10}) for (int scale:{75,110,150}) {
        const int lo=scale==75?5:scale==150?10:7, hi=scale==110?9:lo;
        const auto sim=vistaFixture(seed,scale*.01f,lo,hi);
        const auto &a=sim.arena;
        const auto &v=*a.canyon->basin();
        checkVistaDistribution(a,v,CanyonVista::plan(a,v,{}));
        VistaSettings classic;
        classic.join=false;
        classic.enabled={true,true,false,false,false};
        const auto sites=CanyonVista::plan(a,v,classic);
        auto settings=classic;
        settings.ridges=true;
        const auto joined=CanyonVista::plan(a,v,settings);
        check(joined.size()==sites.size(),"a scenic ridge changed vista eligibility");
        if (scale==110 && (seed==2 || seed==72 || seed==34 || seed==10)) check(!sites.empty(),"lost outer clearing");
        if (scale==110 && seed==42) check(sites.empty(),"opening on an unsuitable floor");
        if (sites.empty()) { ++fallback; continue; }
        ++openings;
        const auto &original=sites.front();
        const auto &changed=joined.front();
        check(!original.ridges && changed.ridges && original.kind==changed.kind &&
              original.room==changed.room && distance(original.lip,changed.lip)==0 &&
              distance(original.outward,changed.outward)==0,"a ridge moved the overlook");
        int rear=0;
        for(const auto &t:v.triangles) for(auto p:t.vertices) {
            if(original.height(p)==changed.height(p))continue;
            const auto q=changed.local(p);
            check(q.z>4,"ridge changed the playable rim");
            if(q.z>23.8f)++rear;
        }
        check(rear>0,"unchanged rear wall");
        // Exercise both profiles on precisely the same basin.
        auto verify=[&](const CanyonVista &site) {
            const auto &r=a.rooms[site.room];
            check(site.room>0 && !r.secret && r.center.y<1 &&
                  (r.kind==RoomKind::Combat || r.kind==RoomKind::Empty),"vista at a protected site");
            const auto repeat=CanyonVista::plan(a,v,classic);
            const auto *again=repeat.empty()?nullptr:&repeat.front();
            check(again && again->room==site.room && distance(again->lip,site.lip)==0 &&
                  distance(again->outward,site.outward)==0,"unstable rim");
            for(auto kind:{VistaKind::Cabin,VistaKind::Ranch,VistaKind::Mine,VistaKind::Oasis,VistaKind::Canyon}) {
                auto alt=site;
                alt.kind=kind;
                if (alt.hasWater()) {
                    for(float x:{-alt.waterEdge(),alt.waterEdge()}) for(float side:{-1.23f,0.f,1.23f}) {
                        auto p=alt.contact(v,x,alt.stream(x)+side*alt.streamWidth(x));
                        check(p.hit && p.point.y>Yard::waterLevel(alt),"exposed end of water ribbon");
                    }
                    if (site.ridges && scale==110 && (seed==2 || seed==10)) {
                        check(alt.hasBend() && alt.stream(-7*alt.bankSide())>18,
                              "missing downstream bend");
                        check(alt.stream(11*alt.bankSide())==original.stream(11*alt.bankSide()),
                              "bend moved the spring");
                    }
                } else check(!alt.hasBend(),"river spur in a dry valley");
                auto yard=Yard::plan(alt,v);
                const auto staticCount=yard.pieces.size();
                CanyonVistaLife life;
                auto off=classic;
                off.horses=off.windmill=off.chimney=off.campfire=false;
                yard.populate(alt,v,off,life);
                check(!life.chimney && !life.fire && !life.axle && life.horses.empty() &&
                      yard.pieces.size()==staticCount,"disabled activity changed the yard");
                yard.populate(alt,v,classic,life);
                check(std::none_of(yard.pieces.begin(),yard.pieces.end(),
                      [](const auto &piece){return piece.kind==Yard::Tower;}),"retired water tower beside windmill");
                if(kind!=VistaKind::Cabin)check(!life.chimney && !life.fire,"fire outside cabin yard");
                if(kind!=VistaKind::Ranch)check(!life.axle && life.horses.empty(),"livestock outside ranch");
                auto dry=[&](Vector3 world) {
                    const auto p=alt.local(world);
                    const auto hit=alt.contact(v,p.x,p.z);
                    return hit.hit && std::abs(hit.point.y-p.y)<.03f &&
                           p.z>alt.stream(p.x)+alt.streamWidth(p.x)+.25f;
                };
                if(life.fire)check(dry(*life.fire),"fire on water or in the air");
                for(const auto &h:life.horses)
                    check(dry(h.feet) && std::abs(length(h.facing)-1)<1e-4f,"horse on unsupported bank");
                if(life.axle) {
                    CanyonCrossing::Section set,fan;
                    yard.append(set,alt,library,0,&fan);
                    check(fan.triangles.size()==356,"lost rotor when vegetation hidden");
                    for(const auto &face:fan.triangles)for(auto vertex:face) {
                        const auto delta=sub(vertex,life.axle->centre);
                        check(std::abs(dot(delta,life.axle->axis))<.2f && length(delta)<1.32f,"misaligned rotor");
                    }
                }
                if(scale==110 && (seed==2 || seed==10)) {
                    if(kind==VistaKind::Cabin)check(life.fire && life.chimney,"missing reviewed hearth");
                    if(kind==VistaKind::Ranch)check(life.axle && !life.horses.empty(),"missing reviewed ranch");
                }
            }
            for(auto kind:{VistaKind::Mine,VistaKind::Canyon,VistaKind::Oasis}) {
                auto alt=site;
                alt.kind=kind;
                const auto view=Yard::plan(alt,v);
                auto count=[&](auto kind){
                    return std::count_if(view.pieces.begin(),view.pieces.end(),
                                         [&](const auto &p){return p.kind==kind;});
                };
                for(const auto &piece:view.pieces) {
                    if(piece.kind<Yard::Cactus || (piece.kind>=Yard::Portal && piece.kind<=Yard::Crate))
                        check(Yard::supported(alt,v,piece),"unsupported structure in vista");
                    const auto p=piece.position;
                    const auto hit=alt.contact(v,p.x,p.z);
                    check(hit.hit && std::abs(hit.point.y-p.y)<.13f,"floating scenic asset");
                }
                if(kind==VistaKind::Mine) {
                    check(!alt.hasWater() && count(Yard::Portal)==1 && count(Yard::Boards)==1 &&
                          count(Yard::Headframe)==1 && count(Yard::Shed)==1,"missing mine yard");
                } else if(kind==VistaKind::Oasis) {
                    check(alt.hasWater() && alt.streamWidth(0)>5*alt.span() && count(Yard::DesertTree)>0 &&
                          count(Yard::Reeds)>0,"missing oasis");
                } else {
                    check(!alt.hasWater() && alt.bed()<CanyonVista::Floor && count(Yard::Shed)==0,
                          "inhabited or shallow canyon");
                }
            }
            const auto yard=Yard::plan(site,v);
            int houses=0;
            for(const auto &piece:yard.pieces) {
                const auto &p=piece.position;
                auto hit=site.contact(v,p.x,p.z);
                check(hit.hit && std::abs(p.y-hit.point.y)<.13f,"floating bank detail");
                check(std::abs(p.z-site.stream(p.x))>site.streamWidth(p.x),"detail in the creek");
                if(piece.kind<Yard::Cactus)check(Yard::supported(site,v,piece),"unsupported structure");
                if(piece.kind==Yard::Cabin){++cabins;++houses;}
                if(piece.kind==Yard::Barn){++barns;++houses;}
            }
            check(houses<=1 && (scale!=110 || houses==1),"missing or duplicate homestead");
            auto submerged=Yard::Piece{Yard::Cabin,{0,site.bed(),site.stream(0)},0,.6f};
            check(!Yard::supported(site,v,submerged),"building on water");
            CanyonCrossing::Section bare,planted;
            yard.append(bare,site,library,0);
            yard.append(planted,site,library,250);
            check(bare.triangles.size()<planted.triangles.size(),"vegetation density ignored");
            int flat=0;
            for(int z=6;z<33;++z) for(int x=-18;x<=18;++x) {
                auto hit=site.contact(v,x*site.span(),site.along(z));
                if(hit.hit && std::abs(hit.point.y-site.bed())<.02f)++flat;
            }
            check(flat>320,"narrow valley bed");
            const auto course=Yard::course(site);
            check(course.size()>2 && course.front().along==0 && course.back().along>=32*site.span(),
                  "missing lower river course");
            for(size_t j=0;j<course.size();++j) {
                const auto &sample=course[j];
                const auto q=site.local(sample.position);
                check(q.y==Yard::waterLevel(site) && std::abs(q.z-site.stream(q.x))<.001f &&
                      sample.width>0 && sample.width<site.streamWidth(q.x),"creek highlights outside the valley");
                if(j)check(sample.along>course[j-1].along &&
                           (q.x-site.local(course[j-1].position).x)*site.bankSide()<0,
                           "creek current flows back into the falls");
            }
            // A reflection's centre can be in the creek while one of its
            // corners sits on dry sand. Check the moving quads at the bends.
            Yard::Motion motion;
            CanyonCrossing::Section rocks,water;
            const auto falls=Yard::spring(site,{},{},a.visualSeed,rocks,water,motion,course);
            for(double time:{0.,.25,1.25,4.,9.,17.,23.}) {
                size_t triangle=0;
                motion.pose(course,falls,time,[](Vector3,float extent){return extent;},
                    [&](Vector3 a,Vector3 b,Vector3 c,Color) {
                        if(triangle++>=2*motion.glints.size())return;
                        for(auto p:{a,b,c}) {
                            const auto q=site.local(p);
                            const float step=Yard::BankStep,x=std::floor(q.x/step)*step;
                            auto edge=[&](float side){
                                auto z=[&](float u){return site.stream(u)+side*site.streamWidth(u);};
                                return std::lerp(z(x),z(x+step),(q.x-x)/step);
                            };
                            check(q.z>=edge(-1) && q.z<=edge(1),"moving glint on dry sand");
                        }
                    });
            }
            for(float x=-12;x<=12;x+=.5f) {
                auto hit=site.contact(v,x*site.span(),site.stream(x*site.span()));
                check(hit.hit && hit.point.y<site.bed()+.04f,"broken stream");
            }
            std::cout<<"lower ground samples "<<flat<<" buildings "<<houses<<" pieces "<<yard.pieces.size()<<std::endl;
            const auto player=site.world({0,.85f,-2.5f});
            check(!a.blocked(player,.48f),"inaccessible overlook");
            const auto stop=a.move(player,mul(site.outward,9.f),.48f);
            check(site.local(stop).z<1 && a.blocked(site.world({0,.85f,4}),.48f),
                  "swept movement crossed the edge");
            auto blocked=v.surface;
            blocked.river.push_back({site.world({0,0,10}),1});
            check(!site.clear(a,blocked),"vista cut a river");
            blocked.river.pop_back();
            blocked.road.push_back({site.lip,1});
            check(!site.clear(a,blocked),"vista cut a road");
            const auto hole=site.opening();
            float low=0;
            for (const auto &t:v.triangles) for (auto p:t.vertices) {
                const float y=site.height(p);
                if (y==p.y) continue;
                const auto q=site.local(p);
                check(t.rock && p.y>CanyonTerrain::WalkableHeight && y<p.y && std::isfinite(y),
                      "vista displaced a contact or raised a shelf");
                if (y<0) {
                    check(q.z>=hole.min.z && q.z<=hole.max.z && std::abs(q.x)<hole.max.x,
                          "negative vista vertex under intact sand");
                    low=std::min(low,y);
                }
                for (const auto &other:a.rooms)
                    if (other.secret || other.kind==RoomKind::Boss)
                        check(p.x<other.bounds.min.x || p.x>other.bounds.max.x ||
                              p.z<other.bounds.min.z || p.z>other.bounds.max.z,"changed a protected wall");
            }
            check(std::abs(low-site.bed())<.01f,"drop outside expected depth");
            for (float j=-4;j<=hole.max.z+3;++j) for (float i=-hole.max.x-3;i<=hole.max.x+3;++i) {
                const auto p=site.world({i+.31f,1,j+.21f});
                const auto q=site.local(p);
                const bool cut=q.z>hole.min.z && q.z<hole.max.z && std::abs(q.x)<hole.max.x;
                check(cut==(j>=2 && j+.21f<site.reach() && std::abs(i+.31f)<site.halfWidth()),
                      "sand mask missed the edge");
                if (cut) check(v.height(p.x,p.z)>.1f && !v.insideSurvey(p),"opening in playable ground");
            }
            std::cout<<"vista "<<seed<<" scale "<<scale<<" room "<<site.room+1<<" low "<<low<<std::endl;
        };
        verify(original);
        verify(changed);
        for(auto mode:{VistaScale::Intimate,VistaScale::Expansive}) {
            auto profile=classic;
            profile.scale=mode;
            const auto next=CanyonVista::plan(a,v,profile);
            check(next.size()==sites.size() && next.front().kind==original.kind &&
                  distance(next.front().lip,original.lip)==0,"size changed vista selection");
            const auto &site=next.front();
            if(scale==110 && seed==2)check(site.scale==mode,"review size fell back");
            if(scale==110 && seed==10 && mode==VistaScale::Expansive)
                check(site.scale==VistaScale::Original,"broad cut exposed a nearby floor");
            if(site.scale==VistaScale::Original) {
                check(mode==VistaScale::Expansive,"unexpected fallback");
                continue;
            }
            const bool small=mode==VistaScale::Intimate;
            check((site.bed()>original.bed())==small && (site.reach()<original.reach())==small &&
                  (site.halfWidth()<original.halfWidth())==small,"size did not change all three dimensions");
            verify(site);
        }
    }
    check(openings && fallback && cabins && barns,"missing vista variant or fallback");
    std::cout<<"Cabins "<<cabins<<" barns "<<barns<<std::endl;
    std::cout<<"PASS "<<openings<<" overlooks, "<<fallback<<" unchanged"<<std::endl;
}
void checkCollapsedShelf(const Arena &a) {
    CanyonProps props;
    const auto &view=*a.canyon->basin();
    const CanyonRoomEdge rim{a,view,{},{},props};
    const auto site=CanyonCollapse::plan(rim,{},-1,-1);
    check(site.has_value(),"expected a suitable dry cliff");
    const auto &r=a.rooms.at(site->room);
    check(site->room && r.kind==RoomKind::Combat && !r.secret && !r.flooded && r.center.y<1,
          "collapse entered a protected room");
    const auto alternate=CanyonCollapse::plan(rim,{},site->room,-1);
    check(!alternate || alternate->room!=site->room,"collapse shared an occupied room");
    // The mirrored profile on seed 12 used to offset shadows into the rock.
    constexpr float sandHeight=-.05f;
    const auto surface=site->mesh(rim,{},{},sandHeight);
    const auto top=cliffPalette(canyonRock::shelves[4].colour);
    int caps=0;
    for (size_t i=0;i<surface.triangles.size();++i) {
        const auto tint=surface.colors[i];
        if (tint.r!=top.r || tint.g!=top.g || tint.b!=top.b) continue;
        const auto &[p,q,t]=surface.triangles[i];
        check(Vector3CrossProduct(sub(q,p),sub(t,p)).y>0,"inverted collapse cap");
        ++caps;
    }
    check(caps>0,"missing sandstone cap");

    // One normalized triangle per chip exposes the full height of each
    // fragment without loading the Western asset pack or a graphics context.
    constexpr CanyonCrossing::Triangle chip[] = {
        {Vector3{-.5f,-.5f,0},Vector3{.5f,-.5f,0},Vector3{0,.5f,0}}
    };
    const auto scattered=site->mesh(rim,{},chip,sandHeight);
    bool small=false,large=false;
    for(size_t i=surface.triangles.size();i<scattered.triangles.size();++i) {
        const auto &[base,other,peak]=scattered.triangles[i];
        check(base.y<=sandHeight && peak.y>sandHeight,"floating or buried collapse fragment");
        const float span=(peak.y-base.y)/.68f;
        if(span<.15f)small=true;
        if(span>.25f) {
            large=true;
            check(std::abs(base.y+.28f*span)<.00001f,"grounded collapse fragment moved");
        }
    }
    check(small && large,"expected both small and large collapse fragments");
}
void wagonTracks() {
    checkCollapsedShelf(canyon(12,1.10f,7,9).arena);
    {
        auto s=canyon(38,1.10f,7,9);
        checkTrailScenes(s.arena,*s.arena.canyon->basin(),38,110);
    }
    {
        auto s=canyon(26,1.10f,7,9);
        checkCreekBend(s.arena,*s.arena.canyon->basin(),26,110);
    }
    size_t painted=0,skipped=0,through=0,shorter=0;
    size_t creekTexels=0,slideTexels=0,passes=0,interior=0,boundary=0;
    for(int seed:{72,42,8,14})for(int scale:{75,110,150}) {
        const int lo=scale==75?5:scale==150?10:7,hi=scale==110?9:lo;
        auto s=canyon(seed,scale*.01f,lo,hi);
        const auto &a=s.arena;
        const auto &survey=*a.canyon;
        const auto &mesh=*survey.basin();
        const auto &visual=mesh.surface;
        const auto &road=visual.road;
        const auto &links=visual.roadPassages;
        check((links.size()==1 || links.size()==2) && visual.roadRooms.size()==links.size()+1,
              "expected one two- or three-room wagon road");
        check(!road.empty() && road.front().along==0 && road.back().along>10,"missing continuous road");
        if(links.size()==2)++through;
        else ++shorter;
        for(size_t i=0;i<links.size();++i) {
            const auto [u,v]=a.passages.at(links[i]).rooms;
            const int from=visual.roadRooms[i],to=visual.roadRooms[i+1];
            check(((from==u && to==v) || (from==v && to==u)) &&
                  std::find(survey.roadPassages.begin(),survey.roadPassages.end(),links[i])!=survey.roadPassages.end(),
                  "wagon road left the ground route");
        }
        size_t cursor=0;
        for(int link:survey.roadPassages) {
            const auto &trail=survey.trails[link];
            check(!a.passages[link].secret && trail.size()>12,"ordinary ground passage");
            for(size_t i=0;i<trail.size();++i) {
                const auto &sample=survey.road.at(cursor++);
                check((sample.along==0)==(i==0) && planarDistance(sample.position,trail[i])<.0001f,
                      "gameplay road changed");
            }
            const bool selected=std::find(links.begin(),links.end(),link)!=links.end();
            const float distanceToRoad=visual.roadSample(trail[trail.size()/2]).distance;
            check(selected ? distanceToRoad<.001f : distanceToRoad>2,"extra or missing wagon trail");
        }
        check(cursor==survey.road.size(),"extra gameplay tracks");
        for(size_t i=1;i<road.size();++i) {
            const auto &p=road[i];
            const auto &previous=road[i-1];
            const float step=distance(previous.position,p.position);
            check(step>0 && step<1.5f && std::abs(previous.along+step-p.along)<.001f,
                  "broken wagon path");
            if(survey.roadSample(p.position).distance>.01f)
                check(mesh.supports(p.position,1.75f,.04f),"bend crosses bank or rock");
        }
        if(mesh.camp)for(auto p:{mesh.camp->ring,mesh.camp->wood}) {
            const auto sample=visual.roadSample(p);
            check(sample.distance>sample.width+.79f,"track through camp");
        }

        GroundSurface ground;
        ground.prepare(a,{});
        Image atlas=LoadImageFromTexture(ground.texture());
        const float x=a.bounds.min.x-8,z=a.bounds.min.z-8;
        constexpr float pitch=.25f;
        check(atlas.data && atlas.width==1+int(std::ceil((a.bounds.max.x+8-x)/pitch)),"ground atlas scale");
        auto markAt=[&](Vector3 p) {
            return GetImageColor(atlas,int(std::round((p.x-x)/pitch)),int(std::round((p.z-z)/pitch)));
        };
        for(int link:survey.roadPassages) {
            const auto &trail=survey.trails[link];
            const auto mark=markAt(trail[trail.size()/2]);
            if(std::find(links.begin(),links.end(),link)!=links.end())
                check(mark.g>220,"selected passage has no road");
            else {
                check(mark.g==0 && mark.b==0,"unselected passage still painted");
                ++skipped;
            }
        }
        for(int row=0;row<atlas.height;++row)for(int col=0;col<atlas.width;++col) {
            const auto mark=GetImageColor(atlas,col,row);
            if(!mark.b&&!mark.g)continue;
            const auto h=mesh.height(x+col*pitch,z+row*pitch);
            check(h>CanyonTerrain::WaterLevel && h<.18f,"painted water or cliff");
            ++painted;
        }
        for(const auto &p:road) {
            check(mesh.height(p.position.x,p.position.z)>CanyonTerrain::WaterLevel,"road divided by water");
            if(p.along>=5 && p.along<=road.back().along-5)
                check(markAt(p.position).g>190,"gap in the painted road");
        }
        if(seed==72 && scale==110) {
            checkCollapsedShelf(a);
            check(visual.roadRooms==std::vector<int>{4,0,1},"seed 72 keeps only the wagon bend");
            const auto center=a.rooms.front().center;
            const auto turn=std::min_element(road.begin(),road.end(),[&](const auto &l,const auto &r) {
                return planarDistance(center,l.position)<planarDistance(center,r.position);
            });
            check(turn!=road.begin() && turn+1!=road.end() && turn->along>5 &&
                  planarDistance(center,turn->position)>1 && planarDistance(center,turn->position)<2.5f,
                  "missing entrance bend");
            const auto tangent=unit(sub((turn+1)->position,(turn-1)->position));
            auto mark=[&](float side) {
                const auto p=add(turn->position,mul({-tangent.z,0,tangent.x},side));
                return markAt(p);
            };
            const float wheel=.68f+.055f*std::sin(turn->along*.31f);
            check(mark(0).g>220 && mark(0).b==0 && mark(-wheel).b>100 && mark(wheel).b>100,
                  "missing paired wheel marks through the bend");
        }
        checkDryChannels(a,mesh);
        checkCreekBend(a,mesh,seed,scale);
        checkTrailScenes(a,mesh,seed,scale);
        if (seed==72 && scale==110) checkObstructedChannel(a,mesh);
        const CanyonPassages paths(a,mesh,PassageScenery::CreeksAndSlides);
        checkWindArch(a,mesh,paths,seed==42 && scale==110);
        if (!paths.detail.deposits.empty()) {
            ground.prepare(a,{},paths.detail.deposits);
            Image trial=LoadImageFromTexture(ground.texture());
            check(trial.data && atlas.width==trial.width && atlas.height==trial.height,"ground detail atlas size");
            for (int row=0; row<atlas.height; ++row) for (int col=0; col<atlas.width; ++col) {
                const auto before=GetImageColor(atlas,col,row), after=GetImageColor(trial,col,row);
                check(before.r==after.r && before.g==after.g && before.b==after.b,
                      "sediment changed existing soil or wagon marks");
                if (after.a==128) continue;
                check(!before.b && !before.g,"sediment over wagon tracks");
                if (after.a>128) ++creekTexels;
                else ++slideTexels;
            }
            if (seed==72 && scale==110) {
                CreekStyles options;
                options.placement.creekLimit=2;
                const CanyonPassages both(a,mesh,PassageScenery::CreeksAndSlides,options);
                ground.prepare(a,{},both.detail.deposits);
                check(ground.slideTexture().id!=0,"third material needs a separate mask");
                Image slide=LoadImageFromTexture(ground.slideTexture());
                check(slide.data && slide.width==trial.width && slide.height==trial.height,"slide mask resolution");
                for(int row=0; row<slide.height; ++row) for(int col=0; col<slide.width; ++col)
                    check(GetImageColor(slide,col,row).r==std::min<int>(128,GetImageColor(trial,col,row).a),
                          "extra creek changed the slide");
                UnloadImage(slide);
                ground.prepare(a,{},paths.detail.deposits);
                check(!ground.slideTexture().id,"default scene releases extra mask");
            }
            UnloadImage(trial);
        }
        CreekStyles styles;
        styles.placement.mountainPasses=styles.placement.riverbankTrails=true;
        const CanyonPassages trails(a,mesh,PassageScenery::CreeksAndSlides,styles);
        const auto &detail=trails.detail;
        const auto offset=paths.detail.deposits.size();
        check(detail.patches.size()==paths.detail.patches.size() && detail.deposits.size()>=offset,
              "footpaths displaced C2 sites");
        for (size_t i=0;i<offset;++i) {
            const auto &d=detail.deposits[i], &old=paths.detail.deposits[i];
            check(distance(d.centre,old.centre)==0 && d.strength==old.strength &&
                  d.radius==old.radius && d.mask==old.mask,"changed creek or slide imprint");
        }
        check(detail.layers.footpaths==(detail.deposits.size()>offset),"unused footpath mask");
        for (size_t i=offset;i<detail.deposits.size();++i) {
            const auto &d=detail.deposits[i];
            const auto p=d.centre;
            const auto road=visual.roadSample(p);
            check(d.mask==GroundMask::Footpath && road.distance>road.width+d.radius,"trail over wagon road");
            check(!mesh.ford || !mesh.ford->excludesPlant(p,d.radius),"trail over bridge or pier");
            for (const auto &boat:mesh.canoes) for (const auto &stop:boat.stops)
                check(planarDistance(p,stop.shore)>d.radius+1.5f,"trail over boat stop");
            if (d.strength>0) {
                check(!mesh.crossing->rises.empty(),"mountain trail without incline");
                ++passes;
                continue;
            }
            check(mesh.insideSurvey(p) && std::abs(mesh.height(p.x,p.z))<.01f,"inaccessible bank");
            for (int j=0;j<16;++j) {
                const auto q=add(p,rotateY({d.radius,0,0},Pi*.125f*j));
                check(mesh.height(q.x,q.z)>CanyonTerrain::WaterLevel,"trail in river");
            }
            if (visual.riverKind==CanyonRiverKind::Interior) ++interior;
            if (visual.riverKind==CanyonRiverKind::Boundary) ++boundary;
        }
        for (const auto &s:trails.trailStones) {
            check(std::abs(mesh.height(s.position.x,s.position.z))<.01f &&
                  (!mesh.ford || !mesh.ford->excludesPlant(s.position,.5f*s.span)),"loose stones off bank");
            for (const auto &link:a.passages) for (const auto &gate:link.gates)
                check(!sphereBox(s.position,.5f+.5f*s.span,gate),"trail gravel at seal");
        }
        ground.prepare(a,{},detail.deposits);
        check(bool(ground.trailTexture().id)==detail.layers.footpaths,"trail atlas allocation");
        if (detail.layers.footpaths) {
            Image mask=LoadImageFromTexture(ground.trailTexture());
            check(mask.data && mask.width==atlas.width && mask.height==atlas.height,"trail mask resolution");
            for (int row=0;row<mask.height;++row) for (int col=0;col<mask.width;++col) {
                const auto value=GetImageColor(mask,col,row).r;
                if (value==128) continue;
                const auto road=GetImageColor(atlas,col,row);
                check(!road.b && !road.g,"footpath over wagon tracks");
                if (value<128)
                    check(mesh.height(x+col*pitch,z+row*pitch)>CanyonTerrain::WaterLevel,"painted water");
            }
            UnloadImage(mask);
            ground.prepare(a,{},paths.detail.deposits);
            check(!ground.trailTexture().id,"trail mask left enabled");
        }
        UnloadImage(atlas);
    }
    check(passes && interior && boundary,"missing mountain or riverbank coverage");
    std::cout<<"Footpath samples, mountain "<<passes<<", interior "<<interior<<", boundary "<<boundary<<"\n";
    check(creekTexels && slideTexels,"missing gravel or sandstone dust mask");
    check(through && shorter && skipped && painted,"missing route coverage");
    std::cout<<"PASS 12 floors, "<<through<<" through roads, "<<shorter<<" shorter roads, "
             <<skipped<<" unmarked passages, "<<painted<<" painted texels\n";
}
void canoeTravel() {
    int total=0;
    for(int seed:{715,72,42,8,14})for(int scale:{75,110,150}) {
        const int lo=scale==75?5:scale==150?10:7,hi=scale==110?9:lo;
        auto s=canyon(seed,scale*.01f,lo,hi);
        const auto &field=*s.arena.canyon;
        const auto &survey=*field.basin();
        std::cout<<"seed "<<seed<<" scale "<<scale<<" river rooms "<<field.riverRooms.size()
                 <<" routes "<<survey.canoes.size()<<std::endl;
        // The original 715 beaches admit zero, one and two routes as the
        // rooms grow. A new pier must not create another connection.
        const size_t expected=seed==715 ? (scale==75?0:scale==110?1:2) : field.riverRooms.size()-1;
        check(survey.canoes.size()==expected,"river connections changed");
        for(const auto &route:survey.canoes) {
            ++total;
            for(const auto &p:route.course) {
                check(field.height(p.position.x,p.position.z)<CanyonTerrain::WaterLevel &&
                      !survey.ford->onDeck(p.position),"canoe leaves water or crosses bridge");
            }
            for(int from:{0,1}) {
                const auto &bank=route.stops[from];
                const auto &far=route.stops[1-from];
                if(survey.ford->landing() && survey.ford->room==bank.room) {
                    check(survey.ford->onLanding(bank.shore),"canoe skipped the bridge landing");
                    const auto pose=route.pose(from,0);
                    for(float end:{-2.25f,0.f,2.25f}) {
                        const auto tip=add(pose.position,mul(pose.forward,end));
                        check(!survey.ford->onDeck(tip) && field.height(tip.x,tip.z)<CanyonTerrain::WaterLevel,
                              "canoe grounded at pier");
                    }
                }
                auto trial=std::make_unique<Simulation>(s);
                trial->jumpDebug(bank.room,false);
                if(!trial->roomClear)trial->clearRoomDebug();
                trial->player.position=bank.shore;
                check(!trial->arena.blocked(bank.shore,.48f),"departure obstructed");
                check(!trial->canoePrompt().empty(),"no boarding prompt");
                const auto original=trial->player.position;
                Input press;press.interact=true;
                trial->roomClear=false;
                trial->step(press);
                check(!trial->canoeTrip,"escape during combat");
                trial->roomClear=true;
                if(route.passage>=0) {
                    auto &p=trial->arena.passages[route.passage];
                    p.sealed[from]=true;
                    trial->step(press);
                    check(!trial->canoeTrip,"escaped through a seal");
                    p.sealed[from]=false;
                    p.locked=true;
                    trial->arena.rebuildWalls();
                    trial->keys=0;trial->keyedDoorCost=2;
                    trial->step(press);
                    check(!trial->canoeTrip && p.locked && trial->keys==0,"keyless canoe unlock");
                    trial->goldenKey=from==1;
                    trial->keys=3;
                }
                trial->step(press);
                check(trial->canoeTrip && trial->validCanoeTrip(),"boarding denied");
                if(route.passage>=0)check(!trial->arena.passages[route.passage].locked &&
                    trial->keys==(from?3:1),"shared door cost or golden key");
                const auto shots=trial->stats.shots;
                Input busy;busy.dodge=busy.fire=busy.interact=busy.placeDynamite=true;
                busy.movement={1,0,0};
                for(int tick=0;trial->canoeTrip && tick<1800;++tick) {
                    const auto old=trial->player.position;
                    trial->step(busy);
                    check(distance(old,trial->player.position)<.5f,"non-continuous canoe trip");
                }
                check(!trial->canoeTrip && trial->room==far.room &&
                      distance(trial->player.position,far.shore)<.01f &&
                      !trial->arena.blocked(trial->player.position,.48f) &&
                      distance(original,trial->player.position)>5,"bad disembarkation");
                check(trial->rooms[far.room].visited && trial->stats.shots==shots && trial->player.dodge<=0,
                      "room activation or input leaked during passage");
            }
        }
    }
    // Both sides of the hairpin need a route. A room rock overlaps one
    // surveyed landing after room contents are populated.
    auto bend=canyon(59,1.1f,7,9);
    const auto &links=bend.arena.canyon->basin()->canoes;
    check(links.size()==2,"hairpin blocked by bridge");
    bool adjusted=false;
    for(const auto &route:links) {
        const int from=route.side(0);
        check(from>=0,"interior river skips the entrance");
        const auto &far=route.stops[1-from];
        auto trip=std::make_unique<Simulation>(bend);
        trip->player.position=route.stops[from].shore;
        const auto cross=[&](int target) {
            if(!trip->roomClear)trip->clearRoomDebug();
            Input press;press.interact=true;
            trip->step(press);
            check(trip->canoeTrip && trip->validCanoeTrip(),"hairpin boarding failed");
            for(int i=0;trip->canoeTrip && i<900;++i)trip->step({});
            check(!trip->canoeTrip && trip->room==target &&
                  !trip->arena.blocked(trip->player.position,.48f),"rock at hairpin landing");
        };
        cross(far.room);
        const float delta=distance(trip->player.position,far.shore);
        check(delta<=1.201f,"landed too far from the canoe");
        adjusted|=delta>.01f;
        cross(0);
        ++total;
    }
    check(adjusted,"missing rock obstruction witness");
    FloorDimensions d;
    d.canyonJunction=d.canyonCrossing=d.smallerRooms=true;
    d.canyonRooms=9;
    Arena dry(72,MissionTheme::Canyon,false,false,StoryRoom::None,9,d);
    check(dry.canyon->basin()->canoes.empty(),"canoe generated on dry ground");
    std::cout<<"PASS "<<total<<" canoe routes both ways, scales, locks, seals, dry floor and combat entry\n";
}
void riverAtlas() {
    int clipped=0,underKey=0,covered=0,hidden=0,leaks=0,falls=0;
    std::cout<<"seed rooms scale type room left_gap right_gap top_gap bottom_gap deck_alpha near_alpha far_alpha falls_x falls_y under_controls key_width\n";
    for(auto [seed,count]:riverCases)for(int percent:{75,110,111,150}) {
        auto s=canyon(seed,percent/100.f,percent==75?5:percent==150?10:7,percent==75?5:percent==150?10:9,count);
        const auto &a=s.arena;
        const auto &f=a.canyon->basin()->ford.value();
        const bool coast=a.canyon->riverKind==CanyonRiverKind::Boundary;
        const CanyonSurvey survey(a);
        constexpr int w=CanyonSurvey::Width,h=CanyonSurvey::Height;
        const auto &grid=a.canyon->basin()->surface;
        const auto target=survey.camera.target;
        const float extent=survey.camera.fovy*.5f*std::hypot(219.f,205.f)/219.f;
        const float east=target.x+survey.width*.5f;
        check(target.x-survey.width*.5f>=grid.x+3 && east<=grid.x+grid.step*(grid.width-1)-3 &&
              target.z-extent>=grid.z+12 && target.z+extent<=grid.z+grid.step*(grid.depth-1)-3,
              "atlas extends beyond generated terrain");
        for(const auto &room:a.rooms)if(room.secret)
            check(room.bounds.min.x>=east+10,"private mine entered terrain photo");
        auto project=[&](Vector3 p){p.y=.85f;return survey.pixel(p);};
        auto alpha=[&](const canyonInk::Mask &mask,float z) {
            const auto p=project(f.at(0,z));
            if(p.x<0||p.y<0||p.x>=w||p.y>=h)return -1;
            return int(mask[int(p.y)*w+int(p.x)]);
        };
        check(a.roomCount()==count && a.roomShownOnMap(f.room),"bridge owner must be public");
        const int start=s.room;
        if(start!=f.room) {
            check(!CanyonMap::seen(s,f.room),"unseen crossing fixture");
            if(alpha(canyonInk::fog(s,{}),0)>0)++leaks;
        }
        // Test discovery before the room has been cleared or marked visited.
        s.room=f.room;
        const auto mask=canyonInk::fog(s,{});
        const int centre=alpha(mask,0),nearBank=alpha(mask,-f.halfSpan),farBank=alpha(mask,f.halfSpan);
        if(std::min({centre,nearBank,farBank})<240)++hidden;
        if(start!=f.room) {
            s.room=start;
            s.rooms[f.room].visited=true;
            check(mask==canyonInk::fog(s,{}),"crossing vanished after leaving the room");
        }
        float left=w,right=w,top=h,bottom=h;
        for(float x:{-2.35f,2.35f})for(float z:{-f.halfSpan,f.halfSpan}) {
            auto p=project(f.at(x,z));
            left=std::min(left,p.x);right=std::min(right,w-p.x);
            top=std::min(top,p.y);bottom=std::min(bottom,h-p.y);
        }
        if(std::min({left,right,top,bottom})<0)++clipped;
        if(right<w-survey.keyLeft)++underKey;
        const auto fall=project(f.fall);
        if(fall.x<0||fall.x>=survey.keyLeft||fall.y<0||fall.y>=h)++falls;
        int overlap=0;
        for(auto [width,height]:{std::pair{640,480},{1024,768},{1280,800},{1920,1080}}) {
            const auto ui=CanyonMap::controls(a,width,height);
            const auto view=CanyonMap::viewport(width,height);
            const float scale=view.width/w;
            const Rectangle deck{view.x+left*scale,view.y+top*scale,(w-left-right)*scale,(h-top-bottom)*scale};
            for(auto panel:{ui.log,ui.location,ui.back})if(CheckCollisionRecs(deck,panel))++overlap;
        }
        covered+=overlap;
        std::cout<<seed<<' '<<count<<' '<<percent<<' '<<(coast?"boundary":"interior")<<' '<<f.room+1<<' '
                 <<left<<' '<<right<<' '<<top<<' '<<bottom<<' '<<centre<<' '<<nearBank<<' '<<farBank<<' '
                 <<fall.x<<' '<<fall.y<<' '<<overlap<<' '<<w-survey.keyLeft<<std::endl;
    }
    std::cout<<"ATLAS clipped "<<clipped<<" under key "<<underKey<<" obscured by controls "<<covered
             <<" hidden "<<hidden<<" revealed early "<<leaks<<" missing falls "<<falls<<std::endl;
    check(!(clipped||underKey||covered||hidden||leaks||falls),"river atlas");
}
// Test the whole shot path. Forcing the spent flag only checks the aftermath.
void shootFire(Simulation &s,Vector3 position) {
    bool placed=false;
    for(int i=0;i<8;++i) {
        const auto direction=rotateY({1,0,0},i*Pi/4);
        const auto stand=add(position,mul(direction,3.f));
        if(s.arena.roomAt(stand)!=s.room || s.arena.blocked(stand,.48f) ||
           !s.arena.clear(stand,position,.25f))continue;
        s.player.position=stand;
        placed=true;
        break;
    }
    check(placed,"no clear firing spot");
    const auto fire=[&]() -> const Enemy * {
        for(const auto &e:s.enemies)if(e.alive && e.monster==monsterId(33) &&
            e.environment && distance(e.position,position)<.01f)return &e;
        return nullptr;
    };
    const int room=s.room,initial=s.stats.shots;
    Input shot;
    shot.fire=true;
    shot.aim=position;
    shot.aimDirection=unit(horizontal(sub(position,s.player.position)));
    for(int t=0;t<360;++t) {
        s.step(shot);
        if(fire() && fire()->environment->spent)break;
    }
    const int shots=s.stats.shots-initial;
    std::cout<<"SHOOT room "<<room+1<<" shots "<<shots<<" spent "
             <<(fire() && fire()->environment->spent)<<std::endl;
    check(shots==3 && fire() && fire()->environment->spent && fire()->hp==1,
          "normal shots did not put out the fire");
    s.jumpDebug(room?0:1,false);
    s.jumpDebug(room,false);
    check(fire() && fire()->environment->spent,"fire relit on return");
    const auto hp=s.player.hp;
    s.walkWithoutInteraction(position);
    for(int tick=0;s.moveDestination() && tick<1500;++tick)s.step({});
    check(planarDistance(s.player.position,position)<.18f && s.player.hp==hp,"spent fire hurt player");
    s.player.position=s.arena.rooms[room].entry;
    const auto id=s.spawnMonster(monsterId(85),position);
    const float spiderHp=s.findEnemy(id)->hp;
    s.step({});
    check(s.findEnemy(id)->hp==spiderHp,"spent fire hurt spider");
}
void walkIntoCamp() {
    const auto original=canyon(42,1.1f,7,9);
    const auto &camp=original.arena.canyon->basin()->camp;
    check(camp.has_value(),"entrance fire");
    for(bool dodge:{false,true}) {
        auto s=std::make_unique<Simulation>(original);
        auto &player=s->player;
        const int before=player.hp;
        if(dodge) {
            player.position=camp->contact();
            player.dodge=.15f;
            s->step({});
            check(player.hp==before,"dodge should avoid fire");
        } else {
            s->walkWithoutInteraction(camp->contact());
            for(int i=0;i<2000 && s->moveDestination();++i)s->step({});
            check(planarDistance(player.position,camp->contact())<.18f && player.hp==before-1,"walk to campfire");
            s->step({});
            check(player.hp==before-1,"campfire ignored immunity");
        }
    }
    auto s=std::make_unique<Simulation>(original);
    const auto id=s->spawnMonster(monsterId(85),camp->contact());
    auto hp=s->findEnemy(id)->hp;
    s->step({});
    check(s->findEnemy(id) && s->findEnemy(id)->hp==hp-10,"campfire did not hurt spider");
    std::cout<<"PASS entrance fire, immunity, dodge, enemy damage"<<std::endl;
    auto shoot=std::make_unique<Simulation>(original);
    shootFire(*shoot,camp->contact());
    // A hostile shot that normally damages other bodies still ignores fire.
    // The fourth player pellet in one volley must clear the spent ring.
    auto volley=std::make_unique<Simulation>(original);
    auto &v=*volley;
    const auto other=v.spawnMonster(monsterId(33),v.arena.rooms[0].center);
    Event bullet;
    bullet.position=bullet.origin=add(camp->contact(),{-1.2f,0,0});
    bullet.direction={1,0,0};
    bullet.projectileHitsEnemies=true;
    bullet.hostile=true;
    auto fireShot=[&](){check(v.queueRoot(bullet),"queue camp shot");v.drainEvents();};
    fireShot();
    for(int i=0;i<5;++i)v.step({});
    check(campfireSteps(*entranceFire(v))==3 && v.projectiles.size()==1 &&
          v.projectiles.front().position.x>camp->ring.x,"enemy bullet stopped at camp");
    bullet.hostile=false;
    for(float damage:{.1f,4000.f,3.5f,20.f}) {bullet.damage=damage;fireShot();}
    for(int i=0;i<5;++i)v.step({});
    int struck=0,spent=0;
    for(const auto &burst:v.particleBursts) {
        struck+=burst.kind==ParticleEffect::FireHit;
        spent+=burst.kind==ParticleEffect::FireOut;
    }
    check(struck==2 && spent==1 && !campfireSteps(*entranceFire(v)) && v.projectiles.size()==2 &&
          v.projectiles.back().position.x>camp->ring.x,"exact three hits and pass-through");
    check(campfireSteps(*v.findEnemy(other))==3 && campfireSteps(*entranceFire(original))==3,
          "independent campfires and runs");
    std::cout<<"PASS hostile pass-through, same-step volley, independent fires and ash"<<std::endl;
}
void walkIntoFires(int seed) {
    auto s=canyon(seed,1.1f,7,9);
    s.multiplyInitialRoomEnemies(4);
    int fires=0;
    for(int room=1;room<s.arena.roomCount();++room) {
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
                if(spent) {
                    shootFire(*run,fire.position);
                    continue;
                }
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
        if(seed==13 && level==2 && scale==.75f && minimum==5 && maximum==5) {
            // Room 5's bank used to bury the west stair and its approach.
            const auto *routes=highRoutes::get(a);
            check(routes && routes->lifted(5),"preserve the plateau beside the west stair");
            const auto view=routes->paint(a,buildCanyonAppearance(a));
            const auto &branch=a.canyon->basin()->crossing->branches[0];
            check(!branch.empty(),"west stair survey");
            for(auto p:branch) {
                if(p.z > -CanyonCrossing::Ledge)continue;
                check(!a.blocked(p,.48f),"west stair blocked by plateau");
                check(view.height(p.x,p.z)<.1f,"sandstone covers the west stair");
            }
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
        auto walk=[&](Vector3 target,int room,std::string what,bool alreadyRouted=false) {
            const int from=s.room;
            const auto start=s.player.position;
            if(!alreadyRouted)s.walkWithoutInteraction(target);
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
            const bool locked=p.locked;
            if(locked) {
                const int before=s.keys;
                check(s.useDoor(link,side)&&!p.locked&&s.keys==before-1,"once-only payment");
                // Follow the actual unlock route, including seed 3's downhill landing on floor 3.
                const auto goal=s.moveDestination();
                check(goal&&distance(*goal,a.doorApproach(link,1-side))<=.05f,"unlock routes to far landing");
                ++locks;
            }
            walk(a.doorApproach(link,1-side),target,"cross "+std::to_string(link),locked);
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
    if(argc==4 && std::string(argv[1])=="--vista-distribution") {
        SetTraceLogLevel(LOG_ERROR);
        try {vistaDistribution(std::stoi(argv[2]),std::stoi(argv[3]));return 0;}
        catch(const std::exception &e) {std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}
    }
    if(argc==2 && std::string(argv[1])=="--vistas") {
        try {openVistas();return 0;}
        catch(const std::exception &e) {std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}
    }
    if(argc==2 && std::string(argv[1])=="--wagon-tracks") {
        SetTraceLogLevel(LOG_WARNING);
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
        InitWindow(320,180,"Wagon tracks");
        try {wagonTracks();CloseWindow();return 0;}
        catch(const std::exception &e) {std::cerr<<"FAIL "<<e.what()<<std::endl;CloseWindow();return 1;}
    }
    if(argc==2 && std::string(argv[1])=="--canoes") {
        try {canoeTravel();return 0;}
        catch(const std::exception &e) {std::cerr<<" FAIL "<<e.what()<<std::endl;return 1;}
    }
    if(argc==2 && std::string(argv[1])=="--river-coverage") {
        SetTraceLogLevel(LOG_WARNING);
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
        InitWindow(1280,800,"Terrain coverage");
        try {
            std::cout<<"seed quarter_turn step holes first_x first_y\n";
            int holes=canyonSurface::measure(canyon(14,1.1f,7,9,9),14,CanyonRiverKind::Boundary);
            holes+=canyonSurface::measure(canyon(42,1.1f,7,9,14),42,CanyonRiverKind::Interior);
            check(holes==0,"background visible through the terrain");
            CloseWindow();
            return 0;
        } catch(const std::exception &e) {
            std::cerr<<"FAIL "<<e.what()<<std::endl;
            CloseWindow();
            return 1;
        }
    }
    if(argc==2 && std::string(argv[1])=="--river-seams") {
        try {riverSeams();return 0;}
        catch(const std::exception &e) {std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}
    }
    if(argc==2 && std::string(argv[1])=="--fires") {
        try {
            for(int seed:{5,81})walkIntoFires(seed);
            walkIntoCamp();
            std::cout<<"PASS 14 lit and 14 spent fireplace approaches\n";
            return 0;
        } catch(const std::exception &e) {
            std::cerr<<"FAIL "<<e.what()<<'\n';
            return 1;
        }
    }
    if(argc==2 && std::string(argv[1])=="--river-atlas") {
        try {riverAtlas();return 0;}
        catch(const std::exception &e) {std::cerr<<"FAIL "<<e.what()<<std::endl;return 1;}
    }
    if((argc==2 || argc==3) && std::string(argv[1])=="--ford") {
        try {
            std::ofstream samples;
            if(argc==3) {
                samples.open(argv[2]);
                samples<<std::setprecision(10);
                check(bool(samples),"opening river samples");
            }
            riverTravel(argc==3?&samples:nullptr);
            if(argc==3)check(bool(samples.flush()),"writing river samples");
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
