#include "persistence/ExpeditionSave.hpp"
#include "world/SaveSlots.hpp"
#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace dw;
void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
std::string bytes(const std::filesystem::path &p){std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
Simulation generated(uint64_t seed){return Simulation(seed,1,{},MissionTheme::Canyon,true,false,WitnessAccount::None,0,ExpeditionPacing::Compact,defaultMechanics(),1.1f,7,9,.26f,true,1,true,true,true,true,true,true,1,1,MonstroTuning{},DukeTuning{},true,25,RoomPropsTuning{});}
// Comparing two archives alone cannot catch a field missing from both of them.
// Check the actual movement state of each controller after a save and reload.
void inheritedMotion(const BalancePreset &preset) {
    auto s=generated(2);
    auto exercise=[&](auto field) {
        auto &actors=s.enemies;
        actors.emplace_back();
        auto &motion=(actors.back().*field).emplace();
        motion.clock=.016f;
        motion.destination={3,.85f,-9};
        motion.momentum={-.3f,0,.2f};
        motion.hasDestination=true;
        motion.stuckTicks=3;
        motion.walkFrame=4;
        motion.walkAxis=1;
        motion.ticks=120;
        auto save=encodeExpedition(s,preset,preset,{});
        auto loaded=decodeExpedition(save,s.summary());
        const auto &copy=loaded.run->enemies.back().*field;
        check(copy && copy->clock==motion.clock && distance(copy->destination,motion.destination)==0 &&
              distance(copy->momentum,motion.momentum)==0 && copy->hasDestination && copy->stuckTicks==3 &&
              copy->walkFrame==4 && copy->walkAxis==1 && copy->ticks==120,"inherited movement lost on reload");
        actors.pop_back();
    };
    exercise(&Enemy::leech);
    exercise(&Enemy::spitty);
    exercise(&Enemy::vis);
    exercise(&Enemy::knight);
    exercise(&Enemy::brain);
    std::cout<<"PASS five controllers retain all eight inherited movement fields\n";
}
template<class F> void mustReject(F action,const char *why) {
    try {action();}catch(const std::exception &){return;}
    throw std::runtime_error(why);
}
void journeySaves(const std::filesystem::path &root) {
    SaveSlots slots(root/"journeys");
    BalancePreset preset;
    preset.mechanicsFingerprint=defaultMechanics()->fingerprint();
    const ExpeditionPlan plan(3,false,WitnessAccount::Rourke);
    auto canyon=[&](const Campaign &campaign,int floor) {
        return Simulation(plan.seed,campaign.pending?campaign.pending->id:campaign.nextRunId,campaign.world,
            MissionTheme::Canyon,true,false,plan.account,floor,plan.pacing,defaultMechanics(),1.1f,7,9,1,
            true,1,true,true,true,true,true,true,1,1,{},{},true,25,{},true,true,true,true,false,false,plan.roomsOnFloor(floor));
    };
    auto encode=[&](const Simulation &run) {
        return encodeExpedition(run,preset,preset,{},HubKind::Redstone,{},true);
    };
    CampaignStore legacy(slots.start(0).file);
    auto old=canyon(legacy.data(),0);
    old.evidence.push_back({StoryRoom::SurveyCamp,plan.account,0,plan.floorSeed(0)});
    legacy.begin(plan.seed,RourkeExpeditionTitle);
    const auto oldLive=encode(old);
    legacy.checkpoint(old.summary(),oldLive);
    CampaignStore reopened(slots.start(0).file);
    auto resume=decodeExpedition(reopened.data().liveExpedition,*reopened.data().pending);
    check(resume.fromHub && resume.run->evidence==old.evidence && encode(*resume.run)==oldLive,"legacy live testimony resumes exactly");
    reopened.resolve(old.summary(),EndReason::Death);
    check(CampaignStore(legacy.path()).data().history.back().evidence==old.evidence,"legacy failed pages persist");
    legacy=CampaignStore(legacy.path());
    legacy.begin(plan.seed,SignalExpeditionTitle);
    check(legacy.data().pending->journey==Journey::Legacy && legacy.data().pending->account==WitnessAccount::None,
          "title alone never selects rescue");

    CampaignStore signal(slots.start(1,Journey::Signal).file);
    auto run=canyon(signal.data(),0);
    const auto first=encode(run),opening=bytes(signal.path());
    mustReject([&]{signal.begin(plan.seed,RourkeExpeditionTitle);},"pending-only rescue accepted");
    mustReject([&]{signal.beginSignal(run.summary(),oldLive);},"legacy snapshot accepted as rescue");
    auto temp=signal.path();temp+=".tmp";
    std::filesystem::create_directory(temp);
    mustReject([&]{signal.beginSignal(run.summary(),first);},"blocked departure succeeded");
    check(bytes(signal.path())==opening && !signal.data().pending && signal.data().nextRunId==1,"failed departure consumed an ID");
    std::filesystem::remove(temp);
    signal.beginSignal(run.summary(),first);
    const auto slot=slots.start(1,Journey::Signal);
    check(!slot.opening && !slot.interrupted && slot.journey==Journey::Signal && slot.chapter==SignalExpeditionTitle,
          "selected Signal checkpoint reopens as a live run");
    const auto durable=bytes(signal.path());
    mustReject([&]{signal.recover();},"Signal treated as interrupted");
    mustReject([&]{signal.checkpoint(run.summary());},"empty checkpoint replaced Signal");
    mustReject([&]{signal.resolve(run.summary(),EndReason::Victory);},"Signal entered legacy settlement");
    for(int field=0;field<5;++field) {
        auto wrong=run.summary();
        switch(field) {
        case 0:++wrong.id;break;
        case 1:++wrong.seed;break;
        case 2:wrong.journey=Journey::Legacy;break;
        case 3:wrong.account=WitnessAccount::Eleanor;break;
        case 4:wrong.evidence.push_back({StoryRoom::SignalCamp,plan.account,0,plan.floorSeed(0)});break;
        }
        mustReject([&]{signal.checkpoint(wrong,first);},"changed pending identity or evidence accepted");
    }
    check(bytes(signal.path())==durable,"invalid checkpoint replaced durable bytes");

    // These are archive fixtures only. No observation interaction is simulated.
    auto last=canyon(signal.data(),plan.floorCount-1);
    for(int floor=0;floor<plan.floorCount;++floor) {
        auto site=plan.storyAt(floor,Journey::Signal);
        if(site!=StoryRoom::None)last.evidence.push_back({site,plan.account,floor,plan.floorSeed(floor)});
    }
    check(last.evidence.size()==4 && last.evidence[1].room==StoryRoom::BlindBend &&
          last.evidence.back().room==StoryRoom::SignalMast,"distinct Signal schedule");
    const auto saved=encode(last);
    // Block the replacement itself, after the temporary file can be written.
    const auto previous=root/"before-replace.save";
    std::filesystem::rename(slot.file,previous);
    std::filesystem::create_directory(slot.file);
    mustReject([&]{signal.checkpoint(last.summary(),saved);},"replacement over a directory succeeded");
    check(std::filesystem::is_regular_file(temp) && signal.data().liveExpedition==first,
          "failed replacement advanced in-memory state");
    std::filesystem::remove(slot.file);
    std::filesystem::rename(previous,slot.file);
    check(bytes(slot.file)==durable,"previous snapshot changed during failed replacement");
    signal.checkpoint(last.summary(),saved);
    mustReject([&]{signal.checkpoint(run.summary(),first);},"stale checkpoint erased later progress");
    CampaignStore loaded(slot.file);
    auto live=decodeExpedition(loaded.data().liveExpedition,*loaded.data().pending);
    check(live.fromHub && live.hub==HubKind::Redstone && live.run->evidence==last.evidence &&
          encode(*live.run)==saved && loaded.data().nextRunId==2,"Signal pages and live archive round trip");
    for(size_t i=0;i<last.evidence.size();++i) {
        auto mixed=last.summary();
        mixed.evidence[i].room=plan.storyAt(mixed.evidence[i].floor);
        mustReject([&]{mixed.validateEvidence();},"legacy page accepted");
    }
    auto bad=last.summary();
    bad.evidence[1]=bad.evidence.front();
    mustReject([&]{bad.validateEvidence();},"duplicate page accepted");
    bad=last.summary();++bad.evidence.front().floorSeed;
    mustReject([&]{bad.validateEvidence();},"wrong floor seed accepted");

    const auto atMast=bytes(slot.file);
    mustReject([&]{loaded.resolve(last.summary(),EndReason::Victory);},"four pages alone won");
    last.finishDebug(true);
    mustReject([&]{loaded.resolve(last.summary(),EndReason::Victory);},"debug victory settled");
    mustReject([&]{loaded.setFlag("signal.answered",true);},"lamp before victory");
    check(bytes(slot.file)==atMast,"prior save preserved");

    // Staged failed trip. No rescue or new story credit on loss, even with a full notebook.
    auto loss=last.summary();
    ++loss.seed;
    mustReject([&]{loaded.resolve(loss,EndReason::Retreat);},"wrong trip settled");
    loss=last.summary();
    loss.evidence.clear();
    mustReject([&]{loaded.resolve(loss,EndReason::Death);},"lost checkpoint observations");
    loss=last.summary();
    loss.moneyCollected=7;loss.moneySpent=2;loss.donationBank=2;
    const auto wallet=loaded.data().world.money;
    loaded.resolve(loss,EndReason::Retreat);
    const auto settled=bytes(slot.file);
    loaded.resolve(loss,EndReason::Retreat);
    CampaignStore returned(slot.file);
    check(bytes(slot.file)==settled && !returned.data().pending && returned.data().liveExpedition.empty() &&
          returned.data().history.size()==1 && returned.data().history.front().evidence==loss.evidence &&
          returned.data().world.money==wallet+5 && returned.data().world.donationBank==2 &&
          returned.data().world.completed==0 && !returned.data().world.flags.contains("redstone.rourke_returned"),
          "Signal retreat settles once without awarding story completion");

    // Replace only the quoted live field in a disposable copy. Recompute the
    // outer checksum so rejection has to come from journey/snapshot validation.
    std::ostringstream field;field<<std::quoted(first)<<'\n';
    check(durable.ends_with(field.str()),"live field located");
    const size_t start=durable.find('\n')+1;
    const auto prefix=durable.substr(start,durable.size()-field.str().size()-start);
    for(int fault=0;fault<5;++fault) {
        auto broken=first;
        const auto schema=8+std::string("ROUGHSHOD SIGNAL 1").size()+8;
        if(fault==0)broken.clear();
        if(fault==1)broken.resize(first.size()/2);
        if(fault==2)broken.at(schema)^=1;
        if(fault==3)broken.at(schema+64+8)^=1;
        if(fault==4)broken=oldLive;
        std::ostringstream payload;payload<<prefix<<std::quoted(broken)<<'\n';
        uint64_t hash=14695981039346656037ULL;
        for(unsigned char c:payload.str())hash=(hash^c)*1099511628211ULL;
        std::ofstream(slots.path(2),std::ios::binary)<<"DEATHWARD 16 "<<hash<<'\n'<<payload.str();
        const auto original=bytes(slots.path(2));
        check(!slots.inspect(2).interrupted,"damaged rescue offered as interrupted");
        mustReject([&]{slots.start(2,Journey::Signal);},"damaged rescue opened");
        mustReject([&]{CampaignStore(slots.path(2)).recover();},"damaged rescue settled");
        check(bytes(slots.path(2))==original,"damaged rescue overwritten");
    }
    std::cout<<"PASS legacy and Signal hub archives, atomic departure, page isolation and damaged save preservation\n";
}
int main(){const auto root=std::filesystem::temp_directory_path()/("dw-live-save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));try{
    journeySaves(root);
    BalancePreset p;p.mechanicsFingerprint=defaultMechanics()->fingerprint();p.regularHealthMultiplier=.75f;
    inheritedMotion(p);
    auto draft=p;draft.roomSizeScale=1.01f;std::optional<BalancePreset> next=draft;
    for(const auto [seed,source]:{std::pair{11,414},std::pair{456,51},std::pair{445,505},std::pair{2,47}}){
        auto s=generated(seed);check(s.enterSourceRoomReview(source),"recorded source room exists");
        s.applyCombatBalance(3.5f,.75f);s.gaperMovementMultiplier=1;s.frowningMovementMultiplier=1;s.attackFlyMovementMultiplier=1;s.pooterTuning=PooterTuning{};
        s.player.hp=4;s.keys=4;s.moneyCollected=11;s.spawnHeartPickup(HeartKind::Red,s.arena.rooms[size_t(s.room)].entry,1);
        s.grant(ItemKey{"isaac",ItemKind::Collectible,8});s.grant(ItemKey{"isaac",ItemKind::Collectible,10});s.grant(BookOfShadowsKey);s.useActiveItem();
        Input input;input.fire=true;input.aim=add(s.player.position,{7,0,0});input.aimDirection=Vector3{1,0,0};
        for(int i=0;i<19;++i)s.step(input);s.placeDynamite();
        check(!s.dead,"live checkpoint");
        auto before=encodeExpedition(s,p,draft,next);auto restored=decodeExpedition(before,s.summary());
        check(encodeExpedition(*restored.run,restored.applied,restored.draft,restored.next)==before,"all serialized fields round trip exactly");
        check(restored.run->content->regularHealthMultiplier()==.75f,"immutable regular HP override restored without rescaling live injury");
        check(restored.draft.roomSizeScale==1.01f&&restored.applied.roomSizeScale==1,"pending map stays separate");
        for(int tick=0;tick<360;++tick){
            input.fire=tick%80<40;input.movement={tick%120<60?.3f:-.3f,0,0};input.dodge=tick==90;
            s.step(input);restored.run->step(input);
            check(encodeExpedition(s,p,draft,next)==encodeExpedition(*restored.run,p,draft,next),"continued state diverged after restore");
            if(s.dead)break;
        }
        std::cout<<"PASS source="<<source<<" exact state + continued combat, RNG, bombs, familiars, injury, pickups; bytes="<<before.size()<<'\n';
    }
    auto s=generated(2);auto snapshot=encodeExpedition(s,p,draft,next);
    CampaignStore store(root/"campaign.save");store.begin(2);store.checkpoint(s.summary(),snapshot);
    const auto original=bytes(store.path());CampaignStore reopened(store.path());
    check(reopened.data().pending&&reopened.data().liveExpedition==snapshot&&reopened.data().history.empty(),"campaign snapshot and summary atomic round trip");
    bool rejected=false;try{reopened.recover();}catch(...){rejected=true;}check(rejected&&bytes(store.path())==original,"generic recovery cannot discard a resumable expedition");
    // An actual rename/write failure keeps the previous complete transaction.
    auto temp=store.path();temp+=".tmp";std::filesystem::create_directory(temp);
    rejected=false;try{store.checkpoint(s.summary(),snapshot);}catch(...){rejected=true;}
    check(rejected&&bytes(store.path())==original,"failed write preserves prior snapshot");std::filesystem::remove(temp);
    for(size_t cut:{size_t(0),size_t(9),snapshot.size()/2,snapshot.size()-1}){rejected=false;try{decodeExpedition(snapshot.substr(0,cut),s.summary());}catch(...){rejected=true;}check(rejected,"truncated snapshot rejected");}
    auto incompatible=snapshot;incompatible[32]^=1;rejected=false;try{decodeExpedition(incompatible,s.summary());}catch(...){rejected=true;}check(rejected,"incompatible snapshot rejected");
    auto mismatch=s.summary();++mismatch.id;rejected=false;try{decodeExpedition(snapshot,mismatch);}catch(...){rejected=true;}check(rejected,"wrong expedition identity rejected");
    auto corrupt=original;corrupt.back()^=1;{std::ofstream f(root/"corrupt.save",std::ios::binary);f<<corrupt;}
    rejected=false;try{CampaignStore damaged(root/"corrupt.save");}catch(...){rejected=true;}check(rejected&&bytes(root/"corrupt.save")==corrupt,"checksum rejection preserves damaged file");
    SaveSlots slots(root/"slots");std::filesystem::create_directories(root/"slots");std::filesystem::copy_file(store.path(),slots.path(0));
    auto slot=slots.inspect(0);check(slot.state==SlotState::Ready&&!slot.interrupted&&!slot.opening&&slot.detail.find("Resume")!=std::string::npos,"front end offers live resume without story intro");
    store.resolve(s.summary(),EndReason::Retreat);check(store.data().liveExpedition.empty()&&!store.data().pending&&store.data().history.size()==1,"explicit retreat clears snapshot exactly once");
    CampaignStore legacy(root/"legacy.save");legacy.begin(3);check(legacy.recover()&&legacy.data().history.back().interrupted,"summary-only interrupted saves remain supported");
    std::cout<<"PASS atomic campaign, corruption/truncation/incompatibility/identity/write failures, slot resume, retreat, legacy recovery\n";
    std::filesystem::remove_all(root);
}catch(const std::exception &e){std::cerr<<"FAIL "<<e.what()<<" test_files="<<root<<'\n';return 1;}}
