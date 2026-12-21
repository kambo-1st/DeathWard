#include "autoplay/Profile.hpp"
#include <nlohmann/json.hpp>
#include <charconv>
#include <fstream>
#include <limits>
#include <stdexcept>

namespace dw::autoplay {
namespace {
using Json=nlohmann::json;
Risk parseRisk(std::string_view name) {
    if(name=="cautious")return Risk::Cautious;
    if(name=="balanced")return Risk::Balanced;
    if(name=="bold")return Risk::Bold;
    throw std::invalid_argument("Autoplay risk must be cautious, balanced or bold");
}
}

int parseFloorLimit(std::string_view value) {
    if(value=="all")return std::numeric_limits<int>::max();
    int count=0;
    const auto end=value.data()+value.size();
    const auto result=std::from_chars(value.data(),end,count);
    if(result.ec!=std::errc{} || result.ptr!=end || count<1 || count>8)
        throw std::invalid_argument("Autoplay floors must be 1..8 or all");
    return count;
}

const char *riskName(Risk risk) {
    switch(risk) {
    case Risk::Cautious:return "cautious";
    case Risk::Balanced:return "balanced";
    case Risk::Bold:return "bold";
    }
    throw std::invalid_argument("Unknown autoplay risk");
}

std::string Profile::json() const {
    return Json{{"version",3},{"name",name},{"combat_ticks",combatTicks},
                {"aim_spread_percent",aimSpreadPercent},{"dodge_delay_ticks",dodgeDelayTicks},
                {"dodge_percent",dodgePercent},{"risk",riskName(risk)},{"behavior_seed",behaviorSeed},
                {"canoes",canoes==Canoes::Off?"off":canoes==Canoes::Prefer?"prefer":"auto"},
                {"use_active",useActive},{"adaptive_rewards",adaptiveRewards},{"adaptive_shop",adaptiveShop}}.dump(2)+"\n";
}

Profile Profile::load(const std::filesystem::path &file) {
    std::ifstream in(file);
    if(!in)throw std::invalid_argument("Expected beginner, average, expert or a readable autoplay profile file");
    try {
        const auto j=Json::parse(in);
        auto integer=[&](const char *key,int low,int high) {
            const auto &v=j.at(key);
            if(!v.is_number_unsigned() || v<low || v>high)
                throw std::invalid_argument(std::string(key)+" must be an integer in "+std::to_string(low)+".."+std::to_string(high));
            return v.get<int>();
        };
        const auto version=integer("version",1,3);
        if(!j.is_object() || j.size()!=(version==1?8u:version==2?11u:12u))
            throw std::invalid_argument("Expected a complete version 1, 2 or 3 autoplay profile");
        Profile p;
        if(version>=2) {
            const auto travel=j.at("canoes").get<std::string>();
            if(travel=="off")p.canoes=Canoes::Off;
            else if(travel=="prefer")p.canoes=Canoes::Prefer;
            else if(travel!="auto")throw std::invalid_argument("Expected auto, prefer or off for canoes");
            p.useActive=j.at("use_active").get<bool>();
            p.adaptiveRewards=j.at("adaptive_rewards").get<bool>();
            // Version 2 used one switch for both shop and menu decisions.
            p.adaptiveShop=version==2?p.adaptiveRewards:j.at("adaptive_shop").get<bool>();
        }
        p.name=j.at("name").get<std::string>();
        if(p.name.empty() || p.name.size()>20 || p.name.find_first_not_of(
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos)
            throw std::invalid_argument("Use 1 to 20 letters, digits, underscores or hyphens for the profile name");
        p.combatTicks=integer("combat_ticks",1,60);
        p.dodgeDelayTicks=integer("dodge_delay_ticks",0,p.combatTicks-1);
        p.dodgePercent=integer("dodge_percent",0,100);
        const auto &spread=j.at("aim_spread_percent");
        if(!spread.is_number() || spread<0 || spread>100)
            throw std::invalid_argument("aim_spread_percent must be in 0..100");
        p.aimSpreadPercent=spread.get<float>();
        p.risk=parseRisk(j.at("risk").get<std::string>());
        if(!j.at("behavior_seed").is_number_unsigned())throw std::invalid_argument("Expected an unsigned behavior_seed");
        p.behaviorSeed=j.at("behavior_seed").get<uint64_t>();
        return p;
    } catch(const std::exception &error) {
        throw std::invalid_argument("Invalid autoplay profile "+file.string()+" ("+error.what()+")");
    }
}

bool ProfileOptions::accepts(std::string_view flag) {
    return flag=="--autoplay-profile" || flag=="--behavior-seed" || flag=="--autoplay-risk";
}
void ProfileOptions::set(std::string_view flag,std::string_view value) {
    if(value.empty() || value.starts_with("--"))throw std::invalid_argument("Missing value for "+std::string(flag));
    if(flag=="--autoplay-profile")selection=value;
    else if(flag=="--autoplay-risk")risk=parseRisk(value);
    else if(flag=="--behavior-seed") {
        uint64_t number=0;
        const auto end=value.data()+value.size();
        const auto parsed=std::from_chars(value.data(),end,number);
        if(parsed.ec!=std::errc{} || parsed.ptr!=end)throw std::invalid_argument("--behavior-seed needs an unsigned whole number");
        seed=number;
    } else throw std::invalid_argument("Unknown autoplay option");
}
std::vector<Profile> ProfileOptions::resolve(bool headless) const {
    if(selection=="all" && !headless)throw std::invalid_argument("Use --headless for all three profiles at once");
    std::vector<Profile> profiles;
    for(const Profile &preset:std::array{Profile{"beginner",19,35,5,55,Risk::Bold},
                                         Profile{"average",12,16,2,85,Risk::Balanced},Profile{}})
        if(selection=="all" || preset.name==(selection.empty()?"expert":selection))profiles.push_back(preset);
    if(profiles.empty())profiles.push_back(Profile::load(selection));
    for(auto &p:profiles) {
        if(seed)p.behaviorSeed=*seed;
        if(risk)p.risk=*risk;
    }
    return profiles;
}
} // namespace dw::autoplay
