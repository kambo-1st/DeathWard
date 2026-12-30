#pragma once
#include "combat/Simulation.hpp"
#include "autoplay/Session.hpp"
#include "core/BalancePreset.hpp"
#include "core/CanyonMap.hpp"
#include "core/CanyonDust.hpp"
#include "overrides/OverrideProfile.hpp"
#include "core/VisualSettings.hpp"
#include "core/VisualStyle.hpp"
#include "world/Animals.hpp"
#include "world/HubDefinition.hpp"
#include "world/HubWorld.hpp"
#include "world/ObjectAnimation.hpp"
#include "world/TownCharacters.hpp"
#include "world/ArrivalQuest.hpp"
#include <memory>

namespace dw {
class OverridesEditor;
enum class Screen { Hub, Expedition, Summary, History };
enum class Action {
    None,
    Launch,
    History,
    Hub,
    Pause,
    Resume,
    Dodge,
    Interact,
    Retreat,
    Quit,
    Reward0,
    Reward1,
    Previous,
    Next,
    Reset,
    Missions,
    CloseMissions,
    NewSeed,
    EditTown,
    ThemeSeeded,
    ThemeMine,
    ThemeCanyon,
    CycleExpeditionPacing,
    TravelHub,
    TravelFrontier,
    TravelRedstone,
    HealthDown,
    HealthUp,
    DamageDown,
    DamageUp,
    ResetPlayer,
    MasterDown,
    MasterUp,
    EffectsDown,
    EffectsUp,
    AmbienceDown,
    AmbienceUp,
    MusicDown,
    MusicUp,
    AudioMute,
    AudioTest,
    BuyShop0,
    BuyShop1,
    BuyShop2,
    BuyShop3,
    CloseShop,
    Dynamite,
    DynamiteMode, // Retired; keep the action ID stable for older automation.
    VegetationLess,
    VegetationMore,
    ToggleGroundDetail,
    ToggleCanyonRiver,
    ToggleSandstorm,
    CycleVisualStyle,
    QuestAction,
    QuestNext,
    QuestCancel,
    ReadLetter,
    CloseLetter,
    ReadJournal,
    CloseJournal,
    JournalPrevious,
    JournalNext,
    SaveOil, SpendOil, ConfirmOil,
    DraftReport, AmendReport, SignReport,
    Controls,
    CloseControls,
    InspectBuild,
    CloseBuild,
    OpenBalance,
    CloseBalance,
    BalanceWorldTab,
    BalanceShootingTab,
    BalanceEnemiesTab,
    BalanceCombatTab, CombatDamageDown, CombatDamageUp, RegularHealthDown, RegularHealthUp, ResetCombat,
    BalanceChasersTab,
    BalancePooterTab,
    BalanceAttackFlyTab,AttackFlyMovementDown,AttackFlyMovementUp,AttackFlyMovementReset,
    BalanceFrowningTab,FrowningMovementDown,FrowningMovementUp,FrowningMovementReset,
    BalanceRoundWormTab,RoundWormCycleDown,RoundWormCycleUp,RoundWormShotDown,RoundWormShotUp,ResetRoundWorm,
    BalanceFullFlyTab,FullFlyMovementDown,FullFlyMovementUp,FullFlyShotDown,FullFlyShotUp,ResetFullFly,
    PooterMovementDown, PooterMovementUp, PooterShotDown, PooterShotUp, PooterDelayDown, PooterDelayUp, ResetPooter,
    GaperMovementDown,
    GaperMovementUp,
    GaperMovementReset,
    SpiderMovementDown,
    SpiderMovementUp,
    SpiderMovementReset,
    TearsDown,
    TearsUp,
    ShotSpeedDown,
    ShotSpeedUp,
    RangeDown,
    RangeUp,
    ResetShooting,
    RoomRangeAuto,
    RoomMinDown,
    RoomMinUp,
    RoomMaxDown,
    RoomMaxUp,
    RoomSizeDown,
    RoomSizeUp,
    RouteLengthDown,
    RouteLengthUp,
    ApplyMapChanges,
    ToggleSourceCombatRoom,
    BalanceRewardsTab, BalanceRoomHeartsTab, BalanceClearHeartsTab,
    RoomHeartsOff, RoomHeartsSource, RoomHeartsTest,
    ToggleRedHeartRewards, ToggleCoinRewards, ToggleChestRewards, ToggleKeyRewards, ToggleBombRewards,
    RewardLuckDown,
    RewardLuckUp,
    ResetRewardLuck, HeartAppearanceDown, HeartAppearanceUp, ResetHeartAppearance,
    DefaultZoomDown,
    DefaultZoomUp,
    DefaultZoomCurrent,
    DefaultZoomReset,
    SpeedDown,
    SpeedUp,
    ResetBalance,
    ExportBalance,
    LoadBalance,
    RememberBalance,
    EditBalancePath,
    RetryExpedition,
    BalanceDamageHealthTab, BalanceBombsTab, BombFuseDown, BombFuseUp,
    BombRadiusDown, BombRadiusUp, BombDamageDown, BombDamageUp,
    BombSelfDamageDown, BombSelfDamageUp, ResetInventoryBombs, ToggleRockBlastShielding,
    BalanceDoorsTab, DoorKeyCostDown, DoorKeyCostUp, ResetKeyedDoors, ToggleSourceRoomLocks, BalanceTreasureTab, ToggleTreasureUpgrade, SadOnionDown, SadOnionUp, ResetSadOnion, BalanceShopTab, ToggleShopHeart, ShopHeartPriceDown, ShopHeartPriceUp, ResetShopHeartPrice, BalanceShopHeartTab, BalanceShopKeyTab, ToggleShopKey, ShopKeyPriceDown, ShopKeyPriceUp, ResetShopKeyPrice, BalanceShopStockTab, ToggleShopVariation, ToggleSteamSaleDiscounts, ShopUpgradePriceDown, ShopUpgradePriceUp, ResetShopUpgradePrice, BalanceShopBombTab, ShopBombPriceDown, ShopBombPriceUp, ResetShopBombPrice, BalanceShopRedHeartTab, BalanceShopSoulHeartTab, ShopSoulHeartPriceDown, ShopSoulHeartPriceUp, ResetShopSoulHeartPrice, CycleShopCollectiblePool, CycleTreasureCollectiblePool, CricketHeadDown, CricketHeadUp, ResetCricketHead, BalanceMomsEyeTab, MomsEyeChanceDown, MomsEyeChanceUp, ResetMomsEye, BalanceFamiliarTab, BobbyMovementDown, BobbyMovementUp, BobbyIntervalDown, BobbyIntervalUp, BobbyDamageDown, BobbyDamageUp, BobbyShotDown, BobbyShotUp, ResetBrotherBobby, BalanceActiveTab, YumHealingDown, YumHealingUp, YumRechargeDown, YumRechargeUp, CycleActiveBinding, ResetYumHeart, UseActiveItem, BalanceTrinketTab, CancerDown, CancerUp, ToggleTrinketRewards, CycleTrinketBinding, ResetTrinkets, DropTrinket, ReviewPowerupFight, ReviewPowerupBoss, WhipDown, WhipUp, BalanceHaloTab, HaloSpeedDown, HaloSpeedUp, HaloRadiusDown, HaloRadiusUp, HaloContactDown, HaloContactUp, ResetHalo, BalanceBookTab, BookDurationDown, BookDurationUp, BookRechargeDown, BookRechargeUp, ResetBook, BalanceMonstroTab, ToggleMonstro, MonstroHealthDown, MonstroHealthUp, MonstroMovementDown, MonstroMovementUp, MonstroShotDown, MonstroShotUp, ResetMonstro, ToggleDuke, SelectLegacyBoss, SelectSeededBosses, CycleBossTuning, BalanceBossRewardTab, SelectBreakfastReward, SelectScrewReward, ScrewTearsDown, ScrewTearsUp, ScrewShotDown, ScrewShotUp, ResetScrew, BalancePropsTab, PropsOff, PropsSource, PropsTest, FireDamageDown, FireDamageUp, TogglePropRewards, BalancePillsTab, PurseCountDown, PurseCountUp, PillStrengthDown, PillStrengthUp, CyclePillBinding, ResetPills, UsePill, DropPill, BalanceTemperanceTab, BalanceBloodRewardsTab, CardPriceDown, CardPriceUp, BloodCostDown, BloodCostUp, BloodCycleDown, BloodCycleUp, BloodBreakDown, BloodBreakUp, BloodPayoutDown, BloodPayoutUp, BloodBagDown, BloodBagUp, IvCooldownDown, IvCooldownUp, CycleBloodOutcome, ResetTemperance, BalanceKeeperTab, ToggleKeeperDestruction, ToggleKeeperRewards, CycleKeeperOutcome, ResetKeeper, BalanceBloodExplosionsTab, ToggleBloodDestruction, ToggleBloodExplosionRewards, CycleBloodExplosionOutcome, ResetBloodExplosions, BalanceCoinDonationTab, ToggleCoinDonation, ToggleDonationDestruction, DonationCycleDown, DonationCycleUp, DonationJamDown, DonationJamUp, CycleDonationOutcome, ResetCoinDonation, BalanceShopProgressTab, ShopLevelDown, ShopLevelUp, ShopLevelEarned, BalanceBatteryTab, ToggleBatteries, BatteryChargeDown, BatteryChargeUp, BatteryPriceDown, BatteryPriceUp, ResetBatteries, BalanceGrabBagTab, ToggleGrabBags, GrabBagPriceDown, GrabBagPriceUp, ResetGrabBags, BagBombFuseDown, BagBombFuseUp, BagBombMovementDown, BagBombMovementUp, ToggleBagGoldenKeys, BalanceGoldenChestsTab, ToggleGoldenChests, GoldenChestCostDown, GoldenChestCostUp, ResetGoldenChests, ToggleWoodenChestLoot, BalanceHangerTab, ToggleHangerAvailable, HangerDown, HangerUp, ResetHanger, BalanceChestPoolTab, ToggleChestPoolHistory, BalanceSqueezyTab, ToggleSqueezyAvailable, SqueezyDown, SqueezyUp, SqueezyHeartsDown, SqueezyHeartsUp, ResetSqueezy, BalanceLatchKeyTab, ToggleLatchKeyAvailable, LatchLuckDown, LatchLuckUp, LatchKeysDown, LatchKeysUp, LatchSoulDown, LatchSoulUp, ResetLatchKey, ToggleSecretRooms, ToggleSuperSecretRooms, BalanceBeggarTab, ToggleCoinBeggar, BeggarCostDown, BeggarCostUp, BeggarCycleDown, BeggarCycleUp, CycleBeggarOutcome, ResetCoinBeggar, BalanceBeggarExplosionsTab, ToggleBeggarDestruction, ToggleBeggarBlastRewards, CycleBeggarBlastOutcome, ResetBeggarExplosions, BalanceSacrificeTab, ToggleSacrificeRooms, ToggleSacrifice, SacrificeCostDown, SacrificeCostUp, ResetSacrifice, ToggleSourceFloorContents,
    ToggleVisualHelpers, NextStoryModelReview, ShotSizeLess, ShotSizeMore, // Append to preserve existing action IDs.
    ExhibitionPlay, ExhibitionNewVisitor, ExhibitionRestart, ExhibitionCancel, ExhibitionTitle, ExhibitionFullscreen,
    ExhibitionTrailer, DevelopmentFpsDown, DevelopmentFpsUp, DevelopmentFpsUncapped,
    OpenOverridesEditor,
    TallTales, TaleSignal, TaleDrain, TaleWheel, TaleRourke, TaleEleanor, TaleMercer,
    TaleEdition, TaleSeed, TalePlay, TaleClose
};
class Game {
  public:
    struct Exhibition {
        struct HubView {
            float yaw,pitch,zoom,targetZoom;
        };
        int population() const {
            if(!canyonFloor) return enemyCopies;
            return overrides?overrides->canyonPopulation:OverrideProfile::DefaultCanyonPopulation;
        }
        BalancePreset preset;
        VisualSettings visuals;
        AudioSettings audio;
        std::string seed;
        int enemyCopies=2;
        bool title = true, confirmRestart = false, inputReady = false;
        float idleSeconds=0, attractAfter=60;
        bool attract=false, wakeInputBlocked=false;
        Vector2 lastPointer{};
        bool development=false;
        bool canyonJunction=false,canyonCrossing=false,canyonFloor=false,canyonExpedition=false;
        bool compareStoryView=false; // Developer comparison for this expedition only.
        int frameCap=60; // Rendering only; zero means uncapped.
        std::optional<OverrideProfile> overrides;
        std::optional<BalancePreset> overrideBaseline;
        std::optional<OverrideView> overrideViewBaseline;
        OverrideView viewDefaults;
        uint64_t overrideEpoch=0;
        std::optional<HubView> returnView;
    };
    std::optional<Exhibition> exhibition;
    void enableExhibition(bool development=false,int frameCap=60,bool canyonJunction=false,bool canyonCrossing=false,bool canyonFloor=false);
    bool canyonExpedition() const { return exhibition && exhibition->canyonExpedition; }
    bool hubCanyon() const { return canyonExpedition() && exhibition->returnView.has_value(); }
    void enableCanyonExpedition(bool development,std::optional<int> frameCap={},const OverrideProfile *start=nullptr,std::optional<bool> river={});
    bool shortDevelopment() const { return exhibition && exhibition->development; }
    // A campaign can opt into just the atlas tools for this process. The
    // regular debug overlay and the saved expedition never grant access.
    bool developerMap = false;
    bool signalToolsEnabled() const { return developerMap && hubCanyon() && signalJourney(); }
    struct TallTales {
        bool open=false,active=false,priceOfLead=false;
        int book=0,hero=0;
        std::string seed,result,storySeed;
        bool storyStorm=false;
        std::array<std::array<unsigned,9>,2> wins{};
        WitnessAccount account() const { return WitnessAccount(int(WitnessAccount::Rourke)+book); }
        WitnessAccount rider() const { return WitnessAccount(int(WitnessAccount::Rourke)+hero); }
        const char *name() const {
            return hero==0?"ROURKE":hero==1?"ELEANOR":"MERCER";
        }
    } tales;
    bool taleUnlocked(int book,int hero) const;
    bool canBrowseTales() const;
    bool actVisuals=false;
    bool storyVisuals() const {
        return run && hubCanyon() && signalJourney() && ((actVisuals || tales.active) != (developerMap && exhibition->compareStoryView));
    }
    bool mapToolsEnabled() const { return shortDevelopment() || (developerMap && canyonExpedition()); }
    int surveyCampTarget() const {
        if(!mapToolsEnabled() || !signalJourney() || !run || run->floor!=0)return -1;
        const int room=run->storyRoomIndex();
        if(room<0)return -1;
        const auto story=run->arena.rooms[room].story;
        return story==StoryRoom::SurveyCamp || story==StoryRoom::SignalCamp || story==StoryRoom::DrainCamp ? room : -1;
    }
    bool canTeleportOnMap() const;
    void setDevelopmentFrameCap(int cap);
    void restartExhibition(bool title);
    std::shared_ptr<OverridesEditor> overridesEditor;
    OverrideView currentOverrideView() const;
    void applyOverrideView(const OverrideView &view);
    std::string overrideSettingContext(const std::string &id) const;
    std::string overrideBaseRevision() const;
    std::string overrideEditRevision() const;
    OverrideProfile currentOverrides() const;
    OverrideProfile prepareOverrides(OverrideProfile profile) const;
    bool overridesNeedRebuild(const OverrideProfile &profile) const;
    OverrideProfile liveOverrides(const OverrideProfile &profile) const;
    void applyOverrides(const OverrideProfile &profile,const std::string &expectedRevision,bool liveOnly=false);
    void loadOverrides(const std::filesystem::path &path);
    void openOverridesEditor();
    void pollOverridesEditor();
    bool overridesEditorVisible() const;
    autoplay::Session pilot;
    // Isolated trials inspect the final tick, including after a victory.
    bool retainTrialState=false;
    void togglePilot(bool automatic=true,int floors=0);
    using SceneryPicker =
        std::function<std::optional<RayCollision>(const Simulation &, const Camera3D &, Ray)>;
    void advanceRun(float dt,Input input,const SceneryPicker &pickScenery={},const RecordedControls *recorded=nullptr);
    explicit Game(const std::filesystem::path &save, HubKind initialHub = HubKind::BlackCreek);
    CampaignStore campaign;
    std::unique_ptr<Simulation> run;
    HubWorld town;
    ObjectAnimationSystem townObjects;
    Animals animals;
    TownCharacters characters;
    TownCharacters questCharacters;
    bool signalJourney() const { return campaign.data().world.journey()==Journey::Signal; }
    ArrivalStage conversation() const { return questDialogueOpen()?conversationStage_:ArrivalStage::None; }
    bool nearQuest(const QuestMarker &marker) const;
    bool playingMercer() const { return signalJourney()&&campaign.data().world.signalLead()==WitnessAccount::Mercer; }
    OilOrder proposedOil=OilOrder::Pending;
    Action reportChoice=Action::None;
    float departureSeconds=0;
    bool atDocument() const { return conversation()==ArrivalStage::Unsigned; }
    bool showingCompass() const { return conversation()==ArrivalStage::Wheelwright && questLine_>=8 && !questLastLine(); }
    float unfoldSeconds=2;
    bool playingEleanor() const { return signalJourney()&&campaign.data().world.signalLead()==WitnessAccount::Eleanor; }
    bool rourkeReleased() const { return signalJourney()&&campaign.data().world.flags.contains("signal.released"); }
    Vector3 lampPosition() const;
    // Transient presentation only. The saved observation always contains the full reply.
    static constexpr std::array<float,5> mastBeats{.30f,.94f,2.24f,2.88f,4.68f};
    static constexpr float flashLength=.34f;
    static constexpr float mastEnd=mastBeats.back()+flashLength;
    float lampSeconds=0, mastSeconds=mastEnd, lampTurn=1, sketchMove=1;
    static constexpr float lessonBeat(size_t i) {return mastBeats[i+2]-mastBeats[2]+mastBeats[0];}
    bool mastFlashing(size_t i) const {
        return mastSeconds>=mastBeats[i] && mastSeconds<mastBeats[i]+flashLength;
    }
    bool lampFlashing() const;
    StoryRoom journalSite() const;
    bool mastPage() const { return journalSite()==StoryRoom::SignalMast; }
    static constexpr std::array<float,6> knocks{.28f,.98f,1.68f,2.52f,2.82f,3.12f};
    float knockSeconds=4;
    float mastWindGain() const {
        if(!storyVisuals() || mastSeconds>=mastEnd || !mastPage())return 1;
        // Ease the canyon loop down after the second reply, then bring it
        // back under the tail of the extra flash. Keep all five clicks.
        const float elapsed=mastSeconds-(mastBeats[3]+flashLength);
        return std::clamp(std::max(1-elapsed/.38f,(mastSeconds-mastBeats[4])/flashLength),0.f,1.f);
    }
    void updateSignal(float dt, StoryRoom inspecting);
    ArrivalStage arrivalStage() const { return ArrivalQuest::stage(campaign.data().world); }
    bool arrivalActive() const { return activeHub==HubKind::Redstone&&arrivalStage()!=ArrivalStage::None; }
    std::optional<QuestMarker> questMarker() const;
    Vector2 questMarkerScreen() const;
    const QuestLine *questLine() const;
    bool questDialogueOpen() const { return !questDialogue_.empty(); }
    bool questLastLine() const { return questLine_+1>=questDialogue_.size(); }
    bool walkingToQuest() const { return walkingToQuest_; }
    bool sleeping() const { return sleepTime_>=0; }
    bool readingLetter = false;
    bool letterVisible() const { return readingLetter||(run&&run->letterOpen); }
    bool journalOpen = false;
    bool controlsOpen = false;
    bool buildOpen = false;
    bool balanceOpen = false, balancePathEditing = false, balanceShootingOpen = false;
    bool balancePillsOpen = false;
    bool balanceKeeperOpen=false;
    bool balanceGoldenChestsOpen=false;
    bool balanceHangerOpen=false;
    bool balanceChestPoolOpen=false,balanceSqueezyOpen=false,balanceLatchKeyOpen=false;
    bool balanceCoinDonationOpen=false,balanceBatteryOpen=false,balanceGrabBagOpen=false,balanceShopProgressOpen=false;
    bool balanceTemperanceOpen=false,balanceBloodRewardsOpen=false,balanceBloodExplosionsOpen=false;
    bool balanceBookOpen = false, balanceHaloOpen = false, balanceFamiliarOpen = false, balanceActiveOpen = false, balanceTrinketOpen = false;
    bool balanceMonstroOpen=false;
    bool balanceDukeValues=false; // Which boss is edited, independent of staged pool selection.
    bool balanceBossRewardOpen = false;
    bool balancePropsOpen=false;
    bool balanceFullFlyOpen=false,balanceRoundWormOpen=false,balanceFrowningOpen=false,balanceAttackFlyOpen=false;
    bool balanceMomsEyeOpen=false;
    bool balanceSacrificeOpen=false;
    bool reviewSacrifice=false;
    bool reviewModelBatch=false; // Explicit three-model main-game fixture.
    bool reviewProvisionModels=false; // Seven provision/medical test pickups.
    bool reviewMedicineModels=false; // Three unknown pill colours and Temperance, normal health.
    bool reviewSceneModels=false; // Natural treasure pedestal and two supplied test bombs.
    bool reviewPickupModels=false; // Seven loose pickups and labelled test injury.
    bool reviewBreakableModels=false; // Three labelled destructible props; no granted resources.
    bool reviewFinalModels=false; // Six stat/protection models and held trinket.
    bool reviewSupplyModels=false; // TNT/tonic/register ordinary test pickups.
    bool reviewFlyModels=false; // Eye/Halo pickups and two labelled attack helpers.
    bool reviewCollectibleModels=false; // Three test pickups; ordinary item effects.
    bool reviewSupportModels=false; // Generated keeper plus a test pump/familiar.
    bool balanceBeggarOpen=false,balanceBeggarExplosionsOpen=false;
    bool balanceEnemiesOpen = false, balancePooterOpen = false, balanceCombatOpen = false, balanceRewardsOpen = false, balanceRoomHeartsOpen = false, balanceTreasureOpen = false, balanceShopOpen=false, balanceShopKeyOpen=false, balanceShopStockOpen=false, balanceShopBombOpen=false, balanceShopSoulHeartOpen=false;
    bool balanceBombsOpen=false, balanceDoorsOpen=false;
    BalancePreset balancePreset, balanceDraft;
    std::optional<BalancePreset> nextBalancePreset;
    std::filesystem::path balanceDirectory;
    std::string balanceFile, balanceNotice;
    void setPlayerSpeed(float speed);
    void setShooting(float tears, float shotSpeed, float rangeTiles);
    void resetShooting();
    void setGaperMovement(float multiplier);
    void setSpiderMovement(float multiplier);
    void setCombatBalance(float damage,float regularHealth);
    void setPooterTuning(float movement,float shotSpeed,float interval);
    void setInventoryBombs(InventoryBombTuning tuning);
    void setDefaultZoom(float percent);
    void setRoomSize(float scale);
    void setRouteLength(float scale);
    bool hasPendingMapChanges() const;
    void applyMapChanges();
    void setSourceCombatRoom(bool enabled);
    void setRoomHeartLayouts(int mode);
    void setRedHeartAppearanceSpeed(float speed);
    void setRedHeartRewards(bool enabled,float luck);
    void setRoomSizeRange(int minimum, int maximum);
    std::pair<int,int> roomSizeRange() const;
    void resetBalance();
    void exportBalancePreset();
    void loadBalancePreset(const std::filesystem::path &path);
    void rememberBalancePreset();
    bool canRetryExpedition() const;
    void retryExpedition();
    int journalIndex = 0;
    bool journalVisible() const { return journalOpen||(run&&run->storyOpen!=StoryRoom::None); }
    std::vector<StoryEvidence> journalEntries() const;
    float sleepFade() const;
    bool reloadTownObjects();
    HubKind activeHub = HubKind::BlackCreek;
    std::filesystem::path hubDirectory() const;
    bool selectHub(HubKind hub);
    bool missionMenu = false, walkingToMission = false;
    bool editorRequested = false;
    Screen screen = Screen::Hub;
    RunSummary lastSummary;
    CanyonMap canyonMap;
    CanyonDust canyonDust;
    double canyonSceneTime = 0;
    bool mineMapActive() const {
        return run && (!exhibition || !exhibition->overrides || exhibition->overrides->canyonMineMap) &&
               CanyonMap::ownsMineMap(*run);
    }
    bool updateCanyonMap();
    Camera3D camera{};
    AudioSettings audioSettings;
    VisualSettings visualSettings;
    VisualStyle visualStyle = VisualStyle::Original;
    bool sandstorm = false; // Optional weather trial; lasts only for this session.
    MusicScene musicScene() const;
    AudioStatus audioStatus = AudioStatus::Disabled;
    AudioCueQueue audioCues;
    uint64_t audioContext = 0;
    std::string seedText = "1866", error;
    bool reviewActives=false,reviewTrinkets=false;
    bool reviewPowerups=false; // Labelled category setup; ordinary consumers and encounters.
    std::optional<int> reviewRoomIndex; // Zero-based generated room; normal health/damage.
    bool reviewGoldenChest=false;
    bool reviewWoodenChests=false;
    bool reviewWireCoatHanger=false;
    bool reviewChestPool=false,reviewSqueezy=false,reviewLatchKey=false,reviewSecretRoom=false,reviewSuperSecretRoom=false,reviewCoinBeggar=false,reviewBeggarExplosions=false;
    bool reviewSupportDetails=false;
    int reviewStoryModel=-1; // Explicit CLI review: case, four evidence sites, three hubs.
    void showStoryModelReview(int index);
    std::string storyModelReviewLabel() const;
    bool reviewShopBattery=false,reviewShopGrabBag=false,reviewGoldenKey=false;
    bool reviewShopStock=false; // Direct bounded stock review with labelled test funds.
    bool reviewShopKeyPurchase=false; // Explicit key/heart review: eight coins and zero keys.
    bool reviewShopPurchase=false; // Explicit review start: shop, two red hearts, at least three coins.
    std::optional<int> reviewSourceRoomTemplate; // Launch/retry aid; not a balance override.
    ThemeChoice themeChoice = ThemeChoice::Canyon;
    ExpeditionPacing expeditionPacing = ExpeditionPacing::Compact;
    MissionTheme offeredTheme() const;
    bool quit = false, paused = false, slow = false, debug = true, collisionDebug = false, resetArmed = false;
    bool debugPanelOpen = false;
    int selectedItem = 0, historyIndex = 0, selectedFlag = 0;
    int selectedMonster = 0;
    float playerHealth = StartingHealth, playerDamage = BalancePreset::ReferenceDamage * CombatHealthUnitsPerSource;
    float accumulator = 0;
    float deathTime = 0;
    EntityId hoveredEnemy = 0;
    void update(float dt, const SceneryPicker &pickScenery = {});
    void perform(Action action);
    void launch(bool freeMission = false);
    void finish(EndReason reason);
    void close();
    const RunSummary *inspectedHistory() const;
    void updateCamera(float dt);
    float cameraZoomPercent() const {
        return 100.0f / cameraZoom_;
    }
    bool pointerOverControls(Vector2 mouse) const;
    bool pointerOverControls() const { return pointerOverControls(GetMousePosition()); }
    Action keyboardFocus() const;
    // Logical 1280 x 800 coordinates, shared by rendering and mouse picking.
    std::optional<Vector2> floorExitMarker() const;
    int ownedItemTypes() const;
    std::string expeditionNotice() const;

  private:
    enum class LeftCommand { None, Move, Attack, Interact };
    LeftCommand leftCommand_ = LeftCommand::None;
    EntityId attackTarget_ = 0;
    bool dodgeQueued_ = false, interactQueued_ = false;
    bool standStillQueued_ = false;
    Action keyboardFocus_ = Action::None;
    enum class Menu { None, Controls, Build, Journal, Letter, Dialogue, HubPause, ExpeditionPause, Missions, Shop, Reward, History, Summary, Balance, Death };
    Menu keyboardMenu_ = Menu::None;
    bool menuArrowsHeld_ = false;
    Menu menuContext() const;
    std::vector<Action> menuActions() const;
    bool updateMenuInput();
    struct FireCommand {
        Vector3 aim;
        std::optional<Vector3> direction;
    };
    std::optional<Vector3> dodgeAimQueued_;
    std::optional<Vector3> moveQueued_;
    std::optional<FireCommand> fireQueued_;
    bool pillUseQueued_ = false, pillDropQueued_ = false;
    bool placeDynamiteQueued_ = false, activeQueued_ = false, trinketQueued_ = false;
    std::optional<std::pair<int, int>> doorQueued_;
    float mouseMoveCooldown_ = 0;
    float cameraZoom_ = 100.0f / BalancePreset::ReferenceZoom, cameraZoomTarget_ = cameraZoom_;
    float cameraYaw_ = 0, cameraPitch_ = 0;
    bool cameraDragging_ = false;
    Vector2 cameraDragPosition_{};
    Vector3 cameraOffset() const;
    Vector3 cameraFocus() const;
    void updateCameraInput(float dt);
    void updateFrame(float dt,const SceneryPicker &pickScenery);
    void snapCamera();
    void teleportOnMap();
    void resetPointerInput();
    void debugInput();
    void checkpoint();
    double lastLiveCheckpoint_ = 0;
    void updateHub(float dt);
    void newSeed();
    void taleAction(Action action);
    void recordTale(EndReason reason);
    struct RetrySetup {
        uint64_t seed;
        MissionTheme theme;
        bool river, tutorial;
        WitnessAccount account;
        ExpeditionPacing pacing;
        bool hubCanyon = false;
    };
    std::optional<RetrySetup> retrySetup_;
    std::string balanceRestoreError_, balancePathBeforeEdit_;
    void initializeBalance();
    void beginCanyonMode(bool fromHub);
    void applyBalance(BalancePreset preset,bool refreshShop=false,bool saveCheckpoint=true,int canyonRooms=0,int population=0,std::optional<bool> river={},std::optional<int> elevatedRoomPercent={},
                      std::optional<CanyonLandscape> landscape={});
    void useDefaultZoom();
    void archiveBalance(const BalancePreset &preset) const;
    void startExpedition(std::unique_ptr<Simulation> candidate, BalancePreset preset, bool retry = false);
    RunSummary configuredSummary() const;
    bool updateBalanceInput();
    ArrivalQuest arrival_;
    std::vector<QuestLine> questDialogue_;
    size_t questLine_ = 0;
    ArrivalStage conversationStage_ = ArrivalStage::None;
    bool walkingToQuest_ = false;
    float sleepTime_ = -1;
    void configureArrival(const TownDocument &document);
    void stageSignal(bool handover=false);
    void requestQuestAction();
    void nextQuestLine();
    void moveWestbound(float seconds);
    bool updateQuest(float dt);
};
} // namespace dw
