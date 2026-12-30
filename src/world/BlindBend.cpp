#include "world/BlindBend.hpp"
#include "combat/Simulation.hpp"
#include "world/plateau/Surface.hpp"
#include "world/PedestalGeometry.hpp"

namespace dw {
namespace {
constexpr float radius=pedestalGeometry::PlayerRadius;
constexpr std::array<float,2> reaches{3.6f,2.8f};
constexpr std::array<Vector3,4> axes{{{0,0,1},{1,0,0},{0,0,-1},{-1,0,0}}};
bool same(Box a,Box b) {
    return distance(a.min,b.min)<.001f && distance(a.max,b.max)<.001f;
}
bool containsBox(const std::vector<Box> &boxes,Box wanted) {
    return std::count_if(boxes.begin(),boxes.end(),[&](auto b){return same(b,wanted);})==1;
}
// Test the actual walking surface, not the height of the clearing's centre
// alone. A straight trail or the timber of a crossing must stay unobstructed.
bool supported(const Arena &a,int site,const BlindBend &b) {
    const auto &mesh=*a.canyon->basin();
    const auto &surface=*mesh.crossing;
    const auto &room=a.rooms[site];
    const auto box=b.shoulder();
    const auto area=b.reservation();
    if(surface.highRoutes)for(const auto &solid:surface.highRoutes->props) {
        const auto p=solid.p;
        if(p.x>=area.min.x-solid.radius && p.x<=area.max.x+solid.radius &&
           p.z>=area.min.z-solid.radius && p.z<=area.max.z+solid.radius)return false;
    }
    for(auto at:{room.center,room.entry,room.exit,room.reward,a.exit})
        if(sphereBox(at,1.35f,box) || planarDistance(at,b.step)<1.9f || planarDistance(at,b.stake())<1.4f)return false;
    for(const auto &route:mesh.canoes)for(const auto &end:route.stops)
        if(planarDistance(end.shore,b.step)<4.5f || planarDistance(end.shore,b.stake())<2 ||
           sphereBox(end.shore,2,box))return false;
    for(int e:room.passages) {
        for(int side:{0,1}) {
            auto gate=a.doorPosition(e,side);
            auto at=a.doorApproach(e,side);
            if(segmentBox(gate,at,box,1.25f).hit || planarDistance(at,b.step)<2 ||
               planarDistance(gate,b.step)<3 || planarDistance(at,b.stake())<1.5f)return false;
        }
    }
    auto stable=[&](Vector3 p) {
        if(p.x<room.bounds.min.x+.5f || p.x>room.bounds.max.x-.5f ||
           p.z<room.bounds.min.z+.5f || p.z>room.bounds.max.z-.5f)return false;
        const auto h=surface.floor(p,.4f);
        if(!h || std::abs(*h+.85f-p.y)>.035f || !mesh.insideSurvey(p) || mesh.nearWater(p))return false;
        if(surface.highRoutes && (surface.highRoutes->onDeck(p) || surface.highRoutes->nearTimber(p,.6f)))return false;
        return true;
    };
    for(auto p:{b.step,b.stake(),b.approach(),b.point(-2,0),b.point(-1.3f,2*b.reach)})
        if(!stable(p))return false;
    // Keep the entire rock, post and step off the wagon track and wet banks.
    for(float side:{-2.f,-1.f,0.f,1.f})for(float depth:{0.f,b.reach-.84f,b.reach,b.reach+.84f,2*b.reach}) {
        auto p=b.point(side,depth);
        if(!stable(p))return false;
        const auto track=a.canyon->roadSample(p);
        if(track.distance<track.width+.65f)return false;
    }
    for(int i=0;i<=12;++i) {
        float t=float(i)/12;
        if(!stable(b.point(4.6f*t,0)) || !stable(b.point(4.6f,2*b.reach*t)) ||
           !stable(b.point(4.6f*t,2*b.reach)))return false;
    }
    return true;
}
bool vacant(const Simulation &s,int site,const BlindBend &b) {
    const auto box=b.shoulder();
    auto reserved=[&](Vector3 p,float pad) {
        return sphereBox(p,pad+.25f,box) || planarDistance(p,b.step)<pad+1.25f ||
               planarDistance(p,b.stake())<pad+1 || planarDistance(p,b.opening())<pad+.55f ||
               planarDistance(p,b.approach())<pad+.55f;
    };
    for(const auto &e:s.rooms[site].residents)if(reserved(e.position,e.radius))return false;
    for(const auto &e:s.rooms[site].pendingSpawns)if(reserved(e.position,1))return false;
    auto clear=[&](const auto &list) {
        for(const auto &p:list)if(reserved(p.position,.9f))return false;
        return true;
    };
    return clear(s.arena.keys)&&clear(s.moneyPickups)&&clear(s.heartPickups)&&clear(s.bombPickups)&&
           clear(s.keyPickups)&&clear(s.chests)&&clear(s.hazards);
}
}
Vector3 BlindBend::point(float side,float along) const {
    return add(step,add(mul(right,side),mul(forward,along)));
}
Box BlindBend::shoulder() const {
    auto a=point(-2,reach-.84f),b=point(1.05f,reach+.84f);
    return {{std::min(a.x,b.x),step.y-.85f,std::min(a.z,b.z)},
            {std::max(a.x,b.x),step.y+2.10f,std::max(a.z,b.z)}};
}
Box BlindBend::reservation() const {
    const auto p=point(-2.2f,-1),q=point(5.3f,2*reach+1);
    return {{std::min(p.x,q.x),step.y-.85f,std::min(p.z,q.z)},
            {std::max(p.x,q.x),step.y+2.1f,std::max(p.z,q.z)}};
}
bool BlindBend::onStep(Vector3 body) const {
    auto d=sub(body,step);
    return std::abs(d.y)<=.05f && std::abs(dot(d,right))<=.681f && std::abs(dot(d,forward))<=.601f;
}
std::optional<BlindBend> BlindBend::read(const Arena &a) {
    if(a.storyProps.size()!=1 || a.storyProps.front().kind!=StoryPropKind::SplitRock)return {};
    for(const auto &room:a.rooms)if(room.story==StoryRoom::BlindBend) {
        for(auto f:axes)for(float sign:{1.f,-1.f})for(auto reach:reaches) {
            BlindBend b{room.objective,f,{sign*f.z,0,-sign*f.x},reach};
            if(same(b.shoulder(),a.storyProps.front().bounds))return b;
        }
    }
    return {};
}
bool BlindBend::valid(const Arena &a,int site) const {
    if(!a.isCanyonFloor() || site<=0 || site>=a.roomCount()-1)return false;
    const auto &room=a.rooms[site];
    const auto box=shoulder();
    const auto offset=sub(point(0,reach),room.center);
    if(std::abs(offset.y)>.001f || std::abs(offset.x-std::round(offset.x))>.001f ||
       std::abs(offset.z-std::round(offset.z))>.001f)return false;
    if(room.story!=StoryRoom::BlindBend || room.kind!=RoomKind::Combat || room.secret || room.superSecret ||
       distance(room.objective,step)>.001f || !containsBox(a.walls,box) || !containsBox(a.flightCover,box) ||
       !supported(a,site,*this))return false;
    for(auto p:{step,stake(),opening(),approach()})
        if(a.roomAt(p)!=site || a.blocked(p,radius))return false;
    for(auto p:{opening(),approach()})
        if(!a.clear(p,stake(),.18f) || !a.clear(stake(),p,.18f))return false;
    // An ordinary round must hit this particular face in both directions.
    for(auto p:{step,stake()}) {
        auto q=planarDistance(p,step)<.01f?stake():step;
        for(float r:{0.f,.14f}) {
            auto actual=a.trace(p,q,r),expected=segmentBox(p,q,box,r);
            if(!actual.hit || !expected.hit || std::abs(actual.t-expected.t)>.001f)return false;
        }
    }
    // Stand-in eye, drawing hand and holster. Include the extreme edges of
    // both marks. The convex shoulder covers all interpolated rays as well.
    for(float x:{-.68f,0.f,.68f})for(float z:{-.60f,0.f,.60f}) {
        auto foot=point(x,z);
        if(a.blocked(foot,radius) || !a.sight(foot,step))return false;
        for(float side:{-.55f,.55f})for(float hand:{-.5f,.5f})for(float h:{.05f,.52f}) {
            auto eye=add(point(side,2*reach),{0,.82f,0});
            auto draw=add(point(x+hand,z),{0,h,0});
            if(!segmentBox(eye,draw,box,0).hit)return false;
        }
    }
    auto walk=[&](Vector3 p,Vector3 q) {return a.clear(p,q,radius)&&a.clear(q,p,radius);};
    auto flank=point(4.6f,2*reach);
    if(!walk(step,approach()) || !walk(approach(),flank) || !walk(flank,stake()))return false;
    auto accessible=[&](Vector3 p) {
        return !a.blocked(p,radius) && (walk(p,step) ||
            (!a.path(p,step,radius).empty() && !a.path(step,p,radius).empty()));
    };
    for(int e:room.passages) {
        const auto &passage=a.passages[e];
        if(passage.secret)continue;
        if(!accessible(a.doorApproach(e,passage.rooms[1]==site)))return false;
    }
    for(const auto &route:a.canyon->basin()->canoes)for(auto end:route.stops)
        if(end.room==site && !accessible(end.shore))return false;
    return accessible(room.center);
}
bool BlindBend::place(Simulation &run,int site) {
    auto &a=run.arena;
    if(!a.isCanyonFloor() || site<0 || !a.storyProps.empty())return false;
    auto &room=a.rooms.at(site);
    // A solid cannot improve a blocked landing. Avoid searching thousands of
    // local orientations when this site already has an unusable approach.
    for(int e:room.passages) {
        const auto &p=a.passages[e];
        if(!p.secret && a.blocked(a.doorApproach(e,p.rooms[1]==site),radius))return false;
    }
    auto old=room.objective;
    // Stable grid ordered from the centre out. No encounter stream is used.
    int limit=int(std::max(room.bounds.max.x-room.center.x,room.bounds.max.z-room.center.z));
    for(auto reach:reaches)for(int ring=0;ring<=limit;++ring)
        for(int x=-ring;x<=ring;++x)for(int z=-ring;z<=ring;++z) {
            if(std::max(std::abs(x),std::abs(z))!=ring)continue;
            const auto c=add(room.center,{float(x),0,float(z)});
            for(int i=0;i<4;++i)for(float sign:{1.f,-1.f}) {
                auto f=axes[(a.visualSeed+i)%4];
                BlindBend b{sub(c,mul(f,reach)),f,{sign*f.z,0,-sign*f.x},reach};
                if(!vacant(run,site,b) || !supported(a,site,b))continue;
                room.objective=b.step;
                a.storyProps.push_back({StoryPropKind::SplitRock,b.shoulder()});
                a.rebuildWalls();
                if(b.valid(a,site))return true;
                a.storyProps.clear();
                a.rebuildWalls();
                room.objective=old;
            }
        }
    return false;
}
}
