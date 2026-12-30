#pragma once
#include "combat/Simulation.hpp"
#include "core/ExpeditionHud.hpp"
#include "world/CanyonCrossing.hpp"
#include "world/CanyonSurvey.hpp"
#include <limits>

namespace dw {
// Session-only presentation. Revealing the survey never writes to RoomProgress.
struct CanyonMap {
    bool open=false, reveal=false, suppressInput=false;
    bool landingBlocked=false;
    int selected=-1, walkTo=-1, markedCamp=-1;
    // A one-site itinerary has no passages but still walks to the pin.
    // Keep the remaining survey corners local to this atlas command.
    int legRoom=-1;
    std::vector<Vector3> corners;
    static bool canTravel(const Simulation &run,int goal,const std::vector<int> &links) {
        return !links.empty() || (goal==run.room && run.roomClear && !run.arena.rooms[run.room].secret);
    }
    void advanceTravel(Simulation &run,bool manual);
    static constexpr int Width=CanyonSurvey::Width, Height=CanyonSurvey::Height;
    // CSS lengths in physical pixels, shared by drawing and pointer input.
    static Rectangle shortcut(int width,int height,const Simulation &run) {
        // ffc1a9f #openAtlas measures 186 x 40 with Bar loaded. The right
        // and bottom insets are resolved to 1/64 of a CSS pixel.
        const float right=width-(width*26*64/1000)/64.f;
        const float y=height-(height*4*64/100)/64.f-40;
        float left=right-186;
        // On compact screens the original box can cover the end of the
        // health bar or Roughshod's drop button. Keep the right edge fixed.
        if(run.boss())left=std::max(left,width*.75f+6);
        const auto charm=expeditionHud::Trinket;
        if(run.heldTrinket && y<(charm.y+charm.height)*height/800+4)
            left=std::max(left,(charm.x+charm.width)*width/1280+6);
        return {left,y,right-left,40};
    }
    static Rectangle dodge(int width,int height) {
        return {.03f*width+25,.035f*height+30,std::clamp(.11f*width,85.f,170.f),10};
    }
    static Rectangle boss(int width,int height) {
        return {.25f*width,.94f*height-14,.5f*width,14};
    }
    // Roughshod's inventory sits under the fixed-height Dust Devils meter.
    // Keep at least the 1024 x 640 layout when the viewport gets smaller.
    static float inventoryScale(int width,int height) {
        return std::clamp(std::min(width/1280.f,height/800.f),.8f,1.5f);
    }
    static Vector2 stock(int width,int height) {
        const auto bar=dodge(width,height);
        return {std::round(width*.03f),std::round(bar.y+bar.height+10)};
    }
    static Rectangle active(int width,int height) {
        const auto at=stock(width,height);
        const float scale=inventoryScale(width,height);
        return {at.x,at.y+std::round(25*scale),std::round(248*scale),std::round(34*scale)};
    }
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
    // The CSS aspect ratio is a preferred size. A single line of text plus
    // both 2px borders can make the button taller, especially at 640x480.
    static constexpr int ShopPin=-1,ClosedMine=-2,OpenMine=-3,InsideMine=-4;
    static constexpr float SelectedScale=1.15f;
    static float pinRadius(int width,int height) {
        return width<=850 || height<=490 ? 10.f : std::clamp(width*22*64/1000,21*64,40*64)/128.f;
    }
    static float pinFont(int width) {return std::clamp(.015f*width,14.f,25.f);}
    static Vector2 pinRadii(int width,int height,int symbol) {
        const float x=pinRadius(width,height);
        if(symbol<0)return {x,x}; // Native shop and mine artwork has no text line.
        // Chrome on Windows lays out the triangle and dot in Arial Bold.
        // Check marks, stars and skulls use the taller Segoe UI Symbol
        // fallback. Use their 2048-unit metrics for the box only. The game
        // keeps its own glyphs and needs neither font installed.
        const float em=pinFont(width);
        const bool fallback=symbol!=0x25b2 && symbol!=0x2022;
        const float ascent=std::round(em*(fallback?2210:1854)/2048);
        const float descent=std::round(em*434/2048);
        const float leading=fallback?1.f:std::round(em*67/2048);
        return {x,std::max(x,(ascent+descent+leading+4)*.5f)};
    }
    static float pinClearance(int width,int height) {
        // Reserve room for the check mark even before a room is discovered.
        return pinRadii(width,height,0x2713).y;
    }
    static bool pinContains(Vector2 point,Vector2 center,Vector2 radii,bool selected) {
        const float x=(point.x-center.x)/radii.x,y=(point.y-center.y)/radii.y;
        return x*x+y*y <= (selected?SelectedScale*SelectedScale:1.f);
    }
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
    static int pinSymbol(const Simulation &run,int index,bool mines) {
        const bool here=location(run,mines)==index;
        const auto &site=run.arena.rooms[index];
        if(site.secret)return here?InsideMine:run.arena.roomRevealed(index)?OpenMine:ClosedMine;
        if(here)return 0x2726;
        if(cleared(run,index))return 0x2713;
        if(site.center.y>2.85f)return 0x25b2;
        if(site.kind==RoomKind::Power)return 0x2605;
        if(site.kind==RoomKind::Shop)return ShopPin;
        return site.kind==RoomKind::Boss?0x2620:0x2022;
    }
    // #valley's containing block and the percentage offsets of each button
    // resolve separately to CSS layout units before the button is centred.
    static Vector2 pinCenter(Vector2 pixel,int width,int height) {
        const int w=std::min(width*64,int(int64_t(height)*15988*64/10000));
        const int h=int(int64_t(w)*Height/Width);
        const auto axis=[](int screen,int extent,double unit){
            return float((screen*64-extent)/2+std::floor(unit*extent))/64;
        };
        return {axis(width,w,double(pixel.x)/Width),axis(height,h,double(pixel.y)/Height)};
    }
    struct Pin {
        int room;
        Vector2 anchor,center;
    };
    static std::vector<Pin> pins(const Arena &arena,int width,int height,bool mines) {
        const CanyonSurvey survey(arena);
        auto center=[&](Vector3 point){return pinCenter(survey.pixel(point),width,height);};
        std::vector<Pin> result;
        for(int i=0;i<arena.roomCount();++i) if(!arena.rooms[i].secret) {
            const auto p=center(arena.rooms[i].center);
            result.push_back({i,p,p});
        }
        // Only displace a mine symbol if it would block a regular room on a
        // small display. A leader ends at the exact projected cliff location.
        if(mines)for(int i:{arena.secretRoom,arena.superSecretRoom}) {
            if(auto spot=marker(arena,i,true)) {
                const auto p=center(*spot);
                auto q=p;
                const float space=2*pinClearance(width,height)+4;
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
    // The full-screen atlas uses CSS pixels for both hit testing and paint.
    // Keep the text column stable when Roughshod swaps objective or room names.
    struct Controls {
        Rectangle log{},location{},back{};
        float em=0,logEm=0,locationEm=0;
        float headingTop() const { return log.y+1+.7f*logEm; }
        float tasksTop() const { return headingTop()+(1.25f+.3f)*logEm; }
        float progressTop() const { return tasksTop()+(3*1.48f+.4f)*logEm; }
        float seedTop() const { return progressTop()+1+(.4f+1.48f)*logEm; }
        Rectangle exportMap() const {
            // Reserve the original arrow and label advances, letter spacing,
            // .55em horizontal padding and .44em vertical padding per side.
            const float size=.73f*logEm;
            return {log.x+1+logEm,seedTop()+(1.48f+.4f)*logEm,
                    (2.166f+1.1f)*size+5+2,(1.48f+.88f)*size+2};
        }
        Rectangle exportTerrain() const {
            auto r=exportMap();
            r.x+=r.width+.45f*logEm;
            r.width=(3.779f+1.1f)*.73f*logEm+9+2;
            return r;
        }
        Rectangle showCamp() const {
            auto r=exportMap();
            r.width=log.width-2*(logEm+1);
            return r;
        }
        Rectangle reveal() const {
            const auto r=exportMap();
            return {r.x,r.y+r.height+.7f*.76f*logEm,log.width-2*(logEm+1),1.48f*.76f*logEm};
        }
        Rectangle ride(bool developer=false) const {
            const float size=.86f*locationEm;
            const float w=(4.904f+1.4f)*size+22+2,h=(1.2f+1.04f)*size+2;
            // Stack both actions inside the existing card. Growing it can
            // cover a pin on small maps or shift the route preview.
            if(developer)return {location.x+location.width-locationEm-1-w,
                                 location.y+.06f*location.height,w,.45f*location.height};
            return {location.x+location.width-locationEm-1-w,location.y+(location.height-h)*.5f,w,h};
        }
        Rectangle teleport() const {
            const auto upper=ride(true);
            return {upper.x,location.y+.56f*location.height,upper.width,.38f*location.height};
        }
    };
    static Controls controls(const Arena &arena,int width,int height,bool mines=false) {
        Controls ui;
        const bool compact=width<=850 || height<=490,portrait=width<=height;
        ui.em=std::clamp(.0145f*width,15.f,24.f);
        const float log=ui.logEm=portrait?13.f:compact?12.f:ui.em;
        const float loc=ui.locationEm=compact?13.f:ui.em;
        // ffc1a9f index.html #log, #location, #backAtlas. Reserve the source
        // text advances in em plus the fixed letter spacing and border pixels.
        const float logWidth=(2+8.02f+1.09f)*log+20+2;
        ui.log={width*.985f-logWidth,height*(portrait?.01f:.02f),logWidth,0};
        const auto reveal=ui.reveal();
        ui.log.height=reveal.y+reveal.height+1+.7f*log-ui.log.y;
        const float locWidth=(3+1.1f*5.326f)*loc+10+2+ui.ride().width;
        const float locHeight=(1.4f+.77f*(1.2f+.28f)+1.1f*1.25f)*loc+2;
        ui.location={.02f*width,(portrait?.92f:.97f)*height-locHeight,locWidth,locHeight};
        const float backWidth=(3.899f+2)*.86f*ui.em+20+2,backHeight=(1.2f+1.4f)*.86f*ui.em+2;
        ui.back={.98f*width-backWidth,(portrait?.99f:.97f)*height-backHeight,backWidth,backHeight};

        const float pad=(pinClearance(width,height)+6)*SelectedScale+1;
        const auto markers=pins(arena,width,height,mines);
        const CanyonSurvey survey(arena);
        std::optional<Rectangle> bridge;
        if(survey.span) {
            // Reserve the entire crossing even before discovery, just like
            // public pins. The panel must not move when fog is lifted.
            const auto view=viewport(width,height);
            const auto a=survey.screen(survey.span->start,view),b=survey.screen(survey.span->end,view);
            const float edge=survey.scale*view.width/Width*CanyonSurvey::TrailRadius;
            bridge=Rectangle{std::min(a.x,b.x)-edge,std::min(a.y,b.y)-edge,
                             std::abs(a.x-b.x)+2*edge,std::abs(a.y-b.y)+2*edge};
        }
        auto free=[&](Rectangle r) {
            if(bridge && CheckCollisionRecs(r,*bridge))return false;
            return std::none_of(markers.begin(),markers.end(),[&](const Pin &p) {
                return CheckCollisionCircleRec(p.center,pad,r);
            });
        };
        // Most maps keep all three source anchors. A branch can occupy an
        // entire side on a compact screen. Try the adjoining edge as well.
        auto place=[&](Rectangle &r,Rectangle other,Rectangle last) {
            auto fits=[&](Rectangle q) {
                return !CheckCollisionRecs(q,other) && !CheckCollisionRecs(q,last) && free(q);
            };
            if(fits(r))return;
            auto next=r;
            float best=std::numeric_limits<float>::max();
            auto pick=[&](float x,float y) {
                const float distance=(r.x-x)*(r.x-x)+(r.y-y)*(r.y-y);
                if(distance<best && fits({x,y,r.width,r.height})) {
                    best=distance;
                    next={x,y,r.width,r.height};
                }
            };
            auto edges=[&](float dx,float dy) {
                const float farX=width-dx-r.width,farY=height-dy-r.height;
                pick(dx,r.y);pick(farX,r.y);
                pick(r.x,dy);pick(r.x,farY);
                for(float y=dy;y<=farY;y+=2) {
                    pick(dx,y);
                    pick(farX,y);
                }
                for(float x=dx;x<=farX;x+=2) {
                    pick(x,dy);
                    pick(x,farY);
                }
            };
            edges(std::min(r.x,width-r.x-r.width),std::min(r.y,height-r.y-r.height));
            // Seed 43 at 640 x 480 needs the last few pixels of the right
            // margin to leave the full white selection outline uncovered.
            if(!fits(next))edges(1,1);
            r=next;
        };
        place(ui.log,ui.location,ui.back);
        place(ui.location,ui.log,ui.back);
        place(ui.back,ui.log,ui.location);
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
        return reveal || room==markedCamp || seen(run,room);
    }
    static bool linkShown(const Simulation &run,const Passage &link) {
        return !link.secret && run.arena.roomShownOnMap(link.rooms[0]) &&
               run.arena.roomShownOnMap(link.rooms[1]) &&
               (seen(run,link.rooms[0]) || seen(run,link.rooms[1]));
    }
  private:
    enum class Search { Walk, Seen, Survey };
    // trail.js itinerary(): search in neighbour order. Only the drawing
    // may look past an encounter seal. Never cross a lock or a mine.
    static std::vector<int> itinerary(const Simulation &run,int goal,Search mode) {
        const auto &arena=run.arena;
        const bool walk=mode==Search::Walk;
        if (goal<0 || goal>=arena.roomCount() || (walk && !run.roomClear) || goal==run.room) return {};
        if(arena.rooms[run.room].secret || arena.rooms[goal].secret)return {};
        std::vector<int> parent(arena.rooms.size(),-1), pending{run.room};
        parent[size_t(run.room)]=-2;
        for (size_t cursor=0; cursor<pending.size(); ++cursor) {
            const int r=pending[cursor];
            for (int index : arena.rooms[size_t(r)].passages) {
                const auto &link=arena.passages.at(size_t(index));
                if (link.secret || link.locked || (walk && !link.open()) ||
                    (arena.isCanyonCrossing() && !CanyonCrossing::permits(index,r))) continue;
                const int next=link.rooms[link.rooms[0]==r ? 1 : 0];
                if (parent[size_t(next)]!=-1 || !arena.roomShownOnMap(next) ||
                    (mode!=Search::Survey && !seen(run,next)) || (walk && !cleared(run,next))) continue;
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

  public:
    // Game input and every leg of automatic walking use this entry point.
    static std::vector<int> route(const Simulation &run,int goal) {
        return itinerary(run,goal,Search::Walk);
    }

    struct Selection {
        std::vector<int> links;
        bool walkable;
        const char *status;
    };
    Selection inspect(const Simulation &run,bool mines) const {
        const auto &arena=run.arena;
        if(!visible(run,selected,mines))return {{},false,"NO EXPLORED ROUTE"};
        const auto &site=arena.rooms[selected];
        const bool current=selected==location(run,mines);
        if(site.secret)return {{},false,current?"INSIDE THE MINE":
            arena.roomRevealed(selected)?"OPEN / WALK IN":"SEALED / USE DYNAMITE"};

        // atlas.js select() reports the site independently of the ride
        // button. Prefer the actual walk when a shortcut is still unseen.
        auto links=route(run,selected);
        const bool walkable=canTravel(run,selected,links);
        if(current)return {{},walkable,"CURRENT LOCATION"};
        if(!walkable)links=itinerary(run,selected,reveal?Search::Survey:Search::Seen);
        if(links.empty())return {{},false,"NO EXPLORED ROUTE"};
        const char *status=cleared(run,selected)?"CLEARED":
            arena.isCanyonCrossing() && selected==CanyonCrossing::East?"ONE-WAY DESCENT":
            site.center.y>2.85f?"UPPER AMBUSH":
            site.kind==RoomKind::Boss?"BOSS ENCOUNTER":
            site.kind==RoomKind::Power?"TREASURE CACHE":
            site.kind==RoomKind::Shop?"TRADING POST":
            site.kind==RoomKind::Combat?"OUTLAW TERRITORY":"CLEARING";
        return {std::move(links),walkable,status};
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
