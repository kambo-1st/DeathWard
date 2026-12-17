#pragma once
#include "core/VisualSettings.hpp"
#include "core/VisualStyle.hpp"
#include <stdexcept>
namespace dw {
// Experiment presentation, separate from gameplay balance and platform/audio preferences.
// River generation is deliberately excluded: it belongs to the map-generation policy.
struct OverrideView {
    int vegetation=250,shotSize=35,frameCap=60;
    bool groundDetail=true,visualHelpers=false,sandstorm=false;
    VisualStyle style=VisualStyle::Original;
    CombatEffects combatEffects;
    bool operator==(const OverrideView &) const=default;
    void validate()const {
        if(!combatEffects.valid())throw std::runtime_error("Invalid combat effect counts, intensity, size or lifetime");
        if(vegetation<0||vegetation>VisualSettings::MaxVegetation||shotSize<15||shotSize>100||
           frameCap<0||frameCap>1000||int(style)<0||style>=VisualStyle::Count)
            throw std::runtime_error("Invalid View settings: vegetation 0-500%, shot size 15-100%, FPS 0-1000, or unsupported visual style");
    }
    void applyVisuals(VisualSettings &v)const {
        v.vegetation=vegetation;v.shotSize=shotSize;v.groundDetail=groundDetail;v.visualHelpers=visualHelpers;
        v.combatEffects=combatEffects;
    }
    std::string revision()const {
        auto key=std::to_string(vegetation)+"/"+std::to_string(shotSize)+"/"+std::to_string(frameCap)+"/"+
            std::to_string(groundDetail)+std::to_string(visualHelpers)+std::to_string(sandstorm)+"/"+std::to_string(int(style));
        for(const auto &s:{combatEffects.dodge,combatEffects.hit,combatEffects.death})
            key+="/"+std::to_string(s.count)+"/"+std::to_string(s.intensity)+"/"+std::to_string(s.size)+"/"+std::to_string(s.lifetime);
        return key;
    }
};
}
