#pragma once
#include "world/Dungeon.hpp"

namespace dw {
// main.js surveyMap(). Room bounds include the extra margin needed for
// Roughshod's wider clearings. Use one frame for the mesh, pins and exports.
struct CanyonSurvey {
    static constexpr int Width=1586,Height=992;
    float width,scale;
    Camera3D camera{};
    explicit CanyonSurvey(const Arena &arena) {
        // Project the public sites, never the offset secret pockets. Use the
        // source margins and only widen the frame for oversized custom rooms
        // that would clip a walkable edge or run under the numbered key.
        float left=arena.rooms.front().center.x,right=left;
        float north=arena.rooms.front().center.z,south=north;
        for(const auto &room:arena.rooms) if(!room.secret) {
            left=std::min(left,room.center.x);right=std::max(right,room.center.x);
            north=std::min(north,room.center.z);south=std::max(south,room.center.z);
        }
        width=std::max((right-left+32)/.76f,(south-north+28)*.73f*1.6f/.81f);
        const float x=(left+right)*.5f,z=(north+south)*.5f;
        for(const auto &room:arena.rooms) if(!room.secret) {
            const auto &b=room.bounds;
            width=std::max({width,(x-b.min.x)/.429f,(b.max.x-x)/(.071f+1276.f/Width-.5f),
                  (z-b.min.z)*.73f*Width/Height/(.5f-.065f*.73f),
                  (b.max.z-z)*.73f*Width/Height/(.5f+.065f*.73f)});
        }
        scale=Width/width;
        camera.target={x+.071f*width,0,z+.065f*Height/scale};
        camera.position=add(camera.target,{0,219,205});
        camera.up={0,1,0};
        camera.projection=CAMERA_ORTHOGRAPHIC;
        camera.fovy=Height/scale;
    }
    Vector2 pixel(Vector3 p) const {
        p.y-=.85f;
        return GetWorldToScreenEx(p,camera,Width,Height);
    }
    Vector2 screen(Vector3 p,Rectangle target) const {
        const auto q=pixel(p);
        return {target.x+q.x*target.width/Width,target.y+q.y*target.height/Height};
    }
};
}
