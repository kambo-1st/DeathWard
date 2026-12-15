#include "render/Renderer.hpp"
#include "render/CanyonMapInk.hpp"
#include <cmath>

namespace dw {
namespace {
constexpr Color Panel{13,32,33,245}, Gold{255,203,84,255}, Ink{24,30,28,255};
constexpr Color Teal{88,234,211,255}, Cream{255,244,216,255}, Here{255,191,55,255};
using Map=CanyonMap;
int labelFor(const Arena &arena,int index) {
    if(arena.isCanyonCrossing()&&!arena.isCanyonFloor()) return CanyonCrossing::labels[index];
    // Consecutive surface numbers never disclose a missing mine room.
    int label=1;
    for(int i=0;i<index;++i) label+=arena.roomShownOnMap(i);
    return label;
}
struct Legend {
    const char *role;
    Color color;
    std::string name;
};
Legend legend(const Arena &arena,int index) {
    const std::string number=std::to_string(labelFor(arena,index));
    const auto &r=arena.rooms[index];
    if(arena.isCanyonCrossing() && (!arena.isCanyonFloor() || index==CanyonCrossing::West || index==CanyonCrossing::East))
        return {index==0?"START":r.center.y>2.85f?"RIDGE":"",index==0?Gold:r.center.y>2.85f?Color{143,224,220,255}:Cream,
                CanyonCrossing::names[index]};
    if(arena.isCanyonFloor())
        if(const auto *rise=arena.canyon->basin()->crossing->rise(index))
            return {"RIDGE",{143,224,220,255},rise->name()};
    if(!index)return {"START",Gold,"ENTRANCE"};
    if(r.kind==RoomKind::Power)return {"CACHE",Gold,"TREASURE "+number};
    if(r.kind==RoomKind::Shop)return {"SHOP",{94,231,203,255},"TRADING POST"};
    if(r.kind==RoomKind::Boss)return {"BOSS",{255,115,91,255},"GUARDIAN"};
    return {"",{255,240,201,255},"CLEARING "+number};
}

// Carry dash phase through bends and passage boundaries. A sample in
// the middle of a dash is a join, not another pair of rounded ends.
template<class Project,class Stroke>
void eachDash(const std::vector<Vector3> &points,Project project,float scale,float on,float gap,Stroke stroke) {
    float phase=0;
    for(size_t i=1;i<points.size();++i) {
        const auto a=project(points[i-1]),b=project(points[i]);
        const float span=std::hypot(b.x-a.x,b.y-a.y)/scale;
        if(span<.0001f) continue;
        auto at=[&](float t){return Vector2{std::lerp(a.x,b.x,t/span),std::lerp(a.y,b.y,t/span)};};
        float cursor=0;
        while(cursor<span) {
            const bool drawing=phase<on;
            const float edge=drawing ? on : on+gap;
            const float length=std::min(span-cursor,edge-phase);
            if(drawing) {
                const bool end=phase+length>=on || (i+1==points.size() && cursor+length>=span);
                stroke(at(cursor),at(cursor+length),phase==0,end);
            }
            phase+=length;
            if(phase>=on+gap)phase=0;
            cursor+=length;
        }
    }
}

template<class Project>
void dashed(const std::vector<Vector3> &points,Project project,float scale,float width,
            Color color,float on,float gap) {
    eachDash(points,project,scale,on,gap,[&](Vector2 p,Vector2 q,bool start,bool end) {
        DrawLineEx(p,q,width,color);
        if(start)DrawCircleV(p,width*.5f,color);
        if(end)DrawCircleV(q,width*.5f,color);
    });
}

// ffc1a9f index.html #valley svg. Stroke widths and dash lengths are
// in the 1586 x 992 viewBox. The CSS filter is in display pixels.
class RouteInk : private canyonInk::Canvas {
  public:
    RouteInk(int width,int height):Canvas(width,height) {}
    template<class Project>
    Texture2D render(const std::vector<Vector3> &points,Project project,float scale) {
        constexpr Color cream{255,242,182,255};
        const float radius=2.5f*scale;
        auto cap=[&](Vector2 p) {
            fill(p,radius,radius,[&](float x,float y){return x*x+y*y<=radius*radius;});
        };
        Vector2 previous{};
        eachDash(points,project,scale,6,11,[&](Vector2 a,Vector2 b,bool start,bool end) {
            const float dx=b.x-a.x,dy=b.y-a.y,len=std::hypot(dx,dy);
            if(len<=1e-6f)return;
            const Vector2 direction{dx/len,dy/len};
            if(start)cap(a);
            else join(a,previous,direction,radius);
            line(a,b,2*radius,cream);
            if(end)cap(b);
            previous=direction;
        });
        paint(cream);
        auto pixels=withShadow(3,{55,25,16,255});
        return LoadTextureFromImage({pixels.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
    }
};

void drawPin(Vector2 p,float radius,bool selected,const Simulation &run,int index,bool mines) {
    const bool here=Map::location(run,mines)==index,cleared=Map::cleared(run,index);
    const auto &site=run.arena.rooms[index];
    const float scale=selected?1.15f:1.f,r=radius*scale;
    const auto fill=here?Here:!cleared && site.kind==RoomKind::Boss?Color{132,31,21,255}:Panel;
    const float unit=scale*std::clamp(.015f*GetScreenWidth(),14.f,25.f);
    auto point=[&](float x,float y){return Vector2{p.x+unit*x,p.y+unit*y};};
    for(float a=0;a<6;++a)DrawCircleV({p.x,p.y+3},r+a,{25,14,14,14});
    if(selected)DrawRing(p,r+4*scale,r+6*scale,0,360,64,WHITE);
    DrawCircleV(p,r,{255,223,167,255});
    DrawCircleV(p,r-2*scale,fill);
    auto star=[&](int n,float f,Color color) {
        auto vertex=[&](int j) {
            const float a=j*Pi/n,k=(j%2?f:1.f)*.445f;
            return point(k*std::sin(a),-k*std::cos(a));
        };
        for(int j=0;j<2*n;++j)DrawTriangle(p,vertex(j+1),vertex(j),color);
    };
    if(site.secret) {
        const auto color=here?Ink:run.arena.roomRevealed(index)?Teal:Cream;
        DrawRing(p,.22f*unit,.36f*unit,180,360,32,color);
        for(float side:{-1.f,1.f})
            DrawLineEx(point(side*.29f,0),point(side*.29f,.31f),unit*.14f,color);
    } else if(here)star(4,.36f,Ink);
    else if(cleared) {
        DrawLineEx(point(-.32f,0),point(-.08f,.24f),.135f*unit,Teal);
        DrawLineEx(point(-.15f,.25f),point(.34f,-.3f),.135f*unit,Teal);
    } else if(!index)star(4,.36f,Cream);
    else if(site.center.y>2.85f)DrawTriangle(point(0,-.39f),point(-.41f,.3f),point(.41f,.3f),Cream);
    else if(site.kind==RoomKind::Power)star(5,.43f,Gold);
    else if(site.kind==RoomKind::Shop) {
        DrawRing(p,.22f*unit,.36f*unit,0,360,28,Teal);
        DrawLineEx(point(0,-.13f),point(0,.13f),.12f*unit,Teal);
    } else if(site.kind==RoomKind::Boss) {
        DrawCircleV(point(0,-.14f),.29f*unit,Cream);
        for(float sign:{-1.f,1.f}) {
            DrawCircleV(point(sign*.12f,-.13f),.073f*unit,fill);
            DrawLineEx(point(-sign*.31f,.12f),point(sign*.31f,.39f),.07f*unit,Cream);
        }
    } else DrawCircleV(p,.175f*unit,Cream);
}
} // namespace

void Renderer::quickCanyonMap(const Simulation &run,bool mines) {
    using Sprite=canyonInk::Mini;
    const auto &arena=run.arena;
    const int w=GetScreenWidth(),h=GetScreenHeight();
    const auto box=Map::mini(w,h);
    // Snap the SVG origin only after layout. Both the viewBox and the
    // pointer target retain the fractional dimensions from Map::mini.
    const int left=int(std::round(box.x)),top=int(std::round(box.y));
    const int units=int(box.width*64);
    const int side=(units+63)/64;
    std::string key=std::to_string(units)+"/"+std::to_string(run.room)+"/";
    for(int i=0;i<arena.roomCount();++i)
        key+=char('0'+Map::seen(run,i)+2*Map::cleared(run,i)+4*arena.roomShownOnMap(i));
    if(mines)for(int i:{arena.secretRoom,arena.superSecretRoom})
        if(i>=0)key+=arena.roomRevealed(i)?'m':'?';
    if(!miniTexture_.id || miniTerrain_.lock()!=arena.canyon || key!=miniKey_) {
        Sprite sprite(side);
        sprite.draw(run,units/64.f,mines);
        const auto size=side+2*Sprite::Border;
        auto rgba=sprite.pixels();
        if(miniTexture_.id) UnloadTexture(miniTexture_);
        miniTexture_=LoadTextureFromImage({rgba.data(),size,size,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
        miniTerrain_=arena.canyon;
        miniKey_=std::move(key);
    }
    if(miniTexture_.id)DrawTexture(miniTexture_,left-Sprite::Border,top-Sprite::Border,WHITE);
}

Image Renderer::captureSurvey(const Game &game,int resolution,bool numbered) {
    const auto &arena=game.run->arena;
    const Map::Survey survey(arena);
    auto target=LoadRenderTexture(Map::Width*resolution,Map::Height*resolution);
    if (!IsRenderTextureValid(target)) return {};
    westernScene_.prepare(arena);
    westernScene_.setVisualStyle(game.visualStyle);
    westernScene_.setFireLights({});
    westernScene_.setPlayerOcclusion(survey.camera,survey.camera.target,false);
    // Dust Devils main.js surveyMap removes gameplay haze and culling,
    // moves the sun out, and fits the shadow camera to the whole survey.
    westernScene_.prepareLighting(survey.camera,{},Map::Width/survey.scale);
    BeginTextureMode(target);
    ClearBackground({16,30,33,255});
    BeginMode3D(survey.camera);
    westernScene_.draw(survey.camera.target);
    westernScene_.drawGlass();
    EndMode3D();
    if(numbered) {
        const float k=float(resolution);
        constexpr Color dark{16,35,38,255};
        auto project=[&](Vector3 p){auto q=survey.pixel(p);return Vector2{q.x*k,q.y*k};};
        // Draw the same 1586 x 992 key at 2x, independent of HUD/window size.
        for(int i=1;i<=128;++i) {
            float r=295.f+555.f*i/128;
            DrawRing({690*k,450*k},(r-555.f/128)*k,r*k,0,360,144,{36,12,16,canyonInk::byte(136.f*i/128)});
        }
        for(size_t i=0;i<arena.passages.size();++i) {
            const auto &link=arena.passages[i];
            if(link.secret || !arena.roomShownOnMap(link.rooms[0]) || !arena.roomShownOnMap(link.rooms[1]))continue;
            const auto &points=arena.canyon->trails.at(i);
            dashed(points,project,k,5*k,{87,39,10,136},2,7);
            dashed(points,project,k,2.6f*k,arena.isCanyonCrossing() && i==CanyonCrossing::Deck?Gold:Color{255,237,189,255},2,7);
        }
        DrawRectangle(1276*resolution,0,310*resolution,992*resolution,dark);
        DrawRectangle(1276*resolution,0,3*resolution,992*resolution,Gold);
        auto label=[&](const std::string &line,float x,float y,float size,Color color,float align=0.f,float maxWidth=300.f) {
            const float length=mainFont_.width(line.c_str(),size*k);
            if(length>maxWidth*k)size*=maxWidth*k/length;
            mainFont_.draw(line.c_str(),{x*k-align*mainFont_.width(line.c_str(),size*k),(y-size*.5f)*k},size*k,color);
        };
        label("ROUGHSHOD",1300,47,30,Gold);
        label("CANYON TRAILS   /   "+game.exhibition->seed,1301,85,19,Cream,0,266);
        int row=0;
        for(int i=0;i<arena.roomCount();++i) {
            if(!arena.roomShownOnMap(i))continue;
            const auto info=legend(arena,i);
            const auto number=std::to_string(labelFor(arena,i));
            auto badge=[&](Vector2 p,float radius) {
                DrawCircleV(p,(radius+1)*k,info.color);
                DrawCircleV(p,(radius-1)*k,dark);
                label(number,p.x/k,p.y/k+1,19,info.color,.5f,(radius-2)*1.8f);
            };
            const float y=129+41.f*row++;
            badge(project(arena.rooms[i].center),16);
            badge({1313*k,y*k},14);
            label(info.name,1338,y+1,18,Cream,0,163);
            label(info.role,1567,y+1,13,info.color,1,55);
        }
    }
    EndTextureMode();
    auto image=LoadImageFromTexture(target.texture);
    UnloadRenderTexture(target);
    if (image.data) ImageFlipVertical(&image);
    return image;
}

void Renderer::drawCanyonMap(const Game &game) {
    const auto &run=*game.run;
    const auto &map=game.canyonMap;
    const auto &arena=run.arena;
    const auto view=Map::viewport(GetScreenWidth(),GetScreenHeight());
    const bool mines=game.mineMapActive();
    const auto ui=Map::controls(arena,GetScreenWidth(),GetScreenHeight(),mines);
    const Map::Survey survey(arena);
    const Vector2 mouse=GetMousePosition();
    const auto hover=[&](Rectangle r){return CheckCollisionPointRec({mouse.x/sx_,mouse.y/sy_},r);};
    int cleared=0,total=0;
    std::string key=std::to_string(game.visualSettings.vegetation)+"/"+std::to_string(int(game.visualStyle))+
                    (game.visualSettings.groundDetail?"d":"p");
    const auto photoKey=key;
    for(int i=0;i<arena.roomCount();++i) {
        key+=map.visible(run,i)?'1':'0';
        if(!arena.roomShownOnMap(i)) continue;
        ++total;
        if(Map::cleared(run,i))++cleared;
    }
    key+=std::to_string(view.width);
    if(!surveyTexture_.id || surveyTerrain_.lock()!=arena.canyon || key!=surveyKey_) {
        surveyRoute_.links.clear();
        if(surveyTexture_.id)UnloadTexture(surveyTexture_);
        surveyTexture_={};
        if(surveyPhoto_.empty() || surveyTerrain_.lock()!=arena.canyon || photoKey!=surveyPhotoKey_) {
            auto image=captureSurvey(game,1,false);
            surveyPhoto_.clear();
            if(image.data) {
                ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
                const auto *pixels=static_cast<Color *>(image.data);
                surveyPhoto_.assign(pixels,pixels+Map::Width*Map::Height);
                UnloadImage(image);
                surveyPhotoKey_=photoKey;
            }
        }
        if(!surveyPhoto_.empty()) {
            auto rgba=surveyPhoto_;
            canyonInk::plate(rgba,canyonInk::fog(run,map),view.width/Map::Width);
            surveyTexture_=LoadTextureFromImage({rgba.data(),Map::Width,Map::Height,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
            SetTextureFilter(surveyTexture_,TEXTURE_FILTER_BILINEAR);
        }
        surveyTerrain_=arena.canyon;
        surveyKey_=key;
        surveyMessage_.clear();
    }
    if (game.shortDevelopment() && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && (hover(ui.exportMap())||hover(ui.exportTerrain()))) {
        const bool numbered=hover(ui.exportMap());
        const auto directory=game.campaign.path().parent_path()/"maps";
        std::error_code ec;
        std::filesystem::create_directories(directory,ec);
        auto image=captureSurvey(game,2,numbered);
        const auto stem=std::string(numbered?"canyon-map-":"canyon-terrain-")+game.exhibition->seed+
            (game.canyonExpedition()?"-floor-"+std::to_string(run.floor+1):"");
        auto file=directory/(stem+".png");
        for (int i=2; !ec && std::filesystem::exists(file,ec); ++i) file=directory/(stem+"-"+std::to_string(i)+".png");
        const bool ok=!ec && image.data && ExportImage(image,file.string().c_str());
        if (image.data) UnloadImage(image);
        surveyMessage_=ok ? "SAVED  "+file.filename().string() : "EXPORT FAILED";
    }
    ClearBackground({13,25,27,255});
    if(surveyTexture_.id) DrawTexturePro(surveyTexture_,{0,0,Map::Width,Map::Height},view,{},0,WHITE);
    const auto route=Map::route(run,map.selected);
    if(!route.empty()) {
        // A selection changes the route, never the underlying survey. Keep
        // only its bounding rectangle and invalidate on travel or resize.
        auto &layer=surveyRoute_;
        if(!layer.texture.id || layer.from!=run.room || layer.links!=route ||
           layer.width!=GetScreenWidth() || layer.height!=GetScreenHeight()) {
            const auto thread=Map::thread(run,route);
            const float scale=view.width/Map::Width;
            const int pad=int(std::ceil(scale*2.5f))+11;
            // Like #map, the browser snaps the positioned SVG's origin
            // while preserving its fractional viewBox scale.
            const Rectangle svg{std::round(view.x),std::round(view.y),view.width,view.height};
            auto project=[&](Vector3 p){return survey.screen(p,svg);};
            auto lo=project(thread.front()),hi=lo;
            for(auto p:thread) {
                const auto q=project(p);
                lo={std::min(lo.x,q.x),std::min(lo.y,q.y)};
                hi={std::max(hi.x,q.x),std::max(hi.y,q.y)};
            }
            if(layer.texture.id)UnloadTexture(layer.texture);
            layer.x=int(std::floor(lo.x))-pad;
            layer.y=int(std::floor(lo.y))-pad;
            layer.from=run.room;
            layer.links=route;
            layer.width=GetScreenWidth();
            layer.height=GetScreenHeight();
            RouteInk ink(int(std::ceil(hi.x))+pad-layer.x,int(std::ceil(hi.y))+pad-layer.y);
            layer.texture=ink.render(thread,[&](Vector3 p) {
                auto q=project(p);
                return Vector2{q.x-layer.x,q.y-layer.y};
            },scale);
        }
        if(layer.texture.id)DrawTexture(layer.texture,layer.x,layer.y,WHITE);
    }
    const float radius=Map::pinRadius(GetScreenWidth(),GetScreenHeight());
    for(const auto &pin:Map::pins(arena,GetScreenWidth(),GetScreenHeight(),mines)) {
        if(!map.visible(run,pin.room,mines))continue;
        if(pin.center.x!=pin.anchor.x || pin.center.y!=pin.anchor.y) {
            DrawLineEx(pin.anchor,pin.center,2,Cream);
            DrawCircleV(pin.anchor,3,Cream);
        }
        drawPin(pin.center,radius,map.selected==pin.room || CheckCollisionPointCircle(mouse,pin.center,radius),
                run,pin.room,mines);
    }
    auto box=[&](Rectangle r,Color fill) {
        const Rectangle rect{r.x*sx_,r.y*sy_,r.width*sx_,r.height*sy_};
        DrawRectangleRec({rect.x,rect.y+3,rect.width,rect.height},{25,14,14,85});
        DrawRectangleRec(rect,fill);
        DrawRectangleLinesEx(rect,1,{230,185,104,153});
    };
    auto control=[&](Rectangle r,const std::string &name,bool enabled=true,bool primary=false,Color color=Cream) {
        const bool active=enabled && (hover(r)||primary);
        box(r,active?Here:Panel);
        text(name,r.x+10,r.y+(r.height-15)*.5f,15,active?Ink:enabled?color:Color{147,150,137,255},r.width-20);
    };
    const float x=ui.log.x,y=ui.log.y;
    box(ui.log,Panel);
    text("CANYON TRAILS",x+17,y+15,21,Gold,205);
    const Color sand{229,201,146,255};
    const auto floor="FLOOR "+std::to_string(run.floor+1)+" / "+std::to_string(run.expedition.floorCount);
    text((game.canyonExpedition()?floor+"    #":"LAYOUT  #")+game.exhibition->seed,x+17,y+182,12,sand,203);
    int line=0;
    auto task=[&](const std::string &title,bool complete) {
        const float cy=y+49+line++*27;
        const Vector2 p{(x+24)*sx_,(cy+7)*sy_};
        if(complete) {
            DrawLineEx({p.x-5*sx_,p.y},{p.x-1*sx_,p.y+4*sy_},2*sx_,Teal);
            DrawLineEx({p.x-2*sx_,p.y+4*sy_},{p.x+5*sx_,p.y-5*sy_},2*sx_,Teal);
        } else DrawPolyLinesEx(p,4,6*sx_,0,1.3f*sx_,Cream);
        text(title,x+40,cy,15,complete?Teal:Cream,182);
    };
    if(arena.isCanyonCrossing()) {
        task("Clear the bridge",Map::cleared(run,CanyonCrossing::West)&&Map::cleared(run,CanyonCrossing::East));
        if(arena.isCanyonFloor()) {
            bool found=false;
            for(int i=0;i<arena.roomCount();++i) if(arena.rooms[i].kind==RoomKind::Power) found|=Map::seen(run,i);
            task("Find the treasure",found);
            task("Defeat the guardian",run.bossKilled);
        } else {
            task("Climb the west side",Map::seen(run,CanyonCrossing::West));
            task("Reach the east side",Map::seen(run,CanyonCrossing::East));
        }
    } else task("Explore the canyon",Map::seen(run,1));
    DrawRectangleRec({(x+17)*sx_,(y+130)*sy_,204*sx_,1},{255,255,255,68});
    text(surveyMessage_.empty()?std::to_string(cleared)+" / "+std::to_string(total)+" CLEARED":surveyMessage_,
         x+17,y+147,17,sand,204);
    control(ui.back,"RETURN   [M]");
    if(game.shortDevelopment()) {
        control(ui.exportMap(),"SAVE MAP",true,false,Gold);
        control(ui.exportTerrain(),"SAVE TERRAIN",true,false,Gold);
        const auto reveal=ui.reveal();
        const Rectangle check{reveal.x*sx_,(reveal.y+7)*sy_,14*sx_,14*sy_};
        DrawRectangleRec(check,map.reveal?Here:Cream);
        if(map.reveal) {
            DrawLineEx({check.x+2*sx_,check.y+7*sy_},{check.x+6*sx_,check.y+11*sy_},2*sx_,Ink);
            DrawLineEx({check.x+5*sx_,check.y+11*sy_},{check.x+12*sx_,check.y+3*sy_},2*sx_,Ink);
        }
        text("DEV  /  REVEAL MAP",reveal.x+23,reveal.y+7,14,hover(reveal)?Here:sand,180);
    } else {
        text(std::string(run.arena.profile.name),x+17,y+218,16,Gold,203);
        text("SELECT A CLEARED ROOM",x+17,y+248,12,sand,203);
    }
    box(ui.location,Panel);
    const bool current=map.selected==Map::location(run,mines);
    const bool known=map.visible(run,map.selected,mines);
    const bool mine=known && arena.rooms[map.selected].secret;
    const std::string status=mine?(current?"INSIDE THE MINE":arena.roomRevealed(map.selected)?"OPEN / WALK IN":"SEALED / USE DYNAMITE"):
                             !run.roomClear?"TRAVEL LOCKED":current?"CURRENT LOCATION":
                             route.empty()?"NO EXPLORED ROUTE":"CLEARED";
    text(status,ui.location.x+15,ui.location.y+13,13,Gold,205);
    const auto name=mine?"OLD MINE":known?legend(arena,map.selected).name:"UNDISCOVERED";
    text(name,ui.location.x+15,ui.location.y+40,20,Cream,205);
    control(ui.ride(),mine?"ON FOOT":run.roomClear?"TRAVEL HERE":"IN COMBAT",!route.empty(),true);
}
}

