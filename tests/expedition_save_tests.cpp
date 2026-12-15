#include "persistence/ExpeditionSave.hpp"
#include "world/SaveSlots.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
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
int main(){const auto root=std::filesystem::temp_directory_path()/("dw-live-save-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));try{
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
