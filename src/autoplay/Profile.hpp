#pragma once
#include "core/Types.hpp"
#include <filesystem>
#include <optional>
#include <string_view>

namespace dw::autoplay {
enum class Risk { Cautious, Balanced, Bold };
enum class Canoes { Auto, Prefer, Off };
const char *riskName(Risk risk);
int parseFloorLimit(std::string_view value);

// These numbers describe simulated input, never attributes of the game character.
// The original controller is the default expert and the comparison control.
struct Profile {
    std::string name="expert";
    int combatTicks=7;
    float aimSpreadPercent=0;
    int dodgeDelayTicks=0, dodgePercent=100;
    Risk risk=Risk::Cautious;
    uint64_t behaviorSeed=1;
    Canoes canoes=Canoes::Auto;
    bool useActive=true, adaptiveRewards=true, adaptiveShop=true;
    bool operator==(const Profile &) const =default;
    std::string json() const;
    static Profile load(const std::filesystem::path &file);
};

struct ProfileOptions {
    std::string selection;
    std::optional<Risk> risk;
    std::optional<uint64_t> seed;
    static bool accepts(std::string_view flag);
    bool configured() const {return !selection.empty() || risk || seed;}
    void set(std::string_view flag,std::string_view value);
    std::vector<Profile> resolve(bool headless) const;
};
} // namespace dw::autoplay
