#pragma once
#include "core/CanyonMap.hpp"
#include <cmath>

namespace dw::canyonInk {
// SVG drop shadows and canvas blur use three area passes. The middle
// two-tap offset is reversed on even windows so the blur stays centred.
using Mask=std::vector<unsigned char>;
inline void blur(Mask &values,int w,int h,float sigma) {
    const int d=std::max(1,int(std::floor(sigma*3*std::sqrt(2*Pi)/4+.5f)));
    Mask scratch(values.size());
    auto axis=[&](const Mask &src,Mask &dest,int width,int height,int before,int after) {
        const int size=before+after+1;
        for(int y=0;y<height;++y) {
            const auto *line=src.data()+y*width;
            int sum=0;
            for(int i=0;i<after && i<width;++i)sum+=line[i];
            for(int x=0;x<width;++x) {
                if(x+after<width)sum+=line[x+after];
                if(x>before)sum-=line[x-before-1];
                dest[x*height+y]=static_cast<unsigned char>((sum+size/2)/size);
            }
        }
    };
    for(int i=0;i<3;++i) {
        const int left=d/2-(d%2==0 && i==1),right=d/2-(d%2==0 && i==0);
        axis(values,scratch,w,h,left,right);
        axis(scratch,values,h,w,left,right);
    }
}

inline unsigned char byte(float x) {return static_cast<unsigned char>(std::clamp(x+.5f,0.f,255.f));}

// atlas.js revealTerrain(). Stroke the projected centreline with round
// caps and joins before blurring the union of revealed rooms and trails.
inline Mask fog(const Simulation &run,const CanyonMap &map) {
    constexpr int w=CanyonMap::Width,h=CanyonMap::Height;
    const auto &arena=run.arena;
    bool complete=true;
    for(int i=0;i<arena.roomCount();++i)
        if(arena.roomShownOnMap(i)) complete &= map.visible(run,i);
    if(complete)return Mask(w*h,255);
    const CanyonSurvey survey(arena);
    const float s=survey.scale;
    Mask mask(w*h);
    auto stamp=[&](Vector2 a,Vector2 b,float rx,float ry) {
        const int left=std::max(0,int(std::min(a.x,b.x)-rx-1)),right=std::min(w-1,int(std::max(a.x,b.x)+rx+1));
        const int top=std::max(0,int(std::min(a.y,b.y)-ry-1)),bottom=std::min(h-1,int(std::max(a.y,b.y)+ry+1));
        const float dx=b.x-a.x,dy=b.y-a.y,len2=dx*dx+dy*dy;
        for(int y=top;y<=bottom;++y)for(int x=left;x<=right;++x) {
            auto &ink=mask[y*w+x];
            if(ink==255)continue;
            const float u=x+.5f-a.x,v=y+.5f-a.y;
            const float t=len2>0?std::clamp((dx*u+dy*v)/len2,0.f,1.f):0.f;
            const float px=(u-dx*t)/rx,py=(v-dy*t)/ry;
            const float edge=(1-std::sqrt(px*px+py*py))*std::min(rx,ry);
            ink=std::max(ink,byte((edge+.5f)*255));
        }
    };
    for(int i=0;i<arena.roomCount();++i) if(map.visible(run,i)) {
        const auto center=arena.rooms[i].center;
        const auto p=survey.pixel(center);
        stamp(p,p,(center.y>2.85f?9:13)*s,(center.y>2.85f?6:8)*s);
    }
    for(size_t i=0;i<arena.passages.size();++i) {
        const auto &t=arena.passages[i];
        if(t.secret || !map.visible(run,t.rooms[0]) || !map.visible(run,t.rooms[1]))continue;
        const auto &points=arena.canyon->trails.at(i);
        for(size_t j=1;j<points.size();++j)
            stamp(survey.pixel(points[j-1]),survey.pixel(points[j]),3.5f*s,3.5f*s);
    }
    blur(mask,w,h,s*1.25f);
    return mask;
}

// index.html #valley, #landscape and #valley:after. Work on a copy of the
// survey so a developer reveal, closing the map or exporting cannot bake
// the fog, route, vignette or controls into the next survey.
inline void plate(std::vector<Color> &pixels,const Mask &mask,float scale) {
    constexpr int w=CanyonMap::Width,h=CanyonMap::Height;
    Mask halo=mask;
    blur(halo,w,h,5/scale);
    const auto radial=[](float u,float v,float center) {
        const float x=u-center,y=v-center;
        return std::sqrt((x*x+y*y)*.5f)/(1-center);
    };
    for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
        const int i=y*w+x;
        const float u=(x+.5f)/w,v=(y+.5f)/h;
        const float g=std::min(1.f,radial(u,v,.45f)/.78f);
        const float gridX=std::abs(std::remainder(u-.475f,.05f))*w*scale;
        const float gridY=std::abs(std::remainder(v-.46f,.08f))*h*scale;
        const float grid=(gridX<.5f || gridY<.5f)?13/255.f:0.f;
        const float alpha=mask[i]/255.f,glow=halo[i]*(170.f/(255*255));
        const float d=radial(u,v,.46f);
        const float a=std::clamp((d-.42f)/.37f,0.f,1.f)*85/255.f;
        const float b=std::clamp((d-.79f)/.21f,0.f,1.f);
        const auto p=pixels[i];
        const float luma=p.r*.213f+p.g*.715f+p.b*.072f;
        const auto channel=[&](float c,float inner,float outer,float line,float gold,float edge,float corner) {
            const float backdrop=std::lerp(std::lerp(inner,outer,g),line,grid);
            const float filtered=std::clamp((c*1.16f-luma*.16f-127.5f)*1.06f+127.5f,0.f,255.f);
            const float color=std::lerp(std::lerp(backdrop,gold,glow),filtered,alpha);
            return byte(std::lerp(std::lerp(color,edge,a),std::lerp(color,corner,163/255.f),b));
        };
        pixels[i]={channel(p.r,50,16,255,247,57,25),channel(p.g,65,30,216,189,26,14),
                   channel(p.b,64,33,153,101,22,16),255};
    }
}

// Rasterize only when discovery, state, layout or pixel size changes. The
// native canvas retains transparent margins for the CSS filter outside the SVG.
class Mini {
    static constexpr int Samples=8;
    const int stride;
    std::vector<Color> samples;
    template<class Inside>
    void fill(Vector2 origin,float dx,float dy,Color color,Inside inside) {
        int left=std::max(0,int((origin.x-dx)*Samples)), right=std::min(stride,int((origin.x+dx)*Samples)+1);
        int top=std::max(0,int((origin.y-dy)*Samples)),bottom=std::min(stride,int((origin.y+dy)*Samples)+1);
        for(int y=top;y<bottom;++y)for(int x=left;x<right;++x) {
            const float u=(x+.5f)/Samples-origin.x,v=(y+.5f)/Samples-origin.y;
            if(inside(u,v)) samples[size_t(y*stride+x)]=color;
        }
    }
    void circle(Vector2 p,float r,Color color) {
        fill(p,r,r,color,[=](float x,float y){return x*x+y*y<=r*r;});
    }
    void triangle(Vector2 p,float scale,float stroke,Color color) {
        // M0 -6 L5 4 H-5 Z, with a centred one-unit miter stroke.
        const float base=(4+stroke)*scale,tip=(-6-std::sqrt(5.f)*stroke)*scale;
        fill(p,7*scale,8*scale,color,[=](float x,float y){return y<=base && y>=tip+2*std::abs(x);});
    }
    void line(Vector2 from,Vector2 to,float width,Color color) {
        const float x=to.x-from.x,y=to.y-from.y,len=std::hypot(x,y);
        if(len<=1e-6f)return;
        // The small SVG uses butt caps, unlike the big survey route.
        fill({(from.x+to.x)*.5f,(from.y+to.y)*.5f},(std::abs(x)+width)*.5f,
             (std::abs(y)+width)*.5f,color,[=](float u,float v){
            return std::abs(x*v-y*u)<=width*len*.5f && std::abs(x*u+y*v)<=len*len*.5f;
        });
    }
  public:
    static constexpr int Border=8;
    explicit Mini(int size):stride((size+2*Border)*Samples),samples(size_t(stride*stride)) {}
    // ffc1a9f main.js mapView(). Project the public endpoints at their true
    // coordinates. An isolated mine cannot stretch or reveal the surface map.
    void draw(const Simulation &run,float side,bool mines=false) {
        using Map=CanyonMap;
        const auto &arena=run.arena;
        std::vector<bool> shown(arena.rooms.size());
        for(const auto &link:arena.passages)
            if(Map::linkShown(run,link))for(int r:link.rooms)shown[size_t(r)]=true;
        if(mines)for(int i:{arena.secretRoom,arena.superSecretRoom})
            if(Map::marker(arena,i,true))shown[size_t(i)]=true;
        const int here=Map::location(run,mines);
        auto project=[](Vector3 p){return Vector2{(p.x-p.z)*.707f,(p.x+p.z)*.49f};};
        Vector2 lo{1e8f,1e8f},hi{-1e8f,-1e8f};
        for(size_t i=0;i<shown.size();++i) if(shown[i]) {
            const auto p=project(*Map::marker(arena,int(i),mines));
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y)};
        }
        const float scale=side/std::max({94.f,hi.x-lo.x+28,hi.y-lo.y+28});
        auto pixel=[&](Vector2 p) {
            return Vector2{Border+side*.5f+(p.x-(lo.x+hi.x)*.5f)*scale,
                           Border+side*.5f+(p.y-(lo.y+hi.y)*.5f)*scale};
        };
        for(size_t i=0;i<arena.passages.size();++i) {
            if(!Map::linkShown(run,arena.passages[i]))continue;
            const auto &points=arena.canyon->trails.at(i);
            float offset=0;
            for(size_t j=1;j<points.size();++j) {
                const auto a=project(points[j-1]),b=project(points[j]);
                const float length=std::hypot(b.x-a.x,b.y-a.y);
                if(length<.00001f)continue;
                auto at=[&](float t){return pixel({std::lerp(a.x,b.x,t/length),std::lerp(a.y,b.y,t/length)});};
                // Split in viewBox coordinates so dash phase survives bends.
                for(float start=-offset;start<length;start+=5.f) {
                    const float u=std::max(0.f,start),v=std::min(length,start+3);
                    if(v>u)line(at(u),at(v),2.5f*scale,{255,226,173,255});
                }
                offset=std::fmod(offset+length,5.f);
            }
        }
        constexpr Color ink{69,37,27,255},teal{73,234,218,255},gold{255,205,85,255};
        for(int i=0;i<arena.roomCount();++i)if(shown[size_t(i)]) {
            const auto &room=arena.rooms[size_t(i)];
            const auto p=pixel(project(*Map::marker(arena,i,mines)));
            if(room.secret) {
                // Compact arch at the physical mouth. The detached room and
                // its non-walkable link never participate in the viewBox.
                const bool open=arena.roomRevealed(i);
                const Color tint=i==here?gold:open?teal:Color{255,235,193,255};
                const float s=std::max(.7f,scale);
                circle(p,4.2f*s,ink);
                circle(p,3.35f*s,tint);
                circle(p,1.8f*s,ink);
                line(p,{p.x,p.y+3.1f*s},3.6f*s,ink);
                continue;
            }
            const bool upper=room.center.y>2.85f;
            const auto color=i==here?gold:Map::cleared(run,i)?teal:upper?Color{255,243,201,255}:
                             room.kind==RoomKind::Boss?Color{255,74,38,255}:Color{255,235,193,255};
            if(upper) {
                triangle(p,scale,.5f,ink);
                triangle(p,scale,-.5f,color);
            } else {
                float radius=i==here?5.5f:3.5f;
                circle(p,(radius+.5f)*scale,ink);
                circle(p,(radius-.5f)*scale,color);
            }
        }
        using C=CanyonCrossing;
        if(!arena.isCanyonCrossing()||!Map::linkShown(run,arena.passages[C::Road]))return;
        const Color bridge=Map::cleared(run,C::West)&&Map::cleared(run,C::East)?teal:Color{255,197,84,255};
        auto at=[&](float x,float y) {
            const float c=std::cos(35*DEG2RAD),s=std::sin(35*DEG2RAD);
            return pixel({x*c-y*s,x*s+y*c});
        };
        for(int k:{-1,1}) {
            line(at(-6,k*2),at(6,k*2),2*scale,bridge);
            line(at(k*4,-4),at(k*4,4),2*scale,bridge);
        }
    }
    std::vector<Color> pixels() const {
        constexpr int count=Samples*Samples;
        const int size=stride/Samples;
        std::vector<Color> rgba(size_t(size*size));
        Mask alpha(rgba.size());
        for(int y=0;y<size;++y)for(int x=0;x<size;++x) {
            unsigned r=0,g=0,b=0,a=0;
            for(int v=0;v<Samples;++v)for(int u=0;u<Samples;++u) {
                auto p=samples[(y*Samples+v)*stride+x*Samples+u];
                if(p.a) {r+=p.r;g+=p.g;b+=p.b;++a;}
            }
            if(!a)continue;
            auto i=y*size+x;
            alpha[i]=byte(255.f*a/count);
            rgba[i]={byte(float(r)/a),byte(float(g)/a),byte(float(b)/a),alpha[i]};
        }
        blur(alpha,size,size,2);
        for(int i=size;i<size*size;++i) {
            auto &p=rgba[i];
            const float shadow=alpha[i-size]*(1-p.a/255.f);
            const float a=p.a+shadow;
            if(a>0) p={byte((p.r*p.a+32*shadow)/a),byte((p.g*p.a+9*shadow)/a),
                       byte((p.b*p.a+4*shadow)/a),byte(a)};
        }
        return rgba;
    }
};
} // namespace dw::canyonInk
