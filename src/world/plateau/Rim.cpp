#include "world/plateau/Contours.hpp"
#include <queue>
namespace dw::highRoutes {
namespace {
constexpr float step=.2f;
float smooth(float a,float b,float v){
    float t=std::clamp((v-a)/(b-a),0.f,1.f);
    return t*t*(3-2*t);
}
// Find the continuous playable clearing. Ignore individual props and little
// holes in the rock, so a boulder never acquires an outline of its own.
struct Coast {


    Vector3 origin;
    float span,level;
    int radius,n;
    std::vector<unsigned char> flags=std::vector<unsigned char>(n*n);
    std::vector<Vector3> samples;
    Vector3 pos(int k)const{return add(origin,{step*(k%n-radius),0,step*(k/n-radius)});}
    Coast(const Arena& a,const Terrace& site,const Surface& data):origin(site.origin),span(extent(a,site.id)),
        level(site.shape.height),radius(int(ceilf((span+9)/step))),n(radius*2+1){
        for(int k=0;k<n*n;k++){
            auto p=pos(k);
            // The playable side ends at the actual bank, including the
            // character footprint. A surveyed trail can lie below the cap.
            flags[k]=a.canyon->basin()->insideSurvey(p)&&!data.bank(p,.48f);
        }
        auto fill=[&](int seed,int from,int to){
            if(flags[seed]!=from)return;
            std::queue<int> q;
            flags[seed]=to;q.push(seed);
            while(!q.empty()){
                int k=q.front();q.pop();
                for(int j:{k-1,k+1,k-n,k+n})if(j>=0&&j<n*n&&std::abs(j%n-k%n)<=1&&flags[j]==from){
                    flags[j]=to;q.push(j);
                }
            }
        };
        fill(radius*n+radius,1,2);
        for(auto& f:flags)if(f!=2)f=0;
        for(int i=0;i<n;++i)for(int k:{i,n*(n-1)+i,i*n,i*n+n-1})fill(k,0,3);
        for(int z=1;z+1<n;++z)for(int x=1;x+1<n;++x){
            int k=z*n+x;
            if(flags[k]!=2)continue;
            for(int j:{k-1,k+1,k-n,k+n})if(flags[j]==3)samples.push_back(mul(add(pos(k),pos(j)),.5f));
        }
    }
    float distance(Vector3 p)const{
        auto local=sub(p,origin);
        int x=radius+int(lroundf(local.x/step)),z=radius+int(lroundf(local.z/step));
        if(x<0||x>=n||z<0||z>=n)return 6;
        float best=36;
        for(auto& q:samples){
            float a=p.x-q.x,b=p.z-q.z;
            best=std::min(best,a*a+b*b);
        }
        return (flags[z*n+x]==3?1.f:-1.f)*sqrtf(best);
    }
};
struct Node{Vector3 p;float d,h;};
// The inset edge is nearly vertical. The broad sunlit surface behind it
// rolls gently back into the existing rock. No independent wall or overlay.
constexpr float breaks[]={.18f,.31f,.46f,1.05f,2.7f};
constexpr float profile[]={0.f,.79f,1.f,.92f,0.f};
constexpr int count=int(std::size(breaks));
Vector3 point(Node a,const Surface& data){
    auto p=a.p;
    for(const auto& link:data.links)for(const auto& r:link.parts){
        float t=std::clamp(r.along(p),-2.f,r.length+2.f);
        a.h*=smooth(2.36f,3.13f,planarDistance(p,r.point(t)));
    }
    for(int i=1;i<count;i++)if(a.d>=breaks[i-1]&&a.d<=breaks[i]){
        p.y+=a.h*std::lerp(profile[i-1],profile[i],(a.d-breaks[i-1])/(breaks[i]-breaks[i-1]));
        break;
    }
    return p;
}
Node at(Node a,Node b,float d){
    if(a.d>b.d)std::swap(a,b);
    float t=(d-a.d)/(b.d-a.d);
    return {add(a.p,mul(sub(b.p,a.p),t)),d,std::lerp(a.h,b.h,t)};
}
struct Lip{
    const Surface& data;
    std::vector<Coast> coasts;
    Lip(const Arena& a,const Surface& data):data(data){
        const auto& display=data.sites;
        coasts.reserve(display.size());
        for(const auto& site:display)coasts.emplace_back(a,site,data);
    }
    const Coast& closest(Vector3 p)const{
        return *std::min_element(coasts.begin(),coasts.end(),[&](auto& a,auto& b){
            return planarDistance(a.origin,p)-a.span<planarDistance(b.origin,p)-b.span;
        });
    }
    std::map<std::array<float,3>,Node> cache;
    int faces=0;
    Node node(Vector3 p){
        auto [it,inserted]=cache.try_emplace({p.x,p.z,p.y});
        if(!inserted)return it->second;
        const auto& coast=closest(p);
        float d=coast.distance(p);
        float drift=.10f*sinf(p.x*1.41f-p.z*.47f)+.075f*cosf(p.z*1.73f+p.x*.87f);
        float amt=smooth(-.98f,-.31f,p.y-coast.level)*(1-smooth(.26f,.79f,p.y-coast.level));
        amt*=1-smooth(coast.span+3.9f,coast.span+7.f,planarDistance(coast.origin,p));
        for(auto& l:data.links)for(auto& r:l.parts)amt*=smooth(2.55f,3.7f,planarDistance(p,r.point(std::clamp(r.along(p),-2.f,r.length+2.f))));
        float strength=.465f+.078f*sinf(.45f*p.x+.65f*p.z)+.043f*cosf(1.22f*p.x-.29f*p.z);
        // Let the cap widen over individual beds without moving the toe.
        float bulge=.87f+.22f*sinf(.68f*p.x+.28f*p.z)+.105f*cosf(.8f*p.z-.45f*p.x);
        d+=drift-.235f;
        if(d>breaks[2])d=breaks[2]+(d-breaks[2])*bulge;
        return it->second={p,d,amt*strength};
    }
    void cut(CanyonAppearance& m,const CanyonSurfaceTriangle& face){
        auto& dst=m.triangles;
        const auto& coast=closest(face.vertices[0]);
        float far=planarDistance(face.vertices[0],coast.origin);
        if(far<5||far>coast.span+13){dst.push_back(face);return;}
        std::array<Node,3> c;
        float lo=20,hi=-20,h=0;
        for(int i=0;i<3;i++){
            c[i]=node(face.vertices[i]);lo=std::min(lo,c[i].d);
            hi=std::max(hi,c[i].d);h=std::max(h,c[i].h);
        }
        if(hi==lo||hi<=breaks[0]||lo>=breaks[count-1]||h==0){dst.push_back(face);return;}
        if(face.shelf)m.shelves[face.shelf-1].carved=true;
        for(int band=-1;band<count;band++){
            float l=band<0?-100:breaks[band],r=band==count-1?100:breaks[band+1];
            if(hi<=l||lo>=r)continue;
            Node poly[9];int size=0;
            for(int i=0;i<3;i++){
                auto a=c[i],b=c[(i+1)%3];
                if(a.d>=l&&a.d<=r)poly[size++]=a;
                auto edge=[&](float v){if(v>std::min(a.d,b.d)&&v<std::max(a.d,b.d))poly[size++]=at(a,b,v);};
                if(a.d<b.d){edge(l);edge(r);}else{edge(r);edge(l);}
            }
            for(int i=2;i<size;i++){
                auto& f=dst.emplace_back(face);
                auto a=poly[0],b=poly[i-1],q=poly[i];
                f.vertices={point(a,data),point(b,data),point(q,data)};
                if(band<0||band>=count-1)continue;
                auto center=mul(add(add(a.p,b.p),q.p),1.f/3);
                float rise=(a.h+b.h+q.h)/3;
                if(rise<.11f)continue;
                const unsigned tone[]={0xd56233,0xf8883e,0xff9f4e,0xfc9544};
                f.rock=true;f.tint=cliffPalette(tone[band]);
                f.gain=.99f+.042f*sinf(center.x*1.72f-center.z*.9f);
                ++faces;
            }
        }
    }
    void apply(CanyonAppearance& m,const CanyonAppearance* bare){
        m.triangles.clear();
        for(size_t j=0;j+1<bare->cellOffsets.size();j++){
            m.cellOffsets[j]=m.triangles.size();
            for(size_t i=bare->cellOffsets[j];i<bare->cellOffsets[j+1];i++)cut(m,bare->triangles[i]);
        }
        m.cellOffsets.back()=m.triangles.size();m.indexFacets();
    }
};
}
CanyonAppearance Surface::paint(const Arena& a,const CanyonAppearance& source)const{
    auto rock=source;
    carve(a,source,*this,rock,nullptr,nullptr);
    auto finished=rock;
    Lip(a,*this).apply(finished,&rock);
    return finished;
}
}
