#include "world/plateau/Contours.hpp"
#include "world/CanyonCliff.hpp"
#include "world/CanyonEncounter.hpp"

namespace dw::highRoutes {
namespace {
struct Survey {
    const Arena& arena;
    const CanyonAppearance& m;
    const C& c;
    std::vector<int> high;
    const Surface& data;
    const PlateauOptions& options;
    float maxGrade;
    const Terrace* lifted(int id)const{
        for(auto& site:data.sites)if(site.id==id)return &site;
        return nullptr;
    }
    Survey(const Arena& a,const Surface& s,const PlateauOptions& o):
        arena(a),m(*a.canyon->basin()),c(*m.crossing),data(s),options(o),maxGrade(.01f*o.maxSlope) {
        for(auto& t:s.sites)high.push_back(t.id);
        for(int i=0;i<a.roomCount();++i)
            if((i==C::West||i==C::East||c.rise(i)) && !a.rooms[i].secret &&
               !a.rooms[i].superSecret && a.rooms[i].kind==RoomKind::Combat)high.push_back(i);
    }
    float rim(int room,Vector3 p) const {
        if(auto r=c.rise(room))return r->distanceToRim(p);
        return c.distanceToRim(room,p);
    }
    bool blockedPort(int room,Vector3 p) const {
        // Keep the existing deck, stairs, major props and encounter cover.
        if(auto r=c.rise(room)){
            for(int i=0;i<r->stairCount();++i){
                auto q=r->stairLocal(i,p);
                if(q.z>=r->lip()-1.6f&&std::abs(q.x)<3.9f)return true;
            }
            for(auto site:canyonEncounter::cover(r->kind,true))
                if(planarDistance(p,r->site(site.x,0,site.y))<2.8f)return true;
            if(r->kind==0&&planarDistance(p,r->site(-3,0,-4.94f))<4.2f)return true;
            if(r->kind==9&&std::abs(r->local(p).x)<5.3f&&r->local(p).z<0)return true;
            if(r->kind==13&&std::abs(r->local(p).z+4*r->scale)<3&&std::abs(r->local(p).x)<6)return true;
        }else{
            float s=room==C::West?-1:1;
            if(std::abs(p.x)<9&&std::abs(p.z)<3.7f)return true;
            if(std::abs(p.x)>17.55f)return true;
            if(std::abs(p.x-15*s)<4&&p.z*s>1.5f)return true;
        }
        return false;
    }
    // Intersect five lines across the width of the deck with the real
    // polygon. Both posts and the full first plank must rest on the cap.
    std::optional<Vector3> port(int id, Vector3 start,Vector3 out,Vector3 across) const {
        float nearest=100,farthest=0;
        for(float z:{-halfDeck,-.9f,0.f,.9f,halfDeck}){
            auto p=add(start,mul(across,z));
            if(rim(id,p)>-.18f)return {};
            float lo=0,hi=26;
            for(int i=0;i<11;++i){
                const float d=.5f*(lo+hi);
                if(rim(id,add(p,mul(out,d)))<0)lo=d;
                else hi=d;
            }
            nearest=std::min(nearest,lo);
            farthest=std::max(farthest,lo);
        }
        if(farthest-nearest>1.83f||nearest<1.6f)return {};
        auto p=add(start,mul(out,nearest-.38f));
        p.y=arena.rooms[id].center.y-.85f+.045f;
        if(blockedPort(id,p)||blockedPort(id,sub(p,mul(out,1.15f))))return {};
        return p;
    }
    // Lower rooms and trails are witnesses, never extra entrances.
    bool contacts(Route& r) const {
        // An inward landing post can clear a stair lip while several planks
        // still run straight over its lanterns. Sweep the entire new span.
        for(const auto& rise:c.rises)for(int side=0;side<rise.stairCount();++side)
            for(float z=rise.lip();z<=rise.foot();z+=.4f)
                if(r.distance(rise.stairWorld(side,0,0,z))<4.2f)return false;
        for(int sign:{-1,1})for(float z=C::Ledge;z<=C::Foot;z+=.35f)
            if(r.distance({C::Offset*sign,0,z*sign})<4.1f)return false;
        for(float x=-6;x<=6;x+=.5f)if(r.distance({x,0,0})<3.85f)return false;
        for(int k:high) {
            if(k==r.from||k==r.to)continue;
            if(r.distance(arena.rooms[k].center)<17)return false;
        }
        for(int k=0;k<arena.roomCount();++k) {
            auto& room=arena.rooms[k];
            if(room.center.y>2.85f||lifted(k))continue;
            auto p=room.center;
            float w=(room.bounds.max.x-room.bounds.min.x)*.5f;
            float h=(room.bounds.max.z-room.bounds.min.z)*.5f;
            if(r.distance(p)>std::hypot(w,h)+3)continue;
            bool protect=room.kind!=RoomKind::Combat&&room.kind!=RoomKind::Empty;
            protect|=room.secret||room.superSecret;
            for(float x=0;x<=r.length;x+=.8f){
                auto v=sub(r.point(x),p);
                if(protect && std::abs(v.x)<w+2&&std::abs(v.z)<h+2)return false;
                if(!protect && v.x*v.x/(w*w)+v.z*v.z/(h*h)<.78f)r.lower=k;
            }
        }
        for(size_t i=0;i<arena.canyon->trails.size();++i){
            const auto& edge=arena.passages.at(i);
            if(edge.secret||edge.locked||lifted(edge.rooms[0])||lifted(edge.rooms[1])||arena.rooms[edge.rooms[0]].center.y>2.85f||
                arena.rooms[edge.rooms[1]].center.y>2.85f)continue;
            const auto& points=arena.canyon->trails[i];
            for(size_t k=1;k<points.size();++k) {
                auto p=points[k-1],q=points[k];
                float z=r.across(p),w=r.across(q);
                if(z*w>0 || std::abs(z-w)<.001f)continue;
                auto hit=add(p,mul(sub(q,p),z/(z-w)));
                float x=r.along(hit);
                if(x<2||x>r.length-2)continue;
                auto dir=unit(horizontal(sub(edge.to,edge.from)));
                if(dot(sub(hit,edge.from),dir)>.25f&&dot(sub(edge.to,hit),dir)>.25f)r.trail=int(i);
            }
        }
        return true;
    }
    bool fit(Route& r,float step) const {
        // Minimum crown to lift the underside above all sampled rock. Leave
        // flat end sections. Reject a high ridge rather than excavating it.
        const float room=(maxGrade*(r.length-2*pad)-std::abs(r.b.y-r.a.y))*.25f;
        // A long trestle has enough run to climb over a ridge and the
        // road behind it. The derivative of the arch is at most 4*lift
        // over the graded length, in addition to the end-to-end grade.
        const float maxLift=std::min(r.trail>=0 && r.length>=18 ? 5.5f : 2.45f,room);
        if(maxLift<0)return false;
        r.lift=0;r.rock=0;
        int n=int(std::ceil(r.length/step)), lanes=int(std::ceil(halfDeck/step));
        for(int i=0;i<=n;++i){
            float x=r.length*i/n,t=r.fraction(x), highPoint=-1;
            const auto center=r.point(x);
            if(std::abs(center.x)<8 && std::abs(center.z)<3.7f)return false;
            if(m.ford && planarDistance(center,m.ford->centre)<m.ford->halfSpan+3)return false;
            for(int j=-lanes;j<=lanes;++j){
                auto p=r.point(x,halfDeck*j/lanes);
                if(m.nearWater(p))return false;
                const float h=m.height(p.x,p.z);
                if(h<-.08f)return false;
                highPoint=std::max(highPoint,h);
            }
            float need=highPoint*1.08f+.73f-std::lerp(r.a.y,r.b.y,t);
            float weight=4*t*(1-t);
            if(need>maxLift*weight)return false;
            if(need>0)r.lift=std::max(r.lift,need/weight);
            if(m.height(center.x,center.z)>.6f)r.rock+=r.length/(n+1);
        }
        return true;
    }
    std::vector<int> distances(int skip,int a=-1,int b=-1)const{
        std::vector<int> d(arena.roomCount(),999),q{0};
        d[0]=0;
        for(size_t i=0;i<q.size();++i){
            int id=q[i];
            auto visit=[&](int k){
                if(k==skip||d[k]!=999)return;
                d[k]=d[id]+1;
                if(arena.rooms[k].kind==RoomKind::Combat||arena.rooms[k].kind==RoomKind::Empty)q.push_back(k);
            };
            for(int e:arena.rooms[id].passages){
                auto& g=arena.passages[e];
                if(g.secret)continue;
                int next=g.rooms[0]+g.rooms[1]-id;
                if(!g.locked||arena.rooms[next].kind!=RoomKind::Combat)visit(next);
            }
            for(auto& l:data.links){
                if(id==l.from())visit(l.to());
                if(id==l.to())visit(l.from());
            }
            if(id==a)visit(b);
            if(id==b)visit(a);
        }
        return d;
    }
    bool safe(int a,int b)const{
        auto d=distances(-1);
        if(d[a]>=999||d[b]>=999)return false;
        for(int skip=-1;skip<arena.roomCount();++skip){
            if(skip>=0&&arena.rooms[skip].kind!=RoomKind::Combat)continue;
            auto was=distances(skip),now=distances(skip,a,b);
            for(int i=1;i<arena.roomCount();++i){
                const auto& r=arena.rooms[i];
                if(r.kind==RoomKind::Combat||r.kind==RoomKind::Empty)continue;
                if((skip<0&&now[i]<was[i])||(was[i]==999&&now[i]!=999))return false;
            }
        }
        return true;
    }
    std::optional<Vector3> landing(int id,Vector3 start,Vector3 out,Vector3 right)const{
        auto t=lifted(id);
        if(!t&&c.rise(id))return port(id,start,out,right);
        auto boundary=[&](Vector3 v){return t?t->rim(v):rim(id,v);};
        float shortest=100,longest=0;
        for(float z:{-halfDeck,-.9f,0.f,.9f,halfDeck}){
            auto p=add(start,mul(right,z));
            if(boundary(p)>-.2f)return {};
            float lo=0,hi=34;
            for(int j=0;j<13;++j){
                float x=(lo+hi)*.5f;
                if(boundary(add(p,mul(out,x)))<0)lo=x;else hi=x;
            }
            shortest=std::min(shortest,lo);longest=std::max(longest,lo);
        }
        if(shortest<2||longest-shortest>2.1f)return {};
        auto p=add(start,mul(out,shortest-.42f));
        if(!t){
            // Open a gap in the outer decorative rail only. Keep the old
            // bridge, the opposite end of the mesa and stairheads intact.
            float side=id==C::West?-1.f:1.f;
            if(p.x*side<14.5f||out.x*side<.15f)return {};
            if(std::abs(p.x-C::Offset*side)<4&&p.z*side>1.5f)return {};
            p.y=arena.rooms[id].center.y-.805f;
            return p;
        }
        p.y=t->shape.height+.045f;
        if(!m.insideSurvey(p)||!m.insideSurvey(sub(p,mul(out,2.4f))))return {};
        auto& contour=data.contours->find(id);
        if(contour.distance(p,contour.envelope.d(p))>-.15f)return {};
        if(t->road(p)<6.7f||t->road(sub(p,mul(out,1.2f)))<5.4f)return {};
        return p;
    }
    std::optional<Vector3> seat(Vector3 p)const {
        const auto h=m.height(p.x,p.z);
        if(h<1.2f||h>5.4f||m.insideSurvey(p))return {};
        float peak=h;
        for(int i=-3;i<=3;++i)for(int j=-3;j<=3;++j) {
            if(i*i+j*j>13)continue;
            auto q=add(p,{float(i),0,float(j)});
            if(m.nearWater(q)||m.insideSurvey(q))return {};
            peak=std::max(peak,m.height(q.x,q.z));
        }
        p.y=std::max(3.55f,1.08f*peak+.85f);
        if(p.y>6.55f)return {};
        return p;
    }
    std::optional<Route> leg(int a,int b,Vector3 centre,Vector3 hub,bool last) const {
        const auto dir=unit(horizontal(sub(hub,centre)));
        const auto transverse=Vector3{-dir.z,0,dir.x};
        for(int index:{0,2,-2,4,-4,6,-6,1,-1,3,-3,5,-5}) {
            auto start=add(centre,mul(transverse,float(index)));
            auto f=unit(horizontal(sub(hub,start)));
            Vector3 right{-f.z,0,f.x};
            auto at=landing(last?b:a,start,f,right);
            if(!at)continue;
            auto end=sub(hub,mul(f,2.38f));
            const float length=planarDistance(*at,end);
            if(length<7||length>options.maxLength)continue;
            Route part{a,b,*at,end,f,right,length};
            if(last){
                std::swap(part.a,part.b);
                part.forward=mul(f,-1);
                part.right=mul(right,-1);
            }
            if(fit(part,1.f)&&contacts(part))return part;
        }
        return {};
    }
    // Retain the best surveyed fit per family, then roll once per family.
    // More sampled offsets must not make one design artificially common.
    std::array<std::optional<Link>,5> candidates;
    bool enabled(Design d)const{return options.allow[int(d)]&&options.weight[int(d)]>0;}
    void consider(Link l){
        auto& best=candidates[int(l.design)];
        if(!enabled(l.design)||l.length()>options.maxLength||(best&&best->value>=l.value))return;
        for(auto& r:l.parts){
            if(!fit(r,.36f)||r.lower>=0)return;
            for(auto& other:data.links)for(auto& existing:other.parts)
                for(float x=0;x<=r.length;x+=1)if(existing.distance(r.point(x))<5)return;
        }
        for(int side:{0,1}){
            auto p=l.endpoint(side);
            for(auto q:data.inputs.occupants)if(planarDistance(p,q)<3.15f)return;
            for(auto& b:data.inputs.cover)if(sphereBox({p.x,b.min.y,p.z},3.2f,b))return;
            for(auto& e:arena.passages)for(auto box:e.gates)
                if(sphereBox({p.x,box.min.y,p.z},4,box))return;
        }
        best=std::move(l);
    }
    void pair(int a,int b){
        auto u=arena.rooms[a].center,v=arena.rooms[b].center;
        const float gap=planarDistance(u,v);
        if(gap>options.maxLength+extent(arena,a)+extent(arena,b)+4||!safe(a,b))return;
        for(auto i:arena.rooms[a].passages){
            auto rooms=arena.passages[i].rooms;
            if(rooms[0]==b||rooms[1]==b)return;
        }
        auto f=unit(horizontal(sub(v,u)));
        Vector3 ortho{-f.z,0,f.x};
        if(enabled(Design::Offset)||enabled(Design::Short)||enabled(Design::Trestle))
        for(int i=-7;i<=7;++i)for(int j=-7;j<=7;++j){
            auto p=add(u,mul(ortho,i*.97f)),q=add(v,mul(ortho,j*.97f));
            auto dir=unit(horizontal(sub(q,p)));Vector3 right{-dir.z,0,dir.x};
            auto start=landing(a,p,dir,right),end=landing(b,q,mul(dir,-1),right);
            if(!start||!end)continue;
            auto len=planarDistance(*start,*end);
            if(len<8||len>options.maxLength||dot(dir,sub(*end,*start))<0)continue;
            Route r{a,b,*start,*end,dir,right,len};
            if(!contacts(r)||!fit(r,.95f))continue;
            float offset=float(std::abs(i-j));
            if(r.trail>=0 && len>=18)consider({{r},Design::Trestle,-1,{},len-2*r.lift});
            else if(r.trail<0&&len<=27){
                if(offset>=3)consider({{r},Design::Offset,-1,{},offset-.4f*len-2*r.lift});
                if(len<=21&&offset<=2)consider({{r},Design::Short,-1,{},-len-offset-2*r.lift});
            }
        }
        if(!enabled(Design::Turn)&&!enabled(Design::Multi))return;
        struct End {Vector3 q; Route r;};
        std::vector<End> left,right;
        for(float t:{.5f,.38f,.62f,.26f,.74f}){
            auto centre=add(u,mul(f,t*gap));
            for(float offset=0;offset<=std::min(32.f,gap*.56f);offset+=2.f)for(int s:{-1,1}){
                if(!offset&&s<0)continue;
                auto q=seat(add(centre,mul(ortho,offset*s)));
                if(!q||planarDistance(u,*q)<15||planarDistance(v,*q)<15)continue;
                auto first=leg(a,b,u,*q,false),second=leg(a,b,v,*q,true);
                if(first&&second&&offset>=4&&dot(first->forward,second->forward)>.12f)
                    consider({{*first,*second},Design::Turn,-1,{*q},offset*.3f-first->length-second->length});
                if(first&&t<=.5f)left.push_back({*q,*first});
                if(second&&t>=.5f)right.push_back({*q,*second});
            }
        }
        if(!enabled(Design::Multi))return;
        for(auto& x:left)for(auto& y:right){
            float len=planarDistance(x.q,y.q)-4.76f;
            if(len<6||len+x.r.length+y.r.length+9.52f>options.maxLength)continue;
            auto dir=unit(horizontal(sub(y.q,x.q)));
            if(dot(x.r.forward,dir)<.12f||dot(dir,y.r.forward)<.12f)continue;
            Route mid{a,b,add(x.q,mul(dir,2.38f)),sub(y.q,mul(dir,2.38f)),dir,{-dir.z,0,dir.x},len};
            if(contacts(mid))consider({{x.r,mid,y.r},Design::Multi,-1,{x.q,y.q},-len-x.r.length-y.r.length});
        }
    }
};
}
void chooseLinks(const Arena& a,Surface& data,const PlateauOptions& options){
    for(int slot=0;slot<options.spans(a.roomCount());slot++){
        CliffRandom rng{uint32_t(a.visualSeed)^0x91e15513u^uint32_t(slot+1)*0x9e3779b9u};
        if(rng()*100>=options.bridgeChance)continue;
        Survey survey(a,data,options);
        for(int x:survey.high)for(int y:survey.high)if(x<y&&(data.lifted(x)||data.lifted(y))){
            bool taken=false;
            for(auto& l:data.links)if(l.from()==x||l.to()==x||l.from()==y||l.to()==y)taken=true;
            if(!taken)survey.pair(x,y);
        }
        int total=0;
        for(int i=0;i<5;i++)if(survey.candidates[i])total+=options.weight[i];
        if(!total)break;
        int choice=int(rng()*total);
        for(int i=0;i<5;i++)if(survey.candidates[i]&&(choice-=options.weight[i])<0){
            data.links.push_back(std::move(*survey.candidates[i]));break;
        }
    }
}
}
