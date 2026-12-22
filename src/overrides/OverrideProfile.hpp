#pragma once
#include "world/CanyonLandscape.hpp"
#include "core/BalancePreset.hpp"
#include "overrides/OverrideView.hpp"
#include <optional>
#include <span>
#include <vector>
namespace dw {
struct ExpeditionPlan;
enum class OverrideValueKind { Integer, Decimal, Boolean, Choice };
struct OverrideSetting {
    const char *id, *category, *label, *keywords, *help, *units, *timing;
    OverrideValueKind kind;
    double minimum, maximum, step;
    float BalancePreset::*member;
    double (*read)(const BalancePreset &)=nullptr;
    void (*write)(BalancePreset &,double)=nullptr;
    const char *group="General", *choices="";
    bool rebuild=false, readOnly=false;
    double quantum=0; // Discrete display units, e.g. two tiles or half a heart.
    void (*copyBaseline)(BalancePreset &,const BalancePreset &)=nullptr;
    double (*viewRead)(const OverrideView &)=nullptr;
    void (*viewWrite)(OverrideView &,double)=nullptr;
    std::string format(double value) const;
};
std::span<const OverrideSetting> overrideSettings();
struct OverrideProfile {
    std::string name="My experiment", baseRevision;
    double extraDynamiteChance=0;
    std::optional<BalancePreset> baseline, balance;
    std::optional<OverrideView> viewBaseline, view;
    int enemyCopies=4;
    static constexpr int DefaultCanyonRooms=9,DefaultCanyonPopulation=1;
    int elevatedRoomPercent=100;
    CanyonLandscape landscape;
    int canyonRooms=DefaultCanyonRooms, canyonPopulation=DefaultCanyonPopulation;
    bool canyonMineMap=true, canyonGrowth=true, canyonRiver=true;
    int roomsOnFloor(const ExpeditionPlan &plan,int floor) const;
    bool importedBalance=false;
    bool operator==(const OverrideProfile &) const;
    double value(const std::string &id) const;
    double baselineValue(const std::string &id) const;
    void setValue(const std::string &id,double value);
    void bind(const BalancePreset &base,int copies);
    void validate() const;
    std::vector<std::string> changesFrom(const OverrideProfile &other) const;
    std::vector<std::string> forcedOptions() const;
    std::string dynamiteSummary() const;
    std::string json() const;
    void save(const std::filesystem::path &path) const;
    static OverrideProfile parse(const std::string &bytes);
    static OverrideProfile load(const std::filesystem::path &path);
};
} // namespace dw
