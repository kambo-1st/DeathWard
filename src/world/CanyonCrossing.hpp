#pragma once
#include "world/CanyonCliff.hpp"
#include <optional>
#include <span>

namespace dw {
struct Arena;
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
        Vector3 origin;
        Profile profile;
        Mesa mesh;
        const char *name() const {
            return kind==0?"SIGNAL RIDGE":kind==13?"SMUGGLER'S PERCH":"SUN TEMPLE";
        }
        bool turn() const { return kind==13; }
        Vector3 world(float x,float y,float z) const {
            return add(origin,turn()?Vector3{z,y,-x}:Vector3{x,y,z});
        }
        Vector3 local(Vector3 p) const {
            const auto v=sub(p,origin);
            return turn()?Vector3{-v.z,v.y,v.x}:v;
        }
        float distanceToRim(Vector3 p) const {
            const auto q=local(p);
            if(std::abs(q.x)>16 || std::abs(q.z)>16) return 1e6f;
            return float(profile.distance(q.x,q.z));
        }
    };
    std::vector<Rise> rises;
    const Rise *rise(int room) const {
        for(const auto &r:rises) if(r.room==room) return &r;
        return nullptr;
    }
    std::array<Mesa,2> mesas;
    std::vector<Triangle> walkways;
    void build(uint64_t seed,const canyonPlan::Layout *layout=nullptr);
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
