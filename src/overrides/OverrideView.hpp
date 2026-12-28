#pragma once
#include "core/VisualSettings.hpp"
#include "core/VisualStyle.hpp"
#include <stdexcept>
namespace dw {
// Experiment presentation, separate from gameplay balance and platform/audio preferences.
// River generation is deliberately excluded: it belongs to the map-generation policy.
struct OverrideView {
    int vegetation=250,shotSize=35,frameCap=60;
    bool groundDetail=true,visualHelpers=false,sandstorm=false,extendCliffs=true;
    VisualStyle style=VisualStyle::Original;
    CombatEffects combatEffects;
    int backgroundCliffLift=VisualSettings::MaxBackgroundCliffLift;
    PassageScenery passageScenery=VisualSettings{}.passageScenery;
    CreekStyles creekStyles;
    BreakableCover breakableCover=DefaultBreakableCover;
    bool operator==(const OverrideView &) const=default;
    void validate()const {
        if(!validBreakableCover(int(breakableCover)))
            throw std::runtime_error("Unknown breakable cover model");
        if(!validPassageScenery(int(passageScenery)))
            throw std::runtime_error("Unknown canyon passage scenery");
        if(!creekStyles.vistas.valid())throw std::runtime_error("Invalid vista chance, count or scale");
        if(!creekStyles.placement.valid())
            throw std::runtime_error("Invalid creek or landslide settings");
        if(backgroundCliffLift<0 || backgroundCliffLift>VisualSettings::MaxBackgroundCliffLift)
            throw std::runtime_error("Background cliff lift must be between 0 and 8 percent");
        if(!combatEffects.valid())throw std::runtime_error("Invalid combat effect counts, intensity, size or lifetime");
        if(vegetation<0||vegetation>VisualSettings::MaxVegetation||shotSize<15||shotSize>100||
           frameCap<0||frameCap>1000||int(style)<0||style>=VisualStyle::Count)
            throw std::runtime_error("Invalid View settings: vegetation 0-500%, shot size 15-100%, FPS 0-1000, or unsupported visual style");
    }
    void applyVisuals(VisualSettings &v)const {
        v.vegetation=vegetation;v.shotSize=shotSize;v.groundDetail=groundDetail;v.visualHelpers=visualHelpers;
        v.extendCliffs=extendCliffs;
        v.backgroundCliffLift=backgroundCliffLift;
        v.passageScenery=passageScenery;
        v.creekStyles=creekStyles;
        v.breakableCover=breakableCover;
        v.combatEffects=combatEffects;
    }
    std::string revision()const {
        auto key=std::to_string(vegetation)+"/"+std::to_string(shotSize)+"/"+std::to_string(frameCap)+"/"+
            std::to_string(groundDetail)+std::to_string(visualHelpers)+std::to_string(sandstorm)+"/"+std::to_string(int(style));
        for(const auto &s:{combatEffects.dodge,combatEffects.hit,combatEffects.death})
            key+="/"+std::to_string(s.count)+"/"+std::to_string(s.intensity)+"/"+std::to_string(s.size)+"/"+std::to_string(s.lifetime);
        if (!extendCliffs) key+="/detached";
        if (breakableCover!=DefaultBreakableCover)
            key+="/cover-"+std::to_string(int(breakableCover));
        if (backgroundCliffLift!=VisualSettings::MaxBackgroundCliffLift)
            key+="/cliffs-"+std::to_string(backgroundCliffLift);
        if (passageScenery!=PassageScenery::Original)
            key+="/passages-"+std::to_string(int(passageScenery));
        if (!creekStyles.erosion) key+="/no-erosion";
        if (!creekStyles.driedMud) key+="/no-mud";
        if (!creekStyles.continuousCreeks) key+="/no-continuous-creeks";
        if (!creekStyles.mineApproach) key+="/no-mine-approach";
        if (!creekStyles.floodDebris) key+="/no-flood-debris";
        if (!creekStyles.wagonWreck) key+="/no-wagon-wreck";
        if (creekStyles.cactusValley) key+="/cactus-valley";
        if (creekStyles.dryRiverBasin) key+="/dry-river-basin";
        if (!creekStyles.collapsedCanyon) key+="/no-collapsed-canyon";
        if (creekStyles.desertOasis) key+="/desert-oasis";
        if (!creekStyles.abandonedSettlement) key+="/no-abandoned-settlement";
        if (creekStyles.windExposedPlateau) key+="/wind-exposed-plateau";
        if (creekStyles.ancientRuins) key+="/ancient-ruins";
        if (creekStyles.erodedSandstone) key+="/eroded-sandstone";
        if (creekStyles.openVistas) key+="/open-vistas";
        if (creekStyles.vistas!=VistaSettings{}) {
            key+="/vistas-"+std::to_string(creekStyles.vistas.limit)+std::to_string(creekStyles.vistas.eagle);
            for (bool enabled:creekStyles.vistas.enabled)key+=std::to_string(enabled);
            const auto &v=creekStyles.vistas;
            if(v.chance!=100)key+="/vista-chance-"+std::to_string(v.chance);
            if(!v.join)key+="/separate-vistas";
            if(!v.openBanks)key+="/enclosed-banks";
            if(v.scale!=VistaScale::Original)key+="/vista-scale-"+std::to_string(int(v.scale));
            if(v.ridges)key+="/ridges";
            if (!v.defaultLife())
                for (bool on:{v.chimney,v.horses,v.windmill,v.campfire})key+=std::to_string(on);
        }
        if (!creekStyles.wateringStop) key+="/no-watering-stop";
        if (!creekStyles.overnightCamp) key+="/no-overnight-camp";
        if (!creekStyles.prospector) key+="/no-prospector";
        if (!creekStyles.cliffStones) key+="/no-cliff-stones";
        if (!creekStyles.riverbankStones) key+="/no-bank-stones";
        if (!creekStyles.riverbankPlants) key+="/no-bank-plants";
        if (!creekStyles.lakes) key+="/no-dry-lakes";
        const auto &t=creekStyles.placement;
        if (!t.windArch) key+="/no-wind-arch";
        if (t.mountainPasses) key+="/mountain";
        if (t.riverbankTrails) key+="/riverbank";
        if (t!=TrailTuning{})
            key+="/trails-"+std::to_string(t.creekLimit)+"-"+std::to_string(t.slideLimit)+"-"+
                 std::to_string(t.reachPercent)+"-"+std::to_string(t.lakeChance)+"-"+
                 std::to_string(t.lakeSizePercent)+"-"+std::to_string(t.extraGap);
        return key;
    }
};
}
