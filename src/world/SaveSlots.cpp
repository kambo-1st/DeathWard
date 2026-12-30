#include "world/SaveSlots.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <stdexcept>

namespace dw {
std::filesystem::path SaveSlots::path(size_t slot) const {
    if (slot >= Count) throw std::out_of_range("Save slot must be between 1 and 3");
    return directory_ / ("slot-" + std::to_string(slot + 1) + ".save");
}
SaveSlot SaveSlots::inspect(size_t slot) const {
    SaveSlot result;
    result.file = path(slot);
    try {
        if (!std::filesystem::exists(result.file)) return result;
        CampaignStore campaign(result.file);
        result.state = SlotState::Ready;
        const auto &data = campaign.data();
        const auto stage = ArrivalQuest::stage(data.world);
        result.opening = stage == ArrivalStage::None && data.liveExpedition.empty();
        result.interrupted = data.pending.has_value() && data.liveExpedition.empty();
        result.expeditions = data.history.size();
        result.journey = data.world.journey();
        if(result.journey==Journey::Signal) {
            result.chapter = stage>=ArrivalStage::ReportDesk?"The Railway Report":
                             stage==ArrivalStage::MercerReady?WheelExpeditionTitle:
                             stage==ArrivalStage::EleanorReady?DrainExpeditionTitle:signalTitle(data.world.signalLead());
            result.detail = data.pending ? "Resume floor "+std::to_string(data.pending->floor+1)+
                " / "+std::to_string(data.pending->floorCount) : result.opening ? "Westbound" :
                stage==ArrivalStage::Station ? "Ask the conductor" :
                stage==ArrivalStage::Lamp ? "Find Mrs. Pike" :
                stage==ArrivalStage::Release ? "Talk to Lt. Mercer" :
                stage==ArrivalStage::ReportSignal ? "Tell Mrs. Pike" :
                stage==ArrivalStage::CorrectSketch ? "Check the sketch" :
                stage==ArrivalStage::RecognisePump ? "Show Eleanor the pump" :
                stage==ArrivalStage::DrainGate ? "Leave as Eleanor" :
                stage==ArrivalStage::ReportDrain ? "Tell Mrs. Pike about Tom" :
                stage==ArrivalStage::CorrectPistol ? "Check the graduate's notes" :
                stage==ArrivalStage::WheelGate ? "Leave as Mercer" :
                stage==ArrivalStage::Wheelwright ? "Settle the wheel account" :
                stage==ArrivalStage::ReportDesk ? "Meet the clerk" :
                stage==ArrivalStage::Unsigned ? "Unsigned railway report" :
                stage==ArrivalStage::Boarding ? "See the graduate off" :
                stage==ArrivalStage::Departed ? "Act I complete" :
                stage==ArrivalStage::MercerReady ? "Mercer ready" :
                stage==ArrivalStage::EleanorReady ? "Eleanor ready" : "Caleb Rourke at the gate";
            return result;
        }
        switch (stage) {
        default: throw std::runtime_error("Invalid stage for the original journey");
        case ArrivalStage::None: result.chapter = "Westbound"; result.detail = "Aboard the evening train"; break;
        case ArrivalStage::Conductor: result.chapter = "An unexpected stop"; result.detail = "Speak to the conductor"; break;
        case ArrivalStage::Tent: result.chapter = "Shelter for the night"; result.detail = "Find your tent in the camp"; break;
        case ArrivalStage::MorningConductor: result.chapter = "Still stranded"; result.detail = "Ask about the morning departure"; break;
        case ArrivalStage::Commander: result.chapter = "Something is wrong"; result.detail = "Speak to the fort commander"; break;
        case ArrivalStage::Trail: result.chapter = "The lost survey"; result.detail = "Recover Bell's records"; break;
        case ArrivalStage::Searching: result.chapter = "The lost survey"; result.detail = "Retry the recovery trail"; break;
        case ArrivalStage::Report: result.chapter = "The recovered papers"; result.detail = "Report to the commander"; break;
        case ArrivalStage::Complete: result.chapter = "He died fighting"; result.detail = "Hear Caleb Rourke's account"; break;
        case ArrivalStage::RourkeTrail: result.chapter = "Rourke's account"; result.detail = "Follow his route into the badlands"; break;
        case ArrivalStage::RourkeSearching: result.chapter = "Rourke's account"; result.detail = "Continue the investigation"; break;
        case ArrivalStage::EleanorResponse: result.chapter = "Another account"; result.detail = "Speak to Eleanor Bell"; break;
        case ArrivalStage::AccountComplete: result.chapter = "Questions remain"; result.detail = "Rourke's account examined"; break;
        }
        if(!data.liveExpedition.empty()){result.chapter="Expedition in progress";result.detail="Resume floor "+std::to_string(data.pending->floor+1)+" / "+std::to_string(data.pending->floorCount);}
        if (result.interrupted) result.detail = "Interrupted at floor "+std::to_string(data.pending->floor+1)+
            " / "+std::to_string(data.pending->floorCount)+": return to the fort";
    } catch (const std::exception &e) {
        result.state = SlotState::Unavailable;
        result.chapter = "Save unavailable";
        result.detail = "The original file has been kept";
        result.error = e.what();
    }
    return result;
}
SaveSlot SaveSlots::start(size_t slot, Journey journey) const {
    const auto info = inspect(slot);
    if (info.state == SlotState::Unavailable) throw std::runtime_error(info.error);
    if (info.state == SlotState::Empty) {
        CampaignStore campaign(info.file);
        campaign.startJourney(journey);
        return inspect(slot);
    }
    if(info.journey!=journey)throw std::runtime_error("Slot belongs to a different journey. Save preserved.");
    if(journey==Journey::Signal && !info.opening) {
        // Only a selected slot pays for reconstruction. Browsing stays read-only.
        CampaignStore campaign(info.file);
        if(campaign.data().world.journey()!=journey)
            throw std::runtime_error("Selected journey changed. Save preserved.");
        if(campaign.data().pending)decodeExpedition(campaign.data().liveExpedition,*campaign.data().pending);
    }
    return info;
}
}
