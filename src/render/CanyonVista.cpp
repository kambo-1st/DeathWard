#include "render/CanyonVista.hpp"

namespace dw {
namespace {
struct VistaCandidate {
    float cost;
    CanyonVista site;
    std::optional<bool> solid;
};

// Trace from inside an eligible room to its actual cliff, then check the
// full frontage and the player's approach. The paired search can slide its
// starting ray along the wall and move the lip one unit farther into rock.
std::vector<VistaCandidate> surveyRims(const Arena &arena,const CanyonAppearance &view,
                                       VistaScale scale,bool extended) {
    std::vector<VistaCandidate> options;
    for(int i=1;i<arena.roomCount();++i) {
        const auto &r=arena.rooms[i];
        if(r.secret || r.center.y>1 || (r.kind!=RoomKind::Combat && r.kind!=RoomKind::Empty))continue;
        const float limit=planarDistance(r.center,r.bounds.max)+4;
        const float phase=float((arena.visualSeed ^ (i*7127u))%628)*.01f;
        const int steps=extended ? 12 : 4;
        for(int n=0;n<=2*steps;++n) {
            // Centre first, followed by alternating left and right rays.
            const int turn=(n%2 ? -(n+1)/2 : n/2)*(extended ? 1 : 2);
            const float angle=Pi*(.25f+turn/32.f);
            const Vector3 dir{-std::cos(angle),0,-std::sin(angle)};
            for(int offset:{0,-4,4,-8,8}) {
                if(!extended && offset)break;
                auto p=add(horizontal(r.center),mul(Vector3{-dir.z,0,dir.x},float(offset)));
                float radius=0;
                for(;radius<limit && view.insideSurvey(p);radius+=.25f)p=add(p,mul(dir,.25f));
                if(radius>=limit || radius<8)continue;
                for(int back=0;back<=(extended ? 1 : 0);++back) {
                    CanyonVista v{i,add(p,mul(dir,float(back))),dir,phase};
                    v.scale=scale;
                    if(!v.clear(arena,view.surface))continue;
                    float score=std::abs(turn)*.35f+std::abs(offset)*.12f+back;
                    bool ok=true;
                    for(float x:{-6.f,-3.f,0.f,3.f,6.f}) {
                        const auto near=v.world({x,0,-4}),edge=v.world({x,0,1.35f});
                        if(view.height(near.x,near.z)>.1f || !view.insideSurvey(near) ||
                           view.height(edge.x,edge.z)<.55f || view.insideSurvey(edge)) {
                            ok=false;
                            break;
                        }
                        const auto at=v.world({x,0,0});
                        score+=.17f*view.height(at.x,at.z);
                    }
                    if(ok && !arena.blocked(v.world({0,.85f,-2.5f}),.55f))
                        options.push_back({score,v,{}});
                }
            }
        }
    }
    std::stable_sort(options.begin(),options.end(),[](auto &a,auto &b){return a.cost<b.cost;});
    return options;
}

std::vector<VistaKind> sceneOrder(const Arena &arena,const VistaSettings &settings,bool shared) {
    std::vector<VistaKind> kinds;
    for(size_t i=0;i<settings.enabled.size();++i)
        if(settings.enabled[i])kinds.push_back(VistaKind(i));
    // Draw without replacement. Keep the independent scene order, skipping
    // the deep canyon only for a pair because it has no equal-depth partner.
    std::vector<VistaKind> order;
    CliffRandom rng{uint32_t(arena.visualSeed)^0x56495335u};
    while(!kinds.empty() && int(order.size())<settings.limit) {
        const auto pick=std::min(size_t(rng()*kinds.size()),kinds.size()-1);
        if(!shared || kinds[pick]!=VistaKind::Canyon)order.push_back(kinds[pick]);
        kinds.erase(kinds.begin()+pick);
    }
    return order;
}

std::vector<CanyonVista> findValley(const Arena &arena,const CanyonAppearance &view,
                                    const VistaSettings &settings) {
    const auto kinds=sceneOrder(arena,settings,true);
    if(kinds.size()<2 || settings.scale==VistaScale::Varied)return {};
    auto options=surveyRims(arena,view,settings.scale,true);
    // Raster geometry dominates the cost. Check each rim at most once,
    // and only if a separate room faces roughly the same way.
    auto solid=[&](VistaCandidate &c) {
        if(!c.solid.has_value())c.solid=c.site.solid(view);
        return *c.solid;
    };
    for(size_t i=0;i<options.size();++i) {
        auto &a=options[i];
        for(size_t j=i+1;j<options.size();++j) {
            auto &b=options[j];
            if(dot(a.site.outward,b.site.outward)<.35f || !a.site.separate(b.site))continue;
            if(!solid(a))break;
            if(!solid(b))continue;
            std::vector<CanyonVista> pair{a.site,b.site};
            for(size_t k=0;k<pair.size();++k) {
                pair[k].kind=kinds[k];
                pair[k].ridges=settings.ridges;
            }
            CanyonVista::connect(pair,arena,view);
            if(pair.front().valley)return pair;
        }
    }
    return {};
}
} // namespace

std::vector<CanyonVista> CanyonVista::plan(const Arena &arena,const CanyonAppearance &view,
                                          const VistaSettings &settings) {
    if(!settings.valid() || settings.chance<floorRoll(arena.visualSeed) ||
       !arena.isCanyonFloor() || arena.roomCount()<=5 || !view.parameters.enabled ||
       !view.crossing || view.triangles.empty())return {};
    const auto kinds=sceneOrder(arena,settings,false);
    if(kinds.empty())return {};
    std::vector<CanyonVista> result;
    for(const auto &candidate:surveyRims(arena,view,VistaScale::Original,false)) {
        const auto &v=candidate.site;
        if(std::any_of(result.begin(),result.end(),[&](const auto &other){return !v.separate(other);}))
            continue;
        if(!v.solid(view))continue;
        auto &site=result.emplace_back(v);
        site.kind=kinds[result.size()-1];
        site.ridges=settings.ridges;
        if(result.size()==kinds.size())break;
    }
    resize(result,settings.scale,arena,view);
    // Preserve working joins, then look for two better-aligned overlooks
    // before falling back to the exact independent sites and their banks.
    if(settings.join && kinds.size()==2) {
        if(result.size()==2)connect(result,arena,view);
        if(result.size()==2 && result.front().valley)return result;
        auto paired=findValley(arena,view,settings);
        if(!paired.empty())return paired;
    }
    if(settings.openBanks)widen(result,arena,view);
    return result;
}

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

void CanyonVista::widen(std::vector<CanyonVista> &sites,const Arena &arena,const CanyonAppearance &view) {
    // Fit the extra cut only after choosing the rooms, scales and any shared
    // valley. Even a tight site can have a lower shoulder within its old cut.
    for(auto &site:sites) {
        if(site.valley)continue;
        site.openBanks=true;
        // Intimate deliberately keeps the far bank close to the player.
        if(site.scale==VistaScale::Intimate)continue;
        auto fits=[&] {
            return site.clear(arena,view.surface) &&
                std::all_of(sites.begin(),sites.end(),[&](const auto &other) {
                    return &site==&other || site.separate(other);
                }) && site.solid(view);
        };
        // Use the same physical distances at every scale. Otherwise a wide
        // valley can step past a safe wall and fall back inside a smaller one.
        // A nearby route can limit width without limiting the far bank.
        auto grow=[&](float &extra,float base,float start) {
            for(float target:{22.f,18.f,14.f,10.f,6.f,3.f}) {
                extra=(start+target-base)/site.span();
                if(extra>14.f || extra<=0)continue;
                if(fits())return;
            }
            extra=0;
        };
        grow(site.flank,site.halfWidth(),Width);
        grow(site.retreat,site.reach(),Reach);
    }
}

float CanyonVista::bankWidth(float x,float z) const {
    // Curve the two ends of the valley back into the cliff at different
    // distances. The rectangular sand cut is only a safety envelope.
    const float original=std::clamp(14.7f+.55f*z,13.f,22.45f);
    const float width=original+flare(z);
    const float bend=std::sin(.25f*z+phase+.14f*x);
    const float rear=fade(20,40+retreat,z);
    const float taper=rear*rear*(.48f+.18f*std::sin(.18f*z+phase+.09f*x));
    const float sculpted=width*(1-taper)-(.5f+.5f*bend)*(2+flank*.28f)*fade(4,17,z);
    // At a tight site the bends must never pinch the original channel.
    return std::max(original*(1-.5f*fade(30,44+retreat,z)),sculpted);
}

float CanyonVista::sideWall(float x,float z,float width,float wave) const {
    const float distance=std::abs(x);
    const float edge=width-1.6f+.9f*std::sin(.32f*z+phase+.15f*x)-.48f*wave;
    const float wall=fade(std::max(17.5f,edge-5.3f),std::max(21.f,edge),distance);
    if(!hasWater())return wall;
    // Keep sandstone behind the spring and over the disappearing creek.
    // Flare the valley on both sides of those two rocky points.
    const float bank=channel(std::copysign(19.f,x));
    const float toe=fade(16.2f,20.f,distance)*(1-fade(2.5f,8.f,std::abs(z-bank+.55f*wave)));
    return std::max(wall,toe);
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
