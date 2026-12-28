#pragma once
#include "core/VisualSettings.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/CanyonShelves.hpp"
#include "world/Dungeon.hpp"
#include "world/PitGeometry.hpp"

namespace dw {
// A floor can contain at most one cabin and one ranch. These world-space
// anchors are presentation data only, never residents or encounter bodies.
struct CanyonVistaLife {
    struct Horse { Vector3 feet, facing; float scale; };
    struct Axle { Vector3 centre, axis; };
    std::optional<Vector3> chimney, fire;
    std::optional<Axle> axle;
    std::vector<Horse> horses;
    static constexpr float FireRadius=.54f;
};

// A dry or watered stretch of valley between two compatible banks. The
// transverse axis points away from the playable rooms, irrespective of flow.
struct CanyonValley {
    Vector3 start, axis, outside;
    float length, nearWidth, farWidth, phase;
    bool river;
    size_t source;
    static constexpr float End=9;
    Vector3 position(float d,float offset=0) const {
        return add(start,add(mul(axis,d),mul(outside,offset)));
    }
    bool covers(Vector3 p,float pad=0) const {
        const auto v=sub(p,start);
        const float d=dot(v,axis), x=dot(v,outside);
        return d>=-End-pad && d<=length+End+pad && x>=-nearWidth-pad && x<=farWidth+pad;
    }
    float height(Vector3 p,float bed) const;
    bool safe(const Arena &arena,const CanyonAppearance &view) const;
};

// A single overlook on the outside of the floor. Local x follows the rim,
// z increases away from the player. All changes are confined to render data.
struct CanyonVista {
    int room;
    Vector3 lip, outward;
    float phase;
    VistaKind kind=VistaKind::Cabin;
    bool ridges=false;
    VistaScale scale=VistaScale::Original;
    std::optional<CanyonValley> valley{};
    float joinedX=0;
    bool openBanks=false;
    // Extra rock available beyond the original walls, in unscaled vista units.
    float flank=0, retreat=0;
    static constexpr float Width = 24, Reach = 41;
    // Keep room, player and prop coordinates in world units. The valley
    // expands from the far edge of the rim, never through the player.
    float span() const {
        return scale==VistaScale::Intimate ? .8f : scale==VistaScale::Expansive ? 1.25f :
               scale==VistaScale::Wide ? 1.125f : 1.f;
    }
    float along(float z) const { return z<=2 || span()==1 ? z : 2+(z-2)*span(); }
    float halfWidth() const { return (Width+flank)*span(); }
    float reach() const { return along(Reach+retreat); }
    Box opening() const { return {{-halfWidth(),0,1.8f},{halfWidth(),0,reach()}}; }
    float waterEdge() const { return 20*span(); }
    float flare(float z) const {
        return flank*(.4f+.6f*fade(0,14,z));
    }
    float widthAt(float z) const {
        return std::min(16.f*std::max(1.f,span())+.55f*std::max(0.f,z)+span()*flare(z/span()),halfWidth());
    }

    Vector3 across() const { return {-outward.z,0,outward.x}; }
    Vector3 local(Vector3 p) const {
        const auto v = sub(p,lip);
        return {dot(v,across()),p.y,dot(v,outward)};
    }
    Vector3 world(Vector3 q) const {
        return add(add(lip,mul(outward,q.z)),add(mul(across(),q.x),{0,q.y,0}));
    }

    // The full cut, rim blend and a two-unit margin have to fit. Compare
    // projections on both rectangles' axes so angled sites can coexist.
    bool separate(const CanyonVista &v) const {
        if(room==v.room)return false;
        auto centre=[](const CanyonVista &s){return s.world({0,0,(s.reach()-7)*.5f});};
        const auto delta=sub(centre(*this),centre(v));
        for(auto axis:{outward,across(),v.outward,v.across()}) {
            auto half=[&](const CanyonVista &site){
                return (site.halfWidth()+2)*std::abs(dot(axis,site.across()))+
                       (site.reach()+11)*.5f*std::abs(dot(axis,site.outward));
            };
            if(std::abs(dot(delta,axis))>half(*this)+half(v))return true;
        }
        return false;
    }

    // One roll per floor, independent of the scene draw and gameplay RNG.
    // Raising the chance can only add floors. Reapplying never rerolls.
    static int floorRoll(uint64_t seed) {
        CliffRandom draw{uint32_t(seed ^ (seed>>32)) ^ 0x56495346u};
        return 1+int(draw()*100);
    }

    static std::vector<CanyonVista> plan(const Arena &arena,const CanyonAppearance &view,
                                         const VistaSettings &settings);

    bool solid(const CanyonAppearance &view) const;
    static void resize(std::vector<CanyonVista> &sites,VistaScale selection,
                       const Arena &arena,const CanyonAppearance &view);
    static void connect(std::vector<CanyonVista> &sites,const Arena &arena,const CanyonAppearance &view);
    static void widen(std::vector<CanyonVista> &sites,const Arena &arena,const CanyonAppearance &view);

    // Reject the whole site if a route, another room, a hidden entrance
    // or either river type needs this part of the outer wall.
    bool clear(const Arena &arena, const CanyonTerrain &grid) const {
        auto intersects=[&](Vector3 p,float pad) {
            auto q=local(p);
            return q.z > -7-pad && q.z<reach()+pad &&
                   std::abs(q.x)<widthAt(q.z)+pad;
        };
        for (float side:{-halfWidth()-3,halfWidth()+3}) {
            auto p=world({side,0,reach()+3});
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
        return q.z>=-7 && q.z<reach() && std::abs(q.x)<widthAt(q.z);
    }

    // A continuous field from the wash to the rim. Use the same coordinates
    // on either side of every sector boundary, including the shoulder blends.
    static constexpr float Floor = -11.25f;
    float depthScale() const {
        return scale==VistaScale::Intimate ? .68f : scale==VistaScale::Expansive ? 4.f/3 : 1.f;
    }
    float bed() const { return (kind==VistaKind::Canyon ? -19.5f : Floor)*depthScale(); }
    bool hasWater() const { return kind!=VistaKind::Canyon && kind!=VistaKind::Mine; }
    // Keep the settlement on the bank facing into the normal isometric
    // view. The whole composition stays fixed when the camera rotates.
    float bankSide() const { return outward.x>outward.z ? -1.f : 1.f; }
    bool hasBend() const { return ridges && hasWater() && std::cos(phase)<.35f; }
    float stream(float x) const;
    float streamWidth(float x) const;
    float channel(float x) const;
    float channelWidth(float x) const;
    float ridgeHeight(float target,float x,float z,float wave) const;

    float height(Vector3 p) const {
        const float localHeight=basinHeight(p);
        return valley && p.y>.28f && valley->covers(p) ?
            std::min(localHeight,valley->height(p,bed())) : localHeight;
    }
    float basinHeight(Vector3 p) const {
        if (p.y<=.28f || !covers(p)) return p.y;
        const auto q=local(p);
        const float y=q.y;
        const float z=q.z<=2 || span()==1 ? q.z : 2+(q.z-2)/span();
        const float x=q.x/std::lerp(1.f,span(),fade(0,10,z));
        const float wave=std::sin(x*.48f+phase)+.44f*std::sin(z*.72f-x*.84f+phase);
        const float width=openBanks ? bankWidth(x,z) : std::clamp(14.7f+.55f*z,13.f,22.45f);
        const float sweep=openBanks ? .64f+.36f*std::sin(.19f*x+phase+.07f*z) : 0;
        const float back=z-(3.4f+retreat)*sweep*fade(18,29+retreat,z);
        const float shoulder=openBanks ? std::lerp(3.4f,6.f,fade(8,21,z)) : 4.9f;
        const float weight=fade(-6,-1,z)*(1-fade(31+retreat*sweep,40+retreat*sweep,z))*
            (1-fade(width-shoulder,width,std::abs(x)+wave));
        if (weight<=0) return y;
        const float roll=std::sin(x*.23f+phase);
        const float rim=.45f+.08f*wave+.07f*roll;
        // Start bending only beyond the sand cut. Keep the entire turn
        // into the descending face outside the playable clearing.
        const float verge=z-(.66f*wave+.42f*roll)*fade(2.5f,5.5f,z);
        // The buildings retain their real dimensions even on a shorter
        // bank. Recess the cliff behind the barn or the cabin's porch.
        const bool yard=kind==VistaKind::Ranch || kind==VistaKind::Cabin;
        const float recess=scale==VistaScale::Intimate && yard ?
            2.45f*(1-fade(4,11,std::abs(x-5.6f*bankSide()))) : 0;
        const float bank=back-26.8f-1.64f*roll-.82f*wave-recess;
        const float slot=x-2.f*std::sin(z*.42f+phase)-.39f*wave;
        const float far=bank-4.f*(1-fade(1,8,std::abs(slot)))*fade(1,9,bank);
        // Ease the shoulder before the first drop. A sharp change here
        // folds the small triangles of the original rim into a false ridge.
        const float u=std::clamp((verge-1.6f)/2.4f,0.f,1.f);
        const float slope=1.2f*u*u+std::max(0.f,verge-4.f);
        const float depth=std::min(slope/(openBanks?5.4f:6.9f),1-far/9.3f);
        const float side=openBanks ? sideWall(x,z,width,wave) : fade(17.5f,21.f,std::abs(x));
        const float cut=std::clamp(depth,0.f,1.f)*(1-side);
        // A flat bed keeps the room's sand free of tall, thin rock facets.
        float target=std::lerp(rim,bed(),cut)+std::max(0.f,far-9.3f)*1.6f;
        if(kind==VistaKind::Mine) {
            // A steep rock face directly behind the boarded tunnel.
            const float drift=openBanks ? .48f*std::max(0.f,z-23.f) : 0;
            const float wall=fade(20.1f,22.4f,z)*(1-fade(3.2f,7.f,std::abs(x-bankSide()*(2.2f+drift))+.28f*wave));
            target=std::max(target,bed()+(6.75f+.39f*wave)*wall);
        } else if(kind==VistaKind::Canyon) {
            // An incised meander flanked by broad benches of sandstone.
            const float bend=z-17.7f-3.1f*std::sin(.26f*x+phase)-.6f*wave;
            // A second winding bench leads the eye into the newly exposed
            // back country instead of stretching one flat shelf to the wall.
            const float terrace=openBanks ? 5.2f*fade(27,35,z)*fade(0,4,bend-10-3.1f*roll+.76f*wave) : 0;
            target=std::max(target,bed()+depthScale()*(6.2f*fade(2.4f,6.6f,std::abs(bend))+terrace));
        }
        if(ridges)target=ridgeHeight(target,x,back,wave);
        return std::lerp(y,std::min(y,target),weight);
    }

    float bankWidth(float x,float z) const;
    float sideWall(float x,float z,float width,float wave) const;

    // Pockets of fallen stone and scrub near the toes of the new cliffs.
    // The positions stay in local units until the terrain contact query.
    template<class Emit> void banks(Emit emit) const {
        if(retreat>=3) {
            emit(-bankSide()*6,26.f+.22f*retreat);
            emit(bankSide()*3.5f,26.8f+.17f*retreat);
            emit(-bankSide()*11,26.f+.51f*retreat);
        }
        if(flank>=6)for(float side:{-1.f,1.f}) {
            emit(side*(15+.6f*flank),22.2f+side*1.6f);
            if(!hasWater() || flank>=10)emit(side*(15+.45f*flank),11.f);
        }
    }

    // Follow the same ledges and colours as the main basin. Split the
    // triangle at each contour before displacing it, so a vertical shelf
    // doesn't get stretched across a whole triangle of sand.
    template<class Emit>
    static void strata(PitTriangle t, Emit emit, float floor=Floor) {
        using canyonRock::shelves;
        constexpr auto top=std::size(shelves)-2;
        const float depth=-floor;
        auto level=[=](size_t i) {return floor+depth*float(shelves[i].distance/shelves[top].distance);};
        auto elevation=[=](size_t i) {return floor+depth*float(shelves[i].height/shelves[top].height);};
        // Clip each contour from the same three edges, in ascending height
        // order. Adjacent triangles then get bit-identical cut vertices.
        const auto [lo,hi]=std::minmax({t[0].y,t[1].y,t[2].y});
        for(size_t band=0;band<=top+1;++band) {
            const float bottom=band ? level(band-1) : floor;
            const float cap=band>top ? std::max(hi,0.f) : level(band);
            if(hi<bottom || lo>=cap) continue;
            std::array<Vector3,6> poly;
            int count=0;
            auto at=[&](float h) {
                if(band==0) return floor;
                if(band>top) return h;
                const float y=band==1 ? floor : elevation(band-1);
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
                if(p.y>floor && p.y<0) {
                    const float u=p.y/floor;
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
            if(std::min({t[0].y,t[1].y,t[2].y})<0) strata(t,cast,bed());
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
            const float foot=bed()-2.25f;
            const auto rise=(top*depthScale()-foot)/crossing.sides[side].height;
            auto at=[&](Vector3 p) {
                const float skirt=1.f+.72f*std::pow(1-p.y/crossing.sides[side].height,2.f);
                auto offset=rotateY({(p.x-dx)*w*skirt,0,p.z*h*skirt},angle);
                return world({span()*(x+offset.x),foot+p.y*rise,along(z+offset.z)});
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

        if(retreat>=6) {
            const float far=29.f+.44f*retreat;
            spire(1,-side*7.4f,far,.44f,.38f,-1.7f,.63f);
            spire(0,-side*4.4f,far-1.4f,.26f,.26f,-4.8f,.3f);
        }
        if(flank>=10)
            spire(0,side*(15+.66f*flank),21.f,.35f,.31f,-3.3f,-.42f);

        if(kind==VistaKind::Canyon) {
            spire(0,side*7.7f,23.5f,.34f,.3f,-6.8f,.3f);
            spire(1,side*4.8f,19.5f,.19f,.17f,-10.65f,-.46f);
            spire(0,-side*5.8f,16.3f,.23f,.25f,-6.2f,.6f);
            spire(1,-side*7.7f,15.2f,.16f,.18f,-9.6f,.37f);
        }

        // A few talus fans break up the bare feet of the buttes. Use
        // actual triangle contacts so changing the seed never floats them.
        CliffRandom rng{uint32_t(view.seed)^0x56495354u};
        auto scatter=[&](float x,float z,float size,bool ledge=false) {
            if(!ledge){ x*=span(); z=along(z); }
            const auto hit=contact(view,x,z);
            if(!hit.hit || std::abs(hit.normal.y)<.52f)return;
            if(ledge ? hit.point.y<.3f || hit.point.y>1.f : hit.point.y>-6*depthScale())return;
            const float yaw=float(rng())*2*Pi;
            auto point=[&](Vector3 p) {
                return add(hit.point,rotateY(mul({p.x,p.y*.86f,p.z*.85f},size),yaw));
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
        if(kind==VistaKind::Canyon) {
            for(int i=0;i<95;++i) {
                const float x=-13.f+26*float(rng());
                const float z=17.7f+3.1f*std::sin(.26f*x+phase)+float(rng())*4.f-2;
                scatter(x,z,(i%7==0?.79f:.16f)+.29f*float(rng()));
            }
        }
        if(hasWater())for(int i=0;i<12;++i) {
            const float x=-side*(14.5f+float(rng())*1.7f);
            const float z=channel(x)+float(rng())*5.f-2.5f;
            scatter(x,z,1.3f+1.6f*float(rng()));
        }
        if(hasWater())for(int i=0;i<9;++i) {
            const float x=-14.f+3.4f*i;
            if(x*side>12)continue;
            const float bank=channel(x)+(i%2?1.f:-1.f)*channelWidth(x);
            for(int j=0;j<7;++j)
                scatter(x+float(rng())*1.6f-.8f,bank+float(rng())-.5f,
                        (j==0?.58f:.12f)+.29f*float(rng()));
        }
        for(float x:{-10.8f,-6.7f,5.1f,9.3f})for(int i=0;i<6;++i) {
            const float px=x+float(rng())*1.9f-.95f;
            const float z=.95f+.9f*float(rng());
            scatter(px,z,(i?.15f:.42f)+.23f*float(rng()),true);
        }
        banks([&](float x,float z) {
            for(int i=0;i<16;++i) {
                const float dx=4.f*float(rng())-2, dz=3.f*float(rng())-1.5f;
                scatter(x+dx,z+dz,(i<2?.83f:.17f)+.33f*float(rng()));
            }
        });
        return part;
    }
};
} // namespace dw
