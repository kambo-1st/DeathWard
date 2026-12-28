#include "world/plateau/Contours.hpp"

namespace dw::highRoutes {
std::optional<float> Surface::deck(Vector3 p,float margin)const{
    if(p.y<=2.85f)return {};
    for(auto& l:links){
        for(auto& r:l.parts){
            float d=r.along(p);
            if(d>=-.48f&&d<=r.length+.48f&&std::abs(r.across(p))<=halfDeck-.15f-margin)
                return r.point(d).y;
        }
        for(auto q:l.seats)if(planarDistance(p,q)<3.05f-margin)return q.y;
    }
    return {};
}
bool Surface::onDeck(Vector3 p,float margin)const{
    return deck(p,margin).has_value();
}
bool Surface::nearTimber(Vector3 p,float radius,float top)const{
    for(auto& l:links){
        for(auto& r:l.parts)
            if(r.distance(p)<radius+2.25f&&r.point(r.along(p)).y-1.1f<top)return true;
        for(auto q:l.seats)if(planarDistance(p,q)<radius+3.45f)return true;
    }
    return false;
}
bool Surface::inLanding(int room,Vector3 p,float slack)const{
    for(auto& l:links)for(int side:{0,1})if(room==(side?l.to():l.from())){
        auto& r=l.end(side);
        float x=dot(sub(p,l.endpoint(side)),l.outward(side));
        if(x>=-3-slack&&x<1+slack&&std::abs(r.across(p))<=2+slack)return true;
    }
    return false;
}
bool Surface::hasSolid(Vector3 p)const{
    for(auto& body:props)if(planarDistance(body.p,p)<.005f)return true;
    return false;
}
float Surface::ground(Vector3 p)const{
    for(auto& f:contours->shapes)if(f.envelope.d(p)<23){
        return std::max(0.f,bare->height(p.x,p.z));
    }
    return 0;
}
bool Surface::bank(Vector3 p,float radius,Vector3* normal)const{
    return !onDeck(p,radius)&&contours->overlaps(p,radius,normal);
}
bool Surface::blocked(Vector3 p,float radius)const{
    if(bank(p,radius))return true;
    for(auto& b:props)if(p.y+radius>b.p.y&&p.y-.86f<b.p.y+b.height&&
        planarDistance(b.p,p)<b.radius+radius)return true;
    return false;
}
SegmentHit Surface::trace(Vector3 a,Vector3 b,float radius)const{
    auto best=bare->trace(a,b,radius);
    auto take=[&](SegmentHit h){if(h.hit&&(!best.hit||h.t<best.t))best=h;};
    for(auto& q:props){
        Vector3 half{q.radius,0,q.radius};
        take(segmentBox(a,b,{sub(q.p,half),add(add(q.p,half),{0,q.height,0})},radius));
    }
    // Trace short deck sections in their own frame. Lines of fire under the
    // planks remain open even when their plan view overlaps a sealed route.
    for(auto& l:links){
        for(auto& r:l.parts){
            auto local=[&](Vector3 p){return Vector3{r.along(p),p.y,r.across(p)};};
            auto start=local(a),end=local(b);
            if(std::max(start.y,end.y)+radius<std::min(r.a.y,r.b.y)-.45f ||
               std::min(start.y,end.y)-radius>std::max(r.a.y,r.b.y)+r.lift)continue;
            for(float x=0;x<r.length;x+=.5f){
                float next=std::min(x+.5f,r.length),y=r.point((x+next)*.5f).y;
                auto hit=segmentBox(start,end,{{x,y-.45f,-halfDeck},{next,y,halfDeck}},radius);
                if(hit.hit){
                    hit.normal=add(add(mul(r.forward,hit.normal.x),mul(r.right,hit.normal.z)),{0,hit.normal.y,0});
                    take(hit);
                }
            }
        }
        for(auto p:l.seats)take(segmentBox(a,b,{sub(p,{2.6f,.45f,2.6f}),add(p,{2.6f,0,2.6f})},radius));
    }
    return best;
}
}
