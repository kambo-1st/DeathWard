#pragma once
#include "world/Dungeon.hpp"

namespace dw {
class Simulation;
// All points use grounded body coordinates. The pump and post are offset
// from the playable marks. The existing room objective and one solid box
// uniquely identify this local frame, including its handedness, on disk.
struct BlindBend {
    Vector3 step, forward, right;
    float reach;
    Vector3 point(float side,float along) const;
    Vector3 stake() const { return point(0,2*reach); }
    Vector3 opening() const { return point(4.1f,0); }
    Vector3 approach() const { return point(4.6f,0); }
    Box shoulder() const;
    Box reservation() const;
    bool onStep(Vector3 body) const;
    bool valid(const Arena &arena,int site) const;
    static std::optional<BlindBend> read(const Arena &arena);
    static bool place(Simulation &run,int site);
};
}
