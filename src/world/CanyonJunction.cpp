#include "world/CanyonAppearance.hpp"
#include "world/CanyonEncounter.hpp"
#include "world/CanyonSurvey.hpp"
#include "world/CanyonCliff.hpp"
#include "world/CanyonSurfaceCuts.hpp"
#include "world/CanyonPlan.hpp"
#include "world/Dungeon.hpp"
#include "world/SourceCombatRoom.hpp"
#include <bit>
#include <numbers>

namespace dw {
namespace {
// Ground-level basin from Dust Devils ffc1a9f (trail.js survey/field and
// canyon.js sample/basin). No river or raised rooms in this pair.
using Clearing=CanyonAppearance::Clearing;
// trail.js survey() cuts the basin at the unrounded trail coordinates.
// Only the navigation polyline and gates need raylib's float positions.
struct TrailPoint {
    double x,z;
    Vector3 position() const { return {float(x),.85f,float(z)}; }
};
TrailPoint trailPoint(double x,double z,double dx,double dz,double length,double bend,double t) {
    const double b=bend*std::sin(t*std::numbers::pi)*(1+.29*std::sin(t*6.28));
    return {x+dx*t-dz*b/length,z+dz*t+dx*b/length};
}
struct Sample {
    double x, z, d, h;
};
struct Shelf {
    double distance, height;
    unsigned colour;
};
// canyon.js basin(). The lowest vertices start below sand. Intersect
// the final displaced facets with sand, after applying each vertex's h.
constexpr Shelf shelves[] = {
    {.18, -.22, 0xcf6035}, {.66, .47, 0xa84026},
    {.77, 1.25, 0xe57940}, {.92, 1.83, 0xffaa58}, {1.24, 2.1, 0xff994c},
    {2.65, 2.32, 0xbb4e2c}, {2.98, 3.56, 0xe3733c}, {3.32, 4, 0xffae5c},
    {3.66, 4.2, 0xfc9544}, {9.5, 4.6, 0xbb5631}, {10.1, 5.9, 0xe2753c},
    {10.9, 6.45, 0xfa994a}, {15.1, 6.8, 0xc45c31}, {16, 8.5, 0xf2a254},
    {16.65, 8.83, 0xe88641}, {32, 9.3, 0}
};
constexpr double pitch = 1.21;

struct JunctionTerrain final : CanyonTerrain {
    CanyonAppearance mesh;
    bool elevated=false;
    bool crossing() const override { return elevated; }
    const CanyonAppearance *basin() const override { return &mesh; }
    void link(Arena &arena,int a,int b,Vector3 from,Vector3 to,Vector3 pad) {
        const int id=int(arena.passages.size());
        auto &p=arena.passages.emplace_back();
        p.rooms={a,b};p.from=from;p.to=to;
        arena.rooms[size_t(a)].passages.push_back(id);
        arena.rooms[size_t(b)].passages.push_back(id);
        const bool stairs=id==CanyonCrossing::Stairs || mesh.crossing->rise(b);
        for (int i=0;i<2;++i) {
            // On a two-way stair, close the bottom for either encounter.
            // Keep the top waypoint for navigation and arrival detection.
            const auto v=i && !stairs ? to : from;
            p.gates[size_t(i)]={sub(v,pad),add(v,pad)};
        }
        p.floor={{std::min(from.x,to.x)-pad.x,-.4f,std::min(from.z,to.z)-pad.z},
                 {std::max(from.x,to.x)+pad.x,std::max(from.y,to.y),std::max(from.z,to.z)+pad.z}};
        trails.emplace_back();
    }
    void leg(Vector3 a,Vector3 b) {
        auto &points=trails.back();
        const int n=std::max(1,int(std::ceil(planarDistance(a,b)/.55f)));
        for (int j=points.empty()?0:1;j<=n;++j) {
            const auto p=add(a,mul(sub(b,a),float(j)/n));
            points.push_back(p);
        }
    }
};

double noise(double x, double z, uint32_t seed) {
    auto hash = [seed](int i, int j) {
        uint32_t h = (uint32_t(i) * 374761393U + uint32_t(j) * 668265263U) ^ seed;
        h = (h ^ (h >> 13)) * 1274126177U;
        return std::bit_cast<int32_t>(h ^ (h >> 16)) / 2147483648.;
    };
    const int i = int(std::floor(x)), j = int(std::floor(z));
    return std::lerp(std::lerp(hash(i,j), hash(i+1,j), x-i),
                     std::lerp(hash(i,j+1), hash(i+1,j+1), x-i), z-j);
}

// Ground geometry is resolved before the basin is tessellated. Keep these
// random streams local so that terrain choices never advance encounter RNG.
struct CanyonSculpt {
    struct Pass {
        Vector3 a,axis;
        double span,side;
        int kind;
    };
    std::vector<Pass> passes;
    std::vector<Vector3> banks;
    std::vector<Box> protectedRooms;
    bool rooms=false,ridges=false,trails=false;
    double ux=0,uz=1,phase=0;
    uint32_t seed=0;
    static double step(double a,double b,double x) {
        const double t=std::clamp((x-a)/(b-a),0.,1.);
        return t*t*(3-2*t);
    }
    void prepare(const Arena &arena,const CanyonTerrain &surface,std::vector<Clearing> &cuts,bool rivers,
                 CanyonLandscape landscape) {
        if(!arena.isCanyonFloor() || arena.roomCount()<=5)return;
        rooms=landscape.roomOutlines;
        ridges=landscape.rockShelves;
        trails=landscape.passageBanks;
        if(!rooms && !ridges && !trails)return;
        seed=uint32_t(arena.visualSeed);
        CliffRandom stream{seed^0xad1f7652U};
        double theta=stream()*3.14159265359;
        ux=std::cos(theta);uz=std::sin(theta);phase=stream()*37;
        // Reserve waterways before erosion. Same trail polylines, limits
        // and survey grid as carveSurveyRiver, with no simulation RNG draws.
        CanyonTerrain river;
        if(rivers){
            river=surface;
            planCanyonRiver(arena,river);
            for(size_t j=0;j<river.river.size();j+=3)banks.push_back(river.river[j].position);
        }
        auto wet=[&](int i){return std::find(river.riverRooms.begin(),river.riverRooms.end(),i)!=river.riverRooms.end();};
        // Secret entrances are fitted by sampling the actual wall. Preserve
        // both ends of each hidden route, including the adjoining cut.
        std::vector<bool> fixed(arena.roomCount());
        for(const auto &portal:arena.passages)if(portal.secret)for(int id:portal.rooms) {
            fixed[id]=true;
            protectedRooms.push_back(arena.rooms[id].bounds);
        }
        if(rooms) for(int i=0;i<arena.roomCount();++i) {
            const auto &r=arena.rooms[i];
            if(r.secret || r.center.y>2.85f || wet(i))continue;
            if(fixed[i])continue;
            const auto pos=std::find_if(cuts.begin(),cuts.end(),[&](const Clearing &e){
                return e.x==r.center.x && e.z==r.center.z && std::min(e.w,e.h)>7;
            });
            if(pos==cuts.end())continue;
            const Clearing before=*pos;
            CliffRandom random{seed^0x6ad81241U^uint32_t(i+1)*0x9e3779b9U};
            const bool swap=(std::abs(uz)>std::abs(ux))!=(random()<.23);
            const double mirror=random()<.5?1:-1;
            const double flip=random()<.5?1:-1;
            auto cut=[&](double u,double v,double w,double h) {
                if(swap){std::swap(u,v);std::swap(w,h);}
                cuts.push_back({before.x+u*before.w*mirror,before.z+v*before.h*flip,w*before.w,h*before.h});
            };
            // Keep a broad uninterrupted fighting floor and the original
            // off-centre bay. Work within each site's unmodified envelope.
            if(r.kind!=RoomKind::Boss && r.kind!=RoomKind::Combat) {
                pos->w*=swap?.79:.84;
                pos->h*=swap?.84:.79;
            }
            // Rock fingers separate broad pockets. Offset slices of
            // different lengths retain the centre, with a steep side and
            // shallower apron on the opposite bank of the same room.
            const double bend=random();
            switch(int(random()*3)){
            case 0:
                cut(-.51,-.29,.49,.59+.11*bend);
                cut(-.22,.55,.42,.45);
                cut(.14,-.38,.42+.14*bend,.62);
                cut(.62,.27,.38,.59);
                cut(.68,.72,.26,.26);
                break;
            case 1:
                cut(-.54,-.22,.46,.74);
                cut(-.68,.56,.27,.39);
                cut(.07,.55,.42+.08*bend,.45);
                cut(.5,-.35,.49,.56);
                cut(.7,-.72,.26,.25);
                break;
            default:
                cut(-.56,.33,.44,.61);
                cut(-.36,-.45,.42,.55);
                cut(.57,-.2,.43,.69);
                cut(.33,.63,.3+.11*bend,.37);
                cut(.2,-.68,.47,.29);
                break;
            }
        }
        if(!trails)return;
        int ordinal=int(seed%3);
        for(size_t i=4;i<arena.passages.size();++i) {
            const auto &p=arena.passages[i];
            if(p.secret || arena.rooms[p.rooms[0]].center.y>2.85f || arena.rooms[p.rooms[1]].center.y>2.85f)continue;
            if(wet(p.rooms[0]) && wet(p.rooms[1]))continue;
            if(fixed[p.rooms[0]] || fixed[p.rooms[1]])continue;
            const auto span=planarDistance(p.from,p.to);
            if(span<5)continue;
            const auto axis=unit(sub(p.to,p.from));
            const int kind=ordinal++%3;
            const double side=(seed+i)%2?-1:1;
            passes.push_back({p.from,axis,span,side,kind});
            // Original gate widths, centreline and traversable swept path
            // survive every cut. A bend can have one or two wider beaches.
            if(kind==0)continue;
            for(const auto &q:surface.trails.at(i)) {
                const double t=dot(axis,sub(q,p.from))/span;
                if(t<.04||t>.96)continue;
                double amount=std::sin(t*3.14159265359);
                const double reach=std::min(t,1-t)*span;
                const double bias=side*(kind==1?1.8:1.55*std::cos(4.5*t))*amount;
                const double width=std::min(3.12+reach*.49,3.55+amount*(kind==1?2.45:1.3));
                const auto centre=add(q,mul(Vector3{-axis.z,0,axis.x},float(bias)));
                // The original seals are axis-aligned. Clip each extra
                // bank to the exact gate rectangle if it crosses a seal.
                double safe=std::min(width,reach+2.55-std::abs(bias));
                for(const auto &gate:p.gates) {
                    const auto mid=mul(add(gate.min,gate.max),.5f);
                    const auto v=sub(centre,mid);
                    const bool east=gate.max.x-gate.min.x<1;
                    const double along=std::max(0.,std::abs(double(east?v.x:v.z))-.25);
                    const double across=std::max(0.,5.8-std::abs(double(east?v.z:v.x)));
                    safe=std::min(safe,std::hypot(along,across));
                }
                if(safe>3.1)cuts.push_back({centre.x,centre.z,safe,safe});
            }
        }
    }
    void sculpt(Sample &p)const {
        if((!ridges&&!trails) || p.d<=.21)return;
        const double x=p.x,z=p.z;
        double fade=1;
        for(const auto &b:protectedRooms){
            const double distance=std::max({b.min.x-x,x-b.max.x,b.min.z-z,z-b.max.z});
            if(distance<=4)return;
            fade=std::min(fade,step(4,10,distance));
        }
        const double bridge=fade*step(0,6,std::max(std::abs(x)-19,std::abs(z)-7));
        if(bridge==0)return;
        double shore=225;
        for(auto b:banks) {
            if(std::abs(b.x-x)>15||std::abs(b.z-z)>15)continue;
            shore=std::min(shore,(x-b.x)*(x-b.x)+(z-b.z)*(z-b.z));
        }
        const double mask=bridge*step(64,196,shore)*step(.98,1.95,p.d);
        if(mask==0)return;
        // Shape the shelf contours in plan. Keep the original basin height
        // variation so neither ridges nor passage banks amplify the cliffs.
        double steep=1;
        if(ridges) {
            // One dipping bed per floor, running behind several clearings.
            // Two wavelengths and a fault bend it across the mouths.
            const double u=x*ux+z*uz,v=z*ux-x*uz;
            const double warp=3.6*noise(x/14,z/14,seed^0x25da12U)+2.6*std::sin(u*.093+phase);
            const double bed=.68*std::cos(.159*(v+warp+phase))+.32*std::sin(.297*v+.043*u+phase*.93);
            const double ledge=step(-.46,.56,bed);
            const double seam=noise((u+.32*v)/10,v/3.2,seed^0x6f28d2a3U);
            steep=.62+.72*ledge+.16*seam;
            if(p.d>3.65) {
                // A ledge runs along the bedding plane, cut by deep
                // seasonal runoff. Keep the donor cliff palette and
                // table tops. Erode the bands before tessellation.
                const double fault=std::abs(std::sin(.089*(u+.31*v+warp)+phase));
                const double gully=1-step(.045,.29,fault);
                const double shelf=3.8+12.9*ledge+2.4*seam-5*gully;
                p.d=std::lerp(p.d, std::max(3.65,.43*p.d+.57*shelf),mask*step(3.65,7.5,p.d));
            }
        }
        for(const auto &pass:passes) {
            const double a=x-pass.a.x,b=z-pass.a.z;
            const double u=pass.axis.x*a+pass.axis.z*b;
            const double v=(pass.axis.x*b-pass.axis.z*a)*pass.side;
            const double gain=step(-7,1,u)*step(-7,1,pass.span-u)*(1-step(8,16,std::abs(v)));
            if(gain<=0)continue;
            const double bank=step(-1.5,1.5,v);
            const double bend=step(.24,.76,u/pass.span);
            const double open=pass.kind==1?bank:pass.kind==2?std::lerp(bank,1-bank,bend):0.;
            steep=std::lerp(steep,pass.kind==0?1.54:1.22-.73*open,gain);
        }
        p.d=.21+(p.d-.21)*std::lerp(1.,steep,mask*(1-step(4,17,p.d)));
    }
};

double surveyField(double x,double z,const std::vector<Clearing> &shapes,
                   const CanyonCrossing *crossing,bool insideOnly=false) {
    double d = 14;
    // Subtract the origin in survey precision. Rounding world positions
    // before translation shifts the distant ledge cuts on long floors.
    if(crossing) for(const auto &rise:crossing->rises) {
        const double dx=x-rise.origin.x,dz=z-rise.origin.z;
        if(std::abs(dx)>rise.extent() || std::abs(dz)>rise.extent()) continue;
        d=std::min(d,rise.profile.distance(rise.turn()?-dz:dx,rise.turn()?dx:dz)-.35);
    }
    if (crossing && std::abs(x)<25 && std::abs(z)<12) {
        for (int i=0;i<2;++i)
            d=std::min(d,crossing->sides[i].distance(x-(i?15:-15),z)-.4);
    }
    for (const auto &s : shapes) {
        if(insideOnly && d<=.001) break;
        const double a = x-s.x, b = z-s.z;
        if (std::abs(a) > s.w+std::max(0.,d) || std::abs(b) > s.h+std::max(0.,d)) continue;
        d = std::min(d, s.w == s.h ? std::sqrt(a*a+b*b)-s.w :
                     (std::sqrt((a/s.w)*(a/s.w)+(b/s.h)*(b/s.h))-1)*std::min(s.w,s.h));
    }
    return d;
}

Sample basinSample(int i, int j, uint32_t seed, const std::vector<Clearing> &shapes,const CanyonCrossing *crossing) {
    const double x = i*pitch + std::sin(i*87 + j*421)*.34;
    const double z = j*pitch + std::sin(i*423 + j*31)*.34;
    double d=surveyField(x,z,shapes,crossing);
    d += .34*std::sin(x*1.38+z) + .26*std::sin(z*1.79-x*.49);
    if (d >= 4) d = std::max(4., d + std::min(1., (d-4)/4) *
                              (noise(x/7,z/7,seed)*9 + noise(x/3,z/3,seed)*3));
    return {x,z,d,.93 + .18*noise(x/6,z/6,seed) + .08*noise(x/2,z/2,seed)};
}

// Split once per shelf, handing the exact cut vertices to both neighbours.
// Always interpolate low to high so reversed edges in adjacent triangles agree.
struct Polygon {
    std::array<Sample, 6> points{};
    size_t count = 0;
    void push(Sample v) { points[count++] = v; }
};
Polygon split(Polygon &remaining, double level) {
    Polygon low, high;
    for (size_t i = 0; i < remaining.count; ++i) {
        auto a = remaining.points[i], b = remaining.points[(i+1)%remaining.count];
        if (a.d <= level) low.push(a);
        if (a.d >= level) high.push(a);
        if (a.d > b.d) std::swap(a,b);
        if (a.d < level && b.d > level) {
            const double t = (level-a.d)/(b.d-a.d);
            const Sample cut{std::lerp(a.x,b.x,t),std::lerp(a.z,b.z,t),level,std::lerp(a.h,b.h,t)};
            low.push(cut);
            high.push(cut);
        }
    }
    remaining = high;
    return low;
}

void emit(CanyonAppearance &mesh, const Polygon &poly, size_t band, CliffRandom &random,
          CanyonSurfaceCuts &cuts,size_t cell) {
    if (poly.count < 3) return;
    const bool rock = band > 0;
    const auto &top = shelves[band], &base = shelves[rock ? band-1 : 0];
    const auto color=rock ? cliffPalette(base.colour) : WHITE;
    const float gain=rock ? float(.91+.15*random()) : 1.f;
    auto vertex = [&](Sample p) {
        const double h=rock ? base.height+(top.height-base.height)*((p.d-base.distance)/(top.distance-base.distance)) : 0;
        return Vector3{float(p.x), float(h*p.h), float(p.z)};
    };
    auto addFacet=[&](Vector3 a,Vector3 b,Vector3 c,bool above,uint32_t shelf=0) {
        if (!cuts.keep(cell,a,b,c)) return;
        mesh.triangles.push_back({{a,b,c},above,above?color:WHITE,above?gain:1.f,shelf});
    };
    const auto a=vertex(poly.points[0]);
    for (size_t i=2;i<poly.count;++i) {
        const auto b=vertex(poly.points[i-1]),c=vertex(poly.points[i]);
        if (band!=1) { addFacet(a,b,c,rock); continue; }
        // Keep canyon.js's original fan for drawing, including faces that
        // lie between main.js's sand (-.05) and the logical floor (0).
        // Split after the fan for the closed native contact surface only.
        uint32_t shelf=0;
        if (std::min({a.y,b.y,c.y})<0) {
            mesh.shelves.push_back({{a,b,c},color,gain});
            shelf=uint32_t(mesh.shelves.size());
        }
        std::array<Vector3,4> upper{},lower{};
        size_t nu=0,nl=0;
        auto edge=[&](Vector3 p,Vector3 q) {
            if (p.y>=0) upper[nu++]=p;
            if (p.y<=0) lower[nl++]={p.x,0,p.z};
            if (p.y>q.y) std::swap(p,q);
            if (p.y<0 && q.y>0) {
                const double t=-double(p.y)/(double(q.y)-p.y);
                const Vector3 cut{float(std::lerp(double(p.x),double(q.x),t)),0,
                                  float(std::lerp(double(p.z),double(q.z),t))};
                upper[nu++]=lower[nl++]=cut;
            }
        };
        edge(a,b);edge(b,c);edge(c,a);
        for(size_t j=2;j<nu;++j) addFacet(upper[0],upper[j-1],upper[j],true,shelf);
        for(size_t j=2;j<nl;++j) addFacet(lower[0],lower[j-1],lower[j],false,shelf);
    }
}

void wagonTrail(CanyonTerrain &grid, float phase,const Arena &arena) {
    if(arena.isCanyonFloor()) {
        for(size_t i=0;i<grid.trails.size();++i) {
            const auto &passage=arena.passages[i];
            if(passage.secret || arena.rooms[passage.rooms[0]].center.y>2.85f ||
               arena.rooms[passage.rooms[1]].center.y>2.85f) continue;
            grid.roadPassages.push_back(int(i));
            for(int room:arena.passages[i].rooms)
                if(std::find(grid.roadRooms.begin(),grid.roadRooms.end(),room)==grid.roadRooms.end())
                    grid.roadRooms.push_back(room);
            float along=0;
            bool first=true;
            for(auto p:grid.trails[i]) {
                p.y=0;
                if(!first) along+=distance(p,grid.road.back().position);
                grid.road.push_back({p,1.4f+.13f*std::sin(along*.08f+phase),along});
                first=false;
            }
        }
        return;
    }
    float along = 0;
    for (auto p : grid.trails.front()) {
        p.y = 0;
        if (!grid.road.empty()) along += distance(p,grid.road.back().position);
        grid.road.push_back({p,1.4f+.13f*std::sin(along*.08f+phase),along});
    }
    grid.roadRooms = {0,1};
    grid.roadPassages = {0};
}

// One stopped wagon beside the track. The large props are ordinary solid
// scenery. The renderer fits the cargo and lamp to the same anchors.
void wagonCamp(Arena &arena,Vector3 center) {
    for (auto [kind,offset,half] : {
        std::tuple{StoryPropKind::Cart,Vector3{},Vector3{1.58f,1.09f,.75f}},
        std::tuple{StoryPropKind::Crate,Vector3{1.94f,0,.98f},Vector3{.42f,.84f,.42f}}}) {
        const auto p = add(center,offset);
        arena.floorProps.push_back({kind,{{p.x-half.x,0,p.z-half.z},add(p,half)}});
    }
}

// The start room in main.js pairs a wagon with atmosphere.js campsite().
// Fit the ring and woodpile together beside Roughshod's solid wagon. They
// remain purely cosmetic, so their presence cannot reroll an encounter.
void dressCamp(CanyonAppearance &mesh,const Arena &arena) {
    const auto &r=arena.rooms.front();
    auto safe=[&](Vector3 p,float radius) {
        const auto track=mesh.surface.roadSample(p);
        if(track.distance<track.width+radius || !mesh.supports(p,radius,.03f) ||
           planarDistance(p,arena.entrance)<2.5f+radius || planarDistance(p,r.objective)<2+radius) return false;
        if(mesh.crossing) {
            const auto floor=mesh.crossing->floor({p.x,.85f,p.z},radius);
            if(!floor || *floor>0) return false;
        }
        for(const auto &prop:arena.floorProps) if(sphereBox(p,radius+.12f,prop.bounds)) return false;
        for(int link:r.passages) {
            const auto &edge=arena.passages[link];
            if(!edge.secret && planarDistance(p,arena.doorApproach(link,edge.rooms[0]==0?0:1))<3+radius)
                return false;
        }
        return true;
    };
    auto tryRing=[&](Vector3 ring) {
        if(!safe(ring,.94f))return false;
        for(auto delta:std::array<Vector3,5>{{{0,0,-1.44f},{0,0,1.44f},{-1.92f,0,0},
                                             {1.92f,0,0},{-1.56f,0,-1.24f}}}) {
            const auto wood=add(ring,delta);
            if(!safe(wood,.79f))continue;
            mesh.camp=CanyonAppearance::Camp{ring,wood};
            return true;
        }
        return false;
    };
    // Seed 42 starts on the south side. In main.js the fire is always
    // (-4,-5.7) from the start, even when the cart is across the road.
    const Vector3 source{r.center.x-4,0,r.center.z-5.7f};
    if(arena.isCanyonCrossing() && !arena.isCanyonFloor()) {
        if(tryRing(source))return;
        // Narrower test clearings can push the north rim onto this point.
        for(float ratio:{.9f,.8f,.7f,.6f}) {
            if(tryRing({source.x,0,r.center.z-5.7f*ratio}))return;
        }
        return;
    }
    for(const auto &prop:arena.floorProps) if(prop.kind==StoryPropKind::Cart) {
        auto cart=mul(add(prop.bounds.min,prop.bounds.max),.5f);
        if(tryRing(source))return;
        cart.y=0;
        for(auto offset:std::array<Vector3,6>{{{-2.88f,0,.4f},{-.91f,0,2.39f},{.9f,0,-2.36f},
                                             {-2.6f,0,-1.7f},{2.92f,0,-.8f},{.6f,0,2.61f}}}) {
            if(tryRing(add(cart,offset)))return;
        }
        // On very small clearings the preferred side can lie behind a
        // cliff. Try the remaining space around the same cart. Rotate
        // both candidate offsets without moving a single solid prop.
        for(float distance:{2.2f,2.85f,3.55f}) for(int i=0;i<20;++i) {
            const float a=i*Pi*.1f;
            const auto ring=add(cart,{distance*std::cos(a),0,distance*std::sin(a)});
            if(!safe(ring,.94f)) continue;
            for(int j=0;j<12;++j) {
                const float b=j*Pi/6;
                const auto wood=add(ring,{1.9f*std::cos(b),0,1.9f*std::sin(b)});
                if(!safe(wood,.79f)) continue;
                mesh.camp=CanyonAppearance::Camp{ring,wood};
                return;
            }
        }
    }
}

// Dust Devils ffc1a9f canyon.js::thicket and canyon. Replay each room in
// source order. The original Math.random stream also rotates individual
// pebbles, twigs and leaves. Replacing a plant with a Synty prefab must
// consume those draws or every subsequent position changes.
void dressBasin(CanyonAppearance &mesh, const Arena &arena, const std::vector<Sample> &samples,
                int left,int top) {
    using Kind=CanyonDecorationKind;
    using Zone=CanyonZone;
    using Exclusion=CanyonDecoration::Exclusion;
    constexpr double tau=2*std::numbers::pi;
    const auto &grid=mesh.surface;
    auto approach=[&](double x,double z) {
        return mesh.crossing && std::abs(std::abs(x)-CanyonCrossing::Offset)<2.65 && std::abs(z)<14;
    };
    auto clearance=[&](Vector3 p,float span,float height,Zone zone) {
        if(mesh.ford && (p.y<-.015f || mesh.ford->excludesPlant(p,.5f*span)))return Exclusion::Crossing;
        if(zone==Zone::Terrace || zone==Zone::Plateau) return Exclusion::None;
        // Dust Devils plants the clearing at sand level. Keep the exposed
        // crown of a cactus even when a shelf conceals its lower stem.
        if(p.y>=height*.9f) return Exclusion::Sandstone;
        if(mesh.crossing) {
            const auto floor=mesh.crossing->floor({p.x,.85f,p.z},.45f);
            if(!floor || *floor>0) return Exclusion::Crossing;
        }
        const auto road=grid.roadSample(p);
        if(road.distance<road.width+.5f*span) return Exclusion::Track;
        if(mesh.camp && (planarDistance(mesh.camp->ring,p)<.96f+.5f*span ||
                         planarDistance(mesh.camp->wood,p)<.82f+.5f*span)) return Exclusion::Cargo;
        for(const auto &prop:arena.floorProps)
            if(sphereBox(p,.5f*span+1.f,prop.bounds)) return Exclusion::Cargo;
        return Exclusion::None;
    };
    // canyon.js thicket() assigns each shelf vertex to its nearest site.
    // Enlarging a clearing moves its centre back from the mouth, while the
    // mesas stay put. Subtract the added distance to the elliptical rim in
    // the sample direction. At the source dimensions this is Euclidean.
    constexpr double sourceW=12.4,sourceH=8.7;
    auto ownerDistance=[=](const RoomLayout &site,const Sample &p) {
        const auto &c=site.center;
        const double dx=c.x-p.x,dz=c.z-p.z;
        const double range=std::sqrt(dx*dx+dz*dz);
        if(c.y>2.85f || range==0) return range;
        const double width=std::max(sourceW,double(site.bounds.max.x)-c.x);
        const double height=std::max(sourceH,double(site.bounds.max.z)-c.z);
        auto radius=[&](double w,double h) {
            return range/std::sqrt(dx*dx/(w*w)+dz*dz/(h*h));
        };
        return range-(radius(width,height)-radius(sourceW,sourceH));
    };
    for(int room=0;room<arena.roomCount();++room) {
        const auto &r=arena.rooms[room];
        if(r.center.y>2.85f) continue; // main.js uses lookout/trestle here.
        const double cx=r.center.x,cz=r.center.z;
        const double w=r.bounds.max.x-cx,h=r.bounds.max.z-cz;
        const int col=int(std::floor(cx/pitch+.5))-left,row=int(std::floor(cz/pitch+.5))-top;
        // Adapt the source 12.4 x 8.7 half-spans to a configurable clearing.
        // Keep the 33 x 27 source window and extend it for larger clearings.
        const int nx=16+int(std::ceil(std::max(0.,w-sourceW)/pitch));
        const int nz=13+int(std::ceil(std::max(0.,h-sourceH)/pitch));
        // At the accepted 250% setting one pass is visible. Extra plants
        // have a separate stream and never change the stones or simulation.
        for(int extra=0;extra<2;++extra) {
            CliffRandom random{uint32_t(mesh.seed)^uint32_t(room)*0x9e3779b9U^
                               (extra?0x45585452U:0x54484943U)};
            auto place=[&](Kind kind,Zone zone,double x,double z,double span,double height,double yaw) {
                if(extra && kind==Kind::Rock) return;
                Vector3 p{float(x),0,float(z)};
                p.y=mesh.height(p.x,p.z);
                mesh.decorations.push_back({kind,zone,p,float(span),float(height),float(yaw),room,extra,
                                            clearance(p,float(span),float(height),zone)});
            };
            auto scrub=[&](Zone zone,double x,double z,double s,bool tree) {
                const uint32_t state=random.state;
                const auto profile=scrubProfile(random,x-cx,tree,[](auto...){});
                place(tree?Kind::Tree:Kind::Shrub,zone,x,z,3.46*s,profile.top*s,profile.palette*tau);
                mesh.decorations.back().crownSeed=state;
            };
            for(int i=-nx;i<=nx;++i) for(int j=-nz;j<=nz;++j) {
                if(col+i<0 || col+i>=grid.width || row+j<0 || row+j>=grid.depth) continue;
                const auto &p=samples[size_t((row+j)*grid.width+col+i)];
                if(approach(p.x,p.z)) continue;
                const double closest=ownerDistance(r,p);
                if(std::any_of(arena.rooms.begin(),arena.rooms.end(),[&](const auto &other) {
                    return ownerDistance(other,p)<closest;
                })) continue;
                if((p.d>1.45 && p.d<2.5) || (p.d>4 && p.d<7)) {
                    const auto zone=p.d<3?Zone::Terrace:Zone::Plateau;
                    if(random()<.095) {
                        const double s=.32+random()*.32;
                        scrub(zone,p.x,p.z,s,random()<.21);
                    } else if(random()<.2) {
                        place(Kind::Rock,zone,p.x,p.z,1.3,.42-.12,random()*tau);
                    }
                }
                if(p.d<.08 && p.d> -1.55 && random()<.39) {
                    const double s=.24+random()*.64;
                    const auto root=mesh.decorations.size();
                    if(random()<.42) scrub(Zone::CliffBase,p.x,p.z,s*.66,false);
                    else for(int k=0;k<4;++k) {
                        const double radius=k?s*random()*.54:s;
                        place(Kind::Rock,Zone::CliffBase,p.x+std::sin(k*4)*s,p.z+std::sin(k*2.1)*s,
                              radius*2,radius*.95,random()*tau);
                    }
                    // thicket() uses the original s for both the shrub and
                    // the four-stone group. The extra pass skips rocks.
                    if(root<mesh.decorations.size())mesh.decorations[root].contactWidth=float(3*s);
                }
            }
            // canyon.js canyon() samples the same central rectangle on
            // every site. Stretching its 68% border test to a large room
            // turns all of the grass near the fire into pebbles. Sample
            // the extra area separately and discard its overlapping core.
            const double baseW=std::min(w,sourceW),baseH=std::min(h,sourceH);
            auto scatter=[&](double rx,double rz,bool extension) {
                const int trials=int(std::round(125*rx*rz/(sourceW*sourceH)));
                for(int i=0;i<trials;++i) {
                    const double x=(random()*2-1)*rx,z=(random()*2-1)*rz;
                    if(extension && std::abs(x)<=baseW && std::abs(z)<=baseH) continue;
                    if(std::abs(x)<2.6 || std::abs(z)<2.6 || approach(cx+x,cz+z)) continue;
                    if(i%4 || std::max(std::abs(x)/rx,std::abs(z)/rz)<.68) {
                        const double t=random(),s=t*t*t*.25+.045;
                        random(); // pebble colour
                        place(Kind::Rock,Zone::Floor,cx+x,cz+z,2*s,.86*s,random()*tau);
                    } else {
                        double height=0;
                        for(int j=0;j<7;++j) {
                            height=std::max(height,.29+random()*.25);
                            random(); // blob yaw, overwritten by the leaf rotation
                        }
                        place(Kind::Grass,Zone::Floor,cx+x,cz+z,.31+2*std::sin(.74)*height,
                              .24+std::cos(.74)*height,0);
                        mesh.decorations.back().contactWidth=1.3f;
                    }
                }
            };
            scatter(baseW,baseH,false);
            if(w>baseW || h>baseH) scatter(w,h,true);
            for(int sign:{-1,1}) {
                const double z=sign*(3.4+random()*3.8),x=sign*(w-.65);
                if(approach(cx+x,cz+z)) continue;
                const double s=.63+random()*.3;
                place(Kind::Cactus,Zone::Floor,cx+x,cz+z,2.1*s,3.8*s,random()*1.2-.6);
                mesh.decorations.back().contactWidth=2.4f;
                for(int j=0;j<43;++j) random(); // main.js cactus() flowers, crowns, spines
            }
            // The low bank used to sit outside the donor clearing. Continue
            // thicket() on its new sand, leaving the landing itself open.
            if(grid.riverKind==CanyonRiverKind::Boundary && mesh.ford && mesh.ford->room==room) {
                const auto &f=*mesh.ford;
                for(int i=-18;i<=18;++i)for(int j=0;j<=9;++j) {
                    const auto p=f.at(float((i+random()-.5)*pitch),float(f.halfSpan+(j+random())*pitch));
                    if(planarDistance(p,f.at(0,f.halfSpan+2.6f))<3.6f || mesh.height(p.x,p.z)<0)continue;
                    if(random()<.095) {
                        const double s=.32+random()*.32;
                        scrub(Zone::Plateau,p.x,p.z,s,random()<.21);
                    } else if(random()<.2) {
                        place(Kind::Rock,Zone::Plateau,p.x,p.z,1.3,.3,random()*tau);
                    }
                }
            }
        }
    }
}

// Put a stopped wagon at the entrance. Prefer the side of the road where
// Dust Devils sets its opening campsite. Treat the cart and its cargo as
// one scene so a narrow clearing can't leave a floating lamp or lone sack.
void dressEntrance(Arena &arena,CanyonAppearance &mesh) {
    const auto &room=arena.rooms.front();
    const float w=room.bounds.max.x-room.center.x,h=room.bounds.max.z-room.center.z;
    auto tryCamp=[&](Vector3 offset) {
        const auto center=add({room.center.x,0,room.center.z},offset);
        for(float dx:{-1.6f,-.5f,.5f,1.5f,2.4f}) for(float dz:{-.8f,.3f,1.5f}) {
            const auto p=add(center,{dx,0,dz});
            const auto road=mesh.surface.roadSample(p);
            if((mesh.ford && mesh.ford->excludesPlant(p,.4f)) || !mesh.supports(p,.3f,.04f)||road.distance<road.width+.5f||
               planarDistance(p,room.objective)<2.f||planarDistance(p,arena.entrance)<2.5f) return false;
            for(int link:room.passages) {
                const auto &passage=arena.passages[link];
                if(passage.secret)continue;
                if(planarDistance(p,arena.doorApproach(link,passage.rooms[0]==0?0:1))<3) return false;
            }
        }
        const auto count=arena.floorProps.size();
        wagonCamp(arena,center);
        dressCamp(mesh,arena);
        if(mesh.camp)return true;
        arena.floorProps.resize(count);
        return false;
    };
    for(const auto offset:std::array<Vector3,6>{{{-4,0,-5.7f},{-6,0,-4},{4,0,-5.7f},
                                              {-6,0,4},{-.53f*w,0,-.42f*h},{.43f*w,0,-.48f*h}}})
        if(tryCamp(offset))return;
    // Crowded junctions can cut every preferred corner with a trail.
    // Test the whole scene around the rim without consuming a layout roll.
    for(float f:{.65f,.56f,.74f,.47f,.83f})for(int i=0;i<48;++i) {
        const float a=2*Pi*i/48;
        if(tryCamp({f*w*std::cos(a),0,f*h*std::sin(a)}))return;
    }
}

void triangulate(JunctionTerrain &terrain, Arena &arena, const std::vector<Clearing> &shapes,bool rivers=false) {
    auto bounds=arena.bounds;
    const auto seed=arena.visualSeed;
    auto &mesh = terrain.mesh;
    mesh.seed = seed;
    mesh.clearings = shapes;
    auto &grid = mesh.surface;
    constexpr int margin = 44;
    if (arena.isCanyonFloor()) {
        // A tall floor can show terrain further to the side than any
        // gameplay camera. Keep the end of the grid out of the survey.
        const CanyonSurvey survey(arena);
        const auto &camera=survey.camera;
        const float h=camera.fovy*.5f*std::hypot(219.f,205.f)/219.f;
        const float padding=float(margin*pitch)-4;
        bounds.min.x=std::min(bounds.min.x,camera.target.x-survey.width*.5f+padding);
        bounds.max.x=std::max(bounds.max.x,camera.target.x+survey.width*.5f-padding);
        bounds.min.z=std::min(bounds.min.z,camera.target.z-h+padding-12);
        bounds.max.z=std::max(bounds.max.z,camera.target.z+h-padding);
    }
    const int left = int(std::floor(bounds.min.x/pitch))-margin;
    const int top = int(std::floor(bounds.min.z/pitch))-margin;
    grid.width = int(std::ceil(bounds.max.x/pitch))+margin-left+1;
    grid.depth = int(std::ceil(bounds.max.z/pitch))+margin-top+1;
    grid.x = float(left*pitch);
    grid.z = float(top*pitch);
    grid.step = float(pitch);
    grid.trails = terrain.trails;
    CanyonSculpt landscape;
    const auto originalClearings=mesh.clearings;
    landscape.prepare(arena,grid,mesh.clearings,rivers,mesh.landscape);
    const size_t count = size_t(grid.width*grid.depth);
    std::vector<Sample> samples;
    samples.reserve(count);
    const auto *crossing=mesh.crossing?&*mesh.crossing:nullptr;
    for (int j=0; j<grid.depth; ++j)
        for (int i=0; i<grid.width; ++i) {
            auto sample=basinSample(i+left,j+top,uint32_t(seed),mesh.clearings,crossing);
            // Both the clearing outlines and the shelf contours affect height.
            // Blend back to the original survey above the upper wall, reaching
            // the unchanged profile at the start of the final shelf.
            constexpr auto bands=std::size(shelves);
            const double crest=CanyonSculpt::step(shelves[bands-5].distance,shelves[bands-2].distance,sample.d);
            const double original=crest>0 && (landscape.rooms || landscape.trails)
                ? basinSample(i+left,j+top,uint32_t(seed),originalClearings,crossing).d : sample.d;
            if(crest<1)landscape.sculpt(sample);
            sample.d=std::lerp(sample.d,original,crest);
            samples.push_back(sample);
        }

    CliffRandom colours{uint32_t(seed)};
    CanyonSurfaceCuts cuts(grid);
    auto triangle = [&](Sample a,Sample b,Sample c,size_t cell) {
        const double lo=std::min({a.d,b.d,c.d}),hi=std::max({a.d,b.d,c.d});
        for (size_t k=0;k<std::size(shelves);++k) {
            if (lo>=shelves[k].distance || (k && hi<shelves[k-1].distance)) continue;
            // Each band starts from the original three points. Cutting a
            // progressively smaller polygon changes the fan and facet normals.
            Polygon poly{{a,b,c},3};
            if (k) split(poly,shelves[k-1].distance);
            emit(mesh,split(poly,shelves[k].distance),k,colours,cuts,cell);
        }
    };
    // Match the source's 20 by 20 patch traversal for colour draws. Preserve
    // row-major offsets for the shared native collision/occlusion index.
    const size_t cells=size_t(grid.width-1)*(grid.depth-1);
    std::vector<std::pair<size_t,size_t>> ranges(cells);
    for (int u=0;u+1<grid.width;u+=20)
        for (int v=0;v+1<grid.depth;v+=20)
            for(int i=u;i<std::min(u+20,grid.width-1);++i)
                for(int j=v;j<std::min(v+20,grid.depth-1);++j) {
                    const size_t cell=size_t(j*(grid.width-1)+i);
                    auto &range=ranges[cell];
                    range.first=mesh.triangles.size();
                    const size_t p=size_t(j*grid.width+i);
                    const auto &a=samples[p],&b=samples[p+1],&c=samples[p+grid.width],&d=samples[p+grid.width+1];
                    triangle(a,c,b,cell);
                    triangle(b,c,d,cell);
                    range.second=mesh.triangles.size();
                }
    {
        auto source=std::move(mesh.triangles);
        mesh.triangles.reserve(source.size());
        for (auto [first,last]:ranges) {
            mesh.cellOffsets.push_back(mesh.triangles.size());
            mesh.triangles.insert(mesh.triangles.end(),source.begin()+first,source.begin()+last);
        }
        mesh.cellOffsets.push_back(mesh.triangles.size());
        cuts.apply(mesh,source);
    }
    mesh.indexFacets();
    // Regular-grid consumers (bounds, navigation and ground detail) still need
    // samples. Movement and rays query the actual jittered triangles directly.
    grid.heights.assign(count, 20.f);
    for (int j=0; j<grid.depth; ++j)
        for (int i=0; i<grid.width; ++i)
            grid.heights[size_t(j*grid.width+i)] = mesh.height(grid.x+i*grid.step,grid.z+j*grid.step);
    grid.boundaryHeights = grid.heights;
    if(rivers) carveSurveyRiver(arena,mesh);
    Random roadRandom(seed ^ 0x43414e594f4e5244ULL);
    const float phase=roadRandom.real(0,2*Pi);
    wagonTrail(grid,phase,arena);
    if(arena.isCanyonFloor()) dressEntrance(arena,mesh);
    else dressCamp(mesh,arena);
    // Keep the original passage clearances for gameplay and the entrance camp.
    // Cosmetic vegetation and the ground atlas follow the same rounded tracks.
    static_cast<CanyonTerrain &>(terrain) = grid;
    if(arena.isCanyonFloor()) mesh.joinWagonTracks(arena,phase);
    dressBasin(mesh,arena,samples,left,top);
}
// Fort Mercy's introductory mission has three ground clearings and two
// bridge landings. Keep its five objectives without adding a shop or boss.
canyonPlan::Layout surveyTrail(uint64_t seed,const FloorDimensions &dimensions) {
    using namespace canyonPlan;
    Layout plan;
    plan.north=0;plan.south=1;
    plan.sites.resize(5);
    CliffRandom random{uint32_t(seed)};
    auto extent=[&] {
        const int lo=dimensions.smallerRooms?dimensions.minHalfTiles:6;
        const int hi=dimensions.smallerRooms?dimensions.maxHalfTiles:10;
        return 2.*std::max(5.f,(lo+int(random()*(hi-lo+1)))*dimensions.roomSizeScale);
    };
    for(int id:{0,1,4}) {
        auto &s=plan.sites[id];
        s.width=extent();s.height=extent();s.angle=random()*2*Pi;
        s.depth=id;
    }
    auto &start=plan.sites[0],&hollow=plan.sites[1],&camp=plan.sites[4];
    start.z=-6.55-start.height;
    hollow.z=6.55+hollow.height;
    camp.z=hollow.z+hollow.height+12+camp.height;
    plan.links={{0,1,.7,false},{1,4,random()*4-2,false}};
    return plan;
}

// Every rendered path is indexed by the same passage used for gates,
// discovery, navigation and rewards. The underpass is link zero, followed
// by stairs, deck and descent. Additional links are ordinary ground trails.
void buildFloor(Arena &arena,JunctionTerrain &terrain,const FloorDimensions &dimensions,
                bool secrets,bool superSecrets,bool rivers) {
    using C=CanyonCrossing;
    const bool tutorial=dimensions.canyonRooms==5;
    const auto plan=tutorial?surveyTrail(arena.visualSeed,dimensions):
        canyonPlan::generate(arena.visualSeed,dimensions.canyonRooms,dimensions);
    const int northID=plan.north,southID=plan.south;
    terrain.elevated=true;
    auto &crossing=terrain.mesh.crossing.emplace();
    crossing.build(arena.visualSeed,&plan,dimensions.elevatedRoomPercent);
    arena.rooms.resize(plan.sites.size());
    arena.shopRoom=plan.shop;
    arena.bounds={{-28,-1,-15},{28,9,15}};
    std::vector<Clearing> shapes;
    const int boss=arena.roomCount()-1;
    auto upper=[&](int i){return i==C::West||i==C::East||crossing.rise(i);};
    for(int i=0;i<arena.roomCount();++i) {
        const auto &s=plan.sites[i];
        auto &r=arena.rooms[i];
        Vector3 p{float(s.x),.85f,float(s.z)};
        float w=float(s.width),h=float(s.height);
        const auto *rise=crossing.rise(i);
        if(rise) {
            p=rise->world(0,.85f+rise->profile.height,0);
            w=0;h=0;
            for(const auto q:rise->profile.rim) {
                w=std::max(w,float(std::abs(rise->turn()?q.y:q.x)));
                h=std::max(h,float(std::abs(rise->turn()?q.x:q.y)));
            }
            r.sourceCombatTemplate=canyonEncounter::Template;
        } else if(upper(i)) {
            p={i==C::West?-C::Offset:C::Offset,.85f+crossing.height(i),0};
            w=9;h=C::Ledge;
            r.sourceCombatTemplate=canyonEncounter::Template;
        }
        r.center=r.entry=r.exit=r.objective=r.reward=r.bossSpawn=p;
        r.bounds={sub(p,{w,.85f,h}),add(p,{w,2.15f,h})};
        r.floors.push_back(r.bounds);
        r.floorArea=Pi*w*h;
        r.depth=(i==C::West||i==C::East)?plan.sites[northID].depth+1+(i==C::East):s.depth;
        r.kind=i==0?RoomKind::Empty:i==boss?RoomKind::Boss:i==plan.shop?RoomKind::Shop:
               i>plan.shop?RoomKind::Power:RoomKind::Combat;
        if(tutorial) {
            r.kind=i==1||i==C::East?RoomKind::Combat:RoomKind::Empty;
            r.sourceCombatTemplate=-1;
        }
        if(!upper(i)||rise) {
            arena.bounds.min.x=std::min(arena.bounds.min.x,p.x-w-6);
            arena.bounds.max.x=std::max(arena.bounds.max.x,p.x+w+6);
            arena.bounds.min.z=std::min(arena.bounds.min.z,p.z-h-6);
            arena.bounds.max.z=std::max(arena.bounds.max.z,p.z+h+6);
            if(!rise) r.objective=add(p,{4,0,3});
        }
    }
    const auto west=arena.rooms[C::West].center,east=arena.rooms[C::East].center;
    const Vector3 right{6,east.y,0},left{-6,west.y,0};
    const Vector3 bottom{-15,.85f,-C::Foot},top{-15,west.y,-6};
    const Vector3 lip{15,east.y,6},exit{15,.85f,C::Foot};
    // Passage ids put the trestle first. Keep a second index in survey
    // order, where each room is immediately followed by its outgoing cuts.
    struct Road { int passage; std::vector<Clearing> cuts; };
    std::vector<Road> roads(plan.links.size());
    auto ground=[&](size_t index) {
        const auto &edge=plan.links[index];
        auto &road=roads[index];
        road.passage=int(arena.passages.size());
        const auto &a=plan.sites[edge.from],&b=plan.sites[edge.to];
        const double dx=b.x-a.x,dz=b.z-a.z,len=std::hypot(dx,dz);
        const int steps=int(std::ceil(len/.85));
        auto curve=[&](double t) {
            return trailPoint(a.x,a.z,dx,dz,len,edge.bend,t);
        };
        // Put both seals across the throat, just outside each room's envelope.
        const double length=edge.horizontal?std::abs(dx):std::abs(dz);
        const auto from=curve(((edge.horizontal?a.width:a.height)+.65)/length).position();
        const auto to=curve(1-((edge.horizontal?b.width:b.height)+.65)/length).position();
        const Vector3 pad=edge.horizontal?Vector3{.21f,1.5f,6.2f}:Vector3{6.2f,1.5f,.21f};
        terrain.link(arena,edge.from,edge.to,from,to,pad);
        // Small clearings share their outer trail with the stair foot. Move
        // only the seal past the fork. The trail endpoints and the spacing
        // of the two clearing edges must stay independent of lock placement.
        if(edge.horizontal)for(int side:{0,1}) {
            const int id=side?edge.to:edge.from;
            const double direction=side?-dx:dx;
            if(!((id==northID && direction<0) || (id==southID && direction>0)))continue;
            const auto &site=plan.sites[id];
            const double fork=C::Offset+3.-std::copysign(1.,direction)*site.x;
            if(fork<=site.width+.65)continue;
            const auto at=curve(side?1-fork/length:fork/length).position();
            arena.passages.back().gates[side]={sub(at,pad),add(at,pad)};
        }
        arena.passages.back().locked=arena.rooms[edge.from].kind==RoomKind::Power ||
                                     arena.rooms[edge.to].kind==RoomKind::Power;
        for(int i=0;i<=steps;++i) {
            const double t=double(i)/steps;
            const double width=3.85+.9*std::sin(edge.from*7+t*6)+.6*std::cos(edge.to*2);
            const auto p=curve(t);
            road.cuts.push_back({p.x,p.z,width,width});
            terrain.trails.back().push_back(p.position());
        }
    };
    auto span=[&](const auto &e) {
        return (e.from==northID && e.to==southID)||(e.from==southID && e.to==northID);
    };
    const auto underpass=std::find_if(plan.links.begin(),plan.links.end(),span);
    if(underpass==plan.links.end())throw std::logic_error("Missing trestle road");
    const size_t roadIndex=size_t(underpass-plan.links.begin());
    ground(roadIndex);
    terrain.link(arena,northID,C::West,bottom,top,{2.05f,1.5f,.2f});
    terrain.link(arena,C::West,C::East,left,right,{.21f,1.5f,2.35f});
    terrain.leg(west,left);terrain.leg(left,right);terrain.leg(right,east);
    for(auto &p:terrain.trails.back()) p.y=.85f+crossing.deck(p.x);
    terrain.link(arena,C::East,southID,lip,exit,{2.05f,1.5f,.2f});
    arena.rooms[C::West].entry=arena.doorApproach(C::Stairs,1);
    arena.rooms[C::East].entry=arena.doorApproach(C::Deck,1);
    for(size_t i=0;i<roads.size();++i) if(i!=roadIndex)ground(i);
    std::vector<Clearing> riseCuts;
    for(const auto &r:crossing.rises) for(int stair=0;stair<r.stairCount();++stair) {
        const int lower=stair?r.west:r.parent;
        const auto parent=arena.rooms[lower].center;
        const auto foot=r.stairWorld(stair,0,.85f,r.foot());
        const auto lip=r.stairWorld(stair,0,.85f+r.profile.height,r.lip());
        // trail.js buildRises(): clear the full width of the stairs and
        // the sixteen-step approach. The fight includes the entire slope.
        for(int d=-1;d<=C::Rise::Run;++d) {
            const auto p=r.stairWorld(stair,0,0,r.lip()+d);
            riseCuts.push_back({p.x,p.z,2.65,2.65});
        }
        const int steps=r.west<0?16:std::max(16,int(std::ceil(planarDistance(parent,foot))));
        for(int j=0;j<=steps;++j) {
            const auto p=add(parent,mul(sub(foot,parent),float(j)/steps));
            riseCuts.push_back({p.x,p.z,2.7,2.7});
        }
        terrain.link(arena,lower,r.room,foot,lip,r.downhill(stair).x?Vector3{.2f,1.5f,2.5f}:Vector3{2.5f,1.5f,.2f});
        terrain.leg(parent,foot);
        terrain.leg(foot,lip);
        const auto turn=stair?r.world(0,lip.y,r.turnZ()):lip;
        if(stair)terrain.leg(lip,turn);
        auto &room=arena.rooms[r.room];
        terrain.leg(turn,room.center);
        (stair?room.exit:room.entry)=arena.doorApproach(int(arena.passages.size())-1,1);
    }
    for(int i=0;i<arena.roomCount();++i) {
        if(upper(i)) continue;
        auto &r=arena.rooms[i];
        const int first=r.passages.front();
        r.entry=r.exit=arena.doorApproach(first,arena.passages[first].rooms[0]==i?0:1);
    }
    auto &start=arena.rooms[0];
    arena.entrance=start.entry=add(start.center,{0,0,2});
    arena.exit=arena.rooms.back().exit=add(arena.rooms.back().center,{0,0,-5});
    arena.miners=west;arena.altar=east;
    // Keep guaranteed keys in unlocked, reachable ordinary rooms.
    std::vector<int> candidates;
    for(int i=0;i<plan.shop;++i) if(!upper(i)) candidates.push_back(i);
    CliffRandom keys{uint32_t(arena.visualSeed)^0x4b455953U};
    for(size_t i=candidates.size();i>1;--i) std::swap(candidates[i-1],candidates[size_t(keys()*i)]);
    std::stable_sort(candidates.begin(),candidates.end(),[&](int a,int b){
        return arena.rooms[a].passages.size()>1 && arena.rooms[b].passages.size()==1;
    });
    for(int i=0;!tutorial && i<boss-plan.shop;++i) {
        const int room=candidates.at(i);
        arena.keys.push_back({room,arena.rooms[room].objective,false});
    }
    if(secrets) arena.prepareSecretAccess();
    if(superSecrets) arena.prepareSecretAccess(true);
    if(arena.secretRoom>=0 || arena.superSecretRoom>=0) arena.detachSecretRooms();
    // trail.js generate() runs survey(), buildRises(), then buildCrossing().
    // field() culls distant ellipses using the current minimum. Evaluating a
    // stair cut before the room can therefore change a distant upper shelf.
    for(int i=0;i<arena.roomCount();++i) if(!upper(i)) {
        const auto &s=plan.sites[i];
        const auto p=arena.rooms[i].center;
        shapes.push_back({p.x,p.z,s.width,s.height});
        shapes.push_back({p.x+std::sin(s.angle)*s.width*.56,p.z+std::cos(s.angle)*s.height*.5,6.6,5.5});
        for(size_t j=0;j<roads.size();++j) if(plan.links[j].from==i) {
            const auto &road=roads[j];
            if(arena.passages[road.passage].secret)terrain.trails[road.passage].clear();
            else shapes.insert(shapes.end(),road.cuts.begin(),road.cuts.end());
        }
    }
    shapes.insert(shapes.end(),riseCuts.begin(),riseCuts.end());
    shapes.push_back({0,0,6.65,3.8});
    for(int side:{-1,1}) {
        const int room=side<0?northID:southID;
        const int mesa=side<0?C::West:C::East;
        const float x=side*C::Offset;
        // Join the last road sample on the room side of the foot. A hidden
        // mine no longer has a public road and must leave no visible stub.
        // buildCrossing() uses the original road points for the twelve
        // clearings up to the stair. The navigation path has lost precision.
        std::vector<TrailPoint> approach;
        for(size_t j=0;j<roads.size();++j) {
            const auto &edge=plan.links[j];
            if(!edge.horizontal || (edge.from!=room && edge.to!=room))continue;
            const int other=edge.from==room?edge.to:edge.from;
            if(plan.sites[other].col!=plan.sites[room].col+side)continue;
            if(arena.passages[roads[j].passage].secret)continue;
            for(const auto &p:roads[j].cuts)
                if(side*(p.x-x)<=0)approach.push_back({p.x,p.z});
            if(edge.to==room)std::reverse(approach.begin(),approach.end());
            break;
        }
        if(approach.empty()) {
            const auto center=arena.rooms[room].center;
            approach.push_back({center.x,center.z});
        }
        auto &path=terrain.trails[side<0?C::Stairs:C::Chute];
        path.push_back(arena.rooms[mesa].center);
        for(float d=C::Ledge;d<C::Foot;d+=.5f) {
            shapes.push_back({x,side*d,2.2,2.2});
            path.push_back({x,.85f+crossing.height(mesa)*(C::Foot-d)/C::Run,side*d});
        }
        const auto junction=approach.back();
        const double footZ=11.8*side;
        for(int j=0;j<12;++j) {
            const double t=j/12.;
            const TrailPoint p{x+(junction.x-x)*t,footZ+(junction.z-footZ)*t};
            shapes.push_back({p.x,p.z,2.35,2.35});
            path.push_back(p.position());
        }
        auto &branch=crossing.branches[side<0?0:1];
        branch=path;
        branch.push_back(junction.position());
        for(auto p=approach.rbegin();p!=approach.rend();++p)path.push_back(p->position());
        if(side<0)std::reverse(path.begin(),path.end());
    }
    terrain.mesh.landscape=dimensions.landscape;
    triangulate(terrain,arena,shapes,rivers);
}

void buildCrossing(Arena &arena,JunctionTerrain &terrain,float small,float large) {
    using C=CanyonCrossing;
    terrain.elevated=true;
    auto &crossing=terrain.mesh.crossing.emplace();
    crossing.build(arena.visualSeed);
    arena.rooms.resize(4);
    arena.profile.boss=BossKind::None;
    arena.profile.bossMonster={};
    arena.profile.bossRails.reset();
    std::vector<Clearing> shapes;
    const float gap=6.55f;
    const float end=gap+small;
    auto site=[&](int id,Vector3 p,float w,float h) {
        auto &r=arena.rooms[size_t(id)];
        r.center=r.entry=r.exit=r.objective=r.reward=r.bossSpawn=p;
        r.bounds={sub(p,{w,.85f,h}),add(p,{w,2.15f,h})};
        r.floors.push_back(r.bounds);
        r.floorArea=Pi*w*h;
        r.depth=id;
        r.kind=id<C::West ? RoomKind::Empty : RoomKind::Combat;
        if (id>=C::West) r.sourceCombatTemplate=canyonEncounter::Template;
        else {
            const double angle=id==C::South ? 2.298075155551629 : 4.930987265492126;
            shapes.push_back({p.x,p.z,w,h});
            shapes.push_back({p.x+std::sin(angle)*w*.56,p.z+std::cos(angle)*h*.5,6.6,5.5});
        }
    };
    site(C::South,{.453544f,.85f,end},small,small);
    site(C::North,{-.453544f,.85f,-end},large,small);
    site(C::West,{-C::Offset,.85f+crossing.height(C::West),0},9,C::Ledge);
    site(C::East,{C::Offset,.85f+crossing.height(C::East),0},9,C::Ledge);
    const auto south=arena.rooms[C::South].center,north=arena.rooms[C::North].center;
    const auto west=arena.rooms[C::West].center,east=arena.rooms[C::East].center;
    const Vector3 right{6,east.y,0},left{-6,west.y,0};
    const Vector3 bottom{-15,.85f,-C::Foot},top{-15,west.y,-6};
    const Vector3 lip{15,east.y,6},exit{15,.85f,C::Foot};
    terrain.link(arena,C::South,C::North,{0,.85f,gap},{0,.85f,-gap},{5,1.3f,.21f});
    // Seed 42, trail.js survey() edge 1 -> 3. The underpass takes
    // eighteen percent of the normal bend, leaving space for the piers.
    const double dx=double(north.x)-south.x,dz=double(north.z)-south.z,len=std::hypot(dx,dz);
    const int steps=int(std::ceil(len/.85));
    for (int i=0;i<=steps;++i) {
        const double t=double(i)/steps;
        const double b=.18*4.015911093144678*std::sin(t*std::numbers::pi)*(1+.29*std::sin(t*6.28));
        const double x=south.x+dx*t-dz*b/len,z=south.z+dz*t+dx*b/len;
        const double width=3.85+.9*std::sin(t*6)+.6*std::cos(4.);
        shapes.push_back({x,z,width,width});
        terrain.trails.back().push_back({float(x),.85f,float(z)});
    }
    shapes.push_back({0,0,6.65,3.8});
    // trail.js buildCrossing() cuts the mesa footprint, stairs and their
    // approaches separately. Preserve the sandstone between those cuts.
    for (int side : {-1,1}) {
        const auto room=side<0 ? north : south;
        for (double d=C::Ledge;d<C::Foot;d+=.5) shapes.push_back({side*15.,side*d,2.2,2.2});
        for (int j=0;j<12;++j) {
            const double t=j/12.;
            shapes.push_back({std::lerp(15.*side,double(room.x),t),std::lerp(11.8*side,double(room.z),t),2.35,2.35});
        }
    }
    terrain.link(arena,C::North,C::West,bottom,top,{2.05f,1.5f,.2f});
    terrain.leg(north,bottom);terrain.leg(bottom,top);terrain.leg(top,west);
    terrain.link(arena,C::West,C::East,left,right,{.21f,1.5f,2.35f});
    terrain.leg(west,left);terrain.leg(left,right);terrain.leg(right,east);
    for(auto &p:terrain.trails.back()) p.y=.85f+crossing.deck(p.x);
    terrain.link(arena,C::East,C::South,lip,exit,{2.05f,1.5f,.2f});
    terrain.leg(east,lip);terrain.leg(lip,exit);terrain.leg(exit,south);
    arena.rooms[C::West].entry=arena.doorApproach(C::Stairs,1);
    arena.rooms[C::East].entry=arena.doorApproach(C::Deck,1);
    arena.entrance=arena.rooms[C::South].entry={0,.85f,8.6f};
    arena.exit=east;
    const float x=std::max(28.f,large+4);
    arena.bounds={{-x,-1,-end-small-4},{x,8,end+small+4}};
    triangulate(terrain,arena,shapes);
}
} // namespace

bool CanyonAppearance::insideSurvey(Vector3 p) const {
    return surveyField(p.x,p.z,clearings,crossing?&*crossing:nullptr,true)<=.001;
}

void CanyonAppearance::constrain(Vector3 &p) const {
    // ffc1a9f trail.js constrain(). Preserve the ordering of the source blocks
    // and ellipses, including where two clearings share their outer boundary.
    if(crossing) for(const auto &rise:crossing->rises)
        canyonEncounter::constrainCover(rise,p);
    if(insideSurvey(p)) return;
    double best=std::numeric_limits<double>::infinity();
    const auto original=p;
    for(const auto &s:clearings) {
        const double a=original.x-s.x,b=original.z-s.z;
        const double f=1/std::sqrt((a/s.w)*(a/s.w)+(b/s.h)*(b/s.h));
        const double d=(a*a+b*b)*(1-f)*(1-f);
        if(d<best) {
            best=d;
            p.x=float(s.x+a*f);
            p.z=float(s.z+b*f);
        }
    }
}

void buildCanyonJunction(Arena &arena, const FloorDimensions &dimensions,bool secrets,bool superSecrets,bool rivers) {
    // Reference eastward trail 1 -> 11, Dust Devils seed 42. Retain the gap
    // between clearing edges as Roughshod changes the two room envelopes.
    constexpr double gap = 34.6992555949837 - 12.449542573327198 - 10.512814071495086;
    constexpr double dz = .10637016873806715, bend = -2.413756024022587;
    constexpr double angles[] = {2.298075155551629, .6024072502114058};
    const int lo = dimensions.smallerRooms ? dimensions.minHalfTiles : 6;
    const int hi = dimensions.smallerRooms ? dimensions.maxHalfTiles : 10;
    auto span = [&](int nominal) { return FloorTile*std::max(5.f,nominal*dimensions.roomSizeScale); };
    const float small = span(lo), large = span(hi);
    auto terrain = std::make_shared<JunctionTerrain>();
    arena.canyon = terrain;
    if (dimensions.canyonRooms) {
        buildFloor(arena,*terrain,dimensions,secrets,superSecrets,rivers);
    } else if (dimensions.canyonCrossing) {
        buildCrossing(arena,*terrain,small,large);
    } else {
    arena.rooms.resize(2);
    auto &start = arena.rooms[0], &fight = arena.rooms[1];
    const double dx = small + gap + large;
    const double length = std::hypot(dx,dz);
    std::vector<Clearing> shapes;
    for (int i=0; i<2; ++i) {
        auto &room = arena.rooms[size_t(i)];
        const float w = i ? large : small, h = small;
        room.center = {i ? float(dx) : 0,.85f,i ? float(dz) : 0};
        room.bounds = {sub(room.center,{w,.85f,h}),add(room.center,{w,2.15f,h})};
        room.depth = i;
        room.objective = room.reward = room.bossSpawn = room.center;
        room.passages.push_back(0);
        room.floors.push_back(room.bounds);
        room.floorArea = Pi*w*h;
        shapes.push_back({room.center.x,room.center.z,w,h});
        shapes.push_back({room.center.x+std::sin(angles[i])*w*.56,room.center.z+std::cos(angles[i])*h*.5,6.6,5.5});
    }
    start.kind = RoomKind::Empty;
    fight.kind = RoomKind::Combat;
    fight.sourceCombatTemplate = BasementGaperTemplate;
    arena.profile.boss = BossKind::None;
    arena.profile.bossMonster = {};
    arena.profile.bossRails.reset();
    auto curve = [&](double t) {
        return trailPoint(0,0,dx,dz,length,bend,t);
    };
    auto &trail = terrain->trails.emplace_back();
    const int count = int(std::ceil(length/.85));
    for (int i=0; i<=count; ++i) {
        const double t = double(i)/count;
        const double width = 3.85+.9*std::sin(t*6)+.6*std::cos(10.*2);
        const auto p = curve(t);
        shapes.push_back({p.x,p.z,width,width});
        trail.push_back(p.position());
    }
    auto &link = arena.passages.emplace_back();
    link.rooms = {0,1};
    link.from = curve(small/dx).position();
    link.to = curve(1-large/dx).position();
    link.from.x = start.bounds.max.x;
    link.to.x = fight.bounds.min.x;
    link.floor = {{link.from.x,-.4f,-9},{link.to.x,0,9}};
    // The seal must span the entire irregular mouth, including the side lobe.
    for (int side=0; side<2; ++side) {
        const auto at = side ? link.to : link.from;
        link.gates[size_t(side)] = {sub(at,{.25f,.85f,10}),add(at,{.25f,2.15f,10})};
    }
    start.exit = arena.doorApproach(0,0);
    fight.entry = arena.doorApproach(0,1);
    arena.entrance = start.entry = curve((small-1.25)/dx).position();
    arena.exit = fight.exit = fight.center;
    arena.bounds = {{-small-4,-1,-small-4},{float(dx)+large+4,4,small+4}};
    wagonCamp(arena,{.55f*start.bounds.max.x,0,std::max(3.2f,.25f*start.bounds.max.z)});
    triangulate(*terrain,arena,shapes);
    }
    for (int x=int(std::floor(arena.bounds.min.x/FloorTile)); x<arena.bounds.max.x/FloorTile; ++x)
        for (int z=int(std::floor(arena.bounds.min.z/FloorTile)); z<arena.bounds.max.z/FloorTile; ++z)
        {
            Vector3 at{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
            if(terrain->mesh.crossing)
                at.y+=terrain->mesh.crossing->floor(at,0).value_or(0);
            if(arena.contains(at)) arena.floorCells.insert({x,z});
        }
    arena.rebuildWalls();
    // The survey bounds stop just beyond the rooms. Include the bridge
    // and pier cells for click-to-walk without opening the whole far shore.
    if(const auto &f=terrain->mesh.ford;f && f->landing()) {
        const auto corner=f->at(-f->PierEnd,-f->halfSpan-2);
        const auto opposite=f->at(f->PierEnd,f->halfSpan+6);
        for(int x=int(std::floor(std::min(corner.x,opposite.x)/FloorTile));x*FloorTile<=std::max(corner.x,opposite.x);++x)
            for(int z=int(std::floor(std::min(corner.z,opposite.z)/FloorTile));z*FloorTile<=std::max(corner.z,opposite.z);++z) {
                const Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
                if((f->onDeck(p) || f->onLanding(p)) && !arena.blocked(p,.48f))
                    arena.floorCells.insert({x,z});
            }
    }
    terrain->mesh.canoes=planCanoes(arena);
    // Keep the original scattering sequence and clear only the foot of
    // each landing, including vegetation added at higher density settings.
    for(const auto &route:terrain->mesh.canoes)
        for(const auto &landing:route.stops)
            for(auto &d:terrain->mesh.decorations)
                if(d.excluded==CanyonDecoration::Exclusion::None &&
                   planarDistance(d.position,landing.shore)<1.15f+.5f*d.span)
                    d.excluded=CanyonDecoration::Exclusion::Crossing;
}
} // namespace dw
