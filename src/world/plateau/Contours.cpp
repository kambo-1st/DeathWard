#include "world/plateau/Contours.hpp"
#include "world/CanyonPockets.hpp"
#include <stdexcept>
namespace dw::highRoutes {
using namespace outline;
const Footprint& Contours::find(int id)const {
    for(auto& f:shapes)if(f.id==id)return f;
    throw std::logic_error("Missing plateau footprint");
}
bool Contours::clipped(Vector3 p,float radius,Vector3* n)const{
    for(auto& f:shapes){
        if(f.parts.empty())continue;
        float base=f.envelope.d(p);
        if(base< -f.inset-1.1f||base>3.5f)continue;
        float d=f.distance(p,base);
        // Native roads and their swept approaches continue beyond the
        // clearing. Only cut out ground inside the old combat envelope.
        if(d<=.48f-radius||d<=base+.005f||base>0.f)continue;
        if(n){
            auto eval=[&](float x,float z){auto q=add(p,{x,0,z});return f.distance(q,f.envelope.d(q));};
            *n=unit({eval(-.02f,0)-eval(.02f,0),0,eval(0,-.02f)-eval(0,.02f)});
        }
        return true;
    }
    return false;
}
void Contours::prepare(const Arena& a,const CanyonAppearance& m,const Surface& data){
    shapes.clear();
    const auto& cuts=m.clearings;
    for(auto& site:data.sites){
        int i=site.id;const auto& r=a.rooms[i];
        auto pos=std::find_if(cuts.begin(),cuts.end(),[&](const Clearing& c){
            return c.x==r.center.x&&c.z==r.center.z&&std::min(c.w,c.h)>7;
        });
        if(pos==cuts.end())throw std::runtime_error("missing clearing");
        auto before=*pos;
        Footprint f{i,Lobe(before),{},{},std::min(5.2f,.29f*float(std::min(before.w,before.h)))};
        if(m.landscape.roomOutlines){
            // Replay only the local room pattern to identify which survey
            // ellipses belong to this room. Use the actual matching cuts.
            uint32_t seed=uint32_t(a.visualSeed);
            auto addPocket=[&](Clearing c){
                auto found=std::find_if(cuts.begin(),cuts.end(),[&](auto& p){
                    return p.x==c.x&&p.z==c.z&&p.w==c.w&&p.h==c.h;
                });
                if(found!=cuts.end())f.parts.emplace_back(*found);
            };
            {
            visitCanyonPockets(seed,i,before,addPocket);
            }
            if(!f.parts.empty()){
                auto bay=std::next(pos);
                if(bay!=cuts.end()&&bay->w==6.6&&bay->h==5.5)f.parts.emplace_back(*bay);
                for(auto e:r.passages){
                    if(e>=data.originalPassages)continue;
                    auto& line=a.canyon->trails.at(e);
                    for(size_t j=0;j+1<line.size();j+=4){
                        if(planarDistance(line[j],site.origin)>std::max(before.w,before.h)+14)continue;
                        auto v=horizontal(sub(line[std::min(line.size()-1,j+4)],line[j]));
                        f.arms.push_back({line[j],v,1/std::max(.0001f,dot(v,v))});
                    }
                }
            }
        }
        if(!f.parts.empty()){
            auto keep=[&](Vector3 q){
                float base=f.envelope.d(q);
                if(base>1.5f || base < -f.inset-1) return;
                if(f.distance(q,base)>-1.f)f.preserve.push_back(q);
            };
            for(auto& b:data.inputs.cover)keep(mul(add(b.min,b.max),.5f));
            keep(r.objective);keep(r.reward);keep(r.entry);keep(r.exit);
            for(auto p:data.inputs.occupants)keep(p);
        }
        shapes.push_back(std::move(f));
    }
}
}
