#pragma once
#include "world/Campaign.hpp"
#include "world/TownCharacters.hpp"

namespace dw {
enum class ArrivalStage { None, Conductor, Tent, MorningConductor, Commander, Trail, Searching, Report, Complete,
                          RourkeTrail, RourkeSearching, EleanorResponse, AccountComplete,
                          Station, Lamp, Release, SignalGate, ReportSignal, CorrectSketch, RecognisePump, EleanorReady,
                          DrainGate, ReportDrain, CorrectPistol, MercerReady, WheelGate, Wheelwright, ReportDesk, Unsigned, Boarding, Departed };
struct QuestLine { std::string speaker, text; };
struct QuestMarker {
    std::string title, instruction, action, symbol;
    Vector3 position{}, approach{};
    float radius = 2.2f;
};
// Small, persisted story prototype. Scene references are resolved on each map load;
// quest progress belongs to the campaign, not to the editable town document.
class ArrivalQuest {
  public:
    static ArrivalStage stage(const WorldState &world);
    static bool morning(const WorldState &world) { const auto s=stage(world);return s>=ArrivalStage::MorningConductor && s<=ArrivalStage::AccountComplete; }
    static bool tutorialReady(const WorldState &world) { const auto s=stage(world);return s==ArrivalStage::Trail||s==ArrivalStage::Searching; }
    static bool testimonyReady(const WorldState &world) { const auto s=stage(world);return s==ArrivalStage::RourkeTrail||s==ArrivalStage::RourkeSearching||s==ArrivalStage::SignalGate||s==ArrivalStage::DrainGate||s==ArrivalStage::WheelGate; }
    static bool ready(const WorldState &world) { return tutorialReady(world)||testimonyReady(world); }
    static void begin(CampaignStore &campaign);
    static void advance(CampaignStore &campaign, ArrivalStage expected);
    static std::vector<QuestLine> dialogue(ArrivalStage stage);
    static size_t benchLine(const WorldState &world);
    static const char *reportEffect(bool spent,bool amend);
    static std::vector<QuestLine> farewell(const WorldState &world);
    static constexpr const char *Claim =
        "I was at the white stake. Bell was on the pump step. I saw him draw first.";
    static constexpr const char *Lesson = "Two to answer. Tom always gives me one more.";
    static constexpr const char *Objective = "Signal the missing crew from the mast.";
    static constexpr const char *Letter =
        "Father, the northern cutting is not on the route you showed the lieutenant. "
        "I have put the survey sheets back in the leather case. Please tell him yourself why we are going there. "
        "You asked me to come west and learn to stand on my own feet. Then let me ask questions without calling it weakness. "
        "Eleanor";
    void locate(const TownDocument &scene, const HubWorld &ground);
    std::optional<QuestMarker> marker(const WorldState &world, const TownCharacters &residents,
                                     const HubWorld &ground) const;
    TownCharacter conductor;
  private:
    std::optional<Vector3> tent_, bedApproach_;
};
}
