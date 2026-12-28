#include "world/plateau/Surface.hpp"
#include "core/Game.hpp"
#include "editor/OverridesEditor.hpp"
#include "world/CanyonAppearance.hpp"
#include <stdexcept>
#include <sstream>
#include <iomanip>
namespace dw {
OverrideView Game::currentOverrideView() const {
    OverrideView v;v.vegetation=visualSettings.vegetation;v.shotSize=visualSettings.shotSize;
    v.groundDetail=visualSettings.groundDetail;v.visualHelpers=visualSettings.visualHelpers;
    v.extendCliffs=visualSettings.extendCliffs;
    v.backgroundCliffLift=visualSettings.backgroundCliffLift;
    v.passageScenery=visualSettings.passageScenery;
    v.creekStyles=visualSettings.creekStyles;
    v.breakableCover=visualSettings.breakableCover;
    v.combatEffects=visualSettings.combatEffects;
    v.style=visualStyle;v.sandstorm=sandstorm;v.frameCap=exhibition?exhibition->frameCap:60;return v;
}
void Game::applyOverrideView(const OverrideView &v) {
    v.validate();v.applyVisuals(visualSettings);visualStyle=v.style;sandstorm=v.sandstorm;
    if(shortDevelopment()) {
        v.applyVisuals(exhibition->visuals);exhibition->viewDefaults=v;
        setDevelopmentFrameCap(v.frameCap);
    }
}
std::string Game::overrideBaseRevision()const {
    const auto&base=exhibition&&exhibition->overrideBaseline?*exhibition->overrideBaseline:balancePreset;
    return "gds-"+base.revision()+"-copies"+std::to_string(exhibition?exhibition->enemyCopies:0);
}
std::string Game::overrideEditRevision()const {
    return overrideBaseRevision()+"-"+balancePreset.revision()+"-"+balanceDraft.revision()+"-"+std::to_string(exhibition?exhibition->overrideEpoch:0)+"-view"+currentOverrideView().revision();
}
OverrideProfile Game::currentOverrides()const {
    auto p=exhibition&&exhibition->overrides?*exhibition->overrides:OverrideProfile{};
    p.bind(exhibition&&exhibition->overrideBaseline?*exhibition->overrideBaseline:balancePreset,exhibition?exhibition->enemyCopies:4);
    p.balance=balancePreset;p.extraDynamiteChance=run?run->extraDynamiteChance:0;
    p.view=currentOverrideView();p.viewBaseline=exhibition&&exhibition->overrideViewBaseline?*exhibition->overrideViewBaseline:*p.view;return p;
}
OverrideProfile Game::prepareOverrides(OverrideProfile p)const {
    p.validate();
    if(!p.baseline){
        const auto legacy="gds-"+balancePreset.revision()+"-copies"+std::to_string(exhibition?exhibition->enemyCopies:0);
        if(p.baseRevision!=legacy)throw std::runtime_error("Version-1 overrides need their matching balance preset. Load that preset first.");
        p.bind(exhibition&&exhibition->overrideBaseline?*exhibition->overrideBaseline:balancePreset,exhibition?exhibition->enemyCopies:4);p.balance=balancePreset;
    }else if(p.importedBalance){
        auto base=*p.baseline;base.sourceSacrificeRooms=false;base.sacrifice.enabled=false;p.bind(base,exhibition?exhibition->enemyCopies:4);
    }
    if(!exhibition||p.enemyCopies!=exhibition->enemyCopies)throw std::runtime_error("Experiment enemy population differs from this mode");
    if(p.balance->sourceSacrificeRooms||p.balance->sacrifice.enabled||p.baseline->sourceSacrificeRooms||p.baseline->sacrifice.enabled)throw std::runtime_error("Sacrifice is disabled in short development; this experiment enables it");
    if(p.balance->mechanicsFingerprint!=balancePreset.mechanicsFingerprint)throw std::runtime_error("Experiment uses incompatible mechanics");
    if(!p.view){p.view=currentOverrideView();p.viewBaseline=exhibition&&exhibition->overrideViewBaseline?*exhibition->overrideViewBaseline:*p.view;}
    p.validate();return p;
}
bool Game::overridesNeedRebuild(const OverrideProfile&p)const{
    if(run&&run->arena.isCanyonFloor()&&(p.roomsOnFloor(run->expedition,run->floor)!=run->arena.roomCount()||
       p.elevatedRoomPercent!=(exhibition->overrides?exhibition->overrides->elevatedRoomPercent:100)||
       p.landscape!=run->arena.canyon->basin()->landscape||
       p.canyonPopulation!=exhibition->population()||
       p.canyonRiver!=(!exhibition->overrides||exhibition->overrides->canyonRiver)))return true;
    return p.balance&&!balancePreset.sameFloorSettings(*p.balance);
}
OverrideProfile Game::liveOverrides(const OverrideProfile &input)const {
    auto p=prepareOverrides(input);p.balance->copyFloorSettings(balancePreset);
    const auto current=currentOverrides();
    p.canyonRooms=current.canyonRooms;p.canyonPopulation=current.canyonPopulation;p.canyonGrowth=current.canyonGrowth;
    p.landscape=current.landscape;
    p.canyonRiver=current.canyonRiver;p.elevatedRoomPercent=current.elevatedRoomPercent;
    return p;
}
void Game::applyOverrides(const OverrideProfile &input,const std::string &expectedRevision,bool liveOnly) {
    if(!shortDevelopment()||!run||run->dead||run->finished)throw std::runtime_error("Overrides require an active short-development run");
    if(expectedRevision!=overrideEditRevision())throw std::runtime_error("Game settings changed. Discard your draft to refresh, then edit again.");
    const auto p=liveOnly?liveOverrides(input):prepareOverrides(input);const auto bytes=p.json();const bool rebuild=overridesNeedRebuild(p);
    const bool canyon=rebuild&&run->arena.isCanyonFloor();
    if(canyon||p.balance->json()!=balancePreset.json())
        applyBalance(*p.balance,false,false,canyon?p.roomsOnFloor(run->expedition,run->floor):0,canyon?p.canyonPopulation:0,
                     canyon?std::optional<bool>{p.canyonRiver}:std::nullopt,p.elevatedRoomPercent,p.landscape);
    if(pilot.active()) {
        pilot.replan(rebuild);
        if(canyon && pilot.driving)snapCamera();
    }
    if(canyon)visualSettings.canyonRiver=exhibition->visuals.canyonRiver=p.canyonRiver;
    if(rebuild)balanceDraft=balancePreset;
    applyOverrideView(*p.view);exhibition->overrideViewBaseline=p.viewBaseline;
    run->setExtraDynamiteChance(p.extraDynamiteChance);run->developmentOverrideProfile=bytes;
    exhibition->overrideBaseline=p.baseline;exhibition->overrides=p;exhibition->preset=balancePreset;nextBalancePreset=balancePreset;++exhibition->overrideEpoch;
    run->checkpointNeeded=true;
}
void Game::loadOverrides(const std::filesystem::path &path){applyOverrides(OverrideProfile::load(path),overrideEditRevision());}
std::string Game::overrideSettingContext(const std::string &id) const {
    if(!run)return "No active run.";
    const auto &s=*run;
    const OverrideSetting *setting=nullptr;
    for(const auto &row:overrideSettings())if(id==row.id){setting=&row;break;}
    if(!setting)return {};
    const std::string group=setting->group;
    std::ostringstream out;out<<std::fixed<<std::setprecision(1);
    if(canyonExpedition()&&(id=="canyon.growth"||id=="canyon.rooms")) {
        const auto p=currentOverrides();
        out<<"Applied floor sizes";
        for(int i=0;i<s.expedition.floorCount;++i) {
            out<<" "<<(i==s.floor?"[":"")<<p.roomsOnFloor(s.expedition,i)<<(i==s.floor?"]":"");
        }
    } else if(s.arena.isCanyonFloor()&&(id.starts_with("canyon.plateau")||id.starts_with("canyon.bridge"))){
        auto* routes=highRoutes::get(s.arena);
        if(!routes)out<<(currentOverrides().landscape.plateaus.enabled?
            "No eligible plateau selected on this floor.":"Extra plateaus and bridges are off.");
        else{
            out<<"Applied to room";
            for(auto& site:routes->sites)out<<" "<<site.id+1;
            out<<". Extra bridges "<<routes->links.size();
            for(auto& link:routes->links)out<<" "<<char('A'+int(link.design))<<" ("<<link.from()+1<<" to "<<link.to()+1<<")";
        }
    } else if(id=="canyon.room_relief" && s.arena.isCanyonFloor()) {
        const auto &mesh=*s.arena.canyon->basin();
        if(mesh.crossing->relief)out<<"Slopes in room "<<mesh.crossing->relief->room+1<<" at "<<mesh.landscape.roomRelief<<"%.";
        else out<<(mesh.landscape.roomRelief?"No dry combat room fits a slope on this floor.":"Ordinary rooms are flat.");
    } else if(id=="canyon.elevated_size" && s.arena.isCanyonFloor()) {
        const auto &rises=s.arena.canyon->basin()->crossing->rises;
        if(rises.empty())out<<"No standalone elevated rooms on this floor.";
        for(const auto &r:rises)
            out<<r.name()<<" "<<std::lround(100*r.scale)<<"%. ";
    } else if(id=="canyon.river" && s.arena.isCanyonFloor()) {
        const auto &field=*s.arena.canyon;
        if(field.river.empty())out<<"River disabled.";
        else {
            out<<(field.riverKind==CanyonRiverKind::Interior?"Interior river through":"Boundary river beside");
            for(int i:field.riverRooms)out<<" "<<i+1;
            out<<".";
        }
    } else if(id=="canyon.mine_map") {
        out<<"Prospector's Key "<<(CanyonMap::ownsMineMap(s)?"owned":"not owned")
           <<". Mine markers "<<(mineMapActive()?"enabled":"hidden")<<".";
    } else if(group=="Lookout Lantern") {
        const auto count=s.itemStacks({"isaac",ItemKind::Collectible,55});
        const float chance=std::clamp((.5f+.1f*s.effectivePlayerStats().luck)*s.momsEyeChanceMultiplier,0.f,1.f);
        out<<"Applied: owned "<<count<<" | effective Luck "<<s.effectivePlayerStats().luck<<" | rear-shot chance "<<(count?chance*100:0)<<"%.";
    } else if(group=="Donation register") {
        double slots=std::clamp(std::ceil(3.*(double(s.donation.deposits)+1)*s.coinDonationTuning.jamScale),0.,2000.);
        if(s.coinDonationTuning.outcome)slots=s.coinDonationTuning.outcome==2?2000:0;
        if(s.donation.bank%1000==999)slots=0;
        out<<"Applied: bank "<<s.donation.bank%1000<<" | deposits "<<s.donation.deposits<<" | next jam threshold "<<std::setprecision(2)<<slots/20<<"% of roll slots"<<(s.donation.jammed?" (currently jammed).":".");
    } else if(group=="Stock"||group=="Prices"||group=="Batteries"||group=="Grab bags"||group=="Blood Contract") {
        out<<"Applied: shop level "<<s.shopLevel<<" | unsold stock prices (coins): ";
        bool any=false;for(size_t i=0;i<s.upgradedShop.size();++i)if(!s.upgradedShop[i].sold){if(any)out<<", ";out<<i+1<<"="<<s.upgradedShopPrice(int(i));any=true;}
        if(!any)out<<"none in upgraded stock";
    } else if(group=="Trinkets") {
        out<<"Applied: held "<<(s.heldTrinket==CancerKey?"Iron Crab":s.heldTrinket==WhipWormKey?"Rawhide Cord":"none")<<" | effective fire rate "<<s.effectivePlayerStats().tearsPerSecond<<" | bullet-speed stat "<<s.effectivePlayerStats().shotSpeed<<".";
    } else if(group=="Medicine") {
        out<<"Applied effective stats: movement "<<s.effectivePlayerStats().speed<<" | fire rate "<<s.effectivePlayerStats().tearsPerSecond<<" | Luck "<<s.effectivePlayerStats().luck<<".";
    } else {
        static constexpr std::pair<const char*,uint32_t> items[]={
            {"Quicksilver Bulb",1},{"Frontier Relic",4},{"Lucky Stirrup",32},{"Rabbit Charm",196},{"Prospector's Key",343},{"Gunsmith's Bolt",255},
            {"Restorative Flask",45},{"Ward Scroll",58},{"Eagle Companion",8},{"Bee Guard",10},{"Red Elixir",119},{"Blood Bargain",135}};
        for(const auto &[name,key]:items)if(group==name)out<<"Applied: owned copies "<<s.itemStacks({"isaac",ItemKind::Collectible,key})<<". ";
        if(group=="Restorative Flask"||group=="Ward Scroll"||group=="Blood Bargain"||group=="Active-item key") {
            if(s.activeItem)out<<"Current active charge "<<s.activeItem->charge<<"/"<<activeCapacity(s.activeItem->item)<<" | protection "<<s.bookProtectionRemaining<<"s | cooldown "<<s.ivBagCooldown<<"s.";
            else out<<"No active item held.";
        }
    }
    return out.str();
}
void Game::openOverridesEditor() {
    if(!shortDevelopment())return;
    if(!overridesEditor)overridesEditor=std::make_shared<OverridesEditor>();
    overridesEditor->show(*this);
}
void Game::pollOverridesEditor(){if(overridesEditor)overridesEditor->poll(*this);}
bool Game::overridesEditorVisible()const{return overridesEditor&&overridesEditor->visible();}
} // namespace dw
