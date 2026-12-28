#pragma once
#include "platform/Browser.hpp"
#include "core/CombatEffects.hpp"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <string>

namespace dw {
// Presentation only. All three use the same saved breakable and reward roll.
enum class BreakableCover { PackRatNest = 0, Tumbleweeds = 1, BuffaloDung = 2 };
// Keep saved choices stable when changing the default for unconfigured games.
inline constexpr BreakableCover DefaultBreakableCover = BreakableCover::BuffaloDung;
inline bool validBreakableCover(int value) {
    return value >= 0 && value <= int(BreakableCover::BuffaloDung);
}

// Preserve the original bank experiment's saved IDs. The ground treatments
// always start from the original cliff geometry.
enum class PassageScenery { Original, Mixed, Gorge, Valley, CreeksAndSlides, DryCreek, Landslide };
inline bool validPassageScenery(int value) {
    return value >= 0 && value <= int(PassageScenery::Landslide);
}
struct TrailTuning {
    // Choices 0..3 are explicit caps. Automatic preserves each saved mode's
    // own density, including the original isolated previews.
    static constexpr int Automatic = 4;
    int creekLimit = Automatic, slideLimit = Automatic;
    int reachPercent = 100, lakeChance = 67, lakeSizePercent = 100;
    int extraGap = 0;
    bool mountainPasses = false, riverbankTrails = false;
    bool windArch = true;
    bool operator==(const TrailTuning &) const = default;
    bool valid() const {
        return creekLimit>=0 && creekLimit<=Automatic && slideLimit>=0 && slideLimit<=Automatic &&
               reachPercent>=50 && reachPercent<=150 && lakeChance>=0 && lakeChance<=100 &&
               lakeSizePercent>=50 && lakeSizePercent<=150 && extraGap>=0 && extraGap<=5;
    }
};
enum class VistaKind { Cabin, Ranch, Mine, Oasis, Canyon, Count };
enum class VistaScale { Original, Intimate, Expansive, Varied, Wide };
struct VistaSettings {
    int limit = 2;
    int chance = 100;
    std::array<bool, size_t(VistaKind::Count)> enabled{true,true,true,true,true};
    VistaScale scale = VistaScale::Original;
    bool join = true;
    bool ridges = false;
    bool eagle = true;
    bool chimney = true, horses = true, windmill = true, campfire = true;
    bool openBanks = true;
    bool defaultLife() const { return chimney && horses && windmill && campfire; }
    bool valid() const {
        return limit>=1 && limit<=2 && chance>=0 && chance<=100 &&
               scale>=VistaScale::Original && scale<=VistaScale::Wide;
    }
    bool operator==(const VistaSettings &) const = default;
};
struct CreekStyles {
    bool erosion = true;
    bool driedMud = true;
    bool lakes = true;
    TrailTuning placement{};
    bool riverbankPlants = true;
    bool cliffStones = true, riverbankStones = true;
    bool continuousCreeks = true;
    bool mineApproach = true;
    bool wagonWreck = true, floodDebris = true;
    bool prospector = true;
    bool overnightCamp = true;
    bool wateringStop = true;
    bool openVistas = true;
    VistaSettings vistas;
    bool cactusValley = false;
    bool dryRiverBasin = false;
    bool collapsedCanyon = true;
    bool desertOasis = false;
    bool erodedSandstone = false;
    bool abandonedSettlement = true;
    bool ancientRuins = false;
    bool windExposedPlateau = false;
    bool operator==(const CreekStyles &) const = default;
};

struct VisualSettings {
    static constexpr int MaxVegetation = 500;
    static constexpr int MaxBackgroundCliffLift = 8;
    int vegetation = 250;
    bool groundDetail = true;
    bool canyonRiver = true;
    bool visualHelpers = false;
    bool extendCliffs = true;
    // Presentation only, relative to the old friendly projectile width.
    int shotSize = 35;
    CombatEffects combatEffects;
    int backgroundCliffLift = MaxBackgroundCliffLift;
    PassageScenery passageScenery = PassageScenery::CreeksAndSlides;
    CreekStyles creekStyles;
    BreakableCover breakableCover = DefaultBreakableCover;
    bool operator==(const VisualSettings &) const = default;
};
inline VisualSettings loadVisualSettings(const std::filesystem::path &path) {
    std::ifstream file(path);
    std::string magic;
    int version = 0;
    VisualSettings settings;
    if (!(file >> magic >> version >> settings.vegetation) || magic != "DEATHWARD_VISUAL" ||
        (version < 1 || version > 41) || settings.vegetation < 0 ||
        settings.vegetation > VisualSettings::MaxVegetation)
        return {};
    if (version >= 2) {
        int detail = 0;
        if (!(file >> detail) || (detail != 0 && detail != 1))
            return {};
        settings.groundDetail = detail != 0;
    }
    if (version >= 3) {
        int river = 0;
        if (!(file >> river) || (river != 0 && river != 1))
            return {};
        settings.canyonRiver = river != 0;
    }
    if (version >= 4) {
        int helpers = 0;
        if (!(file >> helpers) || (helpers != 0 && helpers != 1))
            return {};
        settings.visualHelpers = helpers != 0;
    }
    if (version >= 5 && (!(file >> settings.shotSize) || settings.shotSize < 15 || settings.shotSize > 100))
        return {};
    if (version >= 6) {
        auto &fx = settings.combatEffects;
        for (auto *s : {&fx.dodge, &fx.hit, &fx.death})
            if (!(file >> s->count >> s->intensity >> s->size >> s->lifetime)) return {};
        if (!fx.valid()) return {};
    }
    if (version >= 7) {
        int extend = 0;
        if (!(file >> extend) || (extend != 0 && extend != 1))
            return {};
        settings.extendCliffs = extend != 0;
    }
    if (version >= 8 && (!(file >> settings.backgroundCliffLift) || settings.backgroundCliffLift < 0 ||
                         settings.backgroundCliffLift > VisualSettings::MaxBackgroundCliffLift))
        return {};
    if (version >= 9) {
        int mode;
        if (!(file >> mode) || !validPassageScenery(mode)) return {};
        settings.passageScenery = PassageScenery(mode);
    }
    if (version >= 10 && !(file >> settings.creekStyles.erosion >> settings.creekStyles.driedMud))
        return {};
    if (version >= 11 && !(file >> settings.creekStyles.lakes))
        return {};
    auto &t = settings.creekStyles.placement;
    if (version >= 12 && (!(file >> t.creekLimit >> t.slideLimit >> t.reachPercent >>
                           t.lakeChance >> t.lakeSizePercent >> t.extraGap) || !t.valid()))
        return {};
    if (version >= 13 && !(file >> t.mountainPasses >> t.riverbankTrails))
        return {};
    if (version >= 14 && !(file >> t.windArch))
        return {};
    if (version >= 15 && !(file >> settings.creekStyles.riverbankPlants))
        return {};
    if (version >= 16 && !(file >> settings.creekStyles.cliffStones >> settings.creekStyles.riverbankStones))
        return {};
    if (version >= 17 && !(file >> settings.creekStyles.continuousCreeks))
        return {};
    if (version >= 18 && !(file >> settings.creekStyles.mineApproach))
        return {};
    if (version >= 19 && !(file >> settings.creekStyles.wagonWreck >> settings.creekStyles.floodDebris))
        return {};
    if (version >= 20 && !(file >> settings.creekStyles.prospector))
        return {};
    if (version >= 21 && !(file >> settings.creekStyles.overnightCamp))
        return {};
    if (version >= 22 && !(file >> settings.creekStyles.wateringStop))
        return {};
    if (version >= 23 && !(file >> settings.creekStyles.openVistas))
        return {};
    if (version >= 24) {
        auto &v=settings.creekStyles.vistas;
        if (!(file >> v.limit >> v.eagle) || !v.valid())return {};
        for(auto &enabled:v.enabled)if(!(file >> enabled))return {};
        // A retired preview stored a sixth landscape bit only in v27.
        bool retired;
        if(version==27 && !(file >> retired))return {};
    }
    if (version >= 25 && !(file >> settings.creekStyles.cactusValley))
        return {};
    if (version >= 26) {
        auto &v=settings.creekStyles.vistas;
        if (!(file >> v.chimney >> v.horses >> v.windmill >> v.campfire)) return {};
    }
    if(version>=28 && !(file >> settings.creekStyles.vistas.ridges))return {};
    if(version>=29) {
        int scale;
        if(!(file >> scale) || (version<31 && scale>int(VistaScale::Varied)))return {};
        settings.creekStyles.vistas.scale=VistaScale(scale);
        if(!settings.creekStyles.vistas.valid())return {};
    }
    if(version>=30) {
        auto &v=settings.creekStyles.vistas;
        if(!(file >> v.chance) || !v.valid())return {};
    }
    if(version>=31 && !(file >> settings.creekStyles.vistas.join))return {};
    if(version>=32 && !(file >> settings.creekStyles.dryRiverBasin))return {};
    // Only the withdrawn v33 preview had a boarded excavation switch.
    if(version==33) {
        bool retired;
        if(!(file >> retired))return {};
    }
    if(version>=34 && !(file >> settings.creekStyles.collapsedCanyon))return {};
    if(version>=35 && !(file >> settings.creekStyles.desertOasis))return {};
    if(version>=36 && !(file >> settings.creekStyles.erodedSandstone))return {};
    if(version>=37 && !(file >> settings.creekStyles.abandonedSettlement))return {};
    if(version>=38 && !(file >> settings.creekStyles.ancientRuins))return {};
    if(version>=39 && !(file >> settings.creekStyles.windExposedPlateau))return {};
    if (version >= 40) {
        int style;
        if (!(file >> style) || !validBreakableCover(style)) return {};
        settings.breakableCover = BreakableCover(style);
    }
    if (version >= 41 && !(file >> settings.creekStyles.vistas.openBanks)) return {};
    return settings;
}
inline bool saveVisualSettings(const std::filesystem::path &path, VisualSettings settings) {
    const auto &t = settings.creekStyles.placement;
    if (!settings.creekStyles.vistas.valid() || !t.valid() || !settings.combatEffects.valid() || !validPassageScenery(int(settings.passageScenery)) ||
        !validBreakableCover(int(settings.breakableCover)) || settings.backgroundCliffLift < 0 ||
        settings.backgroundCliffLift > VisualSettings::MaxBackgroundCliffLift) return false;
    if (path.empty())
        return true;
    std::error_code error;
    if (!path.parent_path().empty())
        std::filesystem::create_directories(path.parent_path(), error);
    if (error)
        return false;
    std::ofstream file(path);
    const auto &fx = settings.combatEffects;
    const bool custom = fx != CombatEffects{};
    const auto &v=settings.creekStyles.vistas;
    const int version = !v.openBanks ? 41 :
                        settings.breakableCover != DefaultBreakableCover ? 40 :
                        settings.creekStyles.windExposedPlateau ? 39 :
                        settings.creekStyles.ancientRuins ? 38 :
                        !settings.creekStyles.abandonedSettlement ? 37 :
                        settings.creekStyles.erodedSandstone ? 36 :
                        settings.creekStyles.desertOasis ? 35 :
                        !settings.creekStyles.collapsedCanyon ? 34 :
                        settings.creekStyles.dryRiverBasin ? 32 :
                        !v.join || v.scale==VistaScale::Wide ? 31 :
                        v.chance!=100 ? 30 :
                        v.scale!=VistaScale::Original ? 29 :
                        v.ridges ? 28 :
                        !v.defaultLife() ? 26 :
                        settings.creekStyles.cactusValley ? 25 :
                        v != VistaSettings{} ? 24 :
                        !settings.creekStyles.openVistas ? 23 :
                        !settings.creekStyles.wateringStop ? 22 :
                        !settings.creekStyles.overnightCamp ? 21 :
                        !settings.creekStyles.prospector ? 20 :
                        !settings.creekStyles.wagonWreck || !settings.creekStyles.floodDebris ? 19 :
                        !settings.creekStyles.mineApproach ? 18 :
                        !settings.creekStyles.continuousCreeks ? 17 :
                        !settings.creekStyles.cliffStones || !settings.creekStyles.riverbankStones ? 16 :
                        !settings.creekStyles.riverbankPlants ? 15 :
                        !t.windArch ? 14 :
                        t.mountainPasses || t.riverbankTrails ? 13 :
                        t != TrailTuning{} ? 12 :
                        !settings.creekStyles.lakes ? 11 :
                        settings.creekStyles != CreekStyles{} ? 10 :
                        settings.passageScenery != PassageScenery::CreeksAndSlides ? 9 :
                        settings.backgroundCliffLift != VisualSettings::MaxBackgroundCliffLift ? 8 :
                        !settings.extendCliffs ? 7 : custom ? 6 : 5;
    file << "DEATHWARD_VISUAL " << version << '\n'
         << std::clamp(settings.vegetation, 0, VisualSettings::MaxVegetation) << '\n'
         << int(settings.groundDetail) << '\n'
         << int(settings.canyonRiver) << '\n'
         << int(settings.visualHelpers) << '\n'
         << std::clamp(settings.shotSize, 15, 100) << '\n';
    if (version >= 6)
        for (const auto &s : {fx.dodge, fx.hit, fx.death})
            file << s.count << ' ' << s.intensity << ' ' << s.size << ' ' << s.lifetime << '\n';
    if (version >= 7)
        file << int(settings.extendCliffs) << '\n';
    if (version >= 8)
        file << settings.backgroundCliffLift << '\n';
    if (version >= 9)
        file << int(settings.passageScenery) << '\n';
    if (version >= 10)
        file << settings.creekStyles.erosion << ' ' << settings.creekStyles.driedMud << '\n';
    if (version >= 11)
        file << settings.creekStyles.lakes << '\n';
    if (version >= 12)
        file << t.creekLimit << ' ' << t.slideLimit << ' ' << t.reachPercent << ' '
             << t.lakeChance << ' ' << t.lakeSizePercent << ' ' << t.extraGap << '\n';
    if (version >= 13)
        file << t.mountainPasses << ' ' << t.riverbankTrails << '\n';
    if (version >= 14)
        file << t.windArch << '\n';
    if (version >= 15)
        file << settings.creekStyles.riverbankPlants << '\n';
    if (version >= 16)
        file << settings.creekStyles.cliffStones << ' ' << settings.creekStyles.riverbankStones << '\n';
    if (version >= 17)
        file << settings.creekStyles.continuousCreeks << '\n';
    if (version >= 18)
        file << settings.creekStyles.mineApproach << '\n';
    if (version >= 19)
        file << settings.creekStyles.wagonWreck << ' ' << settings.creekStyles.floodDebris << '\n';
    if (version >= 20)
        file << settings.creekStyles.prospector << '\n';
    if (version >= 21)
        file << settings.creekStyles.overnightCamp << '\n';
    if (version >= 22)
        file << settings.creekStyles.wateringStop << '\n';
    if (version >= 23)
        file << settings.creekStyles.openVistas << '\n';
    if (version >= 24) {
        file << v.limit << ' ' << v.eagle;
        for(bool enabled:v.enabled)file << ' ' << enabled;
        file << '\n';
    }
    if (version >= 25)
        file << settings.creekStyles.cactusValley << '\n';
    if (version >= 26)
        file << v.chimney << ' ' << v.horses << ' ' << v.windmill << ' ' << v.campfire << '\n';
    if(version>=28)file << v.ridges << '\n';
    if(version>=29)file << int(v.scale) << '\n';
    if(version>=30)file << v.chance << '\n';
    if(version>=31)file << v.join << '\n';
    if(version>=32)file << settings.creekStyles.dryRiverBasin << '\n';
    if(version>=34)file << settings.creekStyles.collapsedCanyon << '\n';
    if(version>=35)file << settings.creekStyles.desertOasis << '\n';
    if(version>=36)file << settings.creekStyles.erodedSandstone << '\n';
    if(version>=37)file << settings.creekStyles.abandonedSettlement << '\n';
    if(version>=38)file << settings.creekStyles.ancientRuins << '\n';
    if(version>=39)file << settings.creekStyles.windExposedPlateau << '\n';
    if (version >= 40) file << int(settings.breakableCover) << '\n';
    if (version >= 41) file << v.openBanks << '\n';
    file.close();
    if (!file)
        return false;
    persistBrowserFiles();
    return true;
}
} // namespace dw
