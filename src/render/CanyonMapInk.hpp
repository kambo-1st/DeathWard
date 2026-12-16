#pragma once
#include "core/CanyonMap.hpp"
#include <array>
#include <cmath>
#include <optional>
#include <bit>

namespace dw::canyonInk {
// The three boxes form a single kernel on each axis. Round only after
// the third sum so faint coverage survives until the final division.
using Mask=std::vector<unsigned char>;
inline void blur(Mask &values,int w,int h,float sigma) {
    const int d=std::max(1,int(std::floor(sigma*3*std::sqrt(2*Pi)/4+.5f)));
    if(d==1)return;
    const int last=2*(d/2)+1;
    const int reach=d-1+last/2;
    const int64_t area=int64_t(d)*d*last;
    Mask scratch(values.size());
    std::vector<int64_t> first(std::max(w,h)+d-1),second(first.size()+d-1);
    auto axis=[&](const Mask &src,Mask &dest,int width,int height) {
        // Zero beyond the original canvas. Keep the two intermediate
        // tails, which still contribute to the final pixels near a bank.
        auto slide=[](const auto *line,int length,int size,auto emit) {
            int64_t sum=0;
            for(int x=0;x<length+size-1;++x) {
                if(x<length)sum+=line[x];
                if(x>=size)sum-=line[x-size];
                emit(x,sum);
            }
        };
        for(int y=0;y<height;++y) {
            slide(src.data()+y*width,width,d,[&](int x,int64_t sum){first[x]=sum;});
            slide(first.data(),width+d-1,d,[&](int x,int64_t sum){second[x]=sum;});
            slide(second.data(),width+2*(d-1),last,[&](int x,int64_t sum){
                if(x>=reach && x<reach+width)
                    dest[(x-reach)*height+y]=static_cast<unsigned char>((sum+area/2)/area);
            });
        }
    };
    axis(values,scratch,w,h);
    axis(scratch,values,h,w);
}

inline unsigned char byte(float x) {return static_cast<unsigned char>(std::clamp(x+.5f,0.f,255.f));}

// Canvas scan conversion snaps horizontal stroke edges to quarter rows.
// End caps and oblique strokes use the round distance coverage below.
inline unsigned char horizontalCoverage(float centre,float radius,int row) {
    const float top=std::floor((centre-radius)*4+.5f);
    const float bottom=std::floor((centre+radius)*4+.5f);
    const float coverage=std::min(bottom,4.f*(row+1))-std::max(top,4.f*row);
    return byte(coverage*64);
}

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
            if(dy==0 && dx!=0 && u*(u-dx)<=0) {
                ink=std::max(ink,horizontalCoverage(a.y,ry,y));
                continue;
            }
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
    const float radius=CanyonSurvey::TrailRadius*s;
    auto trail=[&](Vector3 a,Vector3 b){stamp(survey.pixel(a),survey.pixel(b),radius,radius);};
    for(size_t i=0;i<arena.passages.size();++i) {
        const auto &t=arena.passages[i];
        if(t.secret || !map.visible(run,t.rooms[0]) || !map.visible(run,t.rooms[1]))continue;
        const auto &points=arena.canyon->trails.at(i);
        for(size_t j=1;j<points.size();++j)
            trail(points[j-1],points[j]);
    }
    // The local path to the sandbar has one discovery owner. Use the same
    // round caps and blur as public trails without unlocking another room.
    if(const auto &span=survey.span;span && map.visible(run,span->room)) {
        trail(arena.rooms[span->room].center,span->approach);
        trail(span->start,span->end);
    }
    blur(mask,w,h,s*1.25f);
    return mask;
}

// #valley repeats a one-CSS-pixel line at the start of each centered tile.
// The background tiles span the snapped rectangle. Measure how much of
// each survey texel the line covers before the GPU scales the map to fit.
template<int N>
inline auto gridLines(float origin,float extent,float fraction) {
    std::array<float,N> alpha{};
    const float span=std::round(origin+extent)-std::round(origin);
    const float step=std::floor(span*fraction*64)/64;
    if(step<=0 || extent<=0)return alpha;
    const float start=extent-(span+step)*.5f;
    const float scale=extent/N;
    for(int i=0;i<N;++i) {
        const float u=std::remainder((i+.5f)*scale-start,step);
        const float overlap=std::min(1.f,u+.5f*scale)-std::max(0.f,u-.5f*scale);
        alpha[i]=std::clamp(overlap/scale,0.f,1.f)*(13/255.f);
    }
    return alpha;
}

// CSS radial-gradient(ellipse at ...). Both axes use the farthest corner.
inline float valleyRadius(float u,float v,float center) {
    const float x=u-center,y=v-center;
    return std::sqrt((x*x+y*y)*.5f)/(1-center);
}

// #valley:after covers the photograph and the selected SVG route, below
// the pins. Applying this same affine colour transform to both layers
// before blending preserves the route's alpha and the cached photograph.
struct ValleyShade {
    float edge,corner;
    ValleyShade(float u,float v) {
        const float d=valleyRadius(u,v,.46f);
        edge=std::clamp((d-.42f)/.37f,0.f,1.f)*85/255.f;
        corner=std::clamp((d-.79f)/.21f,0.f,1.f);
    }
    unsigned char channel(float color,float middle,float outer) const {
        return byte(std::lerp(std::lerp(color,middle,edge),std::lerp(color,outer,163/255.f),corner));
    }
    Color apply(Color p) const {
        return {channel(p.r,57,25),channel(p.g,26,14),channel(p.b,22,16),p.a};
    }
};

// index.html #valley, #landscape and #valley:after. Work on a copy of the
// survey so a developer reveal, closing the map or exporting cannot bake
// the fog, route, vignette or controls into the next survey.
inline void plate(std::vector<Color> &pixels,Mask mask,Rectangle view) {
    constexpr int w=CanyonMap::Width,h=CanyonMap::Height;
    // atlas.js composites the photograph into the blurred mask using
    // source-in. Its translucent pixels affect the drop shadow as well.
    for(size_t i=0;i<mask.size();++i)
        mask[i]=static_cast<unsigned char>((mask[i]*pixels[i].a+127)/255);
    Mask halo=mask;
    blur(halo,w,h,5*w/view.width);
    const auto columns=gridLines<w>(view.x,view.width,.05f);
    const auto rows=gridLines<h>(view.y,view.height,.08f);
    for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
        const int i=y*w+x;
        const float u=(x+.5f)/w,v=(y+.5f)/h;
        const float g=std::min(1.f,valleyRadius(u,v,.45f)/.78f);
        const float grid=columns[x]+rows[y]*(1-columns[x]);
        const float alpha=mask[i]/255.f,glow=halo[i]*(170.f/(255*255));
        const ValleyShade shade(u,v);
        const auto p=pixels[i];
        const float luma=p.r*.213f+p.g*.715f+p.b*.072f;
        const auto channel=[&](float c,float inner,float outer,float line,float gold,float edge,float corner) {
            const float backdrop=std::lerp(std::lerp(inner,outer,g),line,grid);
            const float filtered=std::clamp((c*1.16f-luma*.16f-127.5f)*1.06f+127.5f,0.f,255.f);
            const float color=std::lerp(std::lerp(backdrop,gold,glow),filtered,alpha);
            return shade.channel(color,edge,corner);
        };
        pixels[i]={channel(p.r,50,16,255,247,57,25),channel(p.g,65,30,216,189,26,14),
                   channel(p.b,64,33,153,101,22,16),255};
    }
}

// The numbered export and the HTML pin symbols use continuous coverage.
class Canvas {
  protected:
    // One bit per subpixel. Union the pieces of one SVG path, then blend
    // its coverage once. The fill and stroke are separate paint operations.
    static constexpr int Samples=8;
    static_assert(Samples*Samples<=64);
    const int w,h;
    std::vector<uint64_t> samples;
    std::vector<Color> rgba;
    std::vector<int> touched;
    Canvas(int width,int height):w(width),h(height),samples(w*h),rgba(w*h) {}

    void blend(int i,Color ink,float src) {
        const auto back=rgba[i];
        const float old=(1-src)*(back.a/255.f);
        const float alpha=src+old;
        if(!alpha)return;
        auto shade=[&](unsigned char a,unsigned char b){return byte((a*src+b*old)/alpha);};
        rgba[i]={shade(ink.r,back.r),shade(ink.g,back.g),shade(ink.b,back.b),byte(alpha*255)};
    }
    void paint(Color ink) {
        for(int i:touched) {
            blend(i,ink,float(std::popcount(samples[i]))/(Samples*Samples)*(ink.a/255.f));
            samples[i]=0;
        }
        touched.clear();
    }
    template<class Inside>
    void fill(Vector2 origin,float dx,float dy,Inside inside) {
        int left=std::max(0,int((origin.x-dx)*Samples)), right=std::min(w*Samples,int((origin.x+dx)*Samples)+1);
        int top=std::max(0,int((origin.y-dy)*Samples)),bottom=std::min(h*Samples,int((origin.y+dy)*Samples)+1);
        for(int y=top;y<bottom;++y)for(int x=left;x<right;++x) {
            const float u=(x+.5f)/Samples-origin.x,v=(y+.5f)/Samples-origin.y;
            if(!inside(u,v))continue;
            const int pixel=(y/Samples)*w+x/Samples;
            auto &bits=samples[pixel];
            if(!bits)touched.push_back(pixel);
            bits|=uint64_t(1)<<((y%Samples)*Samples+x%Samples);
        }
    }
    // Sample SVG straight edges on the browser raster grid. Quantize the
    // final outline in device space, never the projected trail or dash phase.
    template<size_t N>
    static auto contour(std::array<Vector2,N> points) {
        for(auto &p:points) {
            p.x=std::round(p.x*64)/64;
            p.y=std::round(p.y*4)/4;
        }
        return [points](float x,float y) {
            bool inside=false;
            for(size_t i=0,j=N-1;i<N;j=i++) {
                const auto a=points[j],b=points[i];
                if((y<a.y)!=(y<b.y) && x<a.x+(y-a.y)*(b.x-a.x)/(b.y-a.y))
                    inside=!inside;
            }
            return inside;
        };
    }
    void circle(Vector2 p,float r,Color color) {
        fill(p,r,r,[=](float x,float y){return x*x+y*y<=r*r;});
        paint(color);
    }
    // Below one screen pixel, the SVG's antialiased hairline covers two
    // adjacent rows (columns for a steep segment). Weight the endpoint
    // pixels by the length inside each column to preserve the dash gaps.
    void hairline(Vector2 a,Vector2 b,float width,Color color) {
        const bool steep=std::abs(a.y-b.y)>std::abs(a.x-b.x);
        if(steep){std::swap(a.x,a.y);std::swap(b.x,b.y);}
        if(b.x<a.x)std::swap(a,b);
        if(b.x<=a.x)return;
        const float slope=(b.y-a.y)/(b.x-a.x);
        for(int x=int(std::floor(a.x)); x<b.x; ++x) {
            const float lo=std::max(a.x,float(x)),hi=std::min(b.x,float(x+1));
            const float center=a.y+slope*(x+.5f-a.x)-.5f;
            const int y=int(std::floor(center));
            const float fraction=center-y;
            const float weight=width*(hi-lo);
            for(int j:{0,1}) {
                const int row=y+j;
                if(row<0 || row>=(steep?w:h) || x<0 || x>=(steep?h:w))continue;
                blend(steep?x*w+row:row*w+x,color,weight*(j?fraction:1-fraction));
            }
        }
    }
    void line(Vector2 from,Vector2 to,float width,Color ink) {
        if(width<1.f) {
            hairline(from,to,width,ink);
            return;
        }
        const float x=to.x-from.x,y=to.y-from.y,len=std::hypot(x,y);
        if(len<=1e-6f)return;
        const Vector2 normal{y*width/(2*len),-x*width/(2*len)};
        quad({from.x+normal.x,from.y+normal.y},{to.x+normal.x,to.y+normal.y},
             {to.x-normal.x,to.y-normal.y},{from.x-normal.x,from.y-normal.y});
    }
    void quad(Vector2 a,Vector2 b,Vector2 c,Vector2 d) {
        const auto inside=contour(std::array{a,b,c,d});
        const float left=std::min({a.x,b.x,c.x,d.x}),right=std::max({a.x,b.x,c.x,d.x});
        const float top=std::min({a.y,b.y,c.y,d.y}),bottom=std::max({a.y,b.y,c.y,d.y});
        const Vector2 mid{(left+right)*.5f,(top+bottom)*.5f};
        fill(mid,(right-left)*.5f+1/128.f,(bottom-top)*.5f+.125f,
             [=](float u,float v){return inside(mid.x+u,mid.y+v);});
    }
    // The viewBox dash can continue across a polyline vertex. Fill the
    // wedge between both butt ends up to the SVG miter limit of four.
    void join(Vector2 p,Vector2 a,Vector2 b,float radius) {
        const float cosine=std::clamp(a.x*b.x+a.y*b.y,-1.f,1.f);
        if(cosine>=1.f)return;
        const float half=std::sqrt((1+cosine)*.5f);
        const float extent=half<.25f?radius:radius/half;
        fill(p,extent,extent,[=](float x,float y) {
            if(x*a.x+y*a.y<0 || x*b.x+y*b.y>0)return false;
            if(half<.25f && x*(a.x-b.x)+y*(a.y-b.y)>radius*std::abs(a.x*b.y-a.y*b.x))return false;
            return std::abs(x*a.y-y*a.x)<=radius && std::abs(x*b.y-y*b.x)<=radius;
        });
    }
};

// A dash crossing a polyline vertex has one outside corner. Extend both
// outer edges to it before quantizing the contour. Keep both inner corners
// in place, since a turn can be closer to a dash end than the stroke radius.
struct DashStrip {
    Vector2 rightStart,rightEnd,leftEnd,leftStart,direction;

    DashStrip(Vector2 from,Vector2 to,Vector2 dir,float radius):direction(dir) {
        const Vector2 n{dir.y*radius,-dir.x*radius};
        rightStart={from.x+n.x,from.y+n.y};
        rightEnd={to.x+n.x,to.y+n.y};
        leftEnd={to.x-n.x,to.y-n.y};
        leftStart={from.x-n.x,from.y-n.y};
    }

    bool miter(DashStrip &next,Vector2 at,float radius) {
        const auto v=direction,u=next.direction;
        const float cosine=v.x*u.x+v.y*u.y;
        // The SVG default miter limit is four radii. Beyond that point
        // the caller fills a bevel between the original offsets.
        if(cosine<-.875f)return false;
        const float k=std::copysign(radius/(1+cosine),v.x*u.y-v.y*u.x);
        const Vector2 corner{at.x+(v.y+u.y)*k,at.y-(v.x+u.x)*k};
        if(k>0)rightEnd=next.rightStart=corner;
        else leftEnd=next.leftStart=corner;
        return true;
    }
};

// The two SVG overlays in ffc1a9f use opaque paints. Chrome's D3D11
// rasterizer covers a rotated four-sample grid. Keep the premultiplied
// samples separate until all paths and markers have been composited.
// Canvas exports and the HTML pins use their own rasterization above.
class SvgInk {
    static constexpr std::array<Vector2,4> pattern{{
        {.375f,.125f},{.875f,.375f},{.125f,.625f},{.625f,.875f}
    }};
    std::vector<std::array<Color,4>> pixels_;
    std::optional<DashStrip> pending;

    template<class Inside>
    void fill(Vector2 origin,float dx,float dy,Color ink,Inside inside) {
        const int left=std::max(0,int(std::floor(origin.x-dx)));
        const int right=std::min(w,int(std::ceil(origin.x+dx)));
        const int top=std::max(0,int(std::floor(origin.y-dy)));
        const int bottom=std::min(h,int(std::ceil(origin.y+dy)));
        for(int y=top;y<bottom;++y)for(int x=left;x<right;++x) {
            auto &dst=pixels_[y*w+x];
            for(size_t j=0;j<pattern.size();++j) {
                const auto p=pattern[j];
                if(inside(x+p.x-origin.x,y+p.y-origin.y))dst[j]=ink;
            }
        }
    }

    void quad(Vector2 a,Vector2 b,Vector2 c,Vector2 d,Color ink) {
        // Rasterize the completed outline on the 1/256 device pixel grid.
        // Dash lengths and miters stay in unrounded coordinates.
        std::array corners{a,b,c,d};
        for(auto &p:corners) {
            p.x=std::round(p.x*256)/256;
            p.y=std::round(p.y*256)/256;
        }
        const float left=std::min({a.x,b.x,c.x,d.x}),right=std::max({a.x,b.x,c.x,d.x});
        const float top=std::min({a.y,b.y,c.y,d.y}),bottom=std::max({a.y,b.y,c.y,d.y});
        const Vector2 mid{(left+right)*.5f,(top+bottom)*.5f};
        fill(mid,(right-left)*.5f,(bottom-top)*.5f,ink,[&](float u,float v) {
            const float x=mid.x+u,y=mid.y+v;
            bool inside=false;
            auto prev=corners.back();
            for(auto p:corners) {
                if((prev.y>y)!=(p.y>y) && x<prev.x+(y-prev.y)*(p.x-prev.x)/(p.y-prev.y))
                    inside=!inside;
                prev=p;
            }
            return inside;
        });
    }

    void strip(const DashStrip &s,Color ink) {
        quad(s.rightStart,s.rightEnd,s.leftEnd,s.leftStart,ink);
    }

    // CSS drop-shadow is a separable Gaussian on the resolved alpha.
    // The small SVG filters (2px and 3px) both fit at full resolution.
    static void gaussian(Mask &alpha,int width,int height,int sigma) {
        const int radius=3*sigma;
        std::vector<float> weight(radius+1);
        float sum=0;
        for(int k=0;k<=radius;++k) {
            weight[k]=std::exp(-.5f*k*k/(sigma*sigma));
            sum+=weight[k]*(k?2:1);
        }
        for(auto &v:weight)v/=sum;
        Mask scratch(alpha.size());
        auto axis=[&](const Mask &source,Mask &target,int cols,int rows) {
            for(int y=0;y<rows;++y) {
                const auto *line=source.data()+y*cols;
                for(int x=0;x<cols;++x) {
                    float value=0;
                    for(int k=std::max(-radius,-x);k<=std::min(radius,cols-1-x);++k)
                        value+=line[x+k]*weight[std::abs(k)];
                    target[x*rows+y]=byte(value);
                }
            }
        };
        axis(alpha,scratch,width,height);
        axis(scratch,alpha,height,width);
    }

  protected:
    const int w,h;
    SvgInk(int width,int height):pixels_(width*height),w(width),h(height) {}

    void line(Vector2 from,Vector2 to,float width,Color ink) {
        const float x=to.x-from.x,y=to.y-from.y,len=std::hypot(x,y);
        if(len>1e-6f)strip(DashStrip(from,to,{x/len,y/len},width*.5f),ink);
    }
    void circle(Vector2 p,float radius,Color ink) {
        fill(p,radius,radius,ink,[=](float x,float y){return x*x+y*y<=radius*radius;});
    }
    // The full-map path has semicircular ends. Subdivide until the
    // maximum distance from a chord to the arc is at most 1/4 px.
    // In particular a 640-wide map uses three segments per cap.
    static int capSegments(float radius) {
        return radius<=.25f?1:int(std::ceil(Pi/(2*std::acos(1-.25f/radius))));
    }
    void cap(Vector2 p,Vector2 outward,float radius,Color ink) {
        const int n=capSegments(radius);
        const Vector2 tangent{outward.x*radius,outward.y*radius};
        Vector2 a{p.x+tangent.y,p.y-tangent.x};
        for(int i=1;i<=n;++i) {
            const float s=std::sin(Pi*i/n),c=std::cos(Pi*i/n);
            const Vector2 b{p.x+s*tangent.x+c*tangent.y,p.y+s*tangent.y-c*tangent.x};
            quad(p,a,b,p,ink);
            a=b;
        }
    }
    void dash(Vector2 from,Vector2 to,Vector2 dir,float radius,Color ink) {
        DashStrip next(from,to,dir,radius);
        if(pending) {
            if(!pending->miter(next,from,radius)) {
                const auto v=pending->direction;
                const bool right=v.x*dir.y>v.y*dir.x;
                quad(from,right?pending->rightEnd:pending->leftEnd,
                     right?next.rightStart:next.leftStart,from,ink);
            }
            strip(*pending,ink);
        }
        pending=next;
    }
    void finish(Color ink) {
        if(pending)strip(*pending,ink);
        pending.reset();
    }
    std::vector<Color> withShadow(int sigma,Color tint) const {
        Mask shadow(pixels_.size());
        std::vector<Color> result(pixels_.size());
        for(size_t i=0;i<result.size();++i) {
            int r=0,g=0,b=0,a=0;
            for(auto c:pixels_[i]){r+=c.r;g+=c.g;b+=c.b;a+=c.a;}
            auto resolve=[](int v){return static_cast<unsigned char>((v+1)/4);};
            result[i]={resolve(r),resolve(g),resolve(b),resolve(a)};
            shadow[i]=result[i].a;
        }
        gaussian(shadow,w,h,sigma);
        for(size_t i=0;i<result.size();++i) {
            auto &p=result[i];
            if(p.a==255)continue;
            // Shift the shadow down one pixel, then convert the combined
            // premultiplied layers to the straight alpha raylib expects.
            const float back=i>=size_t(w)?shadow[i-w]*(1-p.a/255.f):0.f;
            const float alpha=p.a+back;
            if(alpha==0)continue;
            auto channel=[&](float front,float c){return byte((front*255+c*back)/alpha);};
            p={channel(p.r,tint.r),channel(p.g,tint.g),channel(p.b,tint.b),byte(alpha)};
        }
        return result;
    }

    void markerDisc(Vector2 p,float radius,float width,Color color) {
        // Chrome evaluates SVG circles analytically at the pixel centre.
        // A subpixel outline retains a one-pixel footprint at reduced opacity.
        const float extent=radius+std::max(1.f,width)*.5f+.5f;
        for(int y=std::max(0,int(p.y-extent));y<std::min(h,int(p.y+extent)+1);++y)
            for(int x=std::max(0,int(p.x-extent));x<std::min(w,int(p.x+extent)+1);++x) {
                const float distance=std::hypot(x+.5f-p.x,y+.5f-p.y)-radius;
                const float coverage=width==0?.5f-distance:
                    width<1?width*(1-std::abs(distance)):.5f+width*.5f-std::abs(distance);
                if(coverage<=0)continue;
                for(auto &dst:pixels_[y*w+x]) {
                    if(coverage>=1)dst=color;
                    else {
                        auto over=[&](float back,float front){return byte(std::lerp(back,front,coverage));};
                        dst={over(dst.r,color.r),over(dst.g,color.g),over(dst.b,color.b),over(dst.a,255)};
                    }
                }
            }
    }
    void triangle(Vector2 p,float scale,float stroke,Color color) {
        // M0 -6 L5 4 H-5 Z and its centred one-unit miter stroke.
        fill(p,7*scale,8*scale,color,[=](float x,float y){
            auto inside=[&](float inset){
                return y<(4+inset)*scale && 2*std::abs(x)<y+(6+std::sqrt(5.f)*inset)*scale;
            };
            return inside(stroke) && (!stroke || !inside(-stroke));
        });
    }
};

class Mini : private SvgInk {
  public:
    static constexpr int Border=8;
    explicit Mini(int side):SvgInk(side+2*Border,side+2*Border) {}
    // ffc1a9f main.js mapView(). Project the public endpoints at their true
    // coordinates. An isolated mine cannot stretch or reveal the surface map.
    void draw(const Simulation &run,float side,bool mines=false) {
        using Map=CanyonMap;
        const auto &arena=run.arena;
        // mapView builds a Set in first-seen trail order. This matters when
        // small markers overlap. Revealed mine entrances draw last.
        std::vector<int> nodes;
        auto show=[&](int i) {
            if(std::find(nodes.begin(),nodes.end(),i)==nodes.end())nodes.push_back(i);
        };
        for(const auto &link:arena.passages)
            if(Map::linkShown(run,link))for(int r:link.rooms)show(r);
        if(mines)for(int i:{arena.secretRoom,arena.superSecretRoom})
            if(Map::marker(arena,i,true))show(i);
        const int here=Map::location(run,mines);
        auto project=[](Vector3 p){return Vector2{(p.x-p.z)*.707f,(p.x+p.z)*.49f};};
        Vector2 lo{1e8f,1e8f},hi{-1e8f,-1e8f};
        for(int i:nodes) {
            const auto p=project(*Map::marker(arena,i,mines));
            lo={std::min(lo.x,p.x),std::min(lo.y,p.y)};
            hi={std::max(hi.x,p.x),std::max(hi.y,p.y)};
        }
        const float scale=side/std::max({94.f,hi.x-lo.x+28,hi.y-lo.y+28});
        auto pixel=[&](Vector2 p) {
            return Vector2{Border+side*.5f+(p.x-(lo.x+hi.x)*.5f)*scale,
                           Border+side*.5f+(p.y-(lo.y+hi.y)*.5f)*scale};
        };
        constexpr Color sand{255,226,173,255};
        const float trailWidth=2.5f*scale;
        for(size_t i=0;i<arena.passages.size();++i) {
            if(!Map::linkShown(run,arena.passages[i]))continue;
            const auto &points=arena.canyon->trails.at(i);
            float offset=0;
            for(size_t j=1;j<points.size();++j) {
                const auto a=project(points[j-1]),b=project(points[j]);
                const float length=std::hypot(b.x-a.x,b.y-a.y);
                if(length<.00001f)continue;
                const Vector2 direction{(b.x-a.x)/length,(b.y-a.y)/length};
                auto at=[&](float t){return pixel({std::lerp(a.x,b.x,t/length),std::lerp(a.y,b.y,t/length)});};
                // Split in viewBox coordinates so dash phase survives bends.
                for(float start=-offset;start<length;start+=5.f) {
                    const float u=std::max(0.f,start),v=std::min(length,start+3);
                    if(v>u)dash(at(u),at(v),direction,trailWidth*.5f,sand);
                    if(start+3<=length)finish(sand);
                }
                offset=std::fmod(offset+length,5.f);
            }
            finish(sand);
        }
        constexpr Color ink{69,37,27,255},teal{73,234,218,255},gold{255,205,85,255};
        for(int i:nodes) {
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
                triangle(p,scale,0,color);
                triangle(p,scale,.5f,ink);
            } else {
                const float radius=(i==here?5.5f:3.5f)*scale;
                markerDisc(p,radius,0,color);
                markerDisc(p,radius,scale,ink);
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
        return withShadow(2,{32,9,4,255});
    }
};
} // namespace dw::canyonInk
