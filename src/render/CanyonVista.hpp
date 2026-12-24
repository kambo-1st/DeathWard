#pragma once
#include "world/CanyonAppearance.hpp"
#include "world/CanyonShelves.hpp"
#include "world/Dungeon.hpp"
#include "world/PitGeometry.hpp"

namespace dw {
// A single overlook on the outside of the floor. Local x follows the rim,
// z increases away from the player. All changes are confined to render data.
struct CanyonVista {
    int room;
    Vector3 lip, outward;
    float phase;
    static constexpr float Width = 24, Reach = 41;
    static constexpr Box opening{{-Width,0,1.8f},{Width,0,Reach}};

    Vector3 across() const { return {-outward.z,0,outward.x}; }
    Vector3 local(Vector3 p) const {
        const auto v = sub(p,lip);
        return {dot(v,across()),p.y,dot(v,outward)};
    }
    Vector3 world(Vector3 q) const {
        return add(add(lip,mul(outward,q.z)),add(mul(across(),q.x),{0,q.y,0}));
    }

    static std::optional<CanyonVista> plan(const Arena &arena, const CanyonAppearance &view) {
        if (!arena.isCanyonFloor() || arena.roomCount() <= 5 || !view.parameters.enabled ||
            !view.crossing || view.triangles.empty()) return {};
        const auto &grid = view.surface;
        struct Candidate { float cost; CanyonVista vista; };
        std::vector<Candidate> options;
        for (int i=1;i<arena.roomCount();++i) {
            const auto &r=arena.rooms[i];
            if (r.secret || r.center.y>1 || (r.kind!=RoomKind::Combat && r.kind!=RoomKind::Empty)) continue;
            // Prefer a broad opening facing away from the standard camera.
            // Find the actual rim instead of using the configured room radius.
            for (int turn : {0,-1,1,-2,2,-3,3,-4,4}) {
                const float angle=Pi*(.25f+turn/16.f);
                const Vector3 dir{-std::cos(angle),0,-std::sin(angle)};
                Vector3 p=horizontal(r.center);
                const float limit=planarDistance(r.center,r.bounds.max)+4;
                float radius=0;
                for (; radius<limit && view.insideSurvey(p);radius+=.25f) p=add(p,mul(dir,.25f));
                if (radius>=limit || radius<8) continue;
                CanyonVista v{i,p,dir,float((arena.visualSeed ^ (i*7127u))%628)*.01f};
                if (!v.clear(arena,grid)) continue;
                float score=std::abs(turn)*.7f;
                bool ok=true;
                for (float x : {-6.f,-3.f,0.f,3.f,6.f}) {
                    auto near=v.world({x,0,-4});
                    if (view.height(near.x,near.z)>.1f || !view.insideSurvey(near)) ok=false;
                    auto edge=v.world({x,0,1.35f});
                    if (view.height(edge.x,edge.z)<.55f || view.insideSurvey(edge)) ok=false;
                    auto at=v.world({x,0,0});
                    score+=.17f*view.height(at.x,at.z);
                }
                if (!ok || arena.blocked(v.world({0,.85f,-2.5f}),.55f)) continue;
                options.push_back({score,v});
            }
        }
        std::stable_sort(options.begin(),options.end(),[](auto &a,auto &b){return a.cost<b.cost;});
        for (const auto &candidate : options) {
            // The rectangular cut in the hidden sand plane must be covered
            // entirely by unbroken rock, including its jittered triangle edges.
            const auto &v=candidate.vista;
            if (std::none_of(view.triangles.begin(),view.triangles.end(),[&](const auto &face){
                if (face.rock && !face.shelf) return false;
                for (auto p:face.vertices) {
                    const auto q=v.local(p);
                    if (std::abs(q.x)<Width+2 && q.z>1.05f && q.z<Reach+2) return true;
                }
                return false;
            })) return v;
        }
        return {};
    }

    // Reject the whole site if a route, another room, a hidden entrance
    // or either river type needs this part of the outer wall.
    bool clear(const Arena &arena, const CanyonTerrain &grid) const {
        auto intersects=[&](Vector3 p,float pad) {
            auto q=local(p);
            return q.z > -7-pad && q.z<Reach+pad &&
                   std::abs(q.x)<std::clamp(16.f+.55f*q.z,16.f,Width)+pad;
        };
        for (float side:{-Width-3,Width+3}) {
            auto p=world({side,0,Reach+3});
            if (p.x<grid.x+2 || p.x>grid.x+(grid.width-1)*grid.step-2 ||
                p.z<grid.z+2 || p.z>grid.z+(grid.depth-1)*grid.step-2) return false;
        }
        for (int j=0;j<arena.roomCount();++j) {
            const auto &r=arena.rooms[j];
            if (j==room) continue;
            const auto radius=planarDistance(r.bounds.min,r.bounds.max)*.5f;
            if (intersects(mul(add(r.bounds.min,r.bounds.max),.5f),radius+2)) return false;
        }
        for (const auto &path:grid.trails) for (auto p:path) if (intersects(p,4)) return false;
        for (const auto &p:grid.road) if (intersects(p.position,p.width+2)) return false;
        for (const auto &p:grid.river) if (intersects(p.position,p.width+5)) return false;
        for (const auto &link:arena.passages)
            if (intersects(link.from,4) || intersects(link.to,4)) return false;
        for (const auto &pit:arena.secretPits)
            if (intersects(mul(add(pit.min,pit.max),.5f),planarDistance(pit.min,pit.max)*.5f+2)) return false;
        return true;
    }

    static float fade(float a,float b,float x) {
        const float u=std::clamp((x-a)/(b-a),0.f,1.f);
        return u*u*(3-2*u);
    }
    bool covers(Vector3 p) const {
        const auto q=local(p);
        return q.z>=-7 && q.z<Reach && std::abs(q.x)<std::clamp(16.f+.55f*q.z,16.f,Width);
    }

    // A continuous field from the wash to the rim. Use the same coordinates
    // on either side of every sector boundary, including the shoulder blends.
    static constexpr float Floor = -11.25f;
    // Keep the settlement on the bank facing into the normal isometric
    // view. The whole composition stays fixed when the camera rotates.
    float bankSide() const { return outward.x>outward.z ? -1.f : 1.f; }
    float stream(float x) const {
        const float u=x*bankSide();
        return 15.4f-1.6f*std::sin(.275f*u)+.43f*std::sin(.59f*u+phase);
    }
    float streamWidth(float x) const {
        return 1.84f+.36f*std::sin(.47f*x+phase)+.17f*std::cos(.87f*x-phase)+.14f*std::sin(x*2.35f);
    }

    float height(Vector3 p) const {
        if (p.y<=.28f || !covers(p)) return p.y;
        const auto [x,y,z]=local(p);
        const float wave=std::sin(x*.48f+phase)+.44f*std::sin(z*.72f-x*.84f+phase);
        const float width=std::clamp(14.7f+.55f*z,13.f,22.45f);
        const float weight=fade(-6,-1,z)*(1-fade(31,40,z))*
            (1-fade(width-4.9f,width,std::abs(x)+wave));
        if (weight<=0) return y;
        const float roll=std::sin(x*.23f+phase);
        const float rim=.45f+.08f*wave+.07f*roll;
        // Start bending only beyond the sand cut. Keep the entire turn
        // into the descending face outside the playable clearing.
        const float verge=z-(.66f*wave+.42f*roll)*fade(2.5f,5.5f,z);
        const float bank=z-26.8f-1.64f*roll-.82f*wave;
        const float slot=x-2.f*std::sin(z*.42f+phase)-.39f*wave;
        const float far=bank-4.f*(1-fade(1,8,std::abs(slot)))*fade(1,9,bank);
        // Ease the shoulder before the first drop. A sharp change here
        // folds the small triangles of the original rim into a false ridge.
        const float u=std::clamp((verge-1.6f)/2.4f,0.f,1.f);
        const float slope=1.2f*u*u+std::max(0.f,verge-4.f);
        const float depth=std::min(slope/6.9f,1-far/9.3f);
        const float cut=std::clamp(depth,0.f,1.f)*(1-fade(17.5f,21.f,std::abs(x)));
        // A flat bed keeps the room's sand free of tall, thin rock facets.
        const float target=std::lerp(rim,Floor,cut)+std::max(0.f,far-9.3f)*1.6f;
        return std::lerp(y,std::min(y,target),weight);
    }

    // Follow the same ledges and colours as the main basin. Split the
    // triangle at each contour before displacing it, so a vertical shelf
    // doesn't get stretched across a whole triangle of sand.
    template<class Emit>
    static void strata(PitTriangle t, Emit emit) {
        using canyonRock::shelves;
        constexpr auto top=std::size(shelves)-2;
        constexpr float depth=-Floor;
        auto level=[](size_t i) {return Floor+depth*float(shelves[i].distance/shelves[top].distance);};
        auto elevation=[](size_t i) {return Floor+depth*float(shelves[i].height/shelves[top].height);};
        // Clip each contour from the same three edges, in ascending height
        // order. Adjacent triangles then get bit-identical cut vertices.
        const auto [lo,hi]=std::minmax({t[0].y,t[1].y,t[2].y});
        for(size_t band=0;band<=top+1;++band) {
            const float bottom=band ? level(band-1) : Floor;
            const float cap=band>top ? std::max(hi,0.f) : level(band);
            if(hi<bottom || lo>=cap) continue;
            std::array<Vector3,6> poly;
            int count=0;
            auto at=[&](float h) {
                if(band==0) return Floor;
                if(band>top) return h;
                const float y=band==1 ? Floor : elevation(band-1);
                return std::lerp(y,elevation(band),(h-bottom)/(cap-bottom));
            };
            for(size_t j=0;j<3;++j) {
                auto a=t[j], b=t[(j+1)%3];
                if(a.y>=bottom && a.y<=cap) poly[count++]={a.x,at(a.y),a.z};
                const bool reverse=a.y>b.y;
                if(reverse)std::swap(a,b);
                for(float h:{reverse?cap:bottom,reverse?bottom:cap}) {
                    if(a.y>=h || b.y<=h) continue;
                    const float u=(h-a.y)/(b.y-a.y);
                    poly[count++]={std::lerp(a.x,b.x,u),at(h),std::lerp(a.z,b.z,u)};
                }
            }
            // Warp shared contour points in world space, keeping the sand
            // level and the connection with unmodified rim vertices exact.
            for(int j=0;j<count;++j) {
                auto &p=poly[j];
                if(p.y>Floor && p.y<0) {
                    const float u=p.y/Floor;
                    p.y+=u*(1-u)*(.83f*std::sin(p.x*.62f+p.z*.22f)+.58f*std::cos(p.z*.84f-p.x*.27f));
                }
            }
            // Continue the low rim colour across the last cut at room height.
            const auto tint=band ? cliffPalette(shelves[band>top ? 4 : band-1].colour) : WHITE;
            for(int i=2;i<count;++i) emit(PitTriangle{poly[0],poly[i-1],poly[i]},tint);
        }
    }

    // Decorations attach to the same triangulation used by the renderer.
    RayCollision contact(const CanyonAppearance &view,float x,float z) const {
        const auto center=world({x,0,z});
        const auto &g=view.surface;
        const int i=int((center.x-g.x)/g.step),j=int((center.z-g.z)/g.step);
        RayCollision hit{};
        if (i<0 || j<0 || i>=g.width-1 || j>=g.depth-1) return hit;
        const size_t cell=size_t(j*(g.width-1)+i);
        for (size_t idx=view.queryBegin(cell);idx<view.queryEnd(cell);++idx) {
            auto t=view.triangles[view.queryTriangle(idx)].vertices;
            for (auto &p:t) p.y=height(p);
            auto cast=[&](const PitTriangle &face,Color){
                auto ray=GetRayCollisionTriangle({add(center,{0,20,0}),{0,-1,0}},face[0],face[1],face[2]);
                if(ray.hit && (!hit.hit || ray.distance<hit.distance))hit=ray;
            };
            if(std::min({t[0].y,t[1].y,t[2].y})<0) strata(t,cast);
            else cast(t,WHITE);
        }
        return hit;
    }

    // Reuse the actual sandstone formations of this floor at a smaller
    // scale. Their roots extend into the gully, their cap edges stay intact.
    CanyonCrossing::Section outcrops(const CanyonAppearance &view,
                                     const std::vector<PitTriangle> &rock) const {
        const auto &crossing=*view.crossing;
        CanyonCrossing::Section part;
        auto spire=[&](int side,float x,float z,float w,float h,float top,float angle) {
            const auto &m=crossing.mesas[side];
            const float dx=side ? CanyonCrossing::Offset : -CanyonCrossing::Offset;
            const auto scale=(top+13.5f)/crossing.sides[side].height;
            auto at=[&](Vector3 p) {
                const float skirt=1.f+.72f*std::pow(1-p.y/crossing.sides[side].height,2.f);
                auto offset=rotateY({(p.x-dx)*w*skirt,0,p.z*h*skirt},angle);
                return world({x+offset.x,-13.5f+p.y*scale,z+offset.z});
            };
            for (size_t i=0;i<m.surface.triangles.size();++i) {
                const auto &[a,b,c]=m.surface.triangles[i];
                // Looking out from the rim reverses local Z winding.
                part.add(at(a),at(c),at(b),m.surface.colors[i],m.surface.gains[i]);
            }
        };
        // A single ridge steps down from the far bank, leaving the
        // inside bend open. Keep the two shoulders asymmetrical.
        const float side=bankSide();
        spire(0,side*12.7f,25.9f,.42f,.34f,-2.9f,.6f);
        spire(1,side*14.8f,22.7f,.28f,.22f,-6.2f,.2f);
        spire(0,side*10.4f,25.2f,.31f,.29f,-4.8f,.72f);
        spire(1,-side*11.7f,23.9f,.43f,.41f,-4.6f,-.33f);
        spire(0,-side*8.6f,23.4f,.24f,.27f,-6.6f,.42f);
        spire(0,-side*14.1f,11.1f,.35f,.25f,-6.2f,-.67f);
        spire(1,-side*11.6f,11.3f,.21f,.19f,-8.5f,-.82f);

        // A few talus fans break up the bare feet of the buttes. Use
        // actual triangle contacts so changing the seed never floats them.
        CliffRandom rng{uint32_t(view.seed)^0x56495354u};
        auto scatter=[&](float x,float z,float span,bool ledge=false) {
            const auto hit=contact(view,x,z);
            if(!hit.hit || std::abs(hit.normal.y)<.52f)return;
            if(ledge ? hit.point.y<.3f || hit.point.y>1.f : hit.point.y>-6)return;
            const float yaw=float(rng())*2*Pi;
            auto point=[&](Vector3 p) {
                return add(hit.point,rotateY(mul({p.x,p.y*.86f,p.z*.85f},span),yaw));
            };
            const auto tint=cliffPalette(rng()<.5 ? 0xb9502e : 0xe78646);
            for (auto &[a,b,c]:rock) part.add(point(a),point(b),point(c),tint);
        };
        for(auto p:std::array<Vector2,5>{{{12.7f,20.f},{10.1f,22.7f},{-7.f,21.6f},
                                         {-11.f,13.f},{-13.6f,19.f}}}) {
            for(int i=0;i<11;++i) {
                const float angle=float(rng())*2*Pi;
                const float radius=2.f*float(rng());
                const float size=(i<2 ? .72f : .18f)+.44f*float(rng());
                scatter(side*(p.x+radius*std::cos(angle)),p.y+radius*std::sin(angle),size);
            }
        }
        // The outlet disappears between the feet of the rock formations.
        for(int i=0;i<12;++i) {
            const float x=-side*(14.5f+float(rng())*1.7f);
            const float z=stream(x)+float(rng())*5.f-2.5f;
            scatter(x,z,1.3f+1.6f*float(rng()));
        }
        for(int i=0;i<9;++i) {
            const float x=-14.f+3.4f*i;
            if(x*side>12)continue;
            const float bank=stream(x)+(i%2?1.f:-1.f)*streamWidth(x);
            for(int j=0;j<7;++j)
                scatter(x+float(rng())*1.6f-.8f,bank+float(rng())-.5f,
                        (j==0?.58f:.12f)+.29f*float(rng()));
        }
        for(float x:{-10.8f,-6.7f,5.1f,9.3f})for(int i=0;i<6;++i) {
            const float px=x+float(rng())*1.9f-.95f;
            const float z=.95f+.9f*float(rng());
            scatter(px,z,(i?.15f:.42f)+.23f*float(rng()),true);
        }
        return part;
    }
};
} // namespace dw
