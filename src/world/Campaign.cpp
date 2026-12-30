#include "world/Campaign.hpp"
#include "world/ArrivalQuest.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "world/ShopProgress.hpp"
#include "platform/Browser.hpp"
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI
#define NOUSER
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace dw {
namespace {
constexpr const char *SignalFlag = "journey.signal";
uint64_t checksum(const std::string &text) {
    uint64_t h = 14695981039346656037ULL;
    for (unsigned char c : text) {
        h ^= c;
        h *= 1099511628211ULL;
    }
    return h;
}
void writeStats(std::ostream &out, const Stats &s) {
    out << std::setprecision(17) << s.duration << ' ' << s.bossDuration << ' ' << s.damageDealt << ' '
        << s.damageTaken << ' ' << s.shots << ' ' << s.projectiles << ' ' << s.kills << ' ' << s.explosions
        << ' ' << s.bounces << ' ' << s.splits << ' ' << s.ghosts << ' ' << s.maxProjectiles << ' '
        << s.maxDepth << ' ' << s.largestKillChain << ' ' << s.rooms << ' ' << s.suppressed << '\n';
}
void readStats(std::istream &in, Stats &s) {
    in >> s.duration >> s.bossDuration >> s.damageDealt >> s.damageTaken >> s.shots >> s.projectiles >>
        s.kills >> s.explosions >> s.bounces >> s.splits >> s.ghosts >> s.maxProjectiles >> s.maxDepth >>
        s.largestKillChain >> s.rooms >> s.suppressed;
    if (!std::isfinite(s.duration) || !std::isfinite(s.bossDuration) || !std::isfinite(s.damageDealt) ||
        !std::isfinite(s.damageTaken) || s.duration < 0)
        throw std::runtime_error("Invalid run statistics in save");
}
size_t count(std::istream &in, size_t limit) {
    size_t n = 0;
    if (!(in >> n) || n > limit)
        throw std::runtime_error("Invalid save collection size");
    return n;
}
void writeSummary(std::ostream &out, const RunSummary &s) {
    out << s.id << ' ' << s.seed << ' ' << std::quoted(s.version) << ' ' << std::quoted(s.expedition) << ' '
        << std::quoted(s.startingContext) << ' ' << int(s.reason) << ' ' << s.rescued << ' ' << s.bossKilled
        << ' ' << s.altarDestroyed << ' ' << s.interrupted << ' ' << s.moneyCollected << ' ' << s.moneySpent
        << ' ' << s.surveyRecovered << ' ' << s.floor << ' ' << s.floorCount << ' ' << int(s.account)
        << ' ' << int(s.pacing) << ' ' << std::quoted(s.mechanicsFingerprint) << ' ' << s.donationBank << ' ' << s.donationUnlocks;
    if(s.journey==Journey::Signal) {
        out << ' ' << int(s.journey);
        if(s.account==WitnessAccount::Mercer)out << ' ' << int(s.oilOrder);
    }
    out << '\n';
    writeStats(out, s.stats);
    out << s.items.size();
    for (auto id : s.items)
        out << ' ' << std::quoted(itemKeyText(id));
    out << '\n' << s.consequences.size() << '\n';
    for (const auto &line : s.consequences)
        out << std::quoted(line) << '\n';
    out << s.evidence.size() << '\n';
    for(const auto &e:s.evidence)out<<int(e.room)<<' '<<int(e.account)<<' '<<e.floor<<' '<<e.floorSeed<<'\n';
    out<<bool(s.activeItem);
    if(s.activeItem){s.activeItem->validate();out<<' '<<std::quoted(itemKeyText(s.activeItem->item))<<' '<<s.activeItem->charge;}
    out<<'\n'<<bool(s.heldTrinket);
    if(s.heldTrinket) {
        if(!supportedTrinket(*s.heldTrinket)||std::count(s.items.begin(),s.items.end(),*s.heldTrinket))throw std::runtime_error("Invalid trinket slot ownership");
        out<<' '<<std::quoted(itemKeyText(*s.heldTrinket));
    }
    out<<'\n';
}
RunSummary readSummary(std::istream &in, int version) {
    RunSummary s;
    int reason = 0;
    in >> s.id >> s.seed >> std::quoted(s.version) >> std::quoted(s.expedition) >>
        std::quoted(s.startingContext) >> reason >> s.rescued >> s.bossKilled >> s.altarDestroyed >>
        s.interrupted;
    if (version >= 2)
        in >> s.moneyCollected;
    if (version >= 3)
        in >> s.moneySpent;
    if (version >= 4)
        in >> s.surveyRecovered;
    if(version>=5) {
        int account=0;in>>s.floor>>s.floorCount>>account;
        if(account<0||account>int(WitnessAccount::Cole)||s.floorCount<1||s.floorCount>8||s.floor<0||s.floor>=s.floorCount)
            throw std::runtime_error("Invalid expedition progress in save");
        s.account=WitnessAccount(account);
    }
    if(version>=6) {
        int pacing=-1;in>>pacing;
        if(pacing<0||pacing>int(ExpeditionPacing::Compact))
            throw std::runtime_error("Invalid expedition pacing in save");
        s.pacing=ExpeditionPacing(pacing);
    }
    if (s.moneyCollected > MaxMoney || s.moneySpent > MaxMoney)
        throw std::runtime_error("Invalid money totals in save");
    if (reason < 0 || reason > 3)
        throw std::runtime_error("Invalid outcome in save");
    s.reason = EndReason(reason);
    if(version>=7)in>>std::quoted(s.mechanicsFingerprint);
    if(version>=13){uint64_t bank=0;in>>bank;if(!in||bank>UINT32_MAX)throw std::runtime_error("Invalid donation bank");s.donationBank=uint32_t(bank);}
    if(version>=14){unsigned flags=0;in>>flags;if(!in||flags>AllDonationMilestones)throw std::runtime_error("Invalid donation milestones");s.donationUnlocks=uint16_t(flags);}
    else s.donationUnlocks=donationMilestonesAt(s.donationBank);
    if(version==16) {
        int journey=-1;
        if(!(in>>journey)||journey!=int(Journey::Signal))throw std::runtime_error("Invalid Signal run identity");
        s.journey=Journey::Signal;
        if(s.account==WitnessAccount::Mercer) {
            int order=-1;
            if(!(in>>order)||order<0||order>int(OilOrder::Fired))throw std::runtime_error("Invalid oil order");
            s.oilOrder=OilOrder(order);
        }
    }
    readStats(in, s.stats);
    size_t n = count(in, 4096);
    for (size_t i = 0; i < n; ++i) {
        if(version>=7) {
            std::string key;in>>std::quoted(key);
            s.items.push_back(parseItemKey(key)); // Preserve IDs even if their package is absent.
        } else {
            int id=-1;in>>id;
            if(id<0||id>=ItemCount)throw std::runtime_error("Invalid saved item");
            s.items.push_back(ItemId(id));
        }
    }
    n = count(in, 100);
    for (size_t i = 0; i < n; ++i) {
        std::string line;
        in >> std::quoted(line);
        s.consequences.push_back(line);
    }
    if(version>=5) {
        const auto entries=count(in,4);
        for(size_t i=0;i<entries;++i) {
            int room=0,account=0;StoryEvidence e;in>>room>>account>>e.floor>>e.floorSeed;
            e.room=StoryRoom(room);e.account=WitnessAccount(account);
            s.evidence.push_back(e);
        }
        s.validateEvidence();
    }
    if(version>=8) {
        const auto occupied=count(in,1);
        if(occupied) {
            std::string key;int charge=-1;in>>std::quoted(key)>>charge;
            s.activeItem=ActiveItemState{parseItemKey(key),charge};s.activeItem->validate();
            if(version<12&&s.activeItem->item==IvBagKey)throw std::runtime_error("Unsupported saved active item");
            if(version<11&&s.activeItem->item==BookOfShadowsKey)throw std::runtime_error("Unsupported saved active item");
            if(std::count(s.items.begin(),s.items.end(),s.activeItem->item)!=1)
                throw std::runtime_error("Active slot ownership disagrees with saved inventory");
        }
    }
    if(version>=9) {
        const auto occupied=count(in,1);
        if(occupied) {
            std::string key;in>>std::quoted(key);s.heldTrinket=parseItemKey(key);
            if(!supportedTrinket(*s.heldTrinket)||(version<10&&*s.heldTrinket==WhipWormKey)||std::count(s.items.begin(),s.items.end(),*s.heldTrinket))throw std::runtime_error("Invalid saved trinket ownership");
        }
    }
    return s;
}
// Only a winning record advances the lead or commits the cargo outcome.
void validateSignalReturn(const Campaign &c) {
    if(c.world.journey()!=Journey::Signal)return;
    const auto &flags=c.world.flags;
    unsigned victories=0;
    bool oilSpent=false;
    auto validLead=[&](const RunSummary &run) {
        if(run.journey!=Journey::Signal)return false;
        switch(victories) {
        case 0:return run.account==WitnessAccount::Rourke;
        case 1:return run.account==WitnessAccount::Eleanor && flags.contains("drain.started");
        case 2:return run.account==WitnessAccount::Mercer && flags.contains("wheel.started");
        default:return false;
        }
    };
    for(const auto &s:c.history) {
        if(!validLead(s) || s.rescued!=(s.reason==EndReason::Victory))
            throw std::runtime_error("Invalid expedition history. Save preserved.");
        if(s.reason!=EndReason::Victory)continue;
        if(!s.bossKilled||s.evidence.size()!=4||s.floor+1!=s.floorCount||s.interrupted||!flags.contains("signal.released"))
            throw std::runtime_error("Incomplete expedition victory. Save preserved.");
        if(s.account==WitnessAccount::Mercer)oilSpent=spentOil(s.oilOrder);
        ++victories;
    }
    if(flags.contains("signal.returned")!=(victories>=1) || flags.contains("drain.returned")!=(victories>=2) ||
       flags.contains("wheel.returned")!=(victories==3) || flags.contains("wheel.oil_spent")!=oilSpent ||
       c.world.completed!=victories || (c.pending&&!validLead(*c.pending)))
        throw std::runtime_error("Return does not match history. Save preserved.");
    bool previous=victories>=1;
    for(auto flag:{"signal.answered","signal.corrected","signal.eleanor_ready","drain.started",
                   "drain.returned","drain.reported","drain.confessed","wheel.started","wheel.returned"}) {
        const bool current=flags.contains(flag);
        if(current&&!previous)throw std::runtime_error("Invalid conversation order. Save preserved.");
        previous=current;
    }
    const bool draft=flags.contains("report.draft"),amend=flags.contains("report.amended");
    const bool filed=draft||amend;
    const auto bench=ArrivalQuest::benchLine(c.world);
    if((bench && victories!=3) || (flags.contains("report.bench") &&
        bench+1!=ArrivalQuest::dialogue(ArrivalStage::Wheelwright).size()) ||
       (flags.contains("report.open")&&!flags.contains("report.bench")) ||
       (filed && (!flags.contains("report.open") || draft==amend || c.history.empty() ||
        c.history.back().consequences.empty() ||
        c.history.back().consequences.back()!=CampaignStore::reportLine(oilSpent,amend))) ||
       (flags.contains("report.departed")&&!filed))
        throw std::runtime_error("Invalid railway report. Save preserved.");
}
std::string serialize(const Campaign &c) {
    std::ostringstream out;
    const auto &w = c.world;
    out << c.nextRunId << ' ' << w.population << ' ' << w.prosperity << ' ' << w.law << ' ' << w.minersRescued
        << ' ' << w.bossDefeated << ' ' << w.mineOpen << ' ' << w.altarDestroyed << ' ' << w.mineDebt << ' '
        << w.completed << ' ' << w.money << ' ' << w.donationBank << ' ' << w.donationUnlocks << '\n';
    out << w.flags.size() << '\n';
    for (const auto &flag : w.flags)
        out << std::quoted(flag) << '\n';
    for (const auto &npc : w.npcs)
        out << std::quoted(npc.name) << ' ' << std::quoted(npc.state) << ' ' << npc.relationship << '\n';
    out << bool(c.pending) << '\n';
    if (c.pending)
        writeSummary(out, *c.pending);
    out << c.history.size() << '\n';
    for (const auto &s : c.history)
        writeSummary(out, s);
    out << std::quoted(c.liveExpedition) << '\n';
    return out.str();
}
Campaign deserialize(const std::string &payload, int version) {
    Campaign c;
    auto &w = c.world;
    std::istringstream in(payload);
    in >> c.nextRunId >> w.population >> w.prosperity >> w.law >> w.minersRescued >> w.bossDefeated >>
        w.mineOpen >> w.altarDestroyed >> w.mineDebt >> w.completed;
    if (version >= 2)
        in >> w.money;
    if(version>=13){uint64_t bank=0;in>>bank;if(!in||bank>UINT32_MAX)throw std::runtime_error("Invalid donation bank");w.donationBank=uint32_t(bank);}
    if(version>=14){unsigned flags=0;in>>flags;if(!in||flags>AllDonationMilestones)throw std::runtime_error("Invalid donation milestones");w.donationUnlocks=uint16_t(flags);}
    else w.donationUnlocks=donationMilestonesAt(w.donationBank);
    size_t n = count(in, 1024);
    for (size_t i = 0; i < n; ++i) {
        std::string flag;
        in >> std::quoted(flag);
        w.flags.insert(flag);
    }
    for (auto &npc : w.npcs)
        in >> std::quoted(npc.name) >> std::quoted(npc.state) >> npc.relationship;
    bool pending = false;
    in >> pending;
    if (pending)
        c.pending = readSummary(in, version);
    n = count(in, 100000);
    for (size_t i = 0; i < n; ++i)
        c.history.push_back(readSummary(in, version));
    if(version>=15)in>>std::quoted(c.liveExpedition);
    if((version==16)!=(w.journey()==Journey::Signal) ||
       (version==16 && (!w.flags.contains("journey.started") || (c.pending && c.liveExpedition.empty()))))
        throw std::runtime_error("Invalid journey or missing Signal snapshot. Original save preserved.");
    if(!c.liveExpedition.empty()&&!c.pending)throw std::runtime_error("Snapshot without a pending expedition");
    if (!in || c.nextRunId == 0 || w.population < 0 || w.prosperity < 0 || w.prosperity > 100 ||
        w.mineDebt < 0 || w.mineDebt > 50 || w.money > MaxMoney)
        throw std::runtime_error("Invalid campaign save");
    if(version<14){for(const auto &s:c.history)w.donationUnlocks|=s.donationUnlocks;if(c.pending)w.donationUnlocks|=c.pending->donationUnlocks;}
    in >> std::ws;
    if (!in.eof())
        throw std::runtime_error("Unexpected data in save");
    std::set<uint64_t> ids;
    for (const auto &s : c.history)
        if (s.id == 0 || s.id >= c.nextRunId || !ids.insert(s.id).second)
            throw std::runtime_error("Invalid history IDs");
    if (c.pending && (c.pending->id == 0 || c.pending->id >= c.nextRunId || ids.contains(c.pending->id)))
        throw std::runtime_error("Invalid pending run ID");
    validateSignalReturn(c);
    return c;
}
void saveAtomic(const std::filesystem::path &path, const Campaign &c) {
    if (!path.parent_path().empty())
        std::filesystem::create_directories(path.parent_path());
    const std::string payload = serialize(c);
    auto temp = path;
    temp += ".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out)
            throw std::runtime_error("Cannot create save: " + temp.string());
        const int version=c.world.journey()==Journey::Signal?16:15;
        out << "DEATHWARD " << version << ' ' << checksum(payload) << '\n' << payload;
        out.flush();
        if (!out)
            throw std::runtime_error("Cannot write campaign save");
    }
#ifdef _WIN32
    if (!MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Cannot replace campaign save");
#elif defined(__EMSCRIPTEN__)
    std::filesystem::rename(temp, path);
    persistBrowserFiles();
#else
    int fd = ::open(temp.c_str(), O_RDONLY);
    if (fd < 0)
        throw std::runtime_error("Cannot open save for sync");
    int syncResult = ::fsync(fd);
    ::close(fd);
    if (syncResult != 0)
        throw std::runtime_error("Cannot sync campaign save");
    std::filesystem::rename(temp, path);
    auto parent = path.parent_path().empty() ? std::filesystem::path(".") : path.parent_path();
    fd = ::open(parent.c_str(), O_RDONLY | O_DIRECTORY);
    if (fd >= 0) {
        ::fsync(fd);
        ::close(fd);
    }
#endif
}
} // namespace

Journey WorldState::journey() const {
    return flags.contains(SignalFlag)?Journey::Signal:Journey::Legacy;
}
void RunSummary::validateEvidence() const {
    const ExpeditionPlan plan(seed,false,account,pacing);
    if(journey==Journey::Signal && ((account!=WitnessAccount::Rourke && account!=WitnessAccount::Eleanor && account!=WitnessAccount::Mercer) ||
       expedition!=signalTitle(account) || pacing!=ExpeditionPacing::Compact ||
       floorCount!=plan.floorCount || floor<0 || floor>=floorCount))
        throw std::runtime_error("Invalid Signal expedition");
    std::set<StoryRoom> seen;
    for(const auto &e:evidence) {
        if(e.account!=account || e.floor<0 || e.floor>floor ||
           floorCount!=plan.floorCount || e.room==StoryRoom::None || !seen.insert(e.room).second ||
           plan.storyAt(e.floor,journey)!=e.room || plan.floorSeed(e.floor)!=e.floorSeed)
            throw std::runtime_error("Evidence does not match its expedition");
    }
    if(seen.contains(StoryRoom::OilFreight)!=(oilOrder!=OilOrder::Pending) ||
       (oilOrder==OilOrder::Fired && floor+1!=floorCount) ||
       (journey==Journey::Signal && account==WitnessAccount::Mercer &&
        ((floor>2*floorCount/3 && oilOrder==OilOrder::Pending) ||
         (floor>0 && !seen.contains(StoryRoom::SpareWheel)) ||
         (floor>floorCount/3 && !seen.contains(StoryRoom::WhiteStake)))))
        throw std::runtime_error("Wagon progress does not match this expedition");
}
CampaignStore::CampaignStore(std::filesystem::path path) : path_(std::move(path)) {
    if (!std::filesystem::exists(path_))
        return;
    if (std::filesystem::file_size(path_) > 64 * 1024 * 1024)
        throw std::runtime_error("Campaign save exceeds size limit");
    std::ifstream in(path_, std::ios::binary);
    std::string magic;
    int version = 0;
    uint64_t hash = 0;
    in >> magic >> version >> hash;
    in.get();
    std::string payload((std::istreambuf_iterator<char>(in)), {});
    if (magic != "DEATHWARD" || version < 1 || version > 16 || checksum(payload) != hash)
        throw std::runtime_error("Campaign save is damaged or unsupported. Original file was preserved: " +
                                 path_.string());
    campaign_ = deserialize(payload, version);
}
void CampaignStore::commit(Campaign next) {
    validateSignalReturn(next);
    saveAtomic(path_, next);
    campaign_ = std::move(next);
}
std::string CampaignStore::worldContext(const WorldState &w) {
    Campaign c;
    c.world = w;
    return serialize(c);
}
void CampaignStore::startJourney(Journey journey) {
    if(std::filesystem::exists(path_))throw std::runtime_error("This save slot is occupied");
    Campaign next;
    next.world.flags.insert("journey.started");
    if(journey==Journey::Signal)next.world.flags.insert(SignalFlag);
    commit(std::move(next));
}
uint64_t CampaignStore::begin(uint64_t seed, const std::string &expedition, ExpeditionPacing pacing) {
    if(campaign_.world.journey()!=Journey::Legacy)
        throw std::runtime_error("The Signal requires a live expedition");
    if (campaign_.pending)
        throw std::runtime_error("An expedition is already pending");
    Campaign next = campaign_;
    RunSummary s;
    s.id = next.nextRunId++;
    s.seed = seed;
    s.donationBank=next.world.donationBank;s.donationUnlocks=next.world.donationUnlocks;
    s.expedition = expedition;
    s.pacing = pacing;
    s.account = expedition==RourkeExpeditionTitle?WitnessAccount::Rourke:WitnessAccount::None;
    s.floorCount = ExpeditionPlan(seed,expedition==SurveyExpeditionTitle||expedition==LegacyDaughterExpeditionTitle,s.account).floorCount;
    s.startingContext = worldContext(next.world);
    next.pending = s;
    next.world.donationBank=s.donationBank;
    if(s.donationUnlocks>AllDonationMilestones)throw std::runtime_error("Invalid donation milestones");
    next.world.donationUnlocks|=s.donationUnlocks;
    commit(std::move(next));
    return s.id;
}
void CampaignStore::beginSignal(const RunSummary &s, std::string liveExpedition) {
    if(campaign_.world.journey()!=Journey::Signal || s.journey!=Journey::Signal || campaign_.pending ||
       s.account!=campaign_.world.signalLead() || campaign_.world.flags.contains("wheel.returned") ||
       (s.account==WitnessAccount::Eleanor && campaign_.world.flags.contains("drain.returned")) ||
       (s.account==WitnessAccount::Rourke && campaign_.world.flags.contains("signal.returned")) ||
       s.id!=campaign_.nextRunId || s.floor!=0 || !s.evidence.empty() ||
       s.startingContext!=worldContext(campaign_.world))
        throw std::runtime_error("Invalid Signal departure");
    // Allocate the ID only with the first resumable snapshot. A failed write
    // leaves the original slot, including its next run ID, untouched.
    decodeExpedition(liveExpedition,s);
    Campaign next=campaign_;
    ++next.nextRunId;
    next.pending=s;
    next.liveExpedition=std::move(liveExpedition);
    commit(std::move(next));
}
void CampaignStore::checkpoint(const RunSummary &s, std::string liveExpedition) {
    if (!campaign_.pending || campaign_.pending->id != s.id || campaign_.pending->journey!=s.journey)
        throw std::runtime_error("Cannot checkpoint an inactive expedition");
    s.validateEvidence();
    if(s.journey==Journey::Signal) {
        const auto &active=*campaign_.pending;
        if(s.account!=active.account || s.seed!=active.seed || s.startingContext!=active.startingContext || s.floor<active.floor ||
           (s.oilOrder!=active.oilOrder && !(active.oilOrder==OilOrder::Armed && s.oilOrder==OilOrder::Fired) &&
            !(active.oilOrder==OilOrder::Pending && s.oilOrder!=OilOrder::Fired)) ||
           s.evidence.size()<active.evidence.size() ||
           !std::equal(active.evidence.begin(),active.evidence.end(),s.evidence.begin()))
            throw std::runtime_error("Cannot replace the active Signal expedition");
        decodeExpedition(liveExpedition,s);
    }
    Campaign next = campaign_;
    next.pending = s;
    next.liveExpedition=std::move(liveExpedition);
    next.world.donationBank=s.donationBank;
    if(s.donationUnlocks>AllDonationMilestones)throw std::runtime_error("Invalid donation milestones");
    next.world.donationUnlocks|=s.donationUnlocks;
    commit(std::move(next));
}
RunSummary CampaignStore::resolve(const RunSummary &input, EndReason reason) {
    if(campaign_.world.journey()!=input.journey ||
       (input.journey==Journey::Signal && reason!=EndReason::Death && reason!=EndReason::Retreat && reason!=EndReason::Victory))
        throw std::runtime_error("Invalid settlement for this journey");
    for (const auto &previous : campaign_.history)
        if (previous.id == input.id)
            return previous;
    if (!campaign_.pending || campaign_.pending->id != input.id)
        throw std::runtime_error("Cannot resolve an inactive expedition");
    input.validateEvidence();
    if(input.journey==Journey::Signal) {
        const auto &active=*campaign_.pending;
        if(input.account!=active.account || input.seed!=active.seed || input.startingContext!=active.startingContext ||
           (input.oilOrder!=active.oilOrder && !(reason!=EndReason::Victory &&
            active.oilOrder==OilOrder::Armed && input.oilOrder==OilOrder::Fired)) ||
           input.floor!=active.floor || input.evidence!=active.evidence || input.expedition!=active.expedition)
            throw std::runtime_error("Signal result does not match the active expedition");
        if(reason==EndReason::Victory && (!input.rescued||!input.bossKilled||!active.bossKilled||
           input.floor+1!=input.floorCount||input.evidence.size()!=4||input.expedition!=signalTitle(input.account)||
           !campaign_.world.flags.contains("signal.released")))
            throw std::runtime_error("Record every observation before returning through the cleared exit.");
    }
    Campaign next = campaign_;
    next.liveExpedition.clear();
    auto &w = next.world;
    RunSummary s = input;
    s.reason = reason;
    s.interrupted = reason == EndReason::Interrupted;
    s.consequences.clear();
    auto note = [&](std::string message) { s.consequences.push_back(std::move(message)); };
    if (s.moneyCollected > MaxMoney || s.moneySpent > MaxMoney || s.moneySpent > w.money + s.moneyCollected)
        throw std::runtime_error("Invalid expedition spending");
    w.money = std::min(MaxMoney, w.money + s.moneyCollected - s.moneySpent);
    w.donationBank=s.donationBank;
    if(s.donationUnlocks>AllDonationMilestones)throw std::runtime_error("Invalid donation milestones");
    w.donationUnlocks|=s.donationUnlocks;
    if(s.journey==Journey::Signal) {
        const bool drain=s.account==WitnessAccount::Eleanor;
        if(s.account==WitnessAccount::Mercer) {
            if(reason==EndReason::Victory) {
                w.flags.insert("wheel.returned");
                ++w.completed;
                note("Tom brought the wounded man to the infirmary.");
                if(spentOil(s.oilOrder)) {
                    w.flags.insert("wheel.oil_spent");
                    note("The lamps went dark early. The shortage is against Tom Pike's name.");
                } else note("The oil came home. The lamps are lit.");
            } else note("The wagon still needs a way home. Take a fresh load on the next attempt.");
        } else if(reason==EndReason::Victory) {
            w.flags.insert(drain?"drain.returned":"signal.returned");
            ++w.completed;
            note(drain?"The walkers made it up the shaft. Tom stayed with the wounded man.":
                       "The ruined homestead answered. Two flashes, then one more.");
            note(drain?"Tell Mrs. Pike about Tom.":"Tell Mrs. Pike what you saw.");
        } else note(drain?"Eleanor returns alone. The crew still needs a way out.":
                          "Caleb Rourke returns to Fort Mercy. The crew is still missing.");
        next.history.push_back(s);next.pending.reset();commit(std::move(next));return s;
    }
    if(s.account!=WitnessAccount::None) {
        note(std::string(accountName(s.account))+": the route has left questions that his story does not answer.");
        if(reason==EndReason::Victory&&s.account==WitnessAccount::Rourke&&s.floor+1==s.floorCount&&s.evidence.size()==4) {
            w.flags.insert("redstone.rourke_returned");++w.completed;
            note("Bell's revolver and the omitted firing position raise questions. Speak to Eleanor at Fort Mercy.");
        } else note("The account is unfinished. Recovered observations remain in the journal; the expedition can be retried.");
        if(s.interrupted)note("Interrupted expedition: the journal and floor reached use the last saved checkpoint.");
        next.history.push_back(s);next.pending.reset();commit(std::move(next));return s;
    }
    // Story expeditions must not mutate the unrelated mine campaign. Documents
    // copied at a checkpoint remain known after a retreat or interrupted session.
    if(s.expedition==SurveyExpeditionTitle||s.expedition==LegacyDaughterExpeditionTitle) {
        if(s.expedition==SurveyExpeditionTitle&&s.surveyRecovered) {
            w.flags.insert("redstone.survey_recovered");
            note("Bell's survey records and Eleanor's letter are preserved. Report to the commander at Fort Mercy.");
        } else note("The records are still missing. The recovery trail remains available.");
        if(reason==EndReason::Victory&&s.surveyRecovered)++w.completed;
        if(s.interrupted)note("Interrupted expedition: recovered documents use the last saved checkpoint.");
        next.history.push_back(s);next.pending.reset();commit(std::move(next));return s;
    }
    // Historical save fields/entries remain intact; retired quests have no new consequences.
    w.flags.erase("miners_stranded");
    w.flags.erase("something_followed");
    if (s.bossKilled && s.expedition == "Redstone Canyon" && !w.flags.contains("canyon_cleared")) {
        w.flags.insert("canyon_cleared");
        w.law = std::min(100, w.law + 5);
        note("The Infested Mesa is cleared. Law +5; the canyon route is safer.");
    }
    if (s.bossKilled && s.expedition != "Redstone Canyon" && !w.bossDefeated) {
        w.bossDefeated = true;
        w.law = std::min(100, w.law + 5);
        w.npcs[0].relationship++;
        w.flags.insert("hollow_sheriff_dead");
        note("The mine guardian falls. Law +5; Cole trusts you.");
    }
    if (reason == EndReason::Victory) {
        ++w.completed;
        if (w.bossDefeated) {
            if (w.mineDebt > 0) {
                int restored = std::min(w.mineDebt, 100 - w.prosperity);
                w.prosperity += restored;
                w.mineDebt = 0;
                note("The mine recovers its lost prosperity.");
            }
            if (!w.flags.contains("mine_reopened")) {
                w.prosperity = std::min(100, w.prosperity + 12);
                w.flags.insert("mine_reopened");
                note("Red Hollow reopens. Prosperity +12.");
            }
            w.mineOpen = true;
            w.flags.erase("mine_setback");
        }
    } else {
        int loss = std::min({8, w.prosperity, 50 - w.mineDebt});
        w.prosperity -= loss;
        w.mineDebt += loss;
        w.mineOpen = false;
        w.flags.insert("mine_setback");
        note("The expedition ends early. Mine closed; prosperity -" + std::to_string(loss) +
             ". A return can repair this.");
    }
    if (s.interrupted)
        note("Interrupted expedition: history uses the last saved checkpoint.");
    if (s.consequences.empty())
        note("Black Creek remembers another journey. Previous rewards are not repeated.");
    next.history.push_back(s);
    next.pending.reset();
    commit(std::move(next));
    return s;
}
bool CampaignStore::recover() {
    if(!campaign_.liveExpedition.empty())throw std::runtime_error("Live expedition must be resumed, not resolved as interrupted");
    if (!campaign_.pending)
        return false;
    resolve(*campaign_.pending, EndReason::Interrupted);
    return true;
}
void CampaignStore::reset() {
    if (std::filesystem::exists(path_))
        std::filesystem::copy_file(path_, path_.string() + ".bak",
                                   std::filesystem::copy_options::overwrite_existing);
    commit(Campaign{});
}
const char *CampaignStore::reportLine(bool spent,bool amend) {
    if(spent)return amend?"Lt. Mercer ordered the oil used. Charge our family account.":"Oil lost in the storm.";
    return amend?"Tom Pike took the reins. Lt. Mercer covered him.":"Lt. Mercer brought the wagon through.";
}
void CampaignStore::signReport(bool amend) {
    if(ArrivalQuest::stage(campaign_.world)!=ArrivalStage::Unsigned || campaign_.pending)
        throw std::runtime_error("There is no unsigned railway report.");
    Campaign next=campaign_;
    next.world.flags.insert(amend?"report.amended":"report.draft");
    // Keep the exact sentence in the winning ledger, in the same write as the signature.
    next.history.back().consequences.emplace_back(reportLine(next.world.flags.contains("wheel.oil_spent"),amend));
    commit(std::move(next));
}
void CampaignStore::setFlag(const std::string &flag, bool value) {
    if(flag.starts_with("report.") && (!value || flag=="report.amended" || flag=="report.draft"))
        throw std::runtime_error("Railway records cannot be rewritten.");
    if(flag==SignalFlag || (flag=="journey.started" && campaign_.world.journey()==Journey::Signal))
        throw std::runtime_error("Journey identity is fixed at creation");
    Campaign next = campaign_;
    if (value)
        next.world.flags.insert(flag);
    else
        next.world.flags.erase(flag);
    commit(std::move(next));
}
std::filesystem::path CampaignStore::defaultPath() {
#ifdef __EMSCRIPTEN__
    return "/persist/campaign.save";
#endif
    if (const char *custom = std::getenv("DEATHWARD_SAVE_PATH"))
        return custom;
#ifdef _WIN32
    if (const char *base = std::getenv("LOCALAPPDATA"))
        return std::filesystem::path(base) / "DeathWard" / "campaign.save";
#else
    if (const char *base = std::getenv("XDG_DATA_HOME"))
        return std::filesystem::path(base) / "deathward" / "campaign.save";
    if (const char *base = std::getenv("HOME"))
        return std::filesystem::path(base) / ".local/share/deathward/campaign.save";
#endif
    return "deathward-campaign.save";
}
std::string outcomeTitle(const RunSummary &s) {
    if(s.journey==Journey::Signal&&s.reason==EndReason::Victory) {
        if(s.account==WitnessAccount::Mercer)return "THE WAGON IS HOME";
        return s.account==WitnessAccount::Eleanor?"THE WALKERS ARE HOME":"SOMEONE ANSWERED";
    }
    if(s.expedition==SurveyExpeditionTitle&&s.surveyRecovered)return "THE PAPERS CAME BACK";
    if (s.reason == EndReason::Death)
        return "THE FRONTIER TOOK ITS DUE";
    if (s.reason == EndReason::Interrupted)
        return "AN UNFINISHED EXPEDITION";
    if (s.reason == EndReason::Retreat)
        return "YOU LIVED TO RETURN";
    if(s.account!=WitnessAccount::None)return "MORE EVIDENCE. MORE QUESTIONS.";
    return "BACK FROM THE BADLANDS";
}
std::string npcDialogue(const WorldState &w, size_t npc) {
    switch (npc) {
    case 0:
        return w.bossDefeated ? "That thing wore my badge. Thank you for ending it."
                              : "Something down there is wearing my face. Put it in the ground.";
    case 1:
        return "There is a place at the table. Rest before your next expedition.";
    case 2:
        return "The bell will be here to welcome you home.";
    case 3:
        return w.mineOpen ? "Red Hollow is working again. This town has a tomorrow."
                          : "No ore, no wages. Clear the threat from the mine.";
    default:
        return w.flags.contains("mine_setback")
                   ? "Rest here. A bad journey need not be your last."
                   : "A fresh bandage for every departure. Come back needing fewer.";
    }
}
} // namespace dw
