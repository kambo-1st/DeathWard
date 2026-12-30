#include "world/plateau/Surface.hpp"
#include "world/BlindBend.hpp"
#include "world/SourceRecordedShop.hpp"
#include "persistence/ExpeditionSave.hpp"
#include "overrides/OverrideProfile.hpp"
#include "persistence/SnapshotArchive.hpp"
#include "ExpeditionBuild.hpp"
#include <fstream>
namespace dw {
namespace {
void validate(const Simulation &s,const RunSummary &pending) {
    using snapshot::require;
    require(s.expedition.floorCount>=1&&s.expedition.floorCount<=8&&s.floor>=0&&s.floor<s.expedition.floorCount);
    require(s.room>=0&&size_t(s.room)<s.rooms.size()&&s.rooms.size()==s.arena.rooms.size()&&s.rooms.size()<=64);
    const auto live=s.summary();
    pending.validateEvidence();
    require(live.seed==pending.seed && live.floor==pending.floor && live.id==pending.id &&
            live.journey==pending.journey && live.account==pending.account && live.floorCount==pending.floorCount &&
            live.pacing==pending.pacing && live.evidence==pending.evidence && live.oilOrder==pending.oilOrder,
            "Expedition snapshot does not match campaign checkpoint");
    if(live.journey==Journey::Signal)
        require(!s.surveyTutorial && !s.rescued && !pending.rescued && live.bossKilled==pending.bossKilled &&
                live.startingContext==pending.startingContext &&
                live.mechanicsFingerprint==pending.mechanicsFingerprint,"Invalid Signal checkpoint");
    require(s.arena.shopRoom>=-1&&s.arena.shopRoom<int(s.rooms.size()));
    for(const auto &r:s.arena.rooms)for(int p:r.passages)require(p>=0&&size_t(p)<s.arena.passages.size());
    for(const auto &p:s.arena.passages)for(int r:p.rooms)require(r>=0&&size_t(r)<s.rooms.size());
    if(s.arena.canyon){const auto &c=*s.arena.canyon;require(c.width>1&&c.depth>1&&c.width<=4096&&c.depth<=4096&&c.step>0);require(c.heights.size()==size_t(c.width)*size_t(c.depth)&&c.boundaryHeights.size()==c.heights.size());}
    require(std::isfinite(s.player.hp)&&std::isfinite(s.player.position.x)&&std::isfinite(s.player.position.y)&&std::isfinite(s.player.position.z));
    require(!s.dead&&!s.finished,"Completed expeditions cannot resume");
    if(s.activeItem)s.activeItem->validate();
}
// This extension exists only on promoted floors. Persist birth-time
// reservations, never the transient contents of a partly cleared encounter.
template<class Archive,class Options,class Survey>
void archivePlateaus(Archive& ar,Options& o,Survey& survey){
    ar(o.enabled,o.automatic,o.limit,o.chance,o.gap,o.height,o.bridges,o.bridgeLimit,
       o.bridgeChance,o.maxLength,o.maxSlope,o.allow,o.weight,survey.occupants,survey.cover);
}
void restoreCanyon(Simulation &s,snapshot::Reader& in,Journey journey) {
    auto &saved=s.arena;
    using snapshot::require;
    require(!saved.canyon && saved.theme==MissionTheme::Canyon &&
            (s.surveyTutorial ? saved.roomCount()==5 && s.expedition.floorCount==1 :
             saved.roomCount()>=9 && saved.roomCount()<=15) &&
            (s.expedition.account==WitnessAccount::None || s.expedition.account==WitnessAccount::Rourke ||
             (journey==Journey::Signal && (s.expedition.account==WitnessAccount::Eleanor || s.expedition.account==WitnessAccount::Mercer))) &&
            saved.visualSeed==s.expedition.floorSeed(s.floor),"Invalid generated canyon identity");
    auto d=s.expedition.dimensionsOnFloor(s.floor);
    d.canyonJunction=d.canyonCrossing=true;
    d.canyonRooms=saved.roomCount();
    // Generated runs already archive the applied experiment, never the draft.
    if(!s.developmentOverrideProfile.empty()) {
        const auto profile=OverrideProfile::parse(s.developmentOverrideProfile);
        d.elevatedRoomPercent=profile.elevatedRoomPercent;
        d.landscape=profile.landscape;
    }
    d.roomSizeScale=s.roomSizeScale;
    d.routeLengthScale=s.routeLengthScale;
    require(std::isfinite(d.roomSizeScale)&&d.roomSizeScale>=.75f&&d.roomSizeScale<=1.5f);
    if(s.roomMinHalfTiles||s.roomMaxHalfTiles) {
        d.smallerRooms=true;
        d.minHalfTiles=s.roomMinHalfTiles;
        d.maxHalfTiles=s.roomMaxHalfTiles;
        require(d.minHalfTiles>=5&&d.maxHalfTiles<=10&&d.minHalfTiles<=d.maxHalfTiles);
    }
    const auto expected=s.expedition.storyAt(s.floor,journey);
    const bool bend=expected==StoryRoom::BlindBend;
    const int site=s.storyRoomIndex();
    if(journey==Journey::Signal) {
        const auto count=std::count_if(saved.rooms.begin(),saved.rooms.end(),[](const auto &r){return r.story!=StoryRoom::None;});
        require(count==int(expected!=StoryRoom::None) && (!count || (site>0 && saved.rooms[site].story==expected &&
                !saved.rooms[site].secret && !saved.rooms[site].superSecret &&
                finalSignalSite(expected)==(site==s.finalRoom()))),"Invalid Signal site. Save preserved.");
        require(s.storyOpen==StoryRoom::None || (s.storyOpen==expected && s.room==site &&
                (s.storySeen() || (s.awaitingOilOrder() && s.roomClear && s.rooms[site].cleared))),
                "Invalid open Signal page. Save preserved.");
    }
    const auto tagged=std::count_if(saved.rooms.begin(),saved.rooms.end(),[](auto &r){return r.story==StoryRoom::BlindBend;});
    require(tagged==int(bend) && (!bend || (site>0 && saved.rooms[site].story==StoryRoom::BlindBend)),
            "Missing or unexpected Blind Bend. Save preserved.");
    Arena layout;
    const bool promoted=in.offset<in.bytes.size();
    highRoutes::SurveyInputs inputs;
    auto& options=d.landscape.plateaus;
    if(promoted){
        archivePlateaus(in,options,inputs);
        require(options.enabled&&inputs.occupants.size()<=8192&&inputs.cover.size()<=8192);
#define PLATEAU_OPTION(key, member, low, high, kind, label, units, group, help) require(int(options.member)>=low&&int(options.member)<=high);
#include "overrides/PlateauOptions.inc"
#undef PLATEAU_OPTION
    }
    if(promoted || bend) {
        // The original survey ran after room roles, flood zones and initial
        // locks were assigned. Bare junctions still have combat rooms where
        // services may have reserved a site, and live doors may be unlocked.
        // The saved story tag identifies the reserved site even if an earlier
        // candidate failed. Rebuild only birth roles, never current occupants.
        do {
            layout=Arena(saved.visualSeed,saved.theme,SnapshotAccess::river(s),s.surveyTutorial,
                     s.expedition.storyAt(s.floor,journey),s.expedition.roomsOnFloor(s.floor),d,saved.profile,
                     s.sourceCombatRoom,s.roomHeartLayouts,s.sourceRoomLocks,s.roomProps.layouts,
                     s.sourceTreasureUpgrade?s.treasureCollectiblePool:-1,
                     s.sourceShopHeart&&s.sourceShopVariation&&matchesRecordedShop(saved.visualSeed,s.shopCollectiblePool),
                     s.sourceSecretRooms,s.sourceSuperSecretRooms,s.sourceSacrificeRooms,s.sourceFloorContents);
            require(layout.rooms.size()==saved.rooms.size());
            ++d.bendAttempt;
        } while(bend && layout.rooms[site].story!=StoryRoom::BlindBend);
        if(promoted) {
            highRoutes::restore(layout,options,std::move(inputs));
            require(highRoutes::get(layout)!=nullptr,"Missing plateau from saved survey");
        }
    }else{
        layout.visualSeed=saved.visualSeed;
        layout.theme=saved.theme;
        layout.profile=saved.profile;
        const bool secrets=!s.surveyTutorial&&!s.floor;
        buildCanyonJunction(layout,d,secrets&&s.sourceSecretRooms,secrets&&s.sourceSuperSecretRooms,SnapshotAccess::river(s));
    }
    require(saved.rooms.size()==layout.rooms.size() && saved.passages.size()==layout.passages.size() &&
            saved.secretRoom==layout.secretRoom && saved.superSecretRoom==layout.superSecretRoom &&
            saved.floorCells==layout.floorCells,"Generated surface does not match the saved floor");
    for(size_t i=0;i<saved.rooms.size();++i) {
        const auto &a=saved.rooms[i],&b=layout.rooms[i];
        require(distance(a.center,b.center)<.0001f && a.passages==b.passages,"Saved room layout differs");
    }
    for(size_t i=0;i<saved.passages.size();++i)
        require(saved.passages[i].rooms==layout.passages[i].rooms,"Saved route differs");
    // All mutable objects including destroyed cover, gates and the player's
    // current vertical position remain the ones from the checkpoint.
    saved.canyon=std::move(layout.canyon);
    if(bend) {
        const auto marks=BlindBend::read(saved);
        require(marks && marks->valid(saved,site),"Invalid Blind Bend placement. Save preserved.");
        saved.rebuildWalls();
        require(marks->valid(saved,site),"Blind Bend no longer accessible. Save preserved.");
    }
}
// Presentation data is outside the gameplay archive. Cameras, replays and
// combat snapshots never own a render clock.
std::optional<double> readDust(snapshot::Reader &in) {
    std::optional<double> dust;
    in(dust);
    if(dust) snapshot::require(std::isfinite(*dust) && *dust>=0, "Invalid canyon dust time");
    return dust;
}
std::string crossingHeader(const Simulation &s,const BalancePreset &preset) {
    snapshot::require(s.arena.isCanyonCrossing() && (s.arena.roomCount()==4 || s.arena.isCanyonFloor()));
    snapshot::Writer header;
    header(std::string("ROUGHSHOD CROSSING 4"),std::string(SnapshotSchema),std::string(ExpeditionBuild),
           s.content->fingerprint(),s.expedition.seed,s.arena.visualSeed,s.arena.roomCount(),s.developmentOverrideProfile,preset);
    return std::move(header.bytes);
}
}
void saveCrossing(const std::filesystem::path &file,const Simulation &run,const BalancePreset &preset,
                  std::optional<double> dust) {
    snapshot::Writer out;
    out.bytes=crossingHeader(run,preset);
    out(run,dust);
    std::filesystem::create_directories(file.parent_path());
    auto temp=file;
    temp+=".tmp";
    {
        std::ofstream stream(temp,std::ios::binary|std::ios::trunc);
        stream.write(out.bytes.data(),std::streamsize(out.bytes.size()));
        stream.close();
        snapshot::require(bool(stream),"Could not write crossing save");
    }
    std::filesystem::rename(temp,file);
}
std::unique_ptr<Simulation> loadCrossing(const std::filesystem::path &file,const Simulation &current,const BalancePreset &preset,
                                         CanyonDust *dust) {
    std::ifstream stream(file,std::ios::binary|std::ios::ate);
    snapshot::require(bool(stream),"Save the crossing first with Ctrl+F5");
    const auto size=stream.tellg();
    snapshot::require(size>0 && size<=std::streamoff(snapshot::MaxBytes));
    std::string bytes(size_t(size),'\0');
    stream.seekg(0);
    snapshot::require(bool(stream.read(bytes.data(),size)),"Could not read crossing save");
    const auto header=crossingHeader(current,preset);
    snapshot::require(bytes.starts_with(header),"Crossing save needs the original layout and tuning");
    snapshot::Reader in(std::string_view(bytes).substr(header.size()));
    auto run=SnapshotAccess::empty();
    in(*run);
    const auto restored=readDust(in);
    in.end();
    run->content=current.content;
    validate(*run,current.summary());
    snapshot::require(run->arena.roomCount()==current.arena.roomCount() &&
                      run->arena.passages.size()==current.arena.passages.size() &&
                      run->arena.visualSeed==current.arena.visualSeed);
    for (size_t i=0;i<current.arena.rooms.size();++i)
        snapshot::require(distance(run->arena.rooms[i].center,current.arena.rooms[i].center)<.001f);
    // Reattach the same immutable geometry. Only mutable simulation state comes
    // from disk, including seals, inactive residents and the reward decisions.
    run->arena.canyon=current.arena.canyon;
    snapshot::require(run->validCanoeTrip(),"Invalid canoe trip");
    SnapshotAccess::rebuild(*run);
    run->arena.profile.name=current.arena.profile.name;
    if(dust)dust->restore(restored);
    return run;
}
std::string encodeExpedition(const Simulation &run,const BalancePreset &applied,const BalancePreset &draft,const std::optional<BalancePreset> &next,HubKind hub,
                             std::optional<double> dust,bool fromHub) {
    const bool generated=run.arena.isCanyonFloor();
    const auto summary=run.summary();
    const bool signal=summary.journey==Journey::Signal;
    if(signal) {
        summary.validateEvidence();
        snapshot::require(fromHub && hub==HubKind::Redstone && !run.surveyTutorial,"Invalid Signal origin");
    }
    snapshot::require(!fromHub||generated);
    snapshot::require(generated||!run.arena.isCanyonJunction(),"Fixed canyon reviews support session saves only");
    applied.validate();draft.validate();if(next)next->validate();
    snapshot::Writer out;
    out.regenerateCanyon=generated;
    out(std::string(signal?"ROUGHSHOD SIGNAL 1":fromHub?"ROUGHSHOD HUB CANYON 1":generated?"ROUGHSHOD CANYON 3":"DEATHWARD LIVE 1"),std::string(SnapshotSchema),std::string(ExpeditionBuild),
        run.content->fingerprint(),run.content->regularHealthMultiplier(),hub,applied,draft,next,run);
    if(generated){
        out(dust);
        if(auto* routes=highRoutes::get(run.arena))archivePlateaus(out,routes->options,routes->inputs);
    }
    return std::move(out.bytes);
}
ExpeditionSave decodeExpedition(const std::string &bytes,const RunSummary &pending,std::shared_ptr<const MechanicsLibrary> mechanics) {
    snapshot::Reader in(bytes);std::string magic,schema,build,fingerprint;in(magic,schema,build,fingerprint);
    const bool signal=magic=="ROUGHSHOD SIGNAL 1";
    const bool fromHub=signal||magic=="ROUGHSHOD HUB CANYON 1";
    const bool generated=fromHub||magic=="ROUGHSHOD CANYON 3";
    snapshot::require((generated||magic=="DEATHWARD LIVE 1")&&schema==SnapshotSchema&&build==ExpeditionBuild,
        "Expedition was saved by an incompatible game build. Save preserved; use its original build to continue.");
    snapshot::require(fingerprint==mechanics->fingerprint(),"Expedition mechanics have changed. Save preserved.");
    snapshot::require(signal==(pending.journey==Journey::Signal),"Expedition belongs to a different journey");
    float health=1;in(health);snapshot::require(std::isfinite(health)&&health>=.05f&&health<=4);
    ExpeditionSave result;result.fromHub=fromHub;in(result.hub,result.applied,result.draft,result.next);
    snapshot::require(int(result.hub)>=0&&int(result.hub)<=int(HubKind::Redstone));
    snapshot::require(!signal||result.hub==HubKind::Redstone,"Invalid Signal hub");
    result.applied.validate();result.draft.validate();if(result.next)result.next->validate();
    snapshot::require(result.applied.mechanicsFingerprint==fingerprint&&result.draft.mechanicsFingerprint==fingerprint);
    result.run=SnapshotAccess::empty();in(*result.run);
    if(generated)result.dust=readDust(in);
    result.run->content=mechanics->withRegularHealthMultiplier(health);
    validate(*result.run,pending);
    if(generated)restoreCanyon(*result.run,in,pending.journey);
    in.end();
    snapshot::require(result.run->validCanoeTrip(),"Invalid canoe trip");
    SnapshotAccess::rebuild(*result.run);
    // The derived name is not part of the archive. Match Simulation's
    // floor variant instead of displaying the unmodified region name.
    if(generated) {
        auto &s=*result.run;
        s.arena.profile.name=s.content->configureFloor(s.expedition.profileOnFloor(s.floor),s.arena.visualSeed).name;
    }
    result.canyonRiver=SnapshotAccess::river(*result.run);
    return result;
}
}
