#include "world/plateau/Surface.hpp"
#include "world/CanyonTerrain.hpp"
#include "world/CanyonCrossing.hpp"
#include "world/PedestalGeometry.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/Dungeon.hpp"
#include "world/SourceShopHeart.hpp"
#include "world/CanyonSurfaceCuts.hpp"
#include "world/CanyonCliff.hpp"
#include "world/CanyonShelves.hpp"
#include <memory>

namespace dw {
namespace {
float smooth(float lo, float hi, float value) {
    const float t = std::clamp((value - lo) / (hi - lo), 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
Vector3 cross(Vector3 a, Vector3 b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
float lineDistance(Vector3 p, Vector3 a, Vector3 b) {
    p.y = a.y = b.y = 0;
    const auto v = sub(b, a);
    return distance(p, add(a, mul(v, std::clamp(dot(sub(p, a), v) / std::max(.001f, dot(v, v)), 0.f, 1.f))));
}
struct Basin {
    Vector3 center;
    float rx, rz, phase;
};
struct Outcrop {
    Vector3 center;
    float rx, rz, height, angle, phase;
};
struct TrailSegment {
    Vector3 a, b;
    float radius;
};

// Both Roughshod terrain representations use the same bed, bank and
// shallow crossing profiles. The survey evaluates them on its own facets.
float boundaryHeight(const Arena &arena,const CanyonTerrain &field,Vector3 p,float height,const RiverSample &water) {
    const float outward = -water.side;
    if (outward >= 0) {
        // The opposite landscape stays low all the way to the field
        // edge. There is no remaining cliff hidden behind the river.
        const float lowland = .85f + .3f * std::sin(p.x * .073f + p.z * .031f) +
                              .2f * std::sin(p.z * .091f - p.x * .023f);
        height = std::lerp(-1.65f, lowland, smooth(water.width * .4f, water.width + 5, outward));
    } else {
        const Vector3 tangent{-field.riverOutward.z, 0, field.riverOutward.x};
        float opening = 0;
        for (int index : field.riverRooms) {
            const auto &room = arena.rooms[size_t(index)];
            const auto size = sub(room.bounds.max, room.bounds.min);
            const auto local = sub(p, room.center);
            const float span = std::abs(dot(size, tangent));
            const float reach = std::abs(dot(size, field.riverOutward));
            const float across =
                1 - smooth(span * .20f, span * .43f, std::abs(dot(local, tangent)));
            opening = std::max(opening, across * smooth(reach * .14f, reach * .32f,
                                                      dot(local, field.riverOutward)));
        }
        // Cliff headlands between openings protect passage seals;
        // only the exposed room front becomes a level, reachable bank.
        height *= 1 - opening;
        const float channel = 1 - smooth(water.width * .45f, water.width + 1.2f, -outward);
        height = std::lerp(height, -1.65f, channel);
    }
    return height;
}
constexpr float BankFade=1.15f;
float interiorHeight(const RiverSample &water,Vector3 p,float height,const std::vector<TrailSegment> &reserved) {
    const float bank = water.distance - water.width;
    // A low, eroded shoulder softens the canyon beside the channel.
    // It remains raised wherever the original terrain was a wall.
    if (bank < 7) {
        const float shoulder = std::max(.35f, .8f + std::max(0.f, bank) * .45f);
        height = std::lerp(std::min(height, shoulder), height, smooth(1.5f, 7.f, bank));
    }
    if (bank < BankFade) {
        float crossing = 0;
        // Fords only occupy existing floor: carving the river through
        // a mesa must never create a route around gates or room locks.
        if (height <= CanyonTerrain::WalkableHeight) {
            for (const auto &route : reserved)
                crossing = std::max(crossing, 1 - smooth(route.radius + 1.5f, route.radius + 3.5f,
                                                         lineDistance(p, route.a, route.b)));
        }
        const float depth = std::lerp(1.7f, .065f, crossing);
        const float channel = 1 - smooth(-water.width * .65f, BankFade, bank);
        // Eroded banks meet the riverbed continuously, including where
        // the river disappears into the canyon beyond its end rooms.
        height = std::lerp(height, -depth, channel);
    }
    return height;
}

// Two shelf corners can round to the same XZ on opposite sides of a
// grid edge. Levelling the far bank then brings the two faces together.
// Drop only exact reverse pairs. Never weld or move the remaining corners.
void removeFoldedBanks(CanyonAppearance &mesh,size_t stride) {
    auto &faces=mesh.triangles;
    auto &offset=mesh.cellOffsets;
    auto same=[](Vector3 a,Vector3 b){return a.x==b.x && a.y==b.y && a.z==b.z;};
    auto opposite=[&](const auto &a,const auto &b) {
        for(int i=0;i<3;++i)
            if(same(a[0],b[i]) && same(a[1],b[(i+2)%3]) && same(a[2],b[(i+1)%3]))return true;
        return false;
    };
    std::vector<bool> discard;
    for(size_t cell=0;cell+1<offset.size();++cell) {
        for(size_t i=offset[cell];i<offset[cell+1];++i) {
            if(faces[i].rock)continue;
            auto cancel=[&](size_t first,size_t end) {
                for(size_t j=first;j<end;++j) {
                    if(faces[j].rock || (!discard.empty() && discard[j]))continue;
                    if(!opposite(faces[i].vertices,faces[j].vertices))continue;
                    if(discard.empty())discard.resize(faces.size());
                    discard[i]=discard[j]=true;
                    return true;
                }
                return false;
            };
            // Only edge neighbours share a full shelf segment.
            const size_t left=cell%stride ? cell-1 : cell;
            if(!cancel(offset[left],i) && cell>=stride)
                cancel(offset[cell-stride],offset[cell-stride+1]);
        }
    }
    if(discard.empty())return;
    size_t dst=0;
    for(size_t cell=0;cell+1<offset.size();++cell) {
        const auto first=offset[cell];
        offset[cell]=dst;
        for(size_t i=first;i<offset[cell+1];++i)
            if(!discard[i])faces[dst++]=faces[i];
    }
    offset.back()=dst;
    faces.resize(dst);
}
} // namespace

Vector3 CanyonTerrain::vertex(int ix, int iz, bool boundaryOnly) const {
    const auto index=size_t(iz * width + ix);
    const float h=boundaryOnly && boundaryHeights.size()==heights.size() ?
        std::min(heights[index],boundaryHeights[index]) : heights[index];
    return {x + float(ix) * step, h, z + float(iz) * step};
}
float CanyonTerrain::height(float px, float pz, bool boundaryOnly) const {
    if (const auto *mesh = basin()) return mesh->height(px,pz);
    const float gx = (px - x) / step, gz = (pz - z) / step;
    const int ix = int(std::floor(gx)), iz = int(std::floor(gz));
    if (ix < 0 || iz < 0 || ix >= width - 1 || iz >= depth - 1)
        return 20;
    const float u = gx - ix, v = gz - iz;
    const float a=vertex(ix,iz,boundaryOnly).y,b=vertex(ix+1,iz,boundaryOnly).y,
                c=vertex(ix,iz+1,boundaryOnly).y,d=vertex(ix+1,iz+1,boundaryOnly).y;
    return u >= v ? a + u * (b - a) + v * (d - b) : a + v * (c - a) + u * (d - c);
}
float CanyonCrossing::walkingPad(float radius) {
    // main.js moveGround uses the same stepFloor() for the player and
    // pursuers. A larger monster radius otherwise closes the stair lip.
    return radius>.25f?.4f:radius;
}
bool CanyonTerrain::blocked(Vector3 p, float radius) const {
    if (crossing()) {
        const auto level=basin()->crossing->floor(p,CanyonCrossing::walkingPad(radius));
        if (!level || std::abs(p.y-.85f-*level)>.25f) return true;
        if(auto& routes=basin()->crossing->highRoutes){
            if(routes->blocked(p,radius))return true;
            if(routes->onDeck(p,CanyonCrossing::walkingPad(radius)))return false;
        }
    }
    if(radius==pedestalGeometry::PlayerRadius && basin())
        return !basin()->insideSurvey(p) || !waterClear(p,p,radius);
    if (height(p.x, p.z) > WalkableHeight || waterBlocked(p))
        return true;
    for (int n = 0; n < 8; ++n) {
        const float angle = float(n) * Pi / 4;
        const Vector3 edge{p.x + radius * std::cos(angle), p.y, p.z + radius * std::sin(angle)};
        if (height(edge.x, edge.z) > WalkableHeight || waterBlocked(edge))
            return true;
    }
    return false;
}
SegmentHit CanyonTerrain::trace(Vector3 from, Vector3 to, float radius, bool boundaryOnly) const {
    if (const auto *mesh = basin()) return mesh->trace(from,to,radius);
    const auto direction = sub(to, from);
    const auto volume =
        segmentBox(from, to, {{x, -10000, z}, {x + (width - 1) * step, 10000, z + (depth - 1) * step}});
    if (!volume.hit)
        return {};
    const float begin = std::min(1.f, volume.t + .000001f);
    const auto start = add(from, mul(direction, begin));
    int ix = std::clamp(int(std::floor((start.x - x) / step)), 0, width - 2);
    int iz = std::clamp(int(std::floor((start.z - z) / step)), 0, depth - 2);
    if (height(start.x, start.z, boundaryOnly) > start.y - radius) {
        const Vector3 normal =
            unit(cross(sub(vertex(ix, iz + 1,boundaryOnly), vertex(ix, iz,boundaryOnly)), sub(vertex(ix + 1, iz,boundaryOnly), vertex(ix, iz,boundaryOnly))));
        return {true, volume.t, normal};
    }
    const int sx = direction.x >= 0 ? 1 : -1, sz = direction.z >= 0 ? 1 : -1;
    const float infinity = std::numeric_limits<float>::infinity();
    float tx =
        std::abs(direction.x) < .000001f ? infinity : (x + (ix + (sx > 0)) * step - from.x) / direction.x;
    float tz =
        std::abs(direction.z) < .000001f ? infinity : (z + (iz + (sz > 0)) * step - from.z) / direction.z;
    const float dx = std::abs(direction.x) < .000001f ? infinity : step / std::abs(direction.x);
    const float dz = std::abs(direction.z) < .000001f ? infinity : step / std::abs(direction.z);
    float entered = volume.t;
    for (int cells = 0; cells < width + depth + 4; ++cells) {
        const float leave = std::min({tx, tz, 1.f});
        SegmentHit best;
        auto triangle = [&](Vector3 a, Vector3 b, Vector3 c) {
            const auto normal = unit(cross(sub(b, a), sub(c, a)));
            const float denominator = dot(normal, direction);
            if (denominator >= -.000001f)
                return;
            const float t = (radius - dot(normal, sub(from, a))) / denominator;
            if (t < entered - .00001f || t > leave + .00001f || t < 0 || t > best.t)
                return;
            const auto p = sub(add(from, mul(direction, t)), mul(normal, radius));
            const auto edge = [&](Vector3 v, Vector3 w) { return dot(cross(sub(w, v), sub(p, v)), normal); };
            const float margin = radius * step * 2 + .0001f;
            if (edge(a, b) >= -margin && edge(b, c) >= -margin && edge(c, a) >= -margin)
                best = {true, t, normal};
        };
        const auto a = vertex(ix, iz,boundaryOnly), b = vertex(ix + 1, iz,boundaryOnly), c = vertex(ix, iz + 1,boundaryOnly),
                   d = vertex(ix + 1, iz + 1,boundaryOnly);
        triangle(a, d, b);
        triangle(a, c, d);
        if (best.hit)
            return best;
        if (leave >= 1)
            break;
        entered = leave;
        const bool nextX = tx <= tz, nextZ = tz <= tx;
        if (nextX) {
            ix += sx;
            tx += dx;
        }
        if (nextZ) {
            iz += sz;
            tz += dz;
        }
        if (ix < 0 || iz < 0 || ix >= width - 1 || iz >= depth - 1)
            break;
    }
    return {};
}

// The survey already owns a triangulation. Keep its X/Z coordinates and
// colours and evaluate the same Roughshod bed profiles at shared vertices.
void carveSurveyRiver(Arena &arena,CanyonAppearance &mesh) {
    auto &field=mesh.surface;
    planCanyonRiver(arena,field);
    if(field.river.empty() || field.riverRooms.empty())return;
    const bool boundary=field.riverKind==CanyonRiverKind::Boundary;
    const auto &course=field.river;
    auto &f=mesh.ford.emplace();
    f.room=field.riverRooms[boundary?0:1];
    const auto &room=arena.rooms[f.room];
    std::vector<TrailSegment> reserved;
    for(const auto &path:field.trails)
        for(size_t i=1;i<path.size();++i)
            reserved.push_back({path[i-1],path[i],1.5f});
    // Guaranteed keys can be off the trail. Keep the route to each key
    // clear of both the spillway's rock back and its plunge pool.
    auto keyClearance=[&](Vector3 p) {
        float d=1000;
        for(const auto &key:arena.keys)
            d=std::min(d,lineDistance(p,arena.rooms[key.room].center,key.position));
        return d;
    };
    auto clearance=[&](Vector3 p) {
        float d=keyClearance(p);
        for(const auto &route:reserved)
            d=std::min(d,lineDistance(p,route.a,route.b));
        return d;
    };
    const RiverPoint *head=nullptr;
    // Prefer a crossing that continues an existing path. Penalize a trail
    // running alongside the river, which would require a sharp turn.
    auto approachCost=[&](Vector3 p,Vector3 across) {
        float best=8;
        for(const auto &trail:reserved) {
            const auto dir=unit(horizontal(sub(trail.b,trail.a)));
            best=std::min(best,lineDistance(p,trail.a,trail.b)+4*(1-std::abs(dot(dir,across))));
        }
        return best;
    };
    if(boundary) {
        f.across=field.riverOutward;
        const float span=std::abs(dot(sub(room.bounds.max,room.bounds.min),f.tangent()));
        for(int other:field.riverRooms)if(other!=f.room) {
            const auto d=sub(arena.rooms[other].center,room.center);
            (dot(d,f.tangent())<0?f.leftPier:f.rightPier)=true;
        }
        // A river with only one accessible room gets an unloading wharf
        // facing away from the headland, without inventing a boat route.
        if(!f.landing())(dot(f.tangent(),{1,0,1})>0?f.rightPier:f.leftPier)=true;
        // Stay within the actual opening. Evaluate both shoulders of the
        // approach and keep room for the wharf before cutting the bank.
        float best=1.e9f;
        for(float offset:{0.f,-1.f,1.f,-2.f,2.f,-3.f,3.f}) {
            if(std::abs(offset)>.14f*span)continue;
            const auto axis=add(room.center,mul(f.tangent(),offset));
            for(size_t i=1;i<course.size();++i) {
                const auto &a=course[i-1],&b=course[i];
                const float u=dot(sub(a.position,axis),f.tangent());
                const float v=dot(sub(b.position,axis),f.tangent());
                if(u*v>0)continue;
                const float t=u/(u-v);
                const auto centre=add(a.position,mul(sub(b.position,a.position),t));
                const float half=std::lerp(a.width,b.width,t)+1.55f;
                const auto near=sub(centre,mul(f.across,half+1.5f));
                float cost=std::abs(offset)*.45f+approachCost(near,f.across);
                for(int sign:{-1,1}) {
                    if(!mesh.insideSurvey(add(near,mul(f.tangent(),sign*1.65f))))cost+=100;
                    if(f.pier(sign)) {
                        const auto end=add(centre,add(mul(f.across,half+1),mul(f.tangent(),sign*f.PierEnd)));
                        if(mesh.insideSurvey(end) || clearance(end)<4)cost+=1000;
                    }
                }
                if(keyClearance(near)<2.5f)cost+=30;
                if(cost<best) {best=cost;f.centre=centre;f.halfSpan=half;}
                break;
            }
        }
        // A single walkable apron links the bridge and its loading piers.
        // Leave the rest of the outer bank outside the navigation surface.
        for(float d=-f.halfSpan-2;d<f.halfSpan+3;d+=.6f) {
            auto p=f.at(0,d);
            const float r=d>=f.halfSpan?3.5f:2.08f;
            mesh.clearings.push_back({p.x,p.z,r,r});
        }
        for(int sign:{-1,1})if(f.pier(sign))
            for(float x=2;x<6.2f;x+=.5f) {
                const auto p=f.at(sign*x,f.halfSpan+1.3f);
                mesh.clearings.push_back({p.x,p.z,1.18,1.18});
            }
        // Feed the river from the sandstone headland beside the opening.
        const bool lowBank=dot(f.across,{1,0,1})<=0;
        float sign=dot(f.tangent(),{1,0,1})>0?-1.f:1.f;
        // A low-bank waterfall must not sit in the boat's turn out of
        // the pier. Use the other shoulder, or leave a full turn if both
        // directions have a berth.
        if(lowBank && f.pier(int(sign)) && !f.pier(int(-sign)))sign=-sign;
        const float offset=lowBank?(f.pier(int(sign))?17.f:9.8f):std::max(10.f,.43f*span);
        const auto target=f.at(sign*offset,0);
        const auto it=std::min_element(course.begin(),course.end(),[&](const auto &a,const auto &b) {
            return std::abs(dot(sub(a.position,target),f.tangent()))<
                   std::abs(dot(sub(b.position,target),f.tangent()));
        });
        // The default camera looks north-west. When the inner bank
        // faces away, use a rock outcrop on the opposite low bank.
        f.flow=dot(f.across,{1,0,1})>0?f.across:mul(f.across,-1);
        f.fall=sub(it->position,mul(f.flow,it->width-1.8f));
    } else {
        // Find a broad bend in the entrance basin. Both ends of the bridge
        // must be on the existing floor, clear of the stair, gates and camp.
        float best=1.e9f;
        for(size_t i=2;i+2<course.size();++i) {
            const auto &a=course[i];
            if(a.width<2.1f || !mesh.insideSurvey(a.position))continue;
            const auto along=unit(sub(course[i+2].position,course[i-2].position));
            const Vector3 across{-along.z,0,along.x};
            const float half=std::max(4.3f,a.width+1.6f);
            float score=planarDistance(a.position,room.center)-a.width*2;
            for(float sign:{-1.f,1.f}) {
                const auto p=add(a.position,mul(across,sign*(half+.5f)));
                if(!mesh.insideSurvey(p) || mesh.height(p.x,p.z)>.1f)score+=1000;
                if(!mesh.insideSurvey(add(p,mul(across,sign*1.5f))))score+=100;
                score+=approachCost(p,across);
                const auto sample=field.riverSample(p);
                score+=15*std::max(0.f,sample.width+1-sample.distance);
                if(planarDistance(p,room.objective)<2.f)score+=20;
            }
            if(score<best) {
                f.centre=a.position;
                f.across=across;
                f.halfSpan=half;
                best=score;
            }
        }
        // The channel begins and ends beyond the outer two rooms. Face
        // the cascade towards the open basin where the valley meets rock.
        float cost=1.e9f;
        for(int end:{0,1}) {
            const auto &outer=arena.rooms[field.riverRooms[end?2:0]];
            for(size_t j=2;j+2<course.size()/2;++j) {
                const size_t i=end?course.size()-1-j:j;
                const auto &site=course[i];
                if(site.width<1.6f)continue;
                const auto along=mul(unit(sub(course[i+2].position,course[i-2].position)),end?-1.f:1.f);
                if(dot(sub(outer.center,site.position),along)<2)break;
                // At a fork the stream can follow a through trail beyond
                // the basin. A side inlet lets the road stay open.
                for(int side:{0,-1,1}) {
                    const auto flow=side?Vector3{-side*along.z,0,side*along.x}:along;
                    const auto mouth=sub(site.position,mul(flow,side?site.width-.5f:0.f));
                    const auto back=sub(mouth,mul(flow,2.4f));
                    const float distance=std::min(clearance(mouth),clearance(back));
                    const float score=std::abs(mesh.height(back.x,back.z)-3.5f)+
                        2*mesh.height(mouth.x,mouth.z)-.8f*dot(flow,{1,0,1})+
                        (mesh.insideSurvey(back)?10.f:0.f)+(side?2.f:0.f)+
                        100*std::max(0.f,6.f-distance)+200*std::max(0.f,11.f-planarDistance(mouth,f.centre));
                    if(score<cost) {
                        cost=score;f.flow=flow;f.fall=mouth;
                        f.fallWidth=std::clamp(site.width/3.f,.68f,1.f);
                        head=side ? nullptr : &(end ? course.back() : course.front());
                    }
                }
            }
        }
    }
    for(const auto &r:arena.rooms)if(!r.secret && r.center.y<2.85f)
        for(auto to:{r.objective,r.entry,r.exit})reserved.push_back({r.center,to,2.f});
    reserved.push_back({room.center,arena.entrance,2.f});
    reserved.push_back({f.at(0,-f.halfSpan-1),f.at(0,f.halfSpan+1),1.2f});
    float minX=1.e6f,minZ=minX,maxX=-minX,maxZ=-minX;
    for(const auto &a:course) {
        minX=std::min(minX,a.position.x);maxX=std::max(maxX,a.position.x);
        minZ=std::min(minZ,a.position.z);maxZ=std::max(maxZ,a.position.z);
    }
    auto near=[&](Vector3 p) {
        return p.x>=minX-13 && p.x<=maxX+13 && p.z>=minZ-13 && p.z<=maxZ+13;
    };
    // The planned channel extends past the last basin. Its round end can
    // reach another clearing, even when the centre of the end is in rock.
    // Only close a straight inlet where the dry survey has a solid ridge
    // across the channel behind the spillway lip. Leave open forks alone.
    constexpr float lipEnd=4.5f, ridgeEnd=lipEnd+3.f;
    const float mouth=head?field.riverSample(f.fall).along:0.f;
    const float direction=head && head->along>mouth?1.f:-1.f;
    auto leaksPastRidge=[&]() {
        if(!head || std::abs(head->along-mouth)<ridgeEnd)return false;
        // Keep buried ends that never reach a playable clearing unchanged.
        const bool reachesFloor=std::any_of(course.begin(),course.end(),[&](const RiverPoint &point) {
            if(direction*(point.along-mouth)<ridgeEnd)return false;
            auto floor=point.position;
            mesh.constrain(floor);
            return planarDistance(point.position,floor)<=point.width+BankFade;
        });
        if(!reachesFloor)return false;
        const Vector3 side{-f.flow.z,0,f.flow.x};
        for(float x=lipEnd;x<=ridgeEnd;x+=1.f) {
            const auto centre=sub(f.fall,mul(f.flow,x));
            for(int i=-4;i<=4;++i) {
                const auto p=add(centre,mul(side,i*head->width/4));
                if(mesh.insideSurvey(p) || mesh.height(p.x,p.z)<=CanyonTerrain::WalkableHeight)return false;
            }
        }
        return true;
    };
    const bool sealed=leaksPastRidge();
    auto carve=[&](Vector3 p,bool &lowland) {
        const auto d=sub(p,f.centre);
        const float u=std::abs(dot(d,f.tangent())),v=dot(d,f.across);
        float h=p.y;
        if(!near(p) && (!boundary || v<0))return h;
        for(int id:{arena.secretRoom,arena.superSecretRoom})if(id>=0) {
            const auto &b=arena.rooms[id].bounds;
            if(p.x>b.min.x-12 && p.x<b.max.x+12 && p.z>b.min.z-12 && p.z<b.max.z+12)return h;
        }
        if(boundary) {
            const auto water=field.riverSample(p);
            lowland=water.side<=0;
            h=boundaryHeight(arena,field,p,h,water);
            // Ease the low far shore into a firm landing and leave the
            // rest of the deep boundary impassable.
            const float dist=planarDistance(p,f.at(0,f.halfSpan+2.6f));
            h=std::lerp(0.f,h,smooth(3.9f,5.6f,dist));
            // Hold the loading platform level and give the entire canoe
            // hull a strip of water in front of it, including on bends.
            if(v>f.halfSpan-4 && f.pier(dot(d,f.tangent())<0?-1:1)) {
                const float edge=v-f.halfSpan;
                const float apron=smooth(2,3.3f,u)*(1-smooth(f.PierEnd+.25f,f.PierEnd+1.7f,u));
                const float weight=apron*smooth(-4,-2,edge)*(1-smooth(3.2f,4.7f,edge));
                const float lip=std::lerp(std::min(h,-.68f),0.f,smooth(-1.25f,-.1f,edge));
                h=std::lerp(h,lip,weight);
            }
        } else {
            const auto water=field.riverSample(p);
            // Fade out the actual cut, including its eroded banks. Use
            // course distance so a later bend cannot be filled by mistake.
            const float upstream=direction*(water.along-mouth);
            if(!sealed || upstream<ridgeEnd) {
                h=interiorHeight(water,p,h,reserved);
                if(sealed && upstream>lipEnd)h=std::lerp(h,p.y,smooth(lipEnd,ridgeEnd,upstream));
            }
        }
        // Lower only the spillway mouth, retaining the cliff at its back.
        const auto offset=sub(p,f.fall);
        const float x=dot(offset,f.flow);
        const float z=std::abs(dot(offset,{-f.flow.z,0,f.flow.x}));
        if(z<4 && x>-2 && x<3) {
            const float weight=(1-smooth(1.6f,3.8f,z))*smooth(-2.f,0.f,x)*(1-smooth(.5f,3.f,x));
            // When all candidate sites are tight, preserve the native
            // wading shelf below the key and blend it into the pool.
            h=std::lerp(h,std::min(h,-.8f),weight*smooth(2.f,3.5f,keyClearance(p)));
        }
        // The fixed stair and chute can extend beyond a small perimeter
        // room. Follow the actual fork and its 2.35-wide survey cuts so
        // the bank reaches the timber even when the channel bends inland.
        if(boundary && mesh.crossing && h<0) {
            float distanceToTrail=4;
            for(int id:{CanyonCrossing::Stairs,CanyonCrossing::Chute}) {
                const auto &path=field.trails[id];
                for(size_t i=1;i<path.size();++i)
                    distanceToTrail=std::min(distanceToTrail,lineDistance(p,path[i-1],path[i]));
            }
            h*=smooth(2.35f,4.f,distanceToTrail);
        }
        // Source stairs have walkable wood above the carved ground.
        // Leave the entire foot and slope dry, including both landings.
        if(mesh.crossing)for(const auto &rise:mesh.crossing->rises) {
            for(int stair=0;stair<rise.stairCount();++stair) {
                const auto local=rise.stairLocal(stair,p);
                if(std::abs(local.x)<3.4f && local.z>rise.lip()-3 && local.z<rise.foot()+2)
                    h=std::max(h,0.f);
            }
        }
        if(u<3.7f && std::abs(v)<f.halfSpan+1.6f) {
            const float end=smooth(f.halfSpan-2.5f,f.halfSpan-.4f,std::abs(v));
            const float weight=(1-smooth(2.6f,3.7f,u))*(1-smooth(f.halfSpan+.5f,f.halfSpan+1.6f,std::abs(v)));
            h=std::lerp(h,std::lerp(std::min(h,-.065f),0.f,end),weight);
        }
        return h;
    };
    // main.js landmark(12) hides the source of the stream behind the falls.
    // Roughshod extends its channel past the last basin. Retain the original
    // survey facets as an overhang there, with the river still underneath.
    // A lateral cascade, including one on a boundary river, must stay open.
    if(head && mesh.insideSurvey(head->position))head=nullptr;
    struct Vertex { Vector3 source,bed; bool lowland=false; };
    auto spillway=[&](const CanyonSurfaceTriangle &face,const std::array<Vertex,3> &points) {
        constexpr float water=CanyonTerrain::WaterLevel;
        if(!face.rock && std::none_of(points.begin(),points.end(),[](const Vertex &p){
            return p.bed.y<water;
        }))return;
        auto roof=face.vertices;
        bool exposed=false;
        for(int i=0;i<3;++i) {
            auto &p=roof[i];
            const float upstream=dot(sub(f.fall,p),f.flow);
            const float bed=points[i].bed.y;
            const float drop=p.y-bed;
            float weight=0;
            if(upstream>1.5f && drop>=0) {
                const float bank=lineDistance(p,f.fall,head->position)-head->width;
                weight=smooth(1.5f,lipEnd,upstream)*(1-smooth(2,6,bank));
            }
            // Keep the lowest sandstone lip above the water where the
            // channel cuts the sand plane, then tuck it under the dry bank.
            const float top=std::max(water+.03f,std::lerp(bed-.25f,p.y,smooth(0,.6f,drop)));
            p.y=std::lerp(bed-.25f,top,weight);
            exposed|=p.y>bed;
        }
        if(!exposed)return;
        // A shelf can meet a second room behind the falls. Trim the roof at
        // the survey boundary instead of dragging the whole face underwater
        // when just one corner enters that room.
        const bool inside[]={mesh.insideSurvey(roof[0]),mesh.insideSurvey(roof[1]),mesh.insideSurvey(roof[2])};
        std::array<Vector3,4> rim;
        Vector3 exit{},entry{};
        int n=0;
        for(int i=0;i<3;++i) {
            int next=(i+1)%3;
            auto a=roof[i],b=roof[next];
            if(!inside[i])rim[n++]=a;
            if(inside[i]==inside[next])continue;
            // Always bisect from the outside so adjacent faces agree.
            if(inside[i])std::swap(a,b);
            for(int j=0;j<14;++j) {
                const auto mid=mul(add(a,b),.5f);
                if(mesh.insideSurvey(mid))b=mid;
                else a=mid;
            }
            rim[n++]=a;
            (inside[i]?entry:exit)=a;
        }
        auto &cliff=mesh.spillwayCliff;
        const auto lip=cliffPalette(canyonRock::shelves[1].colour);
        for(int i=2;i<n;++i)cliff.add(rim[0],rim[i-1],rim[i],face.rock?face.tint:lip,face.gain);
        // Return the cut edge below the waterline when seen from the other room.
        if(n && (inside[0] || inside[1] || inside[2]) && std::max(exit.y,entry.y)>water) {
            auto a=exit,b=entry;
            a.y=b.y=std::min({entry.y,exit.y,water})-.05f;
            cliff.add(entry,exit,a,lip);
            cliff.add(entry,a,b,lip);
        }
    };
    // Both incident faces resample an edge that crosses the waterline.
    // On the third edge only one face may refine. Save its linear midpoint
    // so the coarser neighbour can use that exact vertex as well.
    auto cuts=std::make_shared<CanyonSurfaceCuts>(field);
    auto vertex=[&](Vector3 p) {
        Vertex v{p,p};
        v.bed.y=carve(p,v.lowland);
        return v;
    };
    auto original=std::move(mesh.triangles);
    mesh.triangles.reserve(original.size());
    auto emit=[&](auto &&self,size_t cell,const CanyonSurfaceTriangle &face,std::array<Vertex,3> v,int levels)->void {
        constexpr float water=CanyonTerrain::WaterLevel;
        const bool wet=v[0].bed.y<water;
        if(levels>0 && (wet!=(v[1].bed.y<water) || wet!=(v[2].bed.y<water))) {
            auto midpoint=[&](Vertex a,Vertex b) {
                auto p=mul(add(a.source,b.source),.5f);
                if((a.bed.y<water)!=(b.bed.y<water))return vertex(p);
                const auto mid=mul(add(a.bed,b.bed),.5f);
                cuts->insert(cell,a.bed,b.bed,mid);
                return Vertex{p,mid,a.lowland && b.lowland};
            };
            const auto ab=midpoint(v[0],v[1]),bc=midpoint(v[1],v[2]),ca=midpoint(v[2],v[0]);
            self(self,cell,face,{v[0],ab,ca},levels-1);
            self(self,cell,face,{ab,v[1],bc},levels-1);
            self(self,cell,face,{ca,bc,v[2]},levels-1);
            self(self,cell,face,{ab,bc,ca},levels-1);
            return;
        }
        auto part=face;
        for(int i=0;i<3;++i)part.vertices[i]=v[i].bed;
        // Use the bank that carved each vertex. The channel bends past the
        // bridge, so its straight cross-section can cut across a headland.
        if(part.rock && std::all_of(v.begin(),v.end(),[](const Vertex &p){
            return p.bed.y<=.01f || p.lowland;
        }))part.rock=false;
        // A cut on either half invalidates the entire original visual face.
        // Never put buried rock back across the native banks or spillway.
        if(face.shelf && (levels!=2 || part.rock!=face.rock ||
           std::any_of(v.begin(),v.end(),[](const Vertex &p){return p.bed.y!=p.source.y;})))
            mesh.shelves[face.shelf-1].carved=true;
        if(cuts->keep(cell,part.vertices[0],part.vertices[1],part.vertices[2]))mesh.triangles.push_back(part);
    };
    for(size_t cell=0;cell+1<mesh.cellOffsets.size();++cell) {
        auto first=mesh.cellOffsets[cell];
        mesh.cellOffsets[cell]=mesh.triangles.size();
        for(size_t i=first;i<mesh.cellOffsets[cell+1];++i) {
            const auto &face=original[i];
            const auto &v=face.vertices;
            const std::array<Vertex,3> points{vertex(v[0]),vertex(v[1]),vertex(v[2])};
            if(head)spillway(face,points);
            emit(emit,cell,face,points,2);
        }
    }
    mesh.cellOffsets.back()=mesh.triangles.size();
    if(boundary)removeFoldedBanks(mesh,field.width-1);
    // A linear split preserves shape but changes floating point intersection
    // results. Do it only when preparing the ground and water draw meshes.
    mesh.bankCuts=std::move(cuts);
    mesh.indexFacets();
    // Mark two extra cells around all wet
    // triangles for the short-step movement and placement fast path.
    mesh.waterCells.resize(mesh.cellOffsets.size()-1);
    for(int z=0;z+1<field.depth;++z)for(int x=0;x+1<field.width;++x) {
        const size_t cell=z*(field.width-1)+x;
        for(auto k=mesh.queryBegin(cell);k<mesh.queryEnd(cell);++k) {
            const auto &v=mesh.triangles[mesh.queryTriangle(k)].vertices;
            if(std::min({v[0].y,v[1].y,v[2].y})>=CanyonTerrain::WaterLevel)continue;
            for(int j=std::max(0,z-2);j<=std::min(z+2,field.depth-2);++j)
                for(int i=std::max(0,x-2);i<=std::min(x+2,field.width-2);++i)
                    mesh.waterCells[j*(field.width-1)+i]=1;
            break;
        }
    }
    for(int j=0;j<field.depth;++j)for(int i=0;i<field.width;++i) {
        auto p=field.vertex(i,j);
        field.heights[j*field.width+i]=mesh.height(p.x,p.z);
    }
    field.boundaryHeights=field.heights;
}

void buildCanyon(Arena &arena, bool river) {
    auto field = std::make_shared<CanyonTerrain>();
    Random rng(arena.visualSeed ^ 0x43414e594f4e5632ULL);
    std::vector<Basin> basins;
    std::vector<Outcrop> rocks;
    std::vector<TrailSegment> trails;
    for (auto &room : arena.rooms) {
        const auto size = sub(room.bounds.max, room.bounds.min);
        basins.push_back({room.center, size.x * .43f, size.z * .43f, rng.real(0, 2 * Pi)});
        room.obstacles.clear();
    }
    for (auto &passage : arena.passages) {
        const auto direction = unit(sub(passage.to, passage.from));
        const Vector3 side{-direction.z, 0, direction.x};
        const float span = distance(passage.from, passage.to);
        const float bend = rng.real(-1, 1) * std::min(7.f, span * .22f);
        if(passage.secret)continue; // Hidden mines have no physical surface corridor.
        std::vector<Vector3> points;
        for (int n = 0; n <= 16; ++n) {
            const float t = float(n) / 16;
            const float envelope = std::pow(std::sin(Pi * t), 2);
            points.push_back(add(add(passage.from, mul(direction, span * t)), mul(side, bend * envelope)));
            if (n)
                trails.push_back({points[size_t(n - 1)], points[size_t(n)], 4.f});
        }
        field->trails.push_back(points);
        for (int end = 0; end < 2; ++end) {
            const auto &room = arena.rooms[size_t(passage.rooms[size_t(end)])];
            trails.push_back({room.center, end ? passage.to : passage.from, 4.f});
        }
        // Culling uses the full bent route, while gates keep their exact neck width.
        for (auto p : points) {
            passage.floor.min.x = std::min(passage.floor.min.x, p.x - 4);
            passage.floor.min.z = std::min(passage.floor.min.z, p.z - 4);
            passage.floor.max.x = std::max(passage.floor.max.x, p.x + 4);
            passage.floor.max.z = std::max(passage.floor.max.z, p.z + 4);
        }
    }
    // Reserve generous paths to every objective, arrival and door before adding outcrops.
    std::vector<TrailSegment> reserved = trails;
    for (auto &path : reserved)
        path.radius = 1.5f;
    for (const auto &room : arena.rooms) {
        reserved.push_back({room.center, room.objective, 2.0f});
        reserved.push_back({room.center, room.entry, 2.0f});
        reserved.push_back({room.center, room.exit, 2.0f});
        trails.push_back({room.center, room.objective, 3.2f});
        trails.push_back({room.center, room.entry, 3.2f});
        trails.push_back({room.center, room.exit, 3.2f});
    }
    auto distanceToFloor = [&](Vector3 p) {
        float d = 10000;
        for (const auto &b : basins) {
            const float u = (p.x - b.center.x) / b.rx, v = (p.z - b.center.z) / b.rz;
            const float angle = std::atan2(v, u);
            const float rim =
                1 + .085f * std::sin(3 * angle + b.phase) + .055f * std::sin(5 * angle - b.phase);
            d = std::min(d, (std::sqrt(u * u + v * v) - rim) * std::min(b.rx, b.rz));
        }
        for (const auto &t : trails)
            d = std::min(d, lineDistance(p, t.a, t.b) - t.radius);
        return d;
    };
    for (auto &room : arena.rooms) {
        const size_t previousRocks=rocks.size();
        const int desired = arena.profile.active() ? (room.kind==RoomKind::Boss?0:arena.profile.outcrops+int(rng.bounded(2))) : 3+int(rng.bounded(3));
        for (int attempt = 0; attempt < 180 && int(room.obstacles.size()) < desired; ++attempt) {
            Outcrop r{{rng.real(room.bounds.min.x + 4, room.bounds.max.x - 4), 0,
                       rng.real(room.bounds.min.z + 4, room.bounds.max.z - 4)},
                      rng.real(1.5f, 3.5f),
                      rng.real(1.4f, 2.8f),
                      rng.real(1.5f, 3.3f),
                      rng.real(0, 2 * Pi),
                      rng.real(0, 2 * Pi)};
            const float radius = std::max(r.rx, r.rz);
            if (distanceToFloor(r.center) > -radius - 2)
                continue;
            bool safe = distance(r.center, Vector3{room.center.x, 0, room.center.z}) > radius + 3;
            for (const auto &t : reserved)
                if (lineDistance(r.center, t.a, t.b) < radius + t.radius)
                    safe = false;
            for (const auto &other : rocks)
                if (distance(r.center, other.center) < radius + std::max(other.rx, other.rz) + 3)
                    safe = false;
            if (!safe)
                continue;
            rocks.push_back(r);
            room.obstacles.push_back({{r.center.x - radius, 0, r.center.z - radius},
                                      {r.center.x + radius, r.height, r.center.z + radius}});
        }
        if(room.wholeSourceContents||room.sacrifice||room.secret||room.sourceCombatTemplate>=0||room.sourceObstacleTemplate>=0||room.sourceTreasureTemplate>=0||room.sourceShopTemplate>=0)rocks.resize(previousRocks);
    }
    // Selected source rooms provide their own cover. Exclude generated outcrops before baking terrain.
    for(auto &room:arena.rooms)if(room.wholeSourceContents||room.sacrifice||room.secret||room.sourceCombatTemplate>=0||room.sourceObstacleTemplate>=0||room.sourceTreasureTemplate>=0||room.sourceShopTemplate>=0)room.obstacles.clear();
    // A centered treasure pedestal needs room for the player's whole footprint,
    // including diagonal approaches and the outcrop's irregular silhouette.
    // Filter after all seeded draws; other rooms keep their original cover.
    for(auto &room:arena.rooms)if(room.kind==RoomKind::Power||(room.kind==RoomKind::Boss&&(arena.profile.bossMonster==monsterId(20)||arena.profile.bossMonster==monsterId(67)))) {
        std::erase_if(rocks,[&](const Outcrop &rock) {
            return planarDistance(rock.center,room.center)<std::max(rock.rx,rock.rz)+5.f;
        });
        std::erase_if(room.obstacles,[&](Box box) {
            return planarDistance(mul(add(box.min,box.max),.5f),room.center)<(box.max.x-box.min.x)*.5f+5.f;
        });
    }
    // Centered merchant wagons need clearance around their full assembled footprint.
    for(auto &room:arena.rooms)if(room.kind==RoomKind::Shop) {
        std::erase_if(rocks,[&](const Outcrop &rock){return planarDistance(rock.center,room.center)<std::max(rock.rx,rock.rz)+4.f;});
        std::erase_if(room.obstacles,[&](Box box){return planarDistance(mul(add(box.min,box.max),.5f),room.center)<(box.max.x-box.min.x)*.5f+4.f;});
    }
    // Opening-floor shop slots must be reachable without demolition. Filter only
    // intruding outcrops after seeded draws, retaining the surrounding canyon.
    if(arena.profile.active()&&arena.profile.floor==0)for(auto &room:arena.rooms)if(room.kind==RoomKind::Shop) {
        const auto nearStock=[&](Vector3 at,float radius) {
            return lineDistance(at,room.center,sourceShopKeyPosition(room))<radius+3.f||
                   lineDistance(at,room.center,sourceShopHeartPosition(room))<radius+3.f;
        };
        std::erase_if(rocks,[&](const Outcrop &rock){return nearStock(rock.center,std::max(rock.rx,rock.rz));});
        std::erase_if(room.obstacles,[&](Box box){return nearStock(mul(add(box.min,box.max),.5f),(box.max.x-box.min.x)*.5f);});
    }
    field->x = std::floor((arena.bounds.min.x - 40) / field->step) * field->step;
    field->z = std::floor((arena.bounds.min.z - 40) / field->step) * field->step;
    field->width = int(std::ceil((arena.bounds.max.x + 40 - field->x) / field->step)) + 1;
    field->depth = int(std::ceil((arena.bounds.max.z + 40 - field->z) / field->step)) + 1;
    // Keep the original cap RNG grid unchanged when extending the river backdrop.
    CanyonTerrain mesa;
    mesa.x = field->x;
    mesa.z = field->z;
    mesa.step = field->step * 3;
    mesa.width = (field->width + 2) / 3 + 1;
    mesa.depth = (field->depth + 2) / 3 + 1;
    if (river)
        planCanyonRiver(arena, *field);
    if (field->riverKind == CanyonRiverKind::Boundary) {
        // A low far bank reveals much more of the landscape than a tall cliff.
        // Extend that backdrop so the terrain mesh edge stays beyond the camera.
        const int extra = int(std::ceil(80.f / field->step));
        if (field->riverOutward.x != 0) {
            field->width += extra;
            if (field->riverOutward.x < 0)
                field->x -= extra * field->step;
        } else {
            field->depth += extra;
            if (field->riverOutward.z < 0)
                field->z -= extra * field->step;
        }
    }
    if (field->riverKind == CanyonRiverKind::Interior) {
        // Keep the original cover stream intact outside the river region.
        auto touchesRiver = [&](Vector3 p, float radius) {
            const auto sample = field->riverSample(p);
            return sample.distance < sample.width + radius + 1.5f;
        };
        std::erase_if(rocks, [&](const auto &r) { return touchesRiver(r.center, std::max(r.rx, r.rz)); });
        for (auto &room : arena.rooms)
            std::erase_if(room.obstacles, [&](Box box) {
                return touchesRiver(mul(add(box.min, box.max), .5f), (box.max.x - box.min.x) * .5f);
            });
    }
    field->heights.resize(size_t(field->width * field->depth));
    field->boundaryHeights.resize(field->heights.size());
    // Broad, planar cap facets subdivide exactly onto the collision lattice.
    // A separate stream keeps this surface detail independent of trails/cover.
    Random capRng(arena.visualSeed ^ 0x4d45534143415053ULL);
    for (int z = 0; z < mesa.depth; ++z)
        for (int x = 0; x < mesa.width; ++x) {
            const float px = mesa.x + x * mesa.step, pz = mesa.z + z * mesa.step;
            mesa.heights.push_back(7.6f + 1.7f * std::sin(px * .047f + pz * .039f) +
                                   .8f * std::sin(pz * .11f) + capRng.real(-.65f, .65f));
        }
    std::vector<float> dryHeights(field->riverKind == CanyonRiverKind::Interior ? field->heights.size() : 0);
    for (int z = 0; z < field->depth; ++z)
        for (int x = 0; x < field->width; ++x) {
            Vector3 p{field->x + x * field->step, 0, field->z + z * field->step};
            const float d = distanceToFloor(p);
            const bool hiddenPocket=std::any_of(arena.rooms.begin(),arena.rooms.end(),[&](const auto &r){return r.secret&&p.x>r.bounds.min.x-12&&p.x<r.bounds.max.x+12&&p.z>r.bounds.min.z-12&&p.z<r.bounds.max.z+12;});
            const float crag =
                .65f * std::sin(p.x * .63f + p.z * .41f) + .4f * std::sin(p.z * .87f - p.x * .33f);
            const float plateau = mesa.height(p.x, p.z);
            // A short, irregular shoulder produces tall angular faces, rather
            // than a broad ramp. The foot still starts outside the reserved floor.
            float height = plateau * smooth(.35f, 2.8f + crag, d);
            if (!hiddenPocket&&field->riverKind == CanyonRiverKind::Boundary) {
                height=boundaryHeight(arena,*field,p,height,field->riverSample(p));
            }
            field->boundaryHeights[size_t(z * field->width + x)] = height;
            for (const auto &r : rocks) {
                const auto local = rotateY(sub(p, r.center), r.angle);
                const float u = local.x / r.rx, v = local.z / r.rz;
                const float q =
                    std::sqrt(u * u + v * v) / (1 + .11f * std::sin(3 * std::atan2(v, u) + r.phase));
                if (q < 1)
                    height = std::max(height, r.height * (1 - smooth(.48f, 1.f, q)));
            }
            if (field->riverKind == CanyonRiverKind::Interior) {
                dryHeights[size_t(z * field->width + x)] = height;
                height=interiorHeight(field->riverSample(p),p,height,reserved);
            }
            field->heights[size_t(z * field->width + x)] = height;
        }
    arena.canyon = field;
    if (field->riverKind == CanyonRiverKind::Interior)
        connectInteriorRiver(arena, dryHeights);
    arena.floorCells.clear();
    arena.floors.clear();
    arena.obstacles.clear();
    arena.boundaryWalls.clear();
    for (auto &room : arena.rooms) {
        room.floors.clear();
        room.floorArea = 0;
    }
    for (int z = int(std::floor(arena.bounds.min.z / FloorTile));
         z < int(std::ceil(arena.bounds.max.z / FloorTile)); ++z)
        for (int x = int(std::floor(arena.bounds.min.x / FloorTile));
             x < int(std::ceil(arena.bounds.max.x / FloorTile)); ++x) {
            Vector3 p{(x + .5f) * FloorTile, .85f, (z + .5f) * FloorTile};
            if (field->blocked(p, 0))
                continue;
            arena.floorCells.insert({x, z});
            Box tile{{x * FloorTile, -.4f, z * FloorTile}, {(x + 1) * FloorTile, 0, (z + 1) * FloorTile}};
            arena.floors.push_back(tile);
            for (auto &room : arena.rooms)
                if (p.x >= room.bounds.min.x && p.x <= room.bounds.max.x && p.z >= room.bounds.min.z &&
                    p.z <= room.bounds.max.z) {
                    room.floors.push_back(tile);
                    room.floorArea += FloorTile * FloorTile;
                    break;
                }
        }
    arena.rebuildWalls();
    planCanyonRoad(arena);
}
} // namespace dw
