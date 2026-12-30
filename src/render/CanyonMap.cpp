#include "world/plateau/Surface.hpp"
#include "render/Renderer.hpp"
#include "render/CanyonMapInk.hpp"
#include "render/ShaderPlatform.hpp"
#include <cmath>

namespace dw {
namespace {
constexpr Color Panel{13,32,33,245}, Gold{255,203,84,255}, Ink{24,30,28,255};
constexpr Color Teal{88,234,211,255}, Cream{255,244,216,255}, Here{255,191,55,255};
using Map=CanyonMap;
// At 6–12 px the shared font's trilinear mip levels blur the two sides
// of a narrow letter together. Integrate the original glyph over one
// screen pixel instead. Keep the HUD and menu font sampler unchanged.
constexpr auto MapLettering=R"GLSL(#version 330
in vec2 fragTexCoord;
in vec4 fragColor;
uniform sampler2D texture0;
out vec4 finalColor;
void main() {
    vec2 pixel=fwidth(fragTexCoord);
    float ink=0.0;
    for (int y=0;y<4;++y) for (int x=0;x<4;++x) {
        vec2 uv=fragTexCoord+(vec2(x,y)-1.5)*pixel*0.25;
        ink+=textureLod(texture0,uv,0.0).a;
    }
    float coverage=clamp((ink/16.0-0.5)*1.18+0.5,0.0,1.0);
    finalColor=vec4(fragColor.rgb,fragColor.a*coverage);
}
)GLSL";
// #landscape paints into a pixel-aligned box. The SVG and pins keep
// their own fractional scale and the exported survey stays full size.
Rectangle landscapeBox(Rectangle view) {
    const float x=std::round(view.x),y=std::round(view.y);
    return {x,y,std::round(view.x+view.width)-x,std::round(view.y+view.height)-y};
}

Texture2D landscapeTexture(std::vector<Color> &plate,Rectangle view) {
    int w=Map::Width,h=Map::Height;
    // At less than half size the browser filters the next image level.
    // Average each opaque 2x2 block in place on the disposable plate.
    if(view.width<w*.5f) {
        static_assert(Map::Width%2==0 && Map::Height%2==0);
        for(int y=0;y<h;y+=2)for(int x=0;x<w;x+=2) {
            const Color *p=&plate[y*w+x];
            auto mean=[&](unsigned char Color::*c) {
                return static_cast<unsigned char>((p[0].*c+p[1].*c+p[w].*c+p[w+1].*c+2)/4);
            };
            plate[(y/2)*(w/2)+x/2]={mean(&Color::r),mean(&Color::g),mean(&Color::b),255};
        }
        w/=2;
        h/=2;
    }
    return LoadTextureFromImage({plate.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
}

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
struct KeyEntry {
    Vector2 pin,index;
    Legend info;
    std::string number;
};
Legend legend(const Arena &arena,int index) {
    const std::string number=std::to_string(labelFor(arena,index));
    const auto &r=arena.rooms[index];
    if(r.story>=StoryRoom::SignalCamp)return {"CLUE",Gold,storyRoomName(r.story)};
    if(arena.isCanyonCrossing() && (!arena.isCanyonFloor() || index==CanyonCrossing::West || index==CanyonCrossing::East))
        return {index==0?"START":r.center.y>2.85f?"RIDGE":"",index==0?Gold:r.center.y>2.85f?Color{143,224,220,255}:Cream,
                CanyonCrossing::names[index]};
    if(arena.isCanyonFloor())
        if(const auto *rise=arena.canyon->basin()->crossing->rise(index))
            return {"RIDGE",{143,224,220,255},rise->name()};
    if(!index)return {"START",Gold,"ENTRANCE"};
    if(r.story!=StoryRoom::None)return {"CLUE",Gold,storyRoomName(r.story)};
    if(arena.isCanyonFloor() && arena.roomCount()==5 && index==4)return {"CLUE",Gold,"SURVEY CAMP"};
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
    Vector2 previous{};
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
                const auto p=at(cursor),q=at(cursor+length);
                const float dx=q.x-p.x,dy=q.y-p.y,len=std::hypot(dx,dy);
                if(len>1e-6f) {
                    const Vector2 direction{dx/len,dy/len};
                    stroke(p,q,direction,previous,phase==0,end);
                    previous=direction;
                }
            }
            phase+=length;
            if(phase>=on+gap)phase=0;
            cursor+=length;
        }
    }
}

// index.html #valley lays out the containing block in CSS pixels before
// fitting the 1586 x 992 SVG. Keep the fractional inset from xMidYMid meet.
Rectangle routeView(int width,int height) {
    auto css=[](double px) {return std::floor(px*64)/64;};
    const double w=css(std::min(double(width),height*1.5988));
    const double h=css(w*Map::Height/Map::Width);
    const double scale=std::min(w/Map::Width,h/Map::Height);
    const double x=std::round((width-w)*.5)+(w-scale*Map::Width)*.5;
    const double y=std::round((height-h)*.5)+(h-scale*Map::Height)*.5;
    return {float(x),float(y),float(scale*Map::Width),float(scale*Map::Height)};
}

class SelectedTrail : private canyonInk::SvgInk {
  public:
    SelectedTrail(int width,int height):SvgInk(width,height) {}
    // index.html #valley svg. Stroke and dash lengths use the 1586 x 992
    // viewBox. The CSS filter uses display pixels.
    template<class Project>
    Texture2D render(const std::vector<Vector3> &points,Project project,float scale,Rectangle valley) {
        constexpr Color cream{255,242,182,255};
        const float radius=2.5f*scale;
        eachDash(points,project,scale,6,11,[&](Vector2 a,Vector2 b,Vector2 dir,Vector2,bool start,bool end) {
            if(start)cap(a,{-dir.x,-dir.y},radius,cream);
            dash(a,b,dir,radius,cream);
            if(end) {
                finish(cream);
                cap(b,dir,radius,cream);
            }
        });
        finish(cream);
        auto pixels=withShadow(3,{55,25,16,255});
        for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
            auto &p=pixels[y*w+x];
            if(!p.a)continue;
            const float u=(x+.5f-valley.x)/valley.width,v=(y+.5f-valley.y)/valley.height;
            if(u>=0 && u<=1 && v>=0 && v<=1)p=canyonInk::ValleyShade(u,v).apply(p);
        }
        return LoadTextureFromImage({pixels.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
    }
};

// The numbered export uses the separate canvas strokes from atlas.js.
class RouteInk : private canyonInk::Canvas {
    template<class Project>
    void stroke(const std::vector<Vector3> &points,Project project,float scale,float width,
                Color ink,float on,float gap) {
        const float radius=width*.5f*scale;
        auto cap=[&](Vector2 p) {
            fill(p,radius,radius,[&](float x,float y){return x*x+y*y<=radius*radius;});
        };
        eachDash(points,project,scale,on,gap,[&](Vector2 a,Vector2 b,Vector2 dir,Vector2 prev,bool start,bool end) {
            if(start)cap(a);
            else join(a,prev,dir,radius);
            line(a,b,2*radius,ink);
            if(end)cap(b);
        });
        paint(ink);
    }
  public:
    RouteInk(int width,int height):Canvas(width,height) {}
    // atlas.js drawKey at ffc1a9f. Canvas interpolates both colour and
    // opacity between the two circles and extends the final stop outward.
    template<class Project>
    Texture2D key(const Arena &arena,Project project,float scale,int border,
                  const std::vector<KeyEntry> &entries) {
        for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
            const float dx=(x+.5f)/scale-690,dy=(y+.5f)/scale-450;
            const float t=std::clamp((std::sqrt(dx*dx+dy*dy)-295)/555,0.f,1.f);
            rgba[y*w+x]={canyonInk::byte(45-9*t),canyonInk::byte(16-4*t),
                         canyonInk::byte(16*t),canyonInk::byte(136*t)};
        }
        using C=CanyonCrossing;
        const auto &trails=arena.canyon->trails;
        auto mark=[&](const std::vector<Vector3> &points,bool trestle=false) {
            stroke(points,project,scale,5,{87,39,10,136},2,7);
            stroke(points,project,scale,2.6f,trestle?Gold:Color{255,237,189,255},2,7);
        };
        for(size_t i=0;i<arena.passages.size();++i) {
            const auto &link=arena.passages[i];
            if(link.secret || !arena.roomShownOnMap(link.rooms[0]) || !arena.roomShownOnMap(link.rooms[1]))continue;
            if(arena.isCanyonCrossing() && (i==C::Stairs || i==C::Chute || i==C::Deck))continue;
            const auto* routes=highRoutes::get(arena);
            mark(trails.at(i),routes&&routes->link(int(i)));
        }
        if(arena.isCanyonCrossing()) {
            const auto &branches=arena.canyon->basin()->crossing->branches;
            // The four-room crossing fixture has no shared road approach.
            if(branches[0].empty())mark({trails[C::Stairs].rbegin(),trails[C::Stairs].rend()});
            else mark(branches[0]);
            mark(branches[1].empty()?trails[C::Chute]:branches[1]);
            mark({arena.rooms[C::West].center,arena.rooms[C::East].center},true);
        }
        constexpr Color dark{16,35,38,255};
        auto badge=[&](Vector2 p,float radius,Color colour) {
            circle(p,(radius+1)*scale,colour);
            circle(p,(radius-1)*scale,dark);
        };
        for(const auto &row:entries)badge(row.pin,16,row.info.color);
        for(int y=0;y<h;++y) {
            auto *start=rgba.data()+y*w+border;
            auto *edge=start+int(3*scale);
            std::fill(start,edge,Gold);
            std::fill(edge,rgba.data()+(y+1)*w,dark);
        }
        for(const auto &row:entries)badge(row.index,14,row.info.color);
        return LoadTextureFromImage({rgba.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
    }
};

// Dust Devils atlas.js symbols, using the existing Roughshod DejaVu Sans
// glyphs. Shops and mine mouths keep their native symbols and visibility.
constexpr int Symbols[]={0x2726,0x2713,0x25b2,0x2605,0x2620,0x2022};
constexpr int GlyphSize=256;
constexpr int Margin=16;

class AtlasInk : private canyonInk::Canvas {
    void shadow(float scale) {
        canyonInk::Mask mask(rgba.size());
        for(size_t i=0;i<mask.size();++i)mask[i]=rgba[i].a;
        // CSS box-shadow: 0 3px 8px #190e0e55, scaled with the button.
        canyonInk::blur(mask,w,h,4*scale);
        const int offset=int(std::round(3*scale))*w;
        for(int i=0;i<w*h;++i)
            rgba[i]={25,14,14,i>=offset?canyonInk::byte(mask[i-offset]/3.f):static_cast<unsigned char>(0)};
    }
    Texture2D texture() {
        return LoadTextureFromImage({rgba.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8});
    }
    void glyph(Vector2 center,float em,const Image &image,Color color) {
        // LoadFontData uses ascent minus descent for pixel height. The CSS
        // font uses the em square, 2048 units to 2384 units for this face.
        const float k=em*(2384.f/2048)/GlyphSize;
        const float rx=.5f*k*image.width,ry=.5f*k*image.height;
        const auto *pixels=static_cast<const unsigned char *>(image.data);
        fill(center,rx,ry,[=](float x,float y) {
            const int i=int(std::floor((x+rx)/k)),j=int(std::floor((y+ry)/k));
            return i>=0 && i<image.width && j>=0 && j<image.height && pixels[j*image.width+i]>=128;
        });
        paint(color);
    }
  public:
    explicit AtlasInk(int side):Canvas(side,side) {}
    Texture2D panel(bool primary) {
        const float half=w*.5f,edge=half-Margin;
        auto rect=[&](Color color,bool border=false) {
            fill({half,half},edge,edge,[=](float x,float y) {
                const float dx=std::max(0.f,std::abs(x)-(edge-3)),dy=std::max(0.f,std::abs(y)-(edge-3));
                const float rr=dx*dx+dy*dy;
                return rr<=9 && (!border || rr>=4);
            });
            paint(color);
        };
        rect(WHITE);
        shadow(1);
        rect(primary?Here:Panel);
        rect({230,185,104,153},true);
        return texture();
    }
    Texture2D badge(Vector2 p,Vector2 radii,bool selected,float em,int symbol,const GlyphInfo *glyphs) {
        const float scale=selected?Map::SelectedScale:1.f;
        // The CSS box paints between pixel-snapped edges before the
        // translate(-50%, -50%) transform. Keep the fractional translation.
        auto extent=[&](float &v,float radius) {
            const float size=std::round(v+2*radius)-std::round(v);
            v+=scale*(std::round(v)-v+size*.5f-radius);
            return size*scale*.5f;
        };
        const float rx=extent(p.x,radii.x),ry=extent(p.y,radii.y);
        auto oval=[&](float edge,Color tint,bool border=false) {
            const float a=rx+edge*scale,b=ry+edge*scale;
            fill(p,a,b,[=](float x,float y) {
                auto inside=[&](float w,float h){return x*x/(w*w)+y*y/(h*h)<=1;};
                return inside(a,b) && !(border && inside(a-2*scale,b-2*scale));
            });
            paint(tint);
        };
        const bool here=symbol==0x2726 || symbol==Map::InsideMine;
        const Color color=here?Ink:symbol==0x2713 || symbol==Map::ShopPin || symbol==Map::OpenMine?Teal:
                          symbol==0x2605?Gold:Cream;
        const Color face=here?Here:symbol==0x2620?Color{132,31,21,255}:Panel;
        oval(0,WHITE);
        shadow(scale);
        if(selected)oval(6,WHITE,true);
        oval(0,face);
        oval(0,{255,223,167,255},true);
        const float unit=em*scale;
        if(symbol<0) {
            fill(p,.36f*unit,.36f*unit,[&](float x,float y) {
                x/=unit;y/=unit;
                if(symbol==Map::ShopPin)return std::abs(std::hypot(x,y)-.29f)<=.07f || (std::abs(y)<.13f && std::abs(x)<.06f);
                return y<0 ? std::abs(std::hypot(x,y)-.29f)<=.07f :
                             std::abs(std::abs(x)-.29f)<=.07f && y<.31f;
            });
            paint(color);
        } else if(glyphs) {
            for(auto i=0u;i<std::size(Symbols);++i)
                if(Symbols[i]==symbol)glyph(p,unit,glyphs[i].image,color);
        } else circle(p,.16f*unit,color);
        return texture();
    }
};
} // namespace

void Renderer::AtlasStyle::unload() {
    if(glyphs)UnloadFontData(glyphs,int(std::size(Symbols)));
    glyphs=nullptr;
    if(IsWindowReady()) {
        for(auto &b:badges)if(b.texture.id)UnloadTexture(b.texture);
        for(auto &t:panels)if(t.id)UnloadTexture(t);
        if(lettering.id && lettering.id!=rlGetShaderIdDefault())UnloadShader(lettering);
    }
    lettering={};
    badges.clear();
    panels={};
}

void Renderer::AtlasStyle::box(Rectangle r,bool primary,bool enabled) {
    // Stretch only the straight edges. Preserve the 3px corners and the
    // shadow at native resolution on every panel and control.
    constexpr int size=80,edge=Margin+17;
    auto &tile=panels[primary];
    if(!tile.id)tile=AtlasInk(size).panel(primary);
    const Rectangle dest{std::round(r.x)-Margin,std::round(r.y)-Margin,
                         std::round(r.width)+2*Margin,std::round(r.height)+2*Margin};
    DrawTextureNPatch(tile,{{0,0,size,size},edge,edge,edge,edge,NPATCH_NINE_PATCH},dest,{},0,
                      enabled?WHITE:Fade(WHITE,.6f));
}

void Renderer::AtlasStyle::pin(Vector2 p,Vector2 radii,bool selected,int index,int symbol) {
    const float em=Map::pinFont(GetScreenWidth());
    if(index>=int(badges.size()))badges.resize(index+1);
    auto &b=badges[index];
    const int half=int(std::ceil((radii.y+Margin)*Map::SelectedScale));
    const int x=int(std::floor(p.x))-half,y=int(std::floor(p.y))-half;
    if(!b.texture.id || b.x!=p.x || b.y!=p.y || b.rx!=radii.x || b.ry!=radii.y || b.em!=em ||
       b.symbol!=symbol || b.selected!=selected) {
        if(!glyphs) {
            int bytes=0;
            auto data=LoadFileData((sourceAssetDirectory()/"ui/body.ttf").string().c_str(),&bytes);
            if(data) {
                auto codes=std::to_array(Symbols);
                glyphs=LoadFontData(data,bytes,GlyphSize,codes.data(),int(codes.size()),FONT_DEFAULT);
                UnloadFileData(data);
            }
        }
        if(b.texture.id)UnloadTexture(b.texture);
        b={AtlasInk(2*half).badge({p.x-x,p.y-y},radii,selected,em,symbol,glyphs),p.x,p.y,radii.x,radii.y,em,symbol,selected};
    }
    DrawTexture(b.texture,x,y,WHITE);
}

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
    Texture2D overlay{};
    if(numbered) {
        const float k=float(resolution);
        const int edge=survey.keyLeft;
        const int column=Map::Width-edge;
        const bool stacked=edge>Map::Survey::KeyLeft;
        auto project=[&](Vector3 p){auto q=survey.pixel(p);return Vector2{q.x*k,q.y*k};};
        std::vector<KeyEntry> entries;
        for(int i=0;i<arena.roomCount();++i) {
            if(!arena.roomShownOnMap(i))continue;
            Vector2 index{(stacked?edge+28:1313)*k,(129+41.f*entries.size())*k};
            entries.push_back({project(arena.rooms[i].center),index,legend(arena,i),std::to_string(labelFor(arena,i))});
        }
        // Draw the same 1586 x 992 key at 2x, independent of HUD/window size.
        overlay=RouteInk(target.texture.width,target.texture.height).key(arena,project,k,edge*resolution,entries);
        if(!overlay.id) {
            EndTextureMode();
            UnloadRenderTexture(target);
            return {};
        }
        DrawTexture(overlay,0,0,WHITE);
        auto label=[&](const std::string &line,float x,float y,float size,Color color,float align=0.f,float maxWidth=300.f) {
            const float length=mainFont_.width(line.c_str(),size*k);
            if(length>maxWidth*k)size*=maxWidth*k/length;
            mainFont_.draw(line.c_str(),{x*k-align*mainFont_.width(line.c_str(),size*k),(y-size*.5f)*k},size*k,color);
        };
        label("ROUGHSHOD",edge+24,47,30,Gold,0,column-44);
        label("CANYON TRAILS   /   "+game.exhibition->seed,edge+25,85,19,Cream,0,column-44);
        for(const auto &[pin,index,info,number]:entries) {
            auto badge=[&](Vector2 p,float radius) {
                // The source's 20px Bar numerals measure 14px high.
                // MainFont takes cap height directly. Fit the bottom
                // corners inside the ring including its +1 baseline shift.
                constexpr float cap=14,offset=1,dy=cap*.5f+offset;
                const float safe=radius-2.5f;
                const float width=2*std::sqrt(safe*safe-dy*dy);
                label(number,p.x/k,p.y/k+offset,cap,info.color,.5f,width);
            };
            const float y=index.y/k;
            badge(pin,16);
            badge(index,14);
            if(stacked) {
                label(info.name,edge+50,y-7,18,Cream,0,column-60);
                label(info.role,edge+50,y+10,13,info.color,0,column-60);
            } else {
                label(info.name,1338,y+1,18,Cream,0,163);
                label(info.role,1567,y+1,13,info.color,1,55);
            }
        }
    }
    EndTextureMode();
    if(overlay.id)UnloadTexture(overlay);
    auto image=LoadImageFromTexture(target.texture);
    UnloadRenderTexture(target);
    if(image.data) {
        ImageFlipVertical(&image);
        // main.js surveyMap(true) copies an opaque WebGL canvas. The GL
        // target already contains the blended colours. Do not apply glass
        // and trail alpha a second time in a PNG viewer. Keep the 1x
        // interactive survey's existing coverage for fog compositing.
        if(resolution==2) {
            ImageFormat(&image,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
            auto *pixels=static_cast<Color *>(image.data);
            for(int i=0;i<image.width*image.height;++i)pixels[i].a=255;
        }
    }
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
    const auto hover=[&](Rectangle r){return CheckCollisionPointRec(mouse,r);};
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
    // A one-pixel resize can change the grid phase even at the same scale.
    key+="/"+std::to_string(GetScreenWidth())+"/"+std::to_string(GetScreenHeight());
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
            canyonInk::plate(rgba,canyonInk::fog(run,map),view);
            surveyTexture_=landscapeTexture(rgba,view);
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
        surveyMessage_=ok ? (numbered?"MAP SAVED":"TERRAIN SAVED") : "EXPORT FAILED";
    }
    ClearBackground({13,25,27,255});
    if(surveyTexture_.id)
        DrawTexturePro(surveyTexture_,{0,0,float(surveyTexture_.width),float(surveyTexture_.height)},
                       landscapeBox(view),{},0,WHITE);
    const auto selection=map.inspect(run,mines);
    const auto &route=selection.links;
    if(!route.empty()) {
        // A selection changes the route, never the underlying survey. Keep
        // only its bounding rectangle and invalidate on travel or resize.
        auto &layer=surveyRoute_;
        if(!layer.texture.id || layer.from!=run.room || layer.links!=route ||
           layer.width!=GetScreenWidth() || layer.height!=GetScreenHeight()) {
            const auto thread=Map::thread(run,route);
            const auto svg=routeView(GetScreenWidth(),GetScreenHeight());
            const float scale=svg.width/Map::Width;
            const int pad=int(std::ceil(scale*2.5f))+11;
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
            SelectedTrail ink(int(std::ceil(hi.x))+pad-layer.x,int(std::ceil(hi.y))+pad-layer.y);
            layer.texture=ink.render(thread,[&](Vector3 p) {
                auto q=project(p);
                return Vector2{q.x-layer.x,q.y-layer.y};
            },scale,{view.x-layer.x,view.y-layer.y,view.width,view.height});
        }
        if(layer.texture.id)DrawTexture(layer.texture,layer.x,layer.y,WHITE);
    }
    const int camp=game.surveyCampTarget();
    const int clue=game.signalJourney()?run.storyRoomIndex():-1;
    const bool debugCamp=camp>=0&&map.markedCamp==camp;
    const int marked=debugCamp?camp:!run.storySeen()?clue:-1;
    const auto ink=debugCamp?Teal:Gold;
    const auto pins=Map::pins(arena,GetScreenWidth(),GetScreenHeight(),mines);
    for(const auto &pin:pins) {
        // The public lead is ink only. Keep hidden pins out of hit testing and travel.
        const bool visible=map.visible(run,pin.room,mines);
        if(!visible&&pin.room!=marked)continue;
        if(visible&&(pin.center.x!=pin.anchor.x || pin.center.y!=pin.anchor.y)) {
            DrawLineEx(pin.anchor,pin.center,2,Cream);
            DrawCircleV(pin.anchor,3,Cream);
        }
        const int symbol=Map::pinSymbol(run,pin.room,mines);
        const auto radii=Map::pinRadii(GetScreenWidth(),GetScreenHeight(),symbol);
        const bool active=map.selected==pin.room || Map::pinContains(mouse,pin.center,radii,false);
        if(visible)atlasStyle_.pin(pin.center,radii,active,pin.room,symbol);
        if(pin.room==marked) {
            const float radius=std::max(radii.x,radii.y)*Map::SelectedScale+5;
            DrawRing(pin.center,radius-3,radius+4,0,360,48,Ink);
            DrawRing(pin.center,radius-1,radius+2,0,360,48,ink);
        }
    }
    // Keep Roughshod lettering, measured in physical cap heights. Compute
    // the same line boxes and pointer targets at wide and compact sizes.
    struct Label { std::string text; Vector2 position; float cap; Color color; };
    std::vector<Label> labels;
    labels.reserve(14);
    auto label=[&](const std::string &name,Rectangle bounds,float cap,Color color,bool center=false) {
        auto value=displayText(name);
        const float width=mainFont_.width(value.c_str(),cap);
        if(width>bounds.width)cap*=bounds.width/width;
        const float dx=center?(bounds.width-std::min(width,bounds.width))*.5f:0;
        labels.push_back({std::move(value),{std::round(bounds.x+dx),std::round(bounds.y+(bounds.height-cap)*.5f)},cap,color});
    };
    auto control=[&](Rectangle r,const std::string &name,float cap,bool enabled=true,bool primary=false,Color color=Cream) {
        const bool active=enabled && (hover(r)||primary);
        atlasStyle_.box(r,active,enabled);
        const float pad=cap*.6f;
        label(name,{r.x+pad,r.y,r.width-2*pad,r.height},cap,active?Ink:enabled?color:Fade(color,.6f),true);
    };

    if(marked>=0) {
        const float gap=Map::pinClearance(GetScreenWidth(),GetScreenHeight())*Map::SelectedScale+10;
        const float em=ui.logEm;
        for(const auto &pin:pins)if(pin.room==marked) {
            const auto p=pin.center;
            for(Vector2 direction:{Vector2{0,-1},{0,1},{1,0},{-1,0}}) {
                Rectangle tag{p.x-4*em+direction.x*(gap+4*em),p.y-.8f*em+direction.y*(gap+.8f*em),8*em,1.6f*em};
                if(tag.x<1 || tag.y<1 || tag.x+tag.width>GetScreenWidth() || tag.y+tag.height>GetScreenHeight() ||
                   CheckCollisionRecs(tag,ui.log)||CheckCollisionRecs(tag,ui.back)||CheckCollisionRecs(tag,ui.location))continue;
                if(std::any_of(pins.begin(),pins.end(),[&](const auto &other) {
                    return other.room!=marked && CheckCollisionCircleRec(other.center,gap,tag);
                }))continue;
                atlasStyle_.box(tag);
                label(storyRoomName(arena.rooms[marked].story),tag,.76f*em,ink,true);
                break;
            }
        }
    }
    atlasStyle_.box(ui.log);
    const float em=ui.logEm,x=ui.log.x+em+1,w=ui.log.width-2*(em+1),lineHeight=1.48f*em;
    label("CANYON TRAILS",{x,ui.headingTop(),w,1.25f*em},em,Gold);
    const Color sand{229,201,146,255};
    const auto floor="FLOOR "+std::to_string(run.floor+1)+" / "+std::to_string(run.expedition.floorCount);
    label((game.canyonExpedition()?floor+"    #":"LAYOUT  #")+game.exhibition->seed,
          {x,ui.seedTop(),w,lineHeight},.62f*em,sand);
    int line=0;
    auto task=[&](const std::string &title,bool complete) {
        const float cy=ui.tasksTop()+line++*lineHeight;
        const Vector2 p{x+.37f*em,cy+.5f*lineHeight};
        if(complete) {
            DrawLineEx({p.x-.28f*em,p.y},{p.x-.06f*em,p.y+.22f*em},.1f*em,Teal);
            DrawLineEx({p.x-.11f*em,p.y+.22f*em},{p.x+.28f*em,p.y-.26f*em},.1f*em,Teal);
        } else DrawPolyLinesEx(p,4,.32f*em,0,std::max(1.f,.075f*em),Cream);
        const float indent=1.07f*em;
        label(title,{x+indent,cy,w-indent,lineHeight},.8f*em,complete?Teal:Cream);
    };
    if(run.surveyTutorial) {
        task("Reach the survey camp",Map::seen(run,run.finalRoom()));
        task("Recover the records",run.surveyRecovered);
        task("Return to Fort Mercy",run.finished);
    } else if(arena.isCanyonCrossing()) {
        task(game.signalJourney()?"Bridge (optional)":"Clear the bridge",Map::cleared(run,CanyonCrossing::West)&&Map::cleared(run,CanyonCrossing::East));
        if(arena.isCanyonFloor()) {
            bool found=false;
            for(int i=0;i<arena.roomCount();++i) if(arena.rooms[i].kind==RoomKind::Power) found|=Map::seen(run,i);
            if(clue>=0)task(storyRoomName(arena.rooms[clue].story),run.storySeen());
            else if(run.storyRoomIndex()>=0)task("Examine the evidence",run.storySeen());
            else task(game.signalJourney()?"Treasure (optional)":"Find the treasure",found);
            task("Defeat the guardian",run.bossKilled);
        } else {
            task("Climb the west side",Map::seen(run,CanyonCrossing::West));
            task("Reach the east side",Map::seen(run,CanyonCrossing::East));
        }
    } else task("Explore the canyon",Map::seen(run,1));
    DrawRectangleRec({x,ui.progressTop(),w,1},{255,255,255,68});
    label(surveyMessage_.empty()?std::to_string(cleared)+" / "+std::to_string(total)+" CLEARED":surveyMessage_,
          {x,ui.progressTop()+1+.4f*em,w,lineHeight},.81f*em,sand);
    control(ui.back,"RETURN   [M]",.68f*ui.em);
    const auto reveal=ui.reveal();
    if(game.shortDevelopment()) {
        control(ui.exportMap(),"\xe2\x86\x93 MAP",.59f*em,true,false,Gold);
        control(ui.exportTerrain(),"\xe2\x86\x93 TERRAIN",.59f*em,true,false,Gold);
    } else if(camp<0) {
        label(run.surveyTutorial?"The Lost Survey":std::string(run.arena.profile.name),{x,ui.exportMap().y,w,ui.exportMap().height},.84f*em,Gold);
    }
    const bool tools=game.mapToolsEnabled();
    if(tools) {
        auto checkbox=[&](Rectangle row,const char *title,bool on) {
            const Rectangle check{row.x,row.y+(row.height-13)*.5f,13,13};
            DrawRectangleRec(check,on?Here:Cream);
            if(on) {
                DrawLineEx({check.x+2,check.y+6},{check.x+5,check.y+10},2,Ink);
                DrawLineEx({check.x+4,check.y+10},{check.x+11,check.y+2},2,Ink);
            }
            const float inset=13+.45f*.76f*em;
            label(title,{row.x+inset,row.y,row.width-inset,row.height},.64f*em,hover(row)?Here:sand);
        };
        if(camp>=0)checkbox(ui.showCamp(),game.run->expedition.account==WitnessAccount::Eleanor?"SHOW CAMP":"SHOW SURVEY CAMP",map.markedCamp==camp);
        checkbox(reveal,"DEV  /  REVEAL MAP",map.reveal);
    } else {
        label("SELECT A CLEARED ROOM",reveal,.64f*em,sand);
    }
    atlasStyle_.box(ui.location);
    const bool known=map.visible(run,map.selected,mines);
    const bool mine=known && arena.rooms[map.selected].secret;
    const auto name=mine?"OLD MINE":known&&map.selected==camp?(game.run->expedition.account==WitnessAccount::Eleanor?"CAMP":"SURVEY CAMP"):known?legend(arena,map.selected).name:"UNDISCOVERED";
    const float loc=ui.locationEm,left=ui.location.x+1+loc,top=ui.location.y+1+.7f*loc;
    const float column=ui.ride().x-left-loc;
    label(selection.status,{left,top,column,.77f*1.2f*loc},.64f*loc,Gold);
    label(name,{left,top+.77f*1.48f*loc,column,1.1f*1.25f*loc},.97f*loc,Cream);
    control(ui.ride(tools),mine?"ON FOOT":!run.roomClear?"IN COMBAT":
            !selection.walkable && !route.empty()?"PREVIEW ONLY":"TRAVEL HERE",.71f*loc,selection.walkable,true);
    if(tools)control(ui.teleport(),map.landingBlocked?"NO SAFE LANDING":"TELEPORT  [T]",
                     .62f*loc,game.canTeleportOnMap(),false,Gold);

    // One batch after all panels. If the shader is unavailable, the same
    // positions and control bounds still work with the normal font.
    auto &shader=atlasStyle_.lettering;
    if(!shader.id)shader=loadWorldShader(nullptr,MapLettering);
    const bool ready=shader.id && shader.id!=rlGetShaderIdDefault();
    if(ready)BeginShaderMode(shader);
    for(const auto &item:labels)
        mainFont_.draw(item.text.c_str(),item.position,item.cap,item.color);
    if(ready)EndShaderMode();
}
}
