#pragma once
#include "platform/Browser.hpp"
#include "core/CombatEffects.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>

namespace dw {
struct VisualSettings {
    static constexpr int MaxVegetation = 500;
    int vegetation = 250;
    bool groundDetail = true;
    bool canyonRiver = true;
    bool visualHelpers = false;
    // Presentation only, relative to the old friendly projectile width.
    int shotSize = 35;
    CombatEffects combatEffects;
    bool operator==(const VisualSettings &) const = default;
};
inline VisualSettings loadVisualSettings(const std::filesystem::path &path) {
    std::ifstream file(path);
    std::string magic;
    int version = 0;
    VisualSettings settings;
    if (!(file >> magic >> version >> settings.vegetation) || magic != "DEATHWARD_VISUAL" ||
        (version < 1 || version > 6) || settings.vegetation < 0 ||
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
    return settings;
}
inline bool saveVisualSettings(const std::filesystem::path &path, VisualSettings settings) {
    if (!settings.combatEffects.valid()) return false;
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
    file << "DEATHWARD_VISUAL " << (custom ? 6 : 5) << '\n'
         << std::clamp(settings.vegetation, 0, VisualSettings::MaxVegetation) << '\n'
         << int(settings.groundDetail) << '\n'
         << int(settings.canyonRiver) << '\n'
         << int(settings.visualHelpers) << '\n'
         << std::clamp(settings.shotSize, 15, 100) << '\n';
    if (custom)
        for (const auto &s : {fx.dodge, fx.hit, fx.death})
            file << s.count << ' ' << s.intensity << ' ' << s.size << ' ' << s.lifetime << '\n';
    file.close();
    if (!file)
        return false;
    persistBrowserFiles();
    return true;
}
} // namespace dw
