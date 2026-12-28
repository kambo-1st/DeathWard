#include "world/plateau/Surface.hpp"
#include "world/CanyonEncounter.hpp"
#include "world/PedestalGeometry.hpp"
#include "world/CanyonFormations.hpp"
#include "world/CanyonPlan.hpp"
#include <stdexcept>
#include <queue>
#include "world/Dungeon.hpp"

namespace dw {
namespace {
using C=CanyonCrossing;
Vector3 cross(Vector3 a,Vector3 b) {
    return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};
}
// The simple counterclockwise rings use the same ear order as
// ShapeUtils.triangulateShape (Three r187). No holes or Steiner points.
template<class Emit>
void cap(const std::vector<CanyonRimPoint> &rim, Emit emit) {
    auto turn=[&](size_t i,size_t j,size_t k) {
        const auto a=rim[i],b=rim[j],c=rim[k];
        return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
    };
    std::vector<size_t> remaining;
    for(size_t i=0;i<rim.size();++i) remaining.push_back(i);
    size_t cursor=remaining.size()-1, skipped=0;
    while (remaining.size()>2) {
        const auto n=remaining.size();
        const auto a=remaining[(cursor+n-1)%n],b=remaining[cursor],c=remaining[(cursor+1)%n];
        bool ear=turn(a,b,c)>0;
        for (auto v:remaining) if (v!=a && v!=b && v!=c &&
            turn(a,b,v)>=0 && turn(b,c,v)>=0 && turn(c,a,v)>=0) ear=false;
        if(!ear) {
            if (++skipped==n) throw std::logic_error("Invalid crossing rim");
            cursor=(cursor+1)%n;
            continue;
        }
        emit(a,b,c);
        remaining.erase(remaining.begin()+cursor);
        cursor=(cursor+1)%(n-1);
        skipped=0;
    }
}

C::Mesa mesa(const canyonPlan::Formation &profile,int room,uint64_t seed,const C::Rise *rise=nullptr) {
    constexpr double levels[]={0,.26,.38,.49,.78,.89,1};
    constexpr double widths[]={.67,.39,.42,.18,.24,.2,0};
    constexpr unsigned colors[]={0x9b402b,0xc55833,0x9d3925,0xc95f35,0xe17a40,0xf4914c};
    CliffRandom random{uint32_t(seed)^uint32_t(room)*0x4d455341U};
    const auto &rim=profile.rim;
    const double height=profile.height;
    // main.js lookout() uses a Three group with rotation.y = PI / 2.
    // Keep the exact two entries from Three's Matrix4.compose in JS. Native
    // sin(PI/4) rounds differently on Windows and moves halfway vertices.
    const bool turn=rise && rise->turn();
    const double diagonal=turn?0x1p-52:1.;
    const double offAxis=turn?1.:0.;
    const Vector3 origin=rise?rise->origin:Vector3{room==C::West?-C::Offset:C::Offset,0,0};
    std::vector<std::array<Vector3,7>> columns;
    std::vector<size_t> corners(rim.size());
    for (size_t i=0;i<rim.size();++i) {
        corners[i]=columns.size();
        const auto a=rim[i],b=rim[(i+1)%rim.size()];
        const int steps=int(std::ceil(std::hypot(a.x-b.x,a.y-b.y)/1.45));
        for (int j=0;j<steps;++j) {
            const double u=a.x+(b.x-a.x)*j/steps,v=a.y+(b.y-a.y)*j/steps;
            const double drift=.65+random()*.72,offset=(random()-.5)*.11;
            auto &column=columns.emplace_back();
            for(size_t k=0;k<column.size();++k) {
                const double w=widths[k]*drift;
                // Match Three's Float32BufferAttribute before the group transform.
                const float x=float(u+w*((u>0)-(u<0))),z=float(v+w*((v>0)-(v<0)));
                const float y=float(height*(levels[k]+(k>0 && k<6?offset:0)));
                column[k]={float(diagonal*x+offAxis*z+origin.x),y,
                           float(-offAxis*x+diagonal*z+origin.z)};
            }
        }
    }
    C::Mesa result;
    auto &surface=result.surface;
    for (size_t i=0;i<columns.size();++i) {
        const auto &a=columns[i],&b=columns[(i+1)%columns.size()];
        for (int k=0;k<6;++k) {
            const double gain=.88+random()*.19;
            surface.add(a[k],a[k+1],b[k+1],cliffPalette(colors[k]),float(gain));
            surface.add(a[k],b[k+1],b[k],cliffPalette(colors[k]),float(gain+.025));
        }
    }
    result.contacts=surface.triangles;
    const auto sandstone=cliffPalette(0xf4a559);
    std::vector<float> edgeGains(rim.size());
    cap(rim,[&](size_t i,size_t j,size_t k) {
        // canyon.js mesa() uses floor[k], floor[j], floor[i] and a single
        // colour draw per ear, independent of the wall subdivision count.
        const float gain=float(.986+.025*random());
        surface.add(columns[corners[k]].back(),columns[corners[j]].back(),
                    columns[corners[i]].back(),sandstone,gain);
        // Keep the continuous contact mesh and its traversal order.
        using Face=std::array<size_t,3>;
        std::vector<Face> faces{{corners[i],corners[j],corners[k]}};
        for(auto corner:{i,j,k}) {
            const size_t next=(corner+1)%rim.size(),end=corners[next];
            if (next!=i && next!=j && next!=k) continue;
            edgeGains[corner]=gain;
            for (size_t p=corners[corner]+1;p<(next?end:columns.size());++p) {
                for (auto &face:faces) {
                    const auto a=std::find(face.begin(),face.end(),p-1);
                    const auto b=std::find(face.begin(),face.end(),end);
                    if (a==face.end() || b==face.end()) continue;
                    auto half=face;
                    half[size_t(a-face.begin())]=p;
                    *b=p;
                    faces.push_back(half);
                    break;
                }
            }
        }
        for (auto [a,b,c]:faces)
            result.contacts.push_back({columns[c].back(),columns[b].back(),columns[a].back()});
    });
    // A long edge and the same edge rasterized in short pieces can round
    // to opposite sides of a sample. Close each T-junction with a fan
    // confined to that edge. No displaced vertices or extra random draws.
    for(size_t i=0;i<corners.size();++i) {
        const auto start=corners[i],end=i+1<corners.size()?corners[i+1]:columns.size();
        for(size_t p=start+1;p<end;++p) {
            surface.add(columns[start].back(),columns[(p+1)%columns.size()].back(),
                        columns[p].back(),sandstone,edgeGains[i]);
            ++result.stitches;
        }
    }
    return result;
}

} // namespace

void CanyonCrossing::build(uint64_t seed,const canyonPlan::Layout *layout,int percent) {
    if(percent<75 || percent>150)throw std::invalid_argument("Elevated room size must be 75 to 150 percent");
    elevatedRoomPercent=percent;
    auto profiles=canyonPlan::formations(seed);
    for(int i=0;i<2;++i) {
        auto &m=profiles.mesas[i];
        mesas[i]=mesa(m,West+i,seed);
        sides[i]={float(m.height),std::move(m.rim)};
    }
    walkways.clear();
    auto quad=[&](Vector3 a,Vector3 b,Vector3 c,Vector3 d) {
        walkways.push_back({a,b,c});
        walkways.push_back({c,d,a});
    };
    rises.clear();
    if(layout) for(size_t i=0;i<layout->rises.size();++i) {
        const auto [id,parent,west]=layout->rises[i];
        const auto &s=layout->sites[id];
        auto &p=profiles.rises.at(west>=0?2:i);
        auto &r=rises.emplace_back();
        r.room=id;
        r.parent=parent;
        r.west=west;
        r.kind=p.kind;
        if(west>=0) {
            // Widen the west wall behind the lintel into a flat landing.
            // Keep the cap, cliff columns and projectile mesh on one rim.
            p.rim[6]={-Rise::Lip,Rise::TurnZ+2.7f};
            p.rim[7]={-Rise::Lip,Rise::TurnZ-2.7f};
            p.lateral=0;
        }
        r.origin={float(s.x+(r.turn()?0:p.lateral)),0,float(s.z+(r.turn()?p.lateral:0))};
        if(percent!=100) {
            // Reserve the existing stair foot at a dead end. At a bend the
            // two approaches run between the original neighbouring rooms.
            const auto original=r.origin;
            r.scale=percent/100.f;
            if(west<0)r.origin=add(original,mul(r.downhill(0),Rise::Lip-r.lip()));
            auto fits=[&] {
                if(r.scale<=1)return true;
                // The generator reserves room for the original footprint.
                // Keep that site if enlargement would consume another room
                // or the trestle, without rejecting the seed or rerolling.
                float x0=r.origin.x,x1=x0,z0=r.origin.z,z1=z0;
                for(auto point:p.rim) {
                    const auto v=r.site(float(point.x),0,float(point.y));
                    x0=std::min(x0,v.x);x1=std::max(x1,v.x);
                    z0=std::min(z0,v.z);z1=std::max(z1,v.z);
                }
                auto overlaps=[&](double x,double z,double w,double h) {
                    return x0<x+w+2 && x1>x-w-2 && z0<z+h+2 && z1>z-h-2;
                };
                if(overlaps(0,0,24,12))return false;
                for(int j=0;j<int(layout->sites.size());++j) {
                    const auto &other=layout->sites[j];
                    if(j==id || other.depth<0)continue;
                    if(overlaps(other.x,other.z,other.width,other.height))return false;
                }
                return true;
            };
            if(!fits()) {r.scale=1;r.origin=original;}
            for(auto &point:p.rim) {
                point.x*=r.scale;point.y*=r.scale;
                // A narrow, jittered ridge must still support both rails.
                if(point.y==r.lip() && std::abs(point.x)<Rise::HalfWidth+.1f)
                    point.x=std::copysign(Rise::HalfWidth+.1f,point.x);
            }
        }
        r.mesh=mesa(p,id,seed,&r);
        r.profile={float(p.height),std::move(p.rim)};
        const float h=r.profile.height,w=Rise::HalfWidth;
        for(int side=0;side<r.stairCount();++side)
            quad(r.stairWorld(side,-w,h,r.lip()),r.stairWorld(side,w,h,r.lip()),
                 r.stairWorld(side,w,0,r.foot()),r.stairWorld(side,-w,0,r.foot()));
    }
    for (int i=0;i<24;++i) {
        const float x=-6+.5f*i,u=x+.5f;
        quad({x,deck(x),-1.64f},{x,deck(x),1.64f},{u,deck(u),1.64f},{u,deck(u),-1.64f});
    }
    for (int side : {-1,1}) {
        const float x=side*Offset,h=height(side<0?West:East);
        quad({x-1.6f,h,side*Ledge},{x+1.6f,h,side*Ledge},{x+1.6f,0,side*Foot},{x-1.6f,0,side*Foot});
    }
}

SegmentHit CanyonCrossing::trace(Vector3 from,Vector3 to,float radius) const {
    // Test both sides of the raised surfaces. A shot under a bridge has the
    // same XZ as one on top, so a height-field lookup cannot decide this.
    const auto delta=sub(to,from);
    SegmentHit best=highRoutes?highRoutes->trace(from,to,radius):SegmentHit{};
    auto test=[&](const Triangle &face) {
        const auto &a=face[0],&b=face[1],&c=face[2];
        Vector3 n=unit(cross(sub(b,a),sub(c,a)));
        float speed=dot(n,delta);
        if (std::abs(speed)<.000001f) return;
        const float offset=std::copysign(radius,-speed);
        const float t=(offset-dot(n,sub(from,a)))/speed;
        if(t<0 || t>best.t) return;
        const auto p=sub(add(from,mul(delta,t)),mul(n,offset));
        auto inside=[&](Vector3 u,Vector3 v){return dot(cross(sub(v,u),sub(p,u)),n)>=-.00001f;};
        if(inside(a,b) && inside(b,c) && inside(c,a))
            best={true,t,speed>0 ? mul(n,-1) : n};
    };
    for (int i=0;i<2;++i) {
        const float x=i ? Offset : -Offset;
        if (segmentBox(from,to,{{x-10.3f,-.1f,-7.f},{x+10.3f,height(West+i),7.f}},radius).hit)
            for(const auto &face:mesas[size_t(i)].contacts) test(face);
    }
    for(const auto &r:rises) {
        const float span=std::max(15.f,15*r.scale);
        const auto bounds=Box{sub(r.origin,{span,.1f,span}),add(r.origin,{span,r.profile.height,span})};
        if(segmentBox(from,to,bounds,radius).hit)
            for(const auto &face:r.mesh.contacts) test(face);
    }
    if (std::min(from.y,to.y)<=std::max(3.8f,height(West))+radius)
        for(const auto &face:walkways) test(face);
    return best;
}

float CanyonCrossing::deck(float x) const {
    const float t=std::clamp((x+6)/12,0.f,1.f);
    return std::lerp(height(West),height(East),t)-.32f*std::sin(Pi*t);
}
float CanyonCrossing::ramp(int room,float z) const {
    return height(room)*std::clamp((Foot-std::abs(z))/Run,0.f,1.f);
}
float CanyonCrossing::distanceToRim(int room,Vector3 p) const {
    return float(sides.at(room-West).distance(p.x+(room==West?Offset:-Offset),p.z));
}
double CanyonCrossing::Profile::distance(double x,double z) const {
    const auto &outline=rim;
    double best=1e6;
    bool inside=false;
    auto a=outline.back();
    for (auto b : outline) {
        const double u=b.x-a.x,v=b.y-a.y;
        const double t=std::clamp(((x-a.x)*u+(z-a.y)*v)/(u*u+v*v),0.,1.);
        const double dx=x-a.x-u*t,dz=z-a.y-v*t;
        best=std::min(best,dx*dx+dz*dz);
        if ((a.y>z)!=(b.y>z) && x<a.x+u*(z-a.y)/v) inside=!inside;
        a=b;
    }
    return (inside?-1.f:1.f)*std::sqrt(best);
}
int CanyonCrossing::roomAt(Vector3 p) const {
    for(const auto &r:rises) if(p.y>2.85f && r.distanceToRim(p)<=.02f) return r.room;
    const int room=p.x<0 ? West : East;
    if (p.y>2.85f && distanceToRim(room,p)<=0) return room;
    if (p.y<1.1f && std::abs(p.z)>6.5f) return p.z>0 ? South : North;
    return -1;
}
bool CanyonCrossing::onCombatSurface(int room,Vector3 p) const {
    if(highRoutes&&highRoutes->lifted(room)){
        for(auto& t:highRoutes->sites)if(t.id==room)
            return t.rim(p)<8.f&&!highRoutes->onDeck(p)&&std::abs(p.y-.85f-highRoutes->ground(p))<.25f;
    }
    // Landing ownership is stable before the seal closes. Once the upper
    // room is active, it also owns the stair back to the closed foot.
    if(room==West && std::abs(p.x+Offset)<=1.6f && p.z>=-Foot && p.z<=-Ledge) return true;
    if(const auto *r=rise(room)) {
        for(int side=0;side<r->stairCount();++side) {
            const auto v=r->stairLocal(side,p);
            if(std::abs(v.x)<=Rise::HalfWidth && v.z>=r->lip() && v.z<=r->foot()) return true;
        }
        return r->distanceToRim(p)<=.02f;
    }
    return (room==West || room==East) && distanceToRim(room,p)<=.02f;
}
float CanyonCrossing::Relief::height(Vector3 p) const {
    if(!contains(p))return 0;
    const int ix=int((p.x-origin.x)/step),iz=int((p.z-origin.z)/step);
    auto sample=[&](Vector3 a,Vector3 b,Vector3 c)->std::optional<float> {
        const auto u=sub(b,a),v=sub(c,a),d=sub(p,a);
        const float det=u.x*v.z-u.z*v.x;
        if(std::abs(det)<1e-6f)return {};
        const float s=(d.x*v.z-d.z*v.x)/det,t=(u.x*d.z-u.z*d.x)/det;
        if(s<-.00001f || t<-.00001f || s+t>1.00001f)return {};
        return a.y+s*u.y+t*v.y;
    };
    // Survey jitter is smaller than one cell in both axes.
    for(int z=std::max(0,iz-1);z<=std::min(cells-1,iz+1);++z)
        for(int x=std::max(0,ix-1);x<=std::min(cells-1,ix+1);++x) {
            const auto a=at(x,z),b=at(x+1,z),c=at(x,z+1),d=at(x+1,z+1);
            if(auto h=sample(a,c,b))return *h;
            if(auto h=sample(b,c,d))return *h;
        }
    return 0;
}

std::optional<float> CanyonCrossing::floor(Vector3 p,float pad) const {
    if(highRoutes)if(auto h=highRoutes->deck(p,pad))return h;
    const float ax=std::abs(p.x),az=std::abs(p.z);
    const int room=p.x<0 ? West : East;
    if (p.y>2.85f && ax<=6.7f && az<=1.64f-pad) return deck(p.x);
    // trail.js mesaFloor() tests the cap before the stair landing.
    if(ax>=5 && ax<=25 && az<=Foot) {
        const float d=distanceToRim(room,p);
        if(d<=-pad) return height(room);
        const float w=std::abs(ax-Offset);
        const bool landing=p.x*p.z>0 && az>=Ledge-.55f;
        if(landing && w<1.6f-pad) return ramp(room,p.z);
        if(pad && (d<pad || (landing && w<1.6f+pad))) return {};
    }
    // trail.js elevation(). These are ordinary bidirectional stairs,
    // including the rotated approach along the west side of a clearing.
    for(const auto &r:rises) {
        const auto local=r.local(p);
        const float u=std::abs(local.x),v=local.z;
        if(u>r.extent() || v< -r.extent() || v>r.foot()) continue;
        const float d=float(r.profile.distance(local.x,v));
        if(d<=-pad) return r.profile.height;
        for(int side=0;side<r.stairCount();++side) {
            const auto q=r.stairLocal(side,p);
            if(q.z<0 || q.z>r.foot())continue;
            if(std::abs(q.x)<=Rise::HalfWidth-pad)
                return r.profile.height*std::min(1.f,(r.foot()-q.z)/Rise::Run);
            if(pad>0 && q.z>=r.lip()-.4f && std::abs(q.x)<=Rise::HalfWidth+pad)return {};
        }
        if(pad>0 && d<pad)return {};
    }
    if(highRoutes)if(float h=highRoutes->ground(p);h>.001f)return h;
    return reliefHeight(p);
}

// Follow a continuous walking surface, never jumping between two floors at
// the same XZ. Sweep even a dodge or a path simplification in short steps.
bool CanyonCrossing::traversable(Vector3 from,Vector3 to,float radius,std::span<const Box> walls) const {
    const int steps=std::max(1,int(std::ceil(planarDistance(from,to)/.15f)));
    Vector3 previous=from;
    for (int i=1;i<=steps;++i) {
        const float t=float(i)/steps;
        Vector3 p{std::lerp(from.x,to.x,t),previous.y,std::lerp(from.z,to.z,t)};
        if (p.z<previous.z-.000001f && std::abs(p.x-Offset)<2 &&
            p.z>Ledge && p.z<=Foot) return false;
        const auto h=floor(p,walkingPad(radius));
        if (!h || std::abs(*h+.85f-previous.y)>.32f) return false;
        p.y=*h+.85f;
        if(highRoutes&&highRoutes->blocked(p,radius))return false;
        // A straight 3D chord from a room centre to the top of a stair
        // can pass above the seal at its foot. Sweep the actual walk.
        for(const auto &wall:walls) {
            if(!segmentBox(previous,p,wall,radius).hit) continue;
            // An inflated AABB has square corners. Its corner can project
            // past the circular slide around lookout cover. The midpoint
            // sphere encloses the whole swept body, including both ends.
            if(sphereBox(mul(add(previous,p),.5f),radius+distance(previous,p)*.5f,wall))
                return false;
        }
        previous=p;
    }
    return std::abs(to.y-previous.y)<.12f;
}

std::vector<Vector3> CanyonCrossing::path(const Arena &arena,Vector3 from,Vector3 to,float radius) const {
    // trail.js route() constrains the requested point before searching.
    // A clicked enemy can stand closer to a barrel than the player can.
    if(radius==pedestalGeometry::PlayerRadius)
        for(const auto &r:rises) canyonEncounter::constrainCover(r,to);
    if (arena.blocked(to,radius)) return {};
    if (arena.clear(from,to,radius)) return {to};
    // Ordinary floor cells only carry XZ. Use the actual 3D landings as
    // visibility graph vertices, and test each directed edge independently.
    std::vector<Vector3> nodes{from,to};
    for (const auto &room:arena.rooms) nodes.push_back(room.center);
    for (int side : {-1,1}) {
        const float h=height(side<0?West:East);
        nodes.push_back({side*Offset,.85f+h,side*5.f});
        nodes.push_back({side*Offset,.85f,side*(Foot+.7f)});
        nodes.push_back({side*7.f,.85f+h,0});
        nodes.push_back({0,.85f,side*8.f});
        nodes.push_back({side*Offset,.85f,side*15.f});
        if(arena.isCanyonFloor()) {
            // At a fork the ground road can run parallel to the stair
            // before turning. Sample its centreline, keeping the directed
            // collision checks below for both the stair and the drop.
            const auto &trail=arena.canyon->trails.at(side<0?Stairs:Chute);
            Vector3 last{side*Offset,.85f,side*Foot};
            for(size_t j=0;j<trail.size();++j) {
                const auto p=trail[side<0?trail.size()-1-j:j];
                if(p.y!=.85f || planarDistance(last,p)<2.f)continue;
                nodes.push_back(p);
                last=p;
            }
        }
    }
    for(const auto &r:rises) {
        for(int side=0;side<r.stairCount();++side) {
            nodes.push_back(r.stairWorld(side,0,.85f,r.foot()+.7f));
            nodes.push_back(r.stairWorld(side,0,.85f+r.profile.height,r.lip()-.7f));
        }
        if(r.west>=0)nodes.push_back(r.world(0,.85f+r.profile.height,r.turnZ()));
        // A lookout can have several cover pieces between its stairs
        // and a side alcove. Route past the corners on this cap only.
        if(r.distanceToRim(from)>1.f && r.distanceToRim(to)>1.f) continue;
        for(auto site:canyonEncounter::obstacles(r)) {
            const auto body=canyonEncounter::coverBox(r,site);
            const float margin=radius+.12f;
            for(float x:{body.min.x-margin,body.max.x+margin})
                for(float z:{body.min.z-margin,body.max.z+margin})
                    nodes.push_back({x,r.profile.height+.85f,z});
        }
        // Inner points at the rim bends connect the wings of concave caps.
        for(auto q:r.profile.rim)
            nodes.push_back(r.world(float(q.x*.75),.85f+r.profile.height,float(q.y*.75)));
    }
    if(highRoutes){
        for(auto& l:highRoutes->links){
            for(int side:{0,1}){
                nodes.push_back(l.landing(side,2.4f));
                nodes.push_back(l.landing(side,-.75f));
            }
            for(auto p:l.seats)nodes.push_back(add(p,{0,.85f,0}));
        }
        for(auto& site:highRoutes->sites)for(int e:arena.rooms[site.id].passages){
            if(highRoutes->link(e))continue;
            const auto& line=arena.canyon->trails.at(e);
            Vector3 last=site.origin;
            for(auto p:line)if(planarDistance(last,p)>3.5f){
                p.y=.85f+highRoutes->ground(p);
                nodes.push_back(p);
                last=p;
            }
        }
    }
    // Dijkstra on directed visibility edges. Defer the full terrain sweep
    // until an edge can actually settle its destination. Equal path costs
    // keep the original node order and the first predecessor to reach it.
    struct Edge { float cost; int to, order, from; };
    auto later=[](const Edge &a,const Edge &b) {
        if(a.cost!=b.cost)return a.cost>b.cost;
        if(a.to!=b.to)return a.to>b.to;
        return a.order>b.order;
    };
    std::priority_queue<Edge,std::vector<Edge>,decltype(later)> frontier(later);
    std::vector<int> previous(nodes.size(),-1);
    std::vector<bool> blocked(nodes.size());
    for(size_t i=1;i<nodes.size();++i)blocked[i]=arena.blocked(nodes[i],radius);
    frontier.push({0,0,0,0});
    int order=0;
    while(!frontier.empty()) {
        const auto e=frontier.top();
        frontier.pop();
        if(previous[e.to]>=0)continue;
        if(e.to && !arena.clear(nodes[e.from],nodes[e.to],radius))continue;
        previous[e.to]=e.from;
        if(e.to==1)break;
        ++order;
        for(int i=1;i<int(nodes.size());++i) {
            if(previous[i]>=0 || blocked[i])continue;
            frontier.push({e.cost+distance(nodes[e.to],nodes[i]),i,order,e.to});
        }
    }
    if(previous[1]<0)return {};
    std::vector<Vector3> result;
    for (int i=1;i!=0;i=previous[size_t(i)]) result.push_back(nodes[size_t(i)]);
    std::reverse(result.begin(),result.end());
    return result;
}

std::optional<Vector3> CanyonCrossing::pick(Ray ray,Vector3 player) const {
    if (ray.direction.y>=-.001f) return {};
    if(relief) {
        const auto base=add(ray.position,mul(ray.direction,-ray.position.y/ray.direction.y));
        if(relief->contains(base)) {
            // Snap to the same triangle as the feet, including below zero.
            Vector3 p=base;
            for(int i=0;i<6;++i)
                p=add(base,mul(ray.direction,reliefHeight(p)/ray.direction.y));
            p.y=.85f+reliefHeight(p);
            return p;
        }
    }
    // Project the pointer onto the same surfaces used by movement. Below
    // the bridge, the boards do not steal a click intended for the road.
    float top=std::max(3.8f,height(West));
    if(highRoutes){
        for(const auto& site:highRoutes->sites)top=std::max(top,site.shape.height);
        if(player.y>2.85f)for(const auto& link:highRoutes->links)
            for(const auto& r:link.parts)top=std::max(top,std::max(r.a.y,r.b.y)+r.lift);
    }
    for (float h=top;h>=-.02f;h-=.025f) {
        auto p=add(ray.position,mul(ray.direction,(h-ray.position.y)/ray.direction.y));
        p.y=player.y;
        const auto y=floor(p,0);
        if (y && *y>0 && std::abs(h-*y)<.03f) {
            p.y=*y+.85f;
            return p;
        }
    }
    return {};
}
} // namespace dw
