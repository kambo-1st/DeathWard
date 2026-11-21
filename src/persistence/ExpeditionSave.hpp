#pragma once
#include "combat/Simulation.hpp"
#include "core/BalancePreset.hpp"
#include "world/HubDefinition.hpp"
namespace dw {
// Stored atomically with Campaign.pending. Presets remain independent files.
struct ExpeditionSave {
    std::unique_ptr<Simulation> run;
    BalancePreset applied, draft;
    std::optional<BalancePreset> next;
    bool canyonRiver=true;
    HubKind hub=HubKind::BlackCreek;
};
std::string encodeExpedition(const Simulation &run,const BalancePreset &applied,
                             const BalancePreset &draft,const std::optional<BalancePreset> &next,HubKind hub=HubKind::BlackCreek);
ExpeditionSave decodeExpedition(const std::string &bytes,const RunSummary &pending,
                               std::shared_ptr<const MechanicsLibrary> mechanics=defaultMechanics());
}
