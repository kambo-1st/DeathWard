#pragma once
#include "world/Dungeon.hpp"
#include "world/CanyonAppearance.hpp"

namespace dw {
// main.js surveyMap(). Room bounds include the extra margin needed for
// Roughshod's wider clearings. Use one frame for the mesh, pins and exports.
struct CanyonSurvey {
    static constexpr int Width=1586,Height=992,KeyLeft=1276,MinKeyWidth=150;
    int keyLeft=KeyLeft;
    static constexpr float TrailRadius=3.5f; // atlas.js revealTerrain, 7-unit stroke
    // Both ends include the walkable approach reserved by CanyonTerrain.
    // This is a portion of one room, never a graph edge or destination.
    struct RiverSpan {
        int room;
        Vector3 start,end,approach;
    };
    std::optional<RiverSpan> span;
    float width,scale;
    Camera3D camera{};
    explicit CanyonSurvey(const Arena &arena) {
        // Project the public sites, never the offset secret pockets. Use the
        // source margins and only widen the frame for terrain that would
        // clip a walkable edge or run under the numbered key.
        float left=arena.rooms.front().center.x,right=left;
        float north=arena.rooms.front().center.z,south=north;
        for(const auto &room:arena.rooms) if(!room.secret) {
            left=std::min(left,room.center.x);right=std::max(right,room.center.x);
            north=std::min(north,room.center.z);south=std::max(south,room.center.z);
        }
        width=std::max((right-left+32)/.76f,(south-north+28)*.73f*1.6f/.81f);
        const float x=(left+right)*.5f,z=(north+south)*.5f;
        auto include=[&](Vector3 p) {
            width=std::max({width,(x-p.x)/.429f,(p.x-x)/(.071f+float(KeyLeft)/Width-.5f),
                  (z-p.z)*.73f*Width/Height/(.5f-.065f*.73f),
                  (p.z-z)*.73f*Width/Height/(.5f+.065f*.73f)});
            right=std::max(right,p.x);
        };
        for(const auto &room:arena.rooms) if(!room.secret) {
            include(room.bounds.min);
            include(room.bounds.max);
        }
        scale=Width/width;
        camera.target={x+.071f*width,0,z+.065f*Height/scale};
        // The river is fitted AFTER this frame sizes the terrain mesh. Keep
        // that scale. Widening the photo here would expose the end of the
        // mesh. Allow for both landings even before the room is discovered.
        const auto *basin=arena.canyon?arena.canyon->basin():nullptr;
        if(basin && basin->ford) {
            const auto &f=*basin->ford;
            const float reach=f.halfSpan+1;
            const auto centre=arena.rooms[f.room].center;
            const float along=std::clamp(dot(sub(centre,f.centre),f.across),-reach,reach);
            auto at=[&](float offset) {
                auto p=f.at(0,offset);
                p.y=.85f;
                return p;
            };
            span=RiverSpan{f.room,at(-reach),at(reach),at(along)};
            const float west=std::min({span->start.x-TrailRadius,span->end.x-TrailRadius,f.fall.x-4});
            const float east=std::max({right,span->start.x+TrailRadius,span->end.x+TrailRadius,f.fall.x+4});
            // Pan into the existing western margin only if necessary. Leave
            // the opposite bank free by stacking the key's name and role.
            // Shift by whole survey pixels so narrow gaps between boards
            // keep their original coverage at both export resolutions.
            const float edgeX=camera.target.x-width*.5f;
            const float shift=std::ceil(std::max(0.f,(edgeX-west)*scale));
            const float margin=std::floor(std::max(0.f,(edgeX-basin->surface.x-4)*scale));
            camera.target.x-=std::min(shift,margin)/scale;
            const float edge=(east-camera.target.x)*scale+Width*.5f;
            keyLeft=std::clamp(int(std::ceil(edge)),KeyLeft,Width-MinKeyWidth);
        }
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
