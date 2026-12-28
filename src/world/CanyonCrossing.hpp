#pragma once
#include "world/CanyonCliff.hpp"
#include <optional>
#include <span>
#include <memory>

namespace dw {
struct Arena;
namespace highRoutes { struct Surface; }
namespace canyonPlan { struct Layout; }
// Local coordinates are centred on the crossing. The road and bridge have
// identical XZ at the origin. A position includes the actor's .85 body offset.
struct CanyonCrossing {
    enum Room { South, North, West, East };
    enum Link { Road, Stairs, Deck, Chute };
    static constexpr float Ledge=6, Run=5.8f, Foot=Ledge+Run, Offset=15;
    struct Profile {
        float height;
        std::vector<CanyonRimPoint> rim;
        double distance(double x,double z) const;
    };
    std::array<Profile,2> sides{};
    // trail.js buildCrossing keeps the mesa-to-fork branches for the
    // numbered atlas. Navigation still follows the complete room trails.
    std::array<std::vector<Vector3>,2> branches;
    float height(int room) const { return sides.at(room-West).height; }
    const auto &rim(int room) const { return sides.at(room-West).rim; }
    static constexpr int labels[]={1,3,20,21};
    static constexpr const char *names[]={"CROSSROADS","WEST FORK","OUTLAW HEIGHTS","BANDIT BLUFF"};
    using Triangle=std::array<Vector3,3>;
    struct Section {
        std::vector<Triangle> triangles;
        std::vector<Color> colors;
        std::vector<float> gains;
        void add(Vector3 a,Vector3 b,Vector3 c,Color tint,float gain=1) {
            triangles.push_back({a,b,c});
            colors.push_back(tint);
            gains.push_back(gain);
        }
    };
    struct Mesa {
        // The visible top uses the original rim corners. A final strip at
        // the perimeter joins each long edge to the shorter wall edges.
        Section surface;
        size_t stitches=0;
        // Collision uses only positive-area faces, split at every column.
        std::vector<Triangle> contacts;
    };
    // Walkways have continuous collision faces so gaps between boards
    // never snag a shot.
    struct Rise {
        static constexpr float Lip=8, Run=6, Foot=Lip+Run, HalfWidth=1.9f;
        int room,parent,kind;
        int west=-1;
        static constexpr float TurnZ=-8.25f;
        // Only the horizontal footprint scales. Stairs retain the original
        // width, slope, tread depth and landing overhang.
        float scale=1;
        float lip() const { return Lip*scale; }
        float foot() const { return lip()+Run; }
        float turnZ() const { return TurnZ*scale; }
        float extent() const { return std::max(16.f,16*scale); }
        int stairCount() const { return west<0?1:2; }
        Vector3 origin;
        Profile profile;
        Mesa mesh;
        const char *name() const {
            if(west>=0) return "TEMPLE PASS";
            return kind==0?"SIGNAL RIDGE":kind==13?"SMUGGLER'S PERCH":"SUN TEMPLE";
        }
        bool turn() const { return kind==13; }
        Vector3 world(float x,float y,float z) const {
            return add(origin,turn()?Vector3{z,y,-x}:Vector3{x,y,z});
        }
        // Transform a point authored on the original plateau exactly once.
        Vector3 site(float x,float y,float z) const { return world(x*scale,y,z*scale); }
        Vector3 local(Vector3 p) const {
            const auto v=sub(p,origin);
            return turn()?Vector3{-v.z,v.y,v.x}:v;
        }
        // Every staircase runs downhill along its own +Z. The second
        // landing turns west beyond the temple arch.
        Vector3 stairWorld(int side,float x,float y,float z) const {
            return side?world(-z,y,turnZ()+x):world(x,y,z);
        }
        Vector3 stairLocal(int side,Vector3 p) const {
            const auto v=local(p);
            return side?Vector3{v.z-turnZ(),v.y,-v.x}:v;
        }
        Vector3 downhill(int side) const {
            if(side)return {-1,0,0};
            return turn()?Vector3{1,0,0}:Vector3{0,0,1};
        }
        float distanceToRim(Vector3 p) const {
            const auto q=local(p);
            if(std::abs(q.x)>extent() || std::abs(q.z)>extent()) return 1e6f;
            return float(profile.distance(q.x,q.z));
        }
    };
    // A small part of an ordinary clearing. Keep the actual, jittered survey
    // vertices so footsteps, targeting and the sand mesh agree between samples.
    struct Relief {
        int room=-1, cells=0;
        float step=0;
        Vector3 origin{};
        std::vector<Vector3> vertices;
        const Vector3 &at(int x,int z) const {return vertices[size_t(z*(cells+1)+x)];}
        bool contains(Vector3 p) const {
            return p.x>=origin.x && p.z>=origin.z && p.x<=origin.x+step*cells && p.z<=origin.z+step*cells;
        }
        float height(Vector3 p) const;
    };
    std::optional<Relief> relief;
    std::shared_ptr<const highRoutes::Surface> highRoutes;
    float reliefHeight(Vector3 p) const {return relief ? relief->height(p) : 0.f;}
    int elevatedRoomPercent=100;
    std::vector<Rise> rises;
    const Rise *rise(int room) const {
        for(const auto &r:rises) if(r.room==room) return &r;
        return nullptr;
    }
    std::array<Mesa,2> mesas;
    std::vector<Triangle> walkways;
    void build(uint64_t seed,const canyonPlan::Layout *layout=nullptr,int percent=100);
    SegmentHit trace(Vector3 from,Vector3 to,float radius) const;
    float deck(float x) const;
    float ramp(int room,float z) const;
    float distanceToRim(int room,Vector3 position) const;
    static bool permits(int link,int from) { return link!=Chute || from==East; }
    int roomAt(Vector3 p) const;
    bool onCombatSurface(int room,Vector3 p) const;
    // Returns a world floor height, or no support at a vertical edge.
    // Player terrain clearance in trail.js stepFloor is independent of
    // Roughshod’s body radius against a closed gate or an interactive prop.
    static float walkingPad(float radius);
    std::optional<float> floor(Vector3 p,float pad) const;
    bool traversable(Vector3 from,Vector3 to,float radius,std::span<const Box> walls={}) const;
    std::vector<Vector3> path(const Arena &arena,Vector3 from,Vector3 to,float radius) const;
    std::optional<Vector3> pick(Ray ray,Vector3 player) const;
};
}
