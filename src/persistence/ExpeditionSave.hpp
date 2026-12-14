#pragma once
#include "combat/Simulation.hpp"
#include "core/BalancePreset.hpp"
#include "core/CanyonDust.hpp"
#include "world/HubDefinition.hpp"
namespace dw {
// The crossing has an immutable, two-level terrain mesh outside the campaign
// format. Its checkpoint is valid only for the same short-dev layout and rules.
void saveCrossing(const std::filesystem::path &file,const Simulation &run,const BalancePreset &preset,
                  const std::optional<CanyonDust::Cloud> &dust={});
std::unique_ptr<Simulation> loadCrossing(const std::filesystem::path &file,const Simulation &current,const BalancePreset &preset,
                                         CanyonDust *dust=nullptr);
// Stored atomically with Campaign.pending. Presets remain independent files.
struct ExpeditionSave {
    std::unique_ptr<Simulation> run;
    std::optional<CanyonDust::Cloud> dust;
    BalancePreset applied, draft;
    std::optional<BalancePreset> next;
    bool canyonRiver=true;
    HubKind hub=HubKind::BlackCreek;
};
std::string encodeExpedition(const Simulation &run,const BalancePreset &applied,
                             const BalancePreset &draft,const std::optional<BalancePreset> &next,HubKind hub=HubKind::BlackCreek,
                             const std::optional<CanyonDust::Cloud> &dust={});
ExpeditionSave decodeExpedition(const std::string &bytes,const RunSummary &pending,
                               std::shared_ptr<const MechanicsLibrary> mechanics=defaultMechanics());
}
