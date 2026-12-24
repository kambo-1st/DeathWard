#include "render/CanyonVista.hpp"

namespace dw {
bool CanyonVista::solid(const CanyonAppearance &view) const {
    return std::none_of(view.triangles.begin(),view.triangles.end(),[&](const auto &face){
        if (face.rock && !face.shelf) return false;
        for (auto p:face.vertices) {
            const auto q=local(p);
            if (std::abs(q.x)<halfWidth()+2 && q.z>1.05f && q.z<reach()+2) return true;
        }
        return false;
    });
}

void CanyonVista::resize(std::vector<CanyonVista> &sites,VistaScale selection,
                         const Arena &arena,const CanyonAppearance &view) {
    if(selection==VistaScale::Original)return;
    for(size_t i=0;i<sites.size();++i) {
        auto &site=sites[i];
        site.scale=selection;
        if(selection==VistaScale::Varied)
            site.scale=((arena.visualSeed ^ i)&1) ? VistaScale::Intimate : VistaScale::Expansive;
    }
    for(auto &site:sites) {
        if(site.scale!=VistaScale::Expansive && site.scale!=VistaScale::Wide)continue;
        if(!site.clear(arena,view.surface) || !site.solid(view) ||
           std::any_of(sites.begin(),sites.end(),[&](const CanyonVista &other){
               return &other!=&site && !site.separate(other);
           }))site.scale=VistaScale::Original;
    }
}

bool CanyonValley::safe(const Arena &arena,const CanyonAppearance &view) const {
    const auto &grid=view.surface;
    for(float d:{-End,length+End})for(float x:{-nearWidth,farWidth}) {
        const auto p=position(d,x);
        if(p.x<grid.x+2 || p.x>grid.x+(grid.width-1)*grid.step-2 ||
           p.z<grid.z+2 || p.z>grid.z+(grid.depth-1)*grid.step-2)return false;
    }
    // The full underlay cut (including its corners) must lie in solid
    // sandstone. Project the whole face so even a grazing shelf vetoes it.
    for(const auto &face:view.triangles) {
        if(face.rock && !face.shelf)continue;
        float lo=1e8f,hi=-1e8f,in=lo,out=hi;
        for(const auto p:face.vertices) {
            const auto v=sub(p,start);
            const float d=dot(v,axis),x=dot(v,outside);
            lo=std::min(lo,d);hi=std::max(hi,d);
            in=std::min(in,x);out=std::max(out,x);
        }
        if(hi>=-End-1 && lo<=length+End+1 && out>=-nearWidth-1 && in<=farWidth+1)return false;
    }
    for(const auto &path:grid.trails)for(auto p:path)if(covers(p,4))return false;
    for(const auto &p:grid.road)if(covers(p.position,p.width+2))return false;
    for(const auto &p:grid.river)if(covers(p.position,p.width+5))return false;
    for(const auto &link:arena.passages)if(covers(link.from,4)||covers(link.to,4))return false;
    for(const auto &pit:arena.secretPits)
        if(covers(mul(add(pit.min,pit.max),.5f),planarDistance(pit.min,pit.max)*.5f+2))return false;
    for(const auto &r:arena.rooms) {
        // The diagonal of the room overestimates its extent on the bank
        // side. Test the actual bounds on both valley axes instead.
        const auto delta=sub(mul(add(r.bounds.min,r.bounds.max),.5f),start);
        const auto half=mul(sub(r.bounds.max,r.bounds.min),.5f);
        auto extent=[&](Vector3 a){return std::abs(a.x)*half.x+std::abs(a.z)*half.z+2;};
        const auto d=dot(delta,axis),x=dot(delta,outside);
        if(d> -End-extent(axis) && d<length+End+extent(axis) &&
           x> -nearWidth-extent(outside) && x<farWidth+extent(outside))return false;
    }
    return true;
}

void CanyonVista::connect(std::vector<CanyonVista> &sites,const Arena &arena,const CanyonAppearance &view) {
    auto &a=sites[0],&b=sites[1];
    if(a.bed()!=b.bed() || dot(a.outward,b.outward)<.35f)return;
    // Meet both streams at existing half-unit cross sections, past the
    // buildings but before the closed end of either original valley.
    auto abut=[](const CanyonVista &s,const CanyonVista &other) {
        return std::copysign(std::round(22*s.span())*.5f,s.local(other.lip).x);
    };
    const float x=abut(a,b),y=abut(b,a);
    auto end=[](const CanyonVista &s,float at){
        return s.world({at,0,s.hasWater()?s.stream(at):s.along(15.5f)});
    };
    const auto p=end(a,x),q=end(b,y);
    const float span=planarDistance(p,q);
    if(span<19 || span>65)return;
    const auto dir=unit(sub(q,p));
    const auto outside=mul(Vector3{-dir.z,0,dir.x},x<0?1.f:-1.f);
    if(dot(outside,a.outward)<.55f || dot(outside,b.outward)<.55f)return;
    const bool wet=a.hasWater() && b.hasWater();
    const size_t source=x*a.bankSide()<0 ? 0 : 1;
    for(float margin:{14.f,11.f,8.f}) {
        CanyonValley join{p,dir,outside,span,margin,24.f,a.phase+b.phase,wet,source};
        if(!join.safe(arena,view))continue;
        a.joinedX=x;
        b.joinedX=y;
        a.valley=b.valley=join;
        return;
    }
}

float CanyonValley::height(Vector3 p,float bed) const {
    const auto v=sub(p,start);
    const float d=dot(v,axis),x=dot(v,outside);
    const float wind=std::sin(.34f*d+phase)+.52f*std::sin(.76f*d-.61f*x);
    // Broad sandy bends with unequal walls. Both ends overlap the original
    // beds. Only displace original vertices, including along sector seams.
    const float back=farWidth-4.1f+1.75f*wind+1.3f*std::sin(.19f*d+phase);
    const float front=nearWidth-2.2f+.94f*wind;
    const float edge=std::min({(back-x)/8.5f,(front+x)/(front*.59f),
                               (d+End-1)/6.7f,(length+End-1-d)/6.7f});
    return std::lerp(p.y,bed,std::clamp(edge,0.f,1.f));
}

float CanyonVista::stream(float x) const {
    const float u=x/span();
    const float z=channel(u);
    if(!valley || valley->river || x*joinedX<=0)return along(z);
    // Straighten the last few cross sections so the pool has a round lip.
    return along(std::lerp(z,channel(std::copysign(17.f,u)),fade(14,17,std::abs(u))));
}

float CanyonVista::streamWidth(float x) const {
    const float u=std::abs(x)/span();
    const float width=span()*channelWidth(x/span());
    if(!valley || valley->river || x*joinedX<=0 || u<14)return width;
    // A creek meeting a dry mine yard ends in a shallow oval behind the
    // last outcrop. Keep the final strip nonzero for the shore coordinate.
    const float t=std::clamp((u-17)/3,0.f,1.f);
    const float pool=span()*(2.85f+.14f*std::sin(phase))*std::sqrt(1-t*t);
    return std::lerp(width,std::max(.01f,pool),fade(14,17,u));
}

float CanyonVista::channel(float x) const {
    const float u=x*bankSide();
    const float channel=15.4f-1.6f*std::sin(.275f*u)+.43f*std::sin(.59f*u+phase);
    if(!hasBend())return channel;
    // Bend away from the near wall, then return to the original outlet.
    // The entire spring and the upstream half stay on the original course.
    const float turn=fade(0,6,-u)*(1-fade(9,15,-u));
    return std::lerp(channel,18.55f+.38f*std::sin(u*.52f+phase),turn);
}

float CanyonVista::channelWidth(float x) const {
    const float pool=kind==VistaKind::Oasis ? 3.65f*(1.f-fade(2,12,std::abs(x))) : 0;
    const float width=pool+1.84f+.36f*std::sin(.47f*x+phase)+.17f*std::cos(.87f*x-phase)+.14f*std::sin(x*2.35f);
    if(!hasBend())return width;
    const float u=-x*bankSide();
    return std::lerp(width,1.58f+.16f*std::sin(x*.64f+phase),fade(2,6,u)*(1-fade(9,14,u)));
}

float CanyonVista::ridgeHeight(float target,float x,float z,float wave) const {
    const float u=x*bankSide();
    // Two projecting shoulders and an oblique saddle carry the existing
    // bands up to the plateau. Displace before contour clipping so adjacent
    // terrain triangles still meet on every ledge. Leave the yards level.
    if(z>23.8f) {
        const float run=u-.48f*(z-28)+.7f*wave;
        const float crest=1-fade(1,6,std::abs(run+5.4f));
        const float shoulder=1-fade(1,7,std::abs(run-9.5f));
        const float notch=1-fade(.4f,5.2f,std::abs(run-1.3f));
        const float offset=4.8f*crest+3.4f*shoulder-3.1f*notch+.73f*wave;
        const float bank=z-27.f+offset;
        const float rise=std::clamp(bank/8.6f,0.f,1.f);
        const float ridge=std::lerp(bed(),.55f,rise)+std::max(0.f,bank-8.6f)*1.2f;
        const float blend=fade(23.8f,27.f,z)*(1-fade(14.f,19.f,std::abs(x)));
        target=std::lerp(target,ridge,blend);
    }
    if(hasBend() && u<-3 && u>-12 && z>4 && z<17) {
        // A tongue of the near wall projects into the inside of the bend.
        // Leave the wet edge open. The terrain itself occludes the moving
        // water, even when the camera turns to the other side of the valley.
        const float axis=-7.65f+.27f*(13.f-z)+.27f*wave;
        const float half=1.1f+.82f*(1-fade(7,14,z));
        const float flanks=1-fade(half*.56f,half+1.35f,std::abs(u-axis));
        const float toe=channel(x)-1.23f*channelWidth(x)-.35f;
        const float length=fade(4,8,z)*(1-fade(toe-2.25f,toe,z));
        const float crest=6.9f+.25f*wave+.68f*(1-fade(8,13,z));
        target=std::max(target,bed()+depthScale()*crest*flanks*length);
    }
    return target;
}
} // namespace dw
