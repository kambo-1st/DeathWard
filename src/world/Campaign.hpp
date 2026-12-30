#pragma once
#include "core/Types.hpp"
#include "combat/ActiveItem.hpp"
#include "combat/Trinket.hpp"
#include "world/Expedition.hpp"
#include <filesystem>
#include <optional>
#include <set>

namespace dw {
inline constexpr const char *LegacyDaughterExpeditionTitle = "Before First Light";
inline constexpr const char *SurveyExpeditionTitle = "The Lost Survey";
inline constexpr const char *RourkeExpeditionTitle = "Rourke's Account";
inline constexpr const char *SignalExpeditionTitle = "The Signal";
inline constexpr const char *DrainExpeditionTitle = "The Drain";
inline constexpr const char *WheelExpeditionTitle = "The Wheel";
inline constexpr const char *signalTitle(WitnessAccount account) {
    if(account==WitnessAccount::Mercer)return WheelExpeditionTitle;
    return account==WitnessAccount::Eleanor?DrainExpeditionTitle:SignalExpeditionTitle;
}
enum class EndReason : int { Victory, Death, Retreat, Interrupted };
struct Npc {
    std::string name;
    std::string state = "alive";
    int relationship = 0;
};
struct WorldState {
    int population = 42, prosperity = 50, law = 50;
    bool minersRescued = false, bossDefeated = false, mineOpen = false, altarDestroyed = false;
    int mineDebt = 0;
    uint64_t completed = 0;
    uint64_t money = 0;
    uint32_t donationBank=0;
    uint16_t donationUnlocks=0;
    std::set<std::string> flags;
    Journey journey() const;
    WitnessAccount signalLead() const {
        if(flags.contains("wheel.started"))return WitnessAccount::Mercer;
        return flags.contains("drain.started")?WitnessAccount::Eleanor:WitnessAccount::Rourke;
    }
    std::array<Npc, 5> npcs{
        {{"Sheriff Cole"}, {"Mary Bell"}, {"Father Gabriel"}, {"Silas Reed"}, {"Dr. Whitmore"}}};
};
struct RunSummary {
    uint64_t id = 0, seed = 0;
    std::string version = ContentVersion, expedition = "Red Hollow Mine", startingContext;
    EndReason reason = EndReason::Retreat;
    bool rescued = false, bossKilled = false, altarDestroyed = false, interrupted = false;
    bool surveyRecovered = false;
    int floor = 0, floorCount = 1;
    ExpeditionPacing pacing = ExpeditionPacing::Classic;
    WitnessAccount account = WitnessAccount::None;
    std::vector<StoryEvidence> evidence;
    OilOrder oilOrder=OilOrder::Pending;
    Stats stats;
    uint64_t moneyCollected = 0;
    uint64_t moneySpent = 0;
    uint32_t donationBank=0;
    uint16_t donationUnlocks=0;
    std::vector<ItemKey> items;
    std::optional<ActiveItemState> activeItem;
    std::optional<ItemKey> heldTrinket;
    std::string mechanicsFingerprint;
    std::vector<std::string> consequences;
    Journey journey = Journey::Legacy;
    void validateEvidence() const;
};
struct Campaign {
    WorldState world;
    uint64_t nextRunId = 1;
    std::optional<RunSummary> pending;
    std::string liveExpedition; // Versioned snapshot paired atomically with pending.
    std::vector<RunSummary> history;
};
class CampaignStore {
  public:
    explicit CampaignStore(std::filesystem::path path);
    const Campaign &data() const {
        return campaign_;
    }
    const std::filesystem::path &path() const {
        return path_;
    }
    void startJourney(Journey journey);
    uint64_t begin(uint64_t seed, const std::string &expedition = "Red Hollow Mine",
                   ExpeditionPacing pacing = ExpeditionPacing::Compact);
    void beginSignal(const RunSummary &summary, std::string liveExpedition);
    void checkpoint(const RunSummary &summary, std::string liveExpedition = {});
    RunSummary resolve(const RunSummary &summary, EndReason reason);
    bool recover();
    void reset();
    void setFlag(const std::string &flag, bool value);
    static const char *reportLine(bool spent,bool amend);
    void signReport(bool amend);
    static std::string worldContext(const WorldState &world);
    static std::filesystem::path defaultPath();

  private:
    std::filesystem::path path_;
    Campaign campaign_;
    void commit(Campaign next);
};
std::string outcomeTitle(const RunSummary &summary);
std::string npcDialogue(const WorldState &world, size_t npc);
} // namespace dw
