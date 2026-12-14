#pragma once
#include "combat/Simulation.hpp"
#include "world/CanyonCrossing.hpp"
#include "world/CanyonSurvey.hpp"

namespace dw {
// Session-only presentation. Revealing the survey never writes to RoomProgress.
struct CanyonMap {
    bool open=false, reveal=false, suppressInput=false;
    int selected=-1, walkTo=-1;
    static constexpr int Width=CanyonSurvey::Width, Height=CanyonSurvey::Height;
    static constexpr Rectangle Shortcut{1042,728,205,40};
    // CSS lengths in physical pixels. Game actions and active-item buttons
    // use the ordinary logical HUD grid, so convert only at that boundary.
    static Rectangle dodge(int width,int height) {
        return {.03f*width+25,.035f*height+30,std::clamp(.11f*width,85.f,170.f),10};
    }
    static Rectangle boss(int width,int height) {
        return {.25f*width,.94f*height-14,.5f*width,14};
    }
    static float stockY(int height) {return 28+50*800.f/std::max(1,height);}
    static Rectangle active(int height) {return {38,stockY(height)+26,248,32};}
    static Rectangle mini(int width,int height) {
        // index.html #map. Resolve each CSS length to a 1/64 px layout
        // unit before positioning the right-aligned SVG. At 1368 px this
        // puts the left edge at 1176.5, which paints at 1177, not 1176.
        const int side=std::clamp(width*11*64/100,77*64,155*64);
        const int right=width*3*64/100;
        const int top=height*35*64/1000+47*64;
        return {width-(right+side)/64.f,top/64.f,side/64.f,side/64.f};
    }
    static Rectangle viewport(int width,int height) {
        const float scale=std::min(float(width)/Width,float(height)/Height);
        return {(width-Width*scale)*.5f,(height-Height*scale)*.5f,Width*scale,Height*scale};
    }
    // index.html #atlas .pin, #log, #location and #backAtlas. Keep the
    // terrain framing identical to the export. Slide a panel along its edge
    // only when the generated layout would put a pin under it. Use all public
    // sites so that revealing a new room never moves a button under the mouse.
    static float pinRadius(int width,int height) { return width<=850||height<=490 ? 10.f : std::clamp(.011f*width,10.5f,20.f); }
    // The Prospector's Key is collectible 343 in the existing chest pool.
    // Key inventory, demolition, developer reveal and discovery are separate.
    static inline const ItemKey ProspectorKey{"isaac",ItemKind::Collectible,343};
    static bool ownsMineMap(const Simulation &run) {
        return run.arena.isCanyonFloor() && run.itemStacks(ProspectorKey)>0;
    }
    static std::optional<Vector3> marker(const Arena &arena,int i,bool mines) {
        if(i<0 || i>=arena.roomCount() || !arena.roomShownOnMap(i,mines))return {};
        const auto &site=arena.rooms[i];
        if(!site.secret)return site.center;
        // A mine pocket lives outside the surface frame. Mark only the
        // physical entrance. Never add a fictitious road or expose the pocket.
        if(site.passages.empty())return {};
        const int link=site.passages.front();
        const auto &portal=arena.passages[link];
        if(!portal.secret || !portal.portalReady)return {};
        return arena.doorPosition(link,portal.rooms[0]==i?1:0);
    }
    static int location(const Simulation &run,bool mines) {
        const auto &site=run.arena.rooms[run.room];
        if(!site.secret || mines || site.passages.empty())return run.room;
        const auto &ends=run.arena.passages[site.passages.front()].rooms;
        return ends[ends[0]==run.room?1:0];
    }
    struct Pin {
        int room;
        Vector2 anchor,center;
    };
    static std::vector<Pin> pins(const Arena &arena,int width,int height,bool mines) {
        const CanyonSurvey survey(arena);
        const auto view=viewport(width,height);
        std::vector<Pin> result;
        for(int i=0;i<arena.roomCount();++i) if(!arena.rooms[i].secret) {
            const auto p=survey.screen(arena.rooms[i].center,view);
            result.push_back({i,p,p});
        }
        // Only displace a mine symbol if it would block a regular room on a
        // small display. A leader ends at the exact projected cliff location.
        if(mines)for(int i:{arena.secretRoom,arena.superSecretRoom}) {
            if(auto spot=marker(arena,i,true)) {
                const auto p=survey.screen(*spot,view);
                auto q=p;
                const float space=2*pinRadius(width,height)+4;
                auto clear=[&](Vector2 v) {
                    if(v.x<space*.5f||v.y<space*.5f||v.x>width-space*.5f||v.y>height-space*.5f)return false;
                    return std::none_of(result.begin(),result.end(),[&](const Pin &pin){
                        return CheckCollisionPointCircle(v,pin.center,space);
                    });
                };
                for(int j=0;j<96 && !clear(q);++j) {
                    const float a=2*Pi*(j%16)/16,r=space*(1+j/16)/2;
                    q={p.x+r*std::cos(a),p.y+r*std::sin(a)};
                }
                result.push_back({i,p,q});
            }
        }
        return result;
    }
    struct Controls {
        Rectangle log{1023,16,238,287}, location{26,702,379,74}, back{1130,731,124,45};
        Rectangle ride() const { return {location.x+227,location.y+17,137,40}; }
        Rectangle reveal() const { return {log.x+17,log.y+245,204,30}; }
        Rectangle exportMap() const { return {log.x+17,log.y+204,88,32}; }
        Rectangle exportTerrain() const { return {log.x+113,log.y+204,108,32}; }
    };
    static Controls controls(const Arena &arena,int width,int height,bool mines=false) {
        Controls ui;
        const float sx=width/1280.f,sy=height/800.f;
        const float pad=pinRadius(width,height)*1.15f+8;
        const auto markers=pins(arena,width,height,mines);
        auto free=[&](Rectangle r) {
            const Rectangle screen{r.x*sx,r.y*sy,r.width*sx,r.height*sy};
            return std::none_of(markers.begin(),markers.end(),[&](const Pin &p) {
                return CheckCollisionCircleRec(p.center,pad,screen);
            });
        };
        // Keep the full log rectangle clear, including the export controls.
        for(int dy=0;dy<=384;dy+=8) {
            auto next=ui.log;
            next.y+=dy;
            if(free(next)) { ui.log=next;break; }
        }
        for(int dx=0;dx<=496;dx+=8) {
            auto next=ui.location;
            next.x+=dx;
            if(free(next)) { ui.location=next;break; }
        }
        for(int dy=0;dy<=552;dy+=8) {
            auto next=ui.back;
            next.y-=dy;
            if(free(next) && !CheckCollisionRecs(next,ui.log)) { ui.back=next;break; }
        }
        return ui;
    }
    static bool seen(const Simulation &run,int room) {
        return room==run.room || run.rooms.at(size_t(room)).visited;
    }
    static bool cleared(const Simulation &run,int room) {
        return room==run.room ? run.roomClear : run.rooms.at(size_t(room)).cleared;
    }
    bool visible(const Simulation &run,int room,bool mines=false) const {
        if(room<0 || room>=run.arena.roomCount())return false;
        if(run.arena.rooms[room].secret)return mines && marker(run.arena,room,true).has_value();
        return reveal || seen(run,room);
    }
    static bool linkShown(const Simulation &run,const Passage &link) {
        return !link.secret && run.arena.roomShownOnMap(link.rooms[0]) &&
               run.arena.roomShownOnMap(link.rooms[1]) &&
               (seen(run,link.rooms[0]) || seen(run,link.rooms[1]));
    }
    // Return passage indices, ordered from the current room. Recheck every
    // seal and lock even when a developer has revealed the whole survey.
    static std::vector<int> route(const Simulation &run,int goal) {
        const auto &arena=run.arena;
        if (goal<0 || goal>=arena.roomCount() || !run.roomClear || goal==run.room) return {};
        if(arena.rooms[run.room].secret || arena.rooms[goal].secret)return {};
        std::vector<int> parent(arena.rooms.size(),-1), pending{run.room};
        parent[size_t(run.room)]=-2;
        for (size_t cursor=0; cursor<pending.size(); ++cursor) {
            const int r=pending[cursor];
            for (int index : arena.rooms[size_t(r)].passages) {
                const auto &link=arena.passages.at(size_t(index));
                if (!link.open() || !linkShown(run,link) ||
                    (arena.isCanyonCrossing() && !CanyonCrossing::permits(index,r))) continue;
                const int next=link.rooms[link.rooms[0]==r ? 1 : 0];
                if (parent[size_t(next)]!=-1 || !seen(run,next) || !cleared(run,next)) continue;
                parent[size_t(next)]=index;
                pending.push_back(next);
            }
        }
        if (parent[size_t(goal)]<0) return {};
        std::vector<int> result;
        while (goal!=run.room) {
            const int index=parent[size_t(goal)];
            result.push_back(index);
            const auto &link=arena.passages[size_t(index)];
            goal=link.rooms[link.rooms[0]==goal ? 1 : 0];
        }
        std::reverse(result.begin(),result.end());
        return result;
    }

    // atlas.js select() starts at the current pin and reverses the trail
    // samples when walking against the stored order of an undirected road.
    static std::vector<Vector3> thread(const Simulation &run,const std::vector<int> &links) {
        int from=run.room;
        std::vector<Vector3> path{run.arena.rooms[from].center};
        for(int i:links) {
            const auto &ends=run.arena.passages.at(i).rooms;
            const auto &points=run.arena.canyon->trails.at(i);
            if(from==ends[0])path.insert(path.end(),points.begin(),points.end());
            else path.insert(path.end(),points.rbegin(),points.rend());
            from=from==ends[0]?ends[1]:ends[0];
        }
        return path;
    }
    using Survey=CanyonSurvey;
};
}
