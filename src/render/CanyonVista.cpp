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
        if(site.scale!=VistaScale::Expansive)continue;
        if(!site.clear(arena,view.surface) || !site.solid(view) ||
           std::any_of(sites.begin(),sites.end(),[&](const CanyonVista &other){
               return &other!=&site && !site.separate(other);
           }))site.scale=VistaScale::Original;
    }
}

float CanyonVista::stream(float x) const { return along(channel(x/span())); }
float CanyonVista::streamWidth(float x) const { return span()*channelWidth(x/span()); }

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
