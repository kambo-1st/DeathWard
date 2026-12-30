#include "world/SourceShopStock.hpp"
#include "world/SourceRecordedShop.hpp"
#include "core/Game.hpp"
#include "core/ModelBatchReview.hpp"
#include "core/SupportModelReview.hpp"
#include "core/CollectibleModelReview.hpp"
#include "core/FlyModelReview.hpp"
#include "core/SupplyModelReview.hpp"
#include "core/ProvisionModelReview.hpp"
#include "core/FinalModelReview.hpp"
#include "core/BreakableModelReview.hpp"
#include "core/PickupModelReview.hpp"
#include "core/MedicineModelReview.hpp"
#include "core/SceneModelReview.hpp"
#include "core/SupportDetailReview.hpp"
#include "world/ShopCartGeometry.hpp"
#include "persistence/ExpeditionSave.hpp"
#include <iostream>

namespace dw {
void Game::initializeBalance() {
    balanceDirectory=campaign.path();balanceDirectory+=".balance";
    balanceFile=(balanceDirectory/"export.json").string();
    balancePreset={1,defaultMechanics()->fingerprint()};
    try {
        const auto next=balanceDirectory/"next.json";
        if(std::filesystem::exists(next)) {
            auto preset=BalancePreset::load(next,balancePreset.mechanicsFingerprint);
            balancePreset=preset;nextBalancePreset=preset;
            balanceNotice="Remembered player, enemy, view and map settings loaded for expedition start.";
        }
    } catch(const std::exception &e) {
        balanceRestoreError_=std::string("Remembered preset could not load: ")+e.what();
        error=balanceRestoreError_;paused=true;
    }
    balanceDraft=balancePreset;useDefaultZoom();
}
void Game::archiveBalance(const BalancePreset &preset) const {
    const auto path=balanceDirectory/"revisions"/(preset.revision()+".json");
    if(std::filesystem::exists(path)) {
        if(BalancePreset::load(path,preset.mechanicsFingerprint).revision()!=preset.revision())
            throw std::runtime_error("Saved balance revision does not match its contents");
    } else preset.save(path);
}
void Game::applyBalance(BalancePreset preset,bool refreshShop,bool saveCheckpoint,int canyonRooms,int population,std::optional<bool> river,std::optional<int> elevatedRoomPercent,
                        std::optional<CanyonLandscape> landscape) {
    preset.validate();archiveBalance(preset); // No partial runtime update on validation/write failure.
    const bool zoomChanged=preset.defaultZoomPercent!=balancePreset.defaultZoomPercent;
    const bool resize=run&&(canyonRooms||preset.sourceFloorContents!=run->sourceFloorContents||preset.sourceSacrificeRooms!=run->sourceSacrificeRooms||preset.sourceSuperSecretRooms!=run->sourceSuperSecretRooms||preset.sourceSecretRooms!=run->sourceSecretRooms||(refreshShop&&preset.shopLevelOverride<0&&run->shopLevel!=donationShopLevel(run->donation.unlocks))||preset.shopLevelOverride!=run->shopLevelOverride||preset.roomProps.layouts!=run->roomProps.layouts||preset.bossRewardItem!=run->bossRewardItem||preset.seededBosses!=run->seededBosses||preset.duke.enabled!=run->dukeTuning.enabled||preset.monstro.enabled!=run->monstroTuning.enabled||preset.roomSizeScale!=run->roomSizeScale||preset.roomMinHalfTiles!=run->roomMinHalfTiles||preset.roomMaxHalfTiles!=run->roomMaxHalfTiles||preset.routeLengthScale!=run->routeLengthScale||preset.sourceCombatRoom!=run->sourceCombatRoom||preset.roomHeartLayouts!=run->roomHeartLayouts||preset.sourceRoomLocks!=run->sourceRoomLocks||preset.sourceTreasureUpgrade!=run->sourceTreasureUpgrade||preset.sourceShopHeart!=run->sourceShopHeart||preset.sourceShopKey!=run->sourceShopKey||preset.sourceShopVariation!=run->sourceShopVariation||preset.shopCollectiblePool!=run->shopCollectiblePool||preset.treasureCollectiblePool!=run->treasureCollectiblePool);
    if(resize) {
        // Creation-time reward policies must match a mixed live/map Apply. The
        // resize constructs separately; restore these inputs if construction fails.
        const auto oldCoins=run->coinClearRewards,oldWood=run->sourceWoodenChestLoot,oldHistory=run->sourceChestPoolHistory;
        const auto oldAppearance=run->redHeartAppearanceSpeed;
        const auto oldHanger=run->wireCoatHanger;const auto oldSqueezy=run->squeezy;const auto oldLatch=run->latchKey;
        run->coinClearRewards=preset.coinClearRewards;run->sourceWoodenChestLoot=preset.sourceWoodenChestLoot;
        run->sourceChestPoolHistory=preset.sourceChestPoolHistory;run->redHeartAppearanceSpeed=preset.redHeartAppearanceSpeed;
        run->wireCoatHanger=preset.wireCoatHanger;run->squeezy=preset.squeezy;run->latchKey=preset.latchKey;
        const int copies=shortDevelopment()?(population?population:exhibition->population()):0;
        try {
            run->resizeRooms(preset.roomSizeScale,preset.roomMinHalfTiles,preset.roomMaxHalfTiles,preset.routeLengthScale,preset.sourceCombatRoom,preset.roomHeartLayouts,preset.sourceRoomLocks,preset.sourceTreasureUpgrade,preset.sourceShopHeart,preset.sourceShopKey,preset.sourceShopVariation,preset.shopCollectiblePool,preset.treasureCollectiblePool,preset.monstro,preset.duke,preset.seededBosses,preset.bossRewardItem,preset.roomProps,preset.shopLevelOverride,preset.sourceSecretRooms,preset.sourceSuperSecretRooms,preset.sourceSacrificeRooms,preset.sourceFloorContents,canyonRooms,canyonRooms!=0,river,copies,elevatedRoomPercent,landscape);
        } catch(...) {
            run->coinClearRewards=oldCoins;run->sourceWoodenChestLoot=oldWood;
            run->sourceChestPoolHistory=oldHistory;run->redHeartAppearanceSpeed=oldAppearance;
            run->wireCoatHanger=oldHanger;run->squeezy=oldSqueezy;run->latchKey=oldLatch;
            throw;
        }
    }
    if(resize&&shortDevelopment())canyonMap={};
    if(!run){preset.save(balanceDirectory/"next.json");nextBalancePreset=preset;}
    balancePreset=std::move(preset);balanceDraft.playerSpeed=balancePreset.playerSpeed;
    balanceDraft.tearsPerSecond=balancePreset.tearsPerSecond;balanceDraft.shotSpeed=balancePreset.shotSpeed;
    balanceDraft.rangeTiles=balancePreset.rangeTiles;
    balanceDraft.roomProps.fireDamageHalfHearts=balancePreset.roomProps.fireDamageHalfHearts;balanceDraft.roomProps.rewards=balancePreset.roomProps.rewards;
    balanceDraft.screw=balancePreset.screw;balanceDraft.fullFly=balancePreset.fullFly;balanceDraft.roundWorm=balancePreset.roundWorm;
    balanceDraft.inventoryBombs=balancePreset.inventoryBombs;
    balanceDraft.keyedDoorCost=balancePreset.keyedDoorCost;
    balanceDraft.duke.health=balancePreset.duke.health;balanceDraft.duke.movement=balancePreset.duke.movement;balanceDraft.duke.flySpeed=balancePreset.duke.flySpeed;
    balanceDraft.monstro.health=balancePreset.monstro.health;balanceDraft.monstro.movement=balancePreset.monstro.movement;balanceDraft.monstro.shotSpeed=balancePreset.monstro.shotSpeed;
    balanceDraft.trinkets=balancePreset.trinkets;balanceDraft.bookOfShadows=balancePreset.bookOfShadows;balanceDraft.yumHeart=balancePreset.yumHeart;balanceDraft.haloOfFlies=balancePreset.haloOfFlies;balanceDraft.brotherBobby=balancePreset.brotherBobby;balanceDraft.cricketHeadStrength=balancePreset.cricketHeadStrength;balanceDraft.sadOnionStrength=balancePreset.sadOnionStrength;balanceDraft.shopHeartPrice=balancePreset.shopHeartPrice;balanceDraft.shopKeyPrice=balancePreset.shopKeyPrice;balanceDraft.shopBombPrice=balancePreset.shopBombPrice;balanceDraft.shopSoulHeartPrice=balancePreset.shopSoulHeartPrice;balanceDraft.shopUpgradePrice=balancePreset.shopUpgradePrice;balanceDraft.steamSaleDiscounts=balancePreset.steamSaleDiscounts;
    balanceDraft.redHeartAppearanceSpeed=balancePreset.redHeartAppearanceSpeed;
    balanceDraft.bombClearRewards=balancePreset.bombClearRewards;balanceDraft.keyClearRewards=balancePreset.keyClearRewards;balanceDraft.chestClearRewards=balancePreset.chestClearRewards;balanceDraft.coinClearRewards=balancePreset.coinClearRewards;balanceDraft.redHeartClearRewards=balancePreset.redHeartClearRewards;balanceDraft.playerLuck=balancePreset.playerLuck;
    balanceDraft.playerDamage=balancePreset.playerDamage;balanceDraft.regularHealthMultiplier=balancePreset.regularHealthMultiplier;
    balanceDraft.gaperMovementMultiplier=balancePreset.gaperMovementMultiplier;
    balanceDraft.frowningMovementMultiplier=balancePreset.frowningMovementMultiplier;
    balanceDraft.sacrifice=balancePreset.sacrifice;balanceDraft.coinBeggar=balancePreset.coinBeggar;balanceDraft.latchKey=balancePreset.latchKey;balanceDraft.squeezy=balancePreset.squeezy;balanceDraft.sourceChestPoolHistory=balancePreset.sourceChestPoolHistory;balanceDraft.wireCoatHanger=balancePreset.wireCoatHanger;balanceDraft.sourceWoodenChestLoot=balancePreset.sourceWoodenChestLoot;balanceDraft.goldenChests=balancePreset.goldenChests;balanceDraft.grabBags=balancePreset.grabBags;balanceDraft.batteries=balancePreset.batteries;balanceDraft.coinDonation=balancePreset.coinDonation;balanceDraft.bloodExplosions=balancePreset.bloodExplosions;balanceDraft.keeper=balancePreset.keeper;balanceDraft.temperance=balancePreset.temperance;
    balanceDraft.pills=balancePreset.pills;
    balanceDraft.momsEyeChanceMultiplier=balancePreset.momsEyeChanceMultiplier;
    balanceDraft.attackFlyMovementMultiplier=balancePreset.attackFlyMovementMultiplier;
    balanceDraft.spiderMovementMultiplier=balancePreset.spiderMovementMultiplier;
    balanceDraft.pooterMovementMultiplier=balancePreset.pooterMovementMultiplier;
    balanceDraft.pooterShotSpeedMultiplier=balancePreset.pooterShotSpeedMultiplier;
    balanceDraft.pooterAttackIntervalMultiplier=balancePreset.pooterAttackIntervalMultiplier;
    balanceDraft.defaultZoomPercent=balancePreset.defaultZoomPercent;balanceRestoreError_.clear();
    if(resize){resetPointerInput();snapCamera();++audioContext;audioCues.clear();}
    if(zoomChanged)useDefaultZoom();
    if(run) {
        run->applyCombatBalance(balancePreset.playerDamage,balancePreset.regularHealthMultiplier);
        run->roomProps=balancePreset.roomProps;run->screw=balancePreset.screw;run->fullFlyTuning=balancePreset.fullFly;run->roundWormTuning=balancePreset.roundWorm;
        run->inventoryBombTuning=balancePreset.inventoryBombs;
        run->keyedDoorCost=balancePreset.keyedDoorCost;
        run->applyDukeTuning(balancePreset.duke);
        run->applyMonstroTuning(balancePreset.monstro);
        run->trinkets=balancePreset.trinkets;run->bookOfShadows=balancePreset.bookOfShadows;run->yumHeart=balancePreset.yumHeart;run->haloOfFlies=balancePreset.haloOfFlies;run->brotherBobby=balancePreset.brotherBobby;run->cricketHeadStrength=balancePreset.cricketHeadStrength;run->sadOnionStrength=balancePreset.sadOnionStrength;run->shopHeartPrice=balancePreset.shopHeartPrice;run->shopKeyPrice=balancePreset.shopKeyPrice;run->shopBombPrice=balancePreset.shopBombPrice;run->shopSoulHeartPrice=balancePreset.shopSoulHeartPrice;run->shopUpgradePrice=balancePreset.shopUpgradePrice;run->steamSaleDiscounts=balancePreset.steamSaleDiscounts;
        playerDamage=run->player.shotDamage;
        run->redHeartAppearanceSpeed=balancePreset.redHeartAppearanceSpeed;
        run->bombClearRewards=balancePreset.bombClearRewards;run->keyClearRewards=balancePreset.keyClearRewards;run->chestClearRewards=balancePreset.chestClearRewards;run->coinClearRewards=balancePreset.coinClearRewards;run->redHeartClearRewards=balancePreset.redHeartClearRewards;run->player.attributes.luck=balancePreset.playerLuck;
        run->player.attributes.speed=balancePreset.playerSpeed;
        // New shots resolve these base attributes with owned-item modifiers.
        // Leave existing projectile birth specs and the current cooldown intact.
        run->player.attributes.tearsPerSecond=balancePreset.tearsPerSecond;
        run->player.attributes.shotSpeed=balancePreset.shotSpeed;
        run->player.attributes.rangeTiles=balancePreset.rangeTiles;
        run->gaperMovementMultiplier=balancePreset.gaperMovementMultiplier;
        run->frowningMovementMultiplier=balancePreset.frowningMovementMultiplier;
        run->sacrificeTuning=balancePreset.sacrifice;run->coinBeggarTuning=balancePreset.coinBeggar;run->latchKey=balancePreset.latchKey;run->squeezy=balancePreset.squeezy;run->sourceChestPoolHistory=balancePreset.sourceChestPoolHistory;run->wireCoatHanger=balancePreset.wireCoatHanger;run->sourceWoodenChestLoot=balancePreset.sourceWoodenChestLoot;run->goldenChests=balancePreset.goldenChests;run->grabBagTuning=balancePreset.grabBags;run->batteryTuning=balancePreset.batteries;run->coinDonationTuning=balancePreset.coinDonation;run->bloodExplosionTuning=balancePreset.bloodExplosions;run->keeperTuning=balancePreset.keeper;run->bloodMachineTuning=balancePreset.temperance;
        run->pillTuning=balancePreset.pills;
        run->momsEyeChanceMultiplier=balancePreset.momsEyeChanceMultiplier;
        run->attackFlyMovementMultiplier=balancePreset.attackFlyMovementMultiplier;
        run->spiderMovementMultiplier=balancePreset.spiderMovementMultiplier;
        run->pooterTuning=PooterTuning{balancePreset.pooterMovementMultiplier,balancePreset.pooterShotSpeedMultiplier,balancePreset.pooterAttackIntervalMultiplier};
        run->checkpointNeeded=true;if(saveCheckpoint)checkpoint();
    }
    error.clear();balanceNotice="Applied. Walking uses this Speed on the next movement step.";
}
void Game::setPlayerSpeed(float speed) {
    auto candidate=balancePreset;candidate.playerSpeed=speed;applyBalance(std::move(candidate));
}
void Game::setShooting(float tears,float shotSpeed,float rangeTiles) {
    auto preset=balancePreset;preset.tearsPerSecond=tears;preset.shotSpeed=shotSpeed;preset.rangeTiles=rangeTiles;
    applyBalance(std::move(preset));
    balanceNotice="Shooting applied to new shots. Current firing wait and flying shots stay as they were.";
}
void Game::resetShooting() {
    setShooting(BalancePreset::ReferenceTears,BalancePreset::ReferenceShotSpeed,BalancePreset::ReferenceRange);
    balanceNotice="Shooting reset to the accepted base. Movement, zoom and map settings retained.";
}
void Game::setGaperMovement(float multiplier) {
    auto preset=balancePreset;preset.gaperMovementMultiplier=multiplier;applyBalance(std::move(preset));
    balanceNotice="Gaper movement applied at its next steering tick; existing momentum settles naturally.";
}
void Game::setSpiderMovement(float multiplier) {
    auto preset=balancePreset;preset.spiderMovementMultiplier=multiplier;applyBalance(std::move(preset));
    balanceNotice="Spider drive applies at its next steering tick; current burst target and pause timing are retained.";
}
void Game::setCombatBalance(float damage,float regularHealth) {
    auto preset=balancePreset;preset.playerDamage=damage;preset.regularHealthMultiplier=regularHealth;applyBalance(std::move(preset));
    balanceNotice="Damage: next attacks. Regular HP: applied proportionally to living enemies and future spawns. Boss HP retained.";
}
void Game::setInventoryBombs(InventoryBombTuning tuning) {
    auto preset=balancePreset;preset.inventoryBombs=tuning;applyBalance(std::move(preset));
    balanceNotice="Dynamite applied to new charges. Lit charges keep their fuse, radius and damage. Export or Use next expedition to keep edits.";
}
void Game::setPooterTuning(float movement,float shotSpeed,float interval) {
    auto preset=balancePreset;preset.pooterMovementMultiplier=movement;preset.pooterShotSpeedMultiplier=shotSpeed;
    preset.pooterAttackIntervalMultiplier=interval;applyBalance(std::move(preset));
    balanceNotice="Pooter movement: next steering tick. Shot speed/delay: next attack; current attacks and flying shots retained.";
}
void Game::useDefaultZoom() {
    cameraZoom_=cameraZoomTarget_=100.f/balancePreset.defaultZoomPercent;snapCamera();
}
void Game::setDefaultZoom(float percent) {
    auto preset=balancePreset;preset.defaultZoomPercent=percent;applyBalance(std::move(preset));useDefaultZoom();
    balanceNotice="Default zoom previewed. Export or Use next expedition to keep it.";
}
std::pair<int,int> Game::roomSizeRange() const {
    if(balanceDraft.roomMinHalfTiles)return {balanceDraft.roomMinHalfTiles,balanceDraft.roomMaxHalfTiles};
    const auto dimensions=run?run->expedition.dimensionsOnFloor(run->floor):
        ExpeditionPlan(0,false,WitnessAccount::None,expeditionPacing).dimensionsOnFloor(0);
    return dimensions.smallerRooms?std::pair{dimensions.minHalfTiles,dimensions.maxHalfTiles}:std::pair{6,10};
}
bool Game::hasPendingMapChanges() const {
    return (run&&balanceDraft.shopLevelOverride<0&&run->shopLevel!=donationShopLevel(run->donation.unlocks))||balanceDraft.shopLevelOverride!=balancePreset.shopLevelOverride||balanceDraft.roomSizeScale!=balancePreset.roomSizeScale||
        balanceDraft.roomMinHalfTiles!=balancePreset.roomMinHalfTiles||
        balanceDraft.roomMaxHalfTiles!=balancePreset.roomMaxHalfTiles||
        balanceDraft.sourceFloorContents!=balancePreset.sourceFloorContents||balanceDraft.sourceSacrificeRooms!=balancePreset.sourceSacrificeRooms||balanceDraft.sourceSuperSecretRooms!=balancePreset.sourceSuperSecretRooms||balanceDraft.sourceSecretRooms!=balancePreset.sourceSecretRooms||balanceDraft.roomProps.layouts!=balancePreset.roomProps.layouts||balanceDraft.bossRewardItem!=balancePreset.bossRewardItem||balanceDraft.seededBosses!=balancePreset.seededBosses||balanceDraft.duke.enabled!=balancePreset.duke.enabled||balanceDraft.monstro.enabled!=balancePreset.monstro.enabled||balanceDraft.routeLengthScale!=balancePreset.routeLengthScale||balanceDraft.sourceCombatRoom!=balancePreset.sourceCombatRoom||balanceDraft.roomHeartLayouts!=balancePreset.roomHeartLayouts||balanceDraft.sourceRoomLocks!=balancePreset.sourceRoomLocks||balanceDraft.sourceTreasureUpgrade!=balancePreset.sourceTreasureUpgrade||balanceDraft.sourceShopHeart!=balancePreset.sourceShopHeart||balanceDraft.sourceShopKey!=balancePreset.sourceShopKey||balanceDraft.sourceShopVariation!=balancePreset.sourceShopVariation||balanceDraft.shopCollectiblePool!=balancePreset.shopCollectiblePool||balanceDraft.treasureCollectiblePool!=balancePreset.treasureCollectiblePool;
}
void Game::setRoomSizeRange(int minimum,int maximum) {
    auto preset=balanceDraft;preset.roomMinHalfTiles=minimum;preset.roomMaxHalfTiles=maximum;preset.validate();
    balanceDraft=std::move(preset);error.clear();balanceNotice="Map settings pending. Press APPLY MAP CHANGES when ready.";
}
void Game::setRoomSize(float scale) {
    auto preset=balanceDraft;preset.roomSizeScale=scale;preset.validate();
    balanceDraft=std::move(preset);error.clear();balanceNotice="Map settings pending. Press APPLY MAP CHANGES when ready.";
}
void Game::setRouteLength(float scale) {
    auto preset=balanceDraft;preset.routeLengthScale=scale;preset.validate();
    balanceDraft=std::move(preset);error.clear();balanceNotice="Map settings pending. Press APPLY MAP CHANGES when ready.";
}
void Game::setRedHeartAppearanceSpeed(float speed) {
    auto preset=balancePreset;preset.redHeartAppearanceSpeed=speed;applyBalance(std::move(preset));
    balanceNotice="Appearance speed applies to newly spawned red hearts. Existing hearts keep their birth timing.";
}
void Game::setRedHeartRewards(bool enabled,float luck) {
    auto preset=balancePreset;preset.redHeartClearRewards=enabled;preset.playerLuck=luck;applyBalance(std::move(preset));
    balanceNotice="Reward settings apply to future first clears. Existing rolls, pickups and cleared rooms stay as they were.";
}
void Game::setRoomHeartLayouts(int mode) {
    auto candidate=balanceDraft;candidate.roomHeartLayouts=mode;candidate.validate();balanceDraft=std::move(candidate);error.clear();
    balanceNotice="Room hearts pending. APPLY MAP CHANGES resets current-floor encounters and pickups; player/build retained.";
}
void Game::setSourceCombatRoom(bool enabled) {
    balanceDraft.sourceCombatRoom=enabled;error.clear();
    balanceNotice="Opening-floor formation pending. Press APPLY MAP CHANGES; current-floor encounters will reset.";
}
void Game::applyMapChanges() {
    if(!hasPendingMapChanges()){balanceNotice="Map settings are already applied.";return;}
    auto preset=balanceDraft;preset.playerSpeed=balancePreset.playerSpeed;applyBalance(std::move(preset),true);
    balanceDraft=balancePreset;
    balanceNotice=run?((reviewSupportDetails||reviewModelBatch||reviewSupportModels||reviewCollectibleModels||reviewFlyModels||reviewSupplyModels||reviewProvisionModels||reviewFinalModels||reviewBreakableModels||reviewPickupModels||reviewMedicineModels||reviewSceneModels)?"Map applied. Model review fixture ended; player and build retained. Retry restarts the review.":reviewPowerups?"Map applied. Review offerings ended; owned build retained. Retry restarts the review.":"Map applied. Floor encounters/pickups reset; player, build and Speed retained."):
                      "Map settings saved for generation of the next expedition.";
}
void Game::resetBalance() {
    auto preset=balancePreset;preset.playerSpeed=1;applyBalance(std::move(preset));
    balanceNotice="Speed reset to 1.00. Existing movement calibration is unchanged.";
}
void Game::exportBalancePreset() {
    balanceDraft.save(std::filesystem::path(balanceFile));
    balanceNotice=hasPendingMapChanges()?"Exported selected settings. Current map still awaits APPLY MAP CHANGES.":"Exported player, enemy, view and map settings. Use next expedition to remember them.";
    error.clear();
}
void Game::loadBalancePreset(const std::filesystem::path &path) {
    auto candidate=BalancePreset::load(path,defaultMechanics()->fingerprint());
    const auto filename=path.string();
    auto live=balancePreset;live.playerSpeed=candidate.playerSpeed;live.defaultZoomPercent=candidate.defaultZoomPercent;
    live.roomProps=candidate.roomProps;live.roomProps.layouts=balancePreset.roomProps.layouts;
    live.screw=candidate.screw;live.fullFly=candidate.fullFly;live.roundWorm=candidate.roundWorm;
    live.duke=candidate.duke;live.duke.enabled=balancePreset.duke.enabled;
    live.monstro=candidate.monstro;live.monstro.enabled=balancePreset.monstro.enabled;
    live.tearsPerSecond=candidate.tearsPerSecond;live.shotSpeed=candidate.shotSpeed;live.rangeTiles=candidate.rangeTiles;live.inventoryBombs=candidate.inventoryBombs;live.keyedDoorCost=candidate.keyedDoorCost;live.trinkets=candidate.trinkets;live.bookOfShadows=candidate.bookOfShadows;live.yumHeart=candidate.yumHeart;live.haloOfFlies=candidate.haloOfFlies;live.brotherBobby=candidate.brotherBobby;live.cricketHeadStrength=candidate.cricketHeadStrength;live.sadOnionStrength=candidate.sadOnionStrength;live.shopHeartPrice=candidate.shopHeartPrice;live.shopKeyPrice=candidate.shopKeyPrice;live.shopBombPrice=candidate.shopBombPrice;live.shopSoulHeartPrice=candidate.shopSoulHeartPrice;live.shopUpgradePrice=candidate.shopUpgradePrice;live.steamSaleDiscounts=candidate.steamSaleDiscounts;
    live.redHeartAppearanceSpeed=candidate.redHeartAppearanceSpeed;live.bombClearRewards=candidate.bombClearRewards;live.keyClearRewards=candidate.keyClearRewards;live.chestClearRewards=candidate.chestClearRewards;live.coinClearRewards=candidate.coinClearRewards;live.redHeartClearRewards=candidate.redHeartClearRewards;live.playerLuck=candidate.playerLuck;
    live.playerDamage=candidate.playerDamage;live.regularHealthMultiplier=candidate.regularHealthMultiplier;
    live.gaperMovementMultiplier=candidate.gaperMovementMultiplier;
    live.frowningMovementMultiplier=candidate.frowningMovementMultiplier;
    live.sacrifice=candidate.sacrifice;live.coinBeggar=candidate.coinBeggar;live.latchKey=candidate.latchKey;live.squeezy=candidate.squeezy;live.sourceChestPoolHistory=candidate.sourceChestPoolHistory;live.wireCoatHanger=candidate.wireCoatHanger;live.sourceWoodenChestLoot=candidate.sourceWoodenChestLoot;live.goldenChests=candidate.goldenChests;live.grabBags=candidate.grabBags;live.batteries=candidate.batteries;live.coinDonation=candidate.coinDonation;live.bloodExplosions=candidate.bloodExplosions;live.keeper=candidate.keeper;live.temperance=candidate.temperance;
    live.pills=candidate.pills;
    live.momsEyeChanceMultiplier=candidate.momsEyeChanceMultiplier;
    live.attackFlyMovementMultiplier=candidate.attackFlyMovementMultiplier;
    live.spiderMovementMultiplier=candidate.spiderMovementMultiplier;
    live.pooterMovementMultiplier=candidate.pooterMovementMultiplier;
    live.pooterShotSpeedMultiplier=candidate.pooterShotSpeedMultiplier;
    live.pooterAttackIntervalMultiplier=candidate.pooterAttackIntervalMultiplier;
    applyBalance(std::move(live));useDefaultZoom();
    balanceDraft=std::move(candidate);balanceFile=filename;
    balanceNotice=hasPendingMapChanges()?"Loaded. Player/enemy/view applied; map settings await APPLY MAP CHANGES.":
        "Loaded player/enemy/view settings. Map already matches. Use next expedition to remember.";
}
void Game::rememberBalancePreset() {
    archiveBalance(balanceDraft);
    balanceDraft.save(balanceDirectory/"next.json");
    nextBalancePreset=balanceDraft;
    if(shortDevelopment())exhibition->preset=balanceDraft;
    balanceNotice=hasPendingMapChanges()?"Selected settings remembered for next expedition. Current map still awaits APPLY.":"Remembered for future expeditions and application restarts.";
    if(shortDevelopment())balanceNotice=hasPendingMapChanges()?"Remembered for this session; map still awaits APPLY. Export for a later launch with --balance-preset.":"Remembered for this session. Export for a later launch with --balance-preset.";
    error.clear();
}
RunSummary Game::configuredSummary() const {
    auto summary=run->summary();
    if(reviewPowerups&&summary.startingContext.find("PW-C01")==std::string::npos)summary.startingContext+=" / PW-C01 CATEGORY REVIEW: staged test offerings and direct travel";
    if(reviewActives)summary.startingContext+=" / PW-A02 ACTIVE REVIEW: two staged test offerings";
    if(reviewTrinkets)summary.startingContext+=" / PW-T02 TRINKET REVIEW: two staged test pickups";
    if(reviewMedicineModels)summary.startingContext+=" / MODEL BATCH10 REVIEW: three unknown pill colours and Temperance";
    if(reviewSceneModels)summary.startingContext+=" / MODEL BATCH12 REVIEW: natural pedestal and two supplied test bombs";
    if(reviewPickupModels)summary.startingContext+=" / MODEL BATCH09 REVIEW: seven loose pickups; test injury 3/6";
    if(reviewBreakableModels)summary.startingContext+=" / MODEL BATCH08 REVIEW: three test destructible props";
    if(reviewFinalModels)summary.startingContext+=" / MODEL BATCH07 REVIEW: six stat and protection test pickups";
    if(reviewProvisionModels)summary.startingContext+=" / MODEL BATCH06 REVIEW: seven provision and medical test pickups";
    if(reviewSupplyModels)summary.startingContext+=" / MODEL BATCH05 REVIEW: TNT, tonic and register test pickups";
    if(reviewFlyModels)summary.startingContext+=" / MODEL BATCH04 REVIEW: Eye/Halo test pickups and two attack helpers";
    if(reviewCollectibleModels)summary.startingContext+=" / MODEL BATCH03 REVIEW: test case, rope and skull pickups";
    if(reviewSupportModels)summary.startingContext+=" / MODEL BATCH02 REVIEW: test eagle and blood pump in generated secret room";
    summary.mechanicsFingerprint+="/balance-v13:"+balancePreset.revision();
    return summary;
}
void Game::startExpedition(std::unique_ptr<Simulation> candidate,BalancePreset preset,bool retry) {
    if(!balanceRestoreError_.empty())throw std::runtime_error(balanceRestoreError_);
    preset.validate();
    if(!tales.active)archiveBalance(preset);
    candidate->tunePlayer(playerHealth,playerDamage);
    candidate->applyCombatBalance(preset.playerDamage,preset.regularHealthMultiplier);
    candidate->configureShopLevel(preset.shopLevelOverride);
    candidate->roomProps=preset.roomProps;candidate->screw=preset.screw;candidate->fullFlyTuning=preset.fullFly;candidate->roundWormTuning=preset.roundWorm;
    candidate->inventoryBombTuning=preset.inventoryBombs;
    candidate->keyedDoorCost=preset.keyedDoorCost;
    candidate->applyDukeTuning(preset.duke);
    candidate->applyMonstroTuning(preset.monstro);
    candidate->trinkets=preset.trinkets;candidate->bookOfShadows=preset.bookOfShadows;candidate->yumHeart=preset.yumHeart;candidate->haloOfFlies=preset.haloOfFlies;candidate->brotherBobby=preset.brotherBobby;candidate->cricketHeadStrength=preset.cricketHeadStrength;candidate->sadOnionStrength=preset.sadOnionStrength;candidate->shopHeartPrice=preset.shopHeartPrice;candidate->shopKeyPrice=preset.shopKeyPrice;candidate->shopBombPrice=preset.shopBombPrice;candidate->shopSoulHeartPrice=preset.shopSoulHeartPrice;candidate->shopUpgradePrice=preset.shopUpgradePrice;candidate->steamSaleDiscounts=preset.steamSaleDiscounts;
    playerDamage=candidate->player.shotDamage;
    candidate->redHeartAppearanceSpeed=preset.redHeartAppearanceSpeed;
    candidate->bombClearRewards=preset.bombClearRewards;candidate->keyClearRewards=preset.keyClearRewards;candidate->chestClearRewards=preset.chestClearRewards;candidate->coinClearRewards=preset.coinClearRewards;candidate->redHeartClearRewards=preset.redHeartClearRewards;candidate->player.attributes.luck=preset.playerLuck;
    candidate->player.attributes.speed=preset.playerSpeed;
    candidate->player.attributes.tearsPerSecond=preset.tearsPerSecond;
    candidate->player.attributes.shotSpeed=preset.shotSpeed;
    candidate->player.attributes.rangeTiles=preset.rangeTiles;
    candidate->gaperMovementMultiplier=preset.gaperMovementMultiplier;
    candidate->frowningMovementMultiplier=preset.frowningMovementMultiplier;
    candidate->sacrificeTuning=preset.sacrifice;candidate->coinBeggarTuning=preset.coinBeggar;candidate->latchKey=preset.latchKey;candidate->squeezy=preset.squeezy;candidate->sourceChestPoolHistory=preset.sourceChestPoolHistory;candidate->wireCoatHanger=preset.wireCoatHanger;candidate->sourceWoodenChestLoot=preset.sourceWoodenChestLoot;candidate->goldenChests=preset.goldenChests;candidate->grabBagTuning=preset.grabBags;candidate->batteryTuning=preset.batteries;candidate->coinDonationTuning=preset.coinDonation;candidate->bloodExplosionTuning=preset.bloodExplosions;candidate->keeperTuning=preset.keeper;candidate->bloodMachineTuning=preset.temperance;
    candidate->pillTuning=preset.pills;
    candidate->momsEyeChanceMultiplier=preset.momsEyeChanceMultiplier;
    candidate->attackFlyMovementMultiplier=preset.attackFlyMovementMultiplier;
    candidate->spiderMovementMultiplier=preset.spiderMovementMultiplier;
    candidate->pooterTuning=PooterTuning{preset.pooterMovementMultiplier,preset.pooterShotSpeedMultiplier,preset.pooterAttackIntervalMultiplier};
    if(reviewActives&&!candidate->beginActiveReview())throw std::runtime_error("Active review needs an empty build and reachable treasure room");
    if(reviewTrinkets&&!candidate->beginTrinketReview())throw std::runtime_error("Trinket review needs an empty build and reachable opening floor");
    if(reviewPowerups&&!candidate->beginPowerupReview())throw std::runtime_error("Category review needs opening-floor source treasure, an empty build and reachable floor");
    if(reviewSourceRoomTemplate&&!candidate->enterSourceRoomReview(*reviewSourceRoomTemplate)) {
        if(!retry)throw std::runtime_error("Source room "+std::to_string(*reviewSourceRoomTemplate)+" is absent from this generated floor. Use the recorded review seed and enable SOURCE LAYOUTS or SOURCE COMBAT ROOM.");
        candidate->announce("ROOM REVIEW / Requested template is absent with these map settings; starting at the entrance.",8);
    }
    if(reviewRoomIndex) {
        if(*reviewRoomIndex>=candidate->arena.roomCount()||*reviewRoomIndex<0) {
            if(!retry)throw std::runtime_error("Requested review room is absent from this generated floor");
            candidate->announce("ROOM REVIEW / Requested room is absent; starting at the entrance.",8);
        } else {
            const auto &site=candidate->arena.rooms[size_t(*reviewRoomIndex)];
            candidate->player.position=site.kind==RoomKind::Power
                ?add(site.center,mul(unit(sub(site.entry,site.center)),3.f)):site.entry;
            candidate->enterRoom(*reviewRoomIndex);
            if(candidate->hasSourceBoss(*reviewRoomIndex)) {
                const auto anchor=candidate->arena.rooms[size_t(*reviewRoomIndex)].bossSpawn;
                for(int n=0;n<16;++n) {
                    auto at=add(anchor,rotateY({6,0,0},n*Pi/8));at.y=.85f;
                    if(candidate->arena.roomAt(at)==*reviewRoomIndex&&!candidate->arena.blocked(at,.55f)&&candidate->arena.clear(at,anchor,.48f)) {
                        candidate->player.position=at;break;
                    }
                }
            }
            candidate->announce("ROOM REVIEW / Room "+std::to_string(*reviewRoomIndex+1),6);
        }
    }
    if(reviewShopPurchase||reviewShopKeyPurchase||reviewShopStock||reviewShopBattery||reviewShopGrabBag) {
        const int shop=candidate->arena.shopRoom;
        if(!candidate->hasSourceShop(shop)||(reviewShopKeyPurchase&&!candidate->shopKeyOffered())||(reviewShopPurchase&&!candidate->shopHeartOffered())||(reviewShopStock&&!candidate->shopVariationActive()&&candidate->upgradedShop.empty()))throw std::runtime_error("Shop review requires the requested opening-floor stock; use its recorded seed and stock settings");
        if(reviewShopGrabBag&&std::none_of(candidate->upgradedShop.begin(),candidate->upgradedShop.end(),[](const auto &o){return o.category==7;}))throw std::runtime_error("Grab bag review needs naturally selected bag stock; use the recorded review seed");
        if(reviewShopBattery){if(std::none_of(candidate->upgradedShop.begin(),candidate->upgradedShop.end(),[](const auto &o){return o.category==5;}))throw std::runtime_error("Battery review needs naturally selected battery stock; use the recorded review seed");candidate->grant(YumHeartKey);}
        const auto &site=candidate->arena.rooms[size_t(shop)];
        auto start=site.sourceShopTemplate==0?add(recordedShopCell(site,6,4),{0,0,2}):shopCartGeometry::reviewStart(site.center);
        if(candidate->arena.roomAt(start)!=shop||candidate->arena.blocked(start,.55f)||candidate->arena.path(site.entry,start,.48f).empty())start=site.entry;
        candidate->player.position=start;
        candidate->player.hp=4;
        const uint64_t funds=(reviewShopStock||reviewShopBattery||reviewShopGrabBag)?20:reviewShopKeyPurchase?8:3;
        if(reviewShopKeyPurchase||reviewShopStock)candidate->keys=0;
        if(candidate->money()<funds)candidate->moneyCollected+=funds-candidate->money();
        candidate->enterRoom(shop);
        if(reviewGoldenKey) {
            bool gold=false;for(const auto &o:candidate->upgradedShop)if(o.category==7)
                for(const auto &d:sourceGrabBagContents(o.seed))gold|=d.variant==30&&sourceOrdinaryPickup(d.seed,30).subtype==2;
            if(!gold||site.passages.empty())throw std::runtime_error("Golden key review needs its naturally selected bag seed and an exit");
            // Explicit test fixture: source stage1 doors normally stay free.
            // Only this CLI review locks the existing exit; no geometry/settings change.
            candidate->keys=0;candidate->arena.passages[size_t(site.passages.front())].locked=true;
            candidate->arena.rebuildWalls();
        }
        candidate->announce(reviewGoldenKey?"GOLD KEY TEST / BAG + LOCKED EXIT / 20 TEST COINS":reviewShopGrabBag?"GRAB BAG REVIEW / 20 TEST COINS / TOUCH TO BUY":reviewShopBattery?"BATTERY REVIEW / TEST YUM HEART + 20 COINS / C USE":reviewShopStock?(candidate->shopCardSlot>=0?"STOCK REVIEW / TEMPERANCE / 20 TEST COINS":candidate->shopUpgradeItem==195?"STOCK REVIEW / COIN PURSE / 20 TEST COINS":candidate->shopUpgradeItem==250?"STOCK REVIEW / BOGO BOMBS / 20 TEST COINS":"STOCK REVIEW / STEAM SALE / 20 TEST COINS"):reviewShopKeyPurchase?"SHOP REVIEW / KEY + HEART / AT LEAST 8 COINS":"SHOP REVIEW / 2 RED HEARTS / AT LEAST 3 COINS",8);
    }
    if(reviewGoldenChest) {
        if(!reviewSourceRoomTemplate||*reviewSourceRoomTemplate!=87||candidate->arena.rooms[size_t(candidate->room)].sourceObstacleTemplate!=87)
            throw std::runtime_error("Golden chest review needs naturally selected source87");
        candidate->keys=0;candidate->goldenKey=false;
        const auto center=candidate->arena.rooms[size_t(candidate->room)].center;
        int added=0;
        for(int n=0;n<48&&added<2;++n) {
            auto at=add(center,rotateY({4.f,0,0},float(n)*Pi/24));at.y=.85f;
            if(candidate->arena.roomAt(at)!=candidate->room||candidate->arena.blocked(at,.6f)||
               planarDistance(candidate->player.position,at)<2||candidate->arena.path(candidate->player.position,at,.48f).empty())continue;
            if(std::any_of(candidate->keyPickups.begin(),candidate->keyPickups.end(),[&](const auto &k){return planarDistance(k.position,at)<2.5f;}))continue;
            const bool born=added==0?candidate->spawnOrdinaryKey(at,1,123,true):candidate->spawnGoldenKey(at,456);
            if(born){candidate->keyPickups.back().timing={};++added;}
        }
        if(added!=2)throw std::runtime_error("Golden chest review keys need reachable floor");
        candidate->announce("CHEST TEST / START WITH NO KEYS / SILVER OR GOLD TEST KEY",10);
    }
    if(reviewChestPool) {
        const bool latchAvailable=candidate->latchKey.available;candidate->latchKey.available=false;
        const bool squeezyAvailable=candidate->squeezy.available;candidate->squeezy.available=false;
        // Explicit CLI fixture in the real expedition. Ordinary generation never
        // adds these four source-seed examples or the four test keys.
        candidate->keys=4;candidate->goldenKey=false;
        const auto center=candidate->arena.rooms[size_t(candidate->room)].center;
        int ordinal=0;
        for(int example=0;example<4;++example) {
            uint32_t seed=1;
            for(;seed<10000;++seed){uint32_t pool;auto drops=goldenChestContents(seed,nullptr,nullptr,&pool);if(drops.size()==1&&drops[0].variant==100&&sourceTwoCollectibleChoice(pool,32,255)==32)break;}
            if(seed==10000)throw std::runtime_error("Chest pool review source seed missing");
            const auto wanted=add(center,{float(ordinal%2)*5.f-2.5f,0,float(ordinal/2)*5.f-2.5f});
            std::vector<Vector3> places;
            for(auto [x,z]:candidate->arena.floorCells){Vector3 at{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
                if(candidate->arena.roomAt(at)==candidate->room&&!candidate->arena.blocked(at,1.7f)&&
                   !candidate->arena.reservedSupplyCache(at,1)&&!candidate->arena.path(candidate->player.position,at,.48f).empty())places.push_back(at);}
            std::sort(places.begin(),places.end(),[&](auto a,auto b){return planarDistance(a,wanted)<planarDistance(b,wanted);});
            bool born=false;for(auto at:places)if(candidate->spawnChest(at,seed,true)){candidate->chests.back().age=.8f;born=true;break;}
            if(!born)throw std::runtime_error("Chest pool review needs reachable floor");
            ++ordinal;
        }
        Vector3 middle{};for(const auto &chest:candidate->chests)middle=add(middle,chest.position);
        middle=mul(middle,1.f/float(candidate->chests.size()));
        float best=std::numeric_limits<float>::infinity();auto start=candidate->player.position;
        for(auto [x,z]:candidate->arena.floorCells){Vector3 at{(x+.5f)*FloorTile,start.y,(z+.5f)*FloorTile};
            if(candidate->arena.roomAt(at)!=candidate->room||candidate->arena.blocked(at,.6f)||
               std::any_of(candidate->chests.begin(),candidate->chests.end(),[&](const auto &c){return planarDistance(c.position,at)<1.8f;})||
               candidate->arena.path(start,at,.48f).empty())continue;
            const float score=planarDistance(at,middle);if(score<best){best=score;candidate->player.position=at;}}
        candidate->squeezy.available=squeezyAvailable;candidate->latchKey.available=latchAvailable;
        candidate->announce("POOL HISTORY TEST / OPEN FOUR CHESTS / THEN COLLECT THEIR UPGRADES",10);
    }
    if(reviewModelBatch)prepareModelBatchReview(*candidate);
    if(reviewSupportModels)prepareSupportModelReview(*candidate);
    if(reviewCollectibleModels)prepareCollectibleModelReview(*candidate);
    if(reviewFlyModels)prepareFlyModelReview(*candidate);
    if(reviewSupplyModels)prepareSupplyModelReview(*candidate);
    if(reviewProvisionModels)prepareProvisionModelReview(*candidate);
    if(reviewFinalModels)prepareFinalModelReview(*candidate);
    if(reviewBreakableModels)prepareBreakableModelReview(*candidate);
    if(reviewPickupModels)preparePickupModelReview(*candidate);
    if(reviewMedicineModels)prepareMedicineModelReview(*candidate);
    if(reviewSceneModels)prepareSceneModelReview(*candidate);
    if(reviewSupportDetails)prepareSupportDetailReview(*candidate);
    if(reviewSacrifice) {
        const int target=candidate->arena.sacrificeRoom;
        if(target<0){if(!retry)throw std::runtime_error("No compatible sacrifice site. Use the supplied review seed and SOURCE layouts.");}
        else {
            candidate->jumpDebug(target);
            const auto center=candidate->arena.rooms[size_t(target)].center;
            bool placed=false;
            for(int i=0;i<16&&!placed;++i){const float a=i*Pi/8;auto at=add(center,{std::cos(a)*3.5f,0,std::sin(a)*3.5f});if(!candidate->arena.blocked(at,.6f)&&candidate->arena.roomAt(at)==target&&!candidate->arena.path(at,center,.48f).empty()){candidate->player.position=at;placed=true;}}
            if(!placed)throw std::runtime_error("No safe sacrifice review approach");
            candidate->announce(candidate->arena.rooms[size_t(target)].yellowPlate.phase!=YellowPlateState::Phase::Absent?
                "SACRIFICE REVIEW / Clear the pots beside the yellow plate, then step onto it. The central spikes still take one full heart per offering.":
                "SACRIFICE REVIEW / Walk onto the spikes: one full heart per offering. First two offerings available; later stages pending.",15);
        }
    }
    if(reviewSecretRoom||reviewSuperSecretRoom) {
        const int secret=reviewSuperSecretRoom?candidate->arena.superSecretRoom:candidate->arena.secretRoom;
        if(secret<0||!candidate->arena.passages[size_t(candidate->arena.rooms[size_t(secret)].passages.front())].portalReady) {
            if(!retry)throw std::runtime_error("No compatible hidden room. Enable its access toggle and use the review seed/preset.");
            candidate->announce("Secret access review ended: this generated floor has no enabled compatible entrance.",6);
        } else {
        const int link=candidate->arena.rooms[size_t(secret)].passages.front();
        const auto &door=candidate->arena.passages[size_t(link)];
        const int side=door.rooms[0]==secret?1:0,parent=door.rooms[size_t(side)];
        candidate->jumpDebug(parent);
        // Access review only: clear this approach without drops or healing. Ordinary generation retains its encounter.
        candidate->rooms[size_t(parent)].cleared=true;candidate->clearRoomDebug();
        candidate->player.position=candidate->arena.doorApproach(link,side);
        candidate->player.position.y=.85f;
        candidate->player.facing=unit(sub(candidate->arena.doorPosition(link,side),candidate->player.position));
        if(reviewBeggarExplosions)candidate->announce("BEGGAR DESTRUCTION REVIEW / Reveal the mine, enter, then place dynamite near the seated traveler and retreat.",15);
        else if(reviewCoinBeggar){if(candidate->money()<20)candidate->moneyCollected+=20-candidate->money();candidate->announce("COIN BEGGAR REVIEW / At least 20 test coins. Bomb ahead, enter the mine, then walk up to the traveler.",15);}
        else candidate->announce("HIDDEN MINE REVIEW / Bomb the ground just ahead, step away, then walk into the revealed mine.",12);
        }
    }
    if(reviewLatchKey) {
        // Explicit CLI fixture in the real expedition. Ordinary generation never
        // adds this source-seed example or the test key.
        candidate->keys=1;candidate->goldenKey=false;
        const auto center=candidate->arena.rooms[size_t(candidate->room)].center;
        int ordinal=0;
        for(int example=0;example<1;++example) {
            uint32_t seed=1;
            for(;seed<10000;++seed){uint32_t pool;auto drops=goldenChestContents(seed,nullptr,nullptr,&pool);if(drops.size()==1&&drops[0].variant==100&&ChestCollectiblePool{}.draw(pool,false,candidate->wireCoatHanger.available,candidate->squeezy.available,true)==343)break;}
            if(seed==10000)throw std::runtime_error("Latch Key review source seed missing");
            const auto wanted=add(center,{float(ordinal)*5.f-2.5f,0,0});
            std::vector<Vector3> places;
            for(auto [x,z]:candidate->arena.floorCells){Vector3 at{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
                if(candidate->arena.roomAt(at)==candidate->room&&!candidate->arena.blocked(at,1.7f)&&
                   !candidate->arena.reservedSupplyCache(at,1)&&!candidate->arena.path(candidate->player.position,at,.48f).empty())places.push_back(at);}
            std::sort(places.begin(),places.end(),[&](auto a,auto b){return planarDistance(a,wanted)<planarDistance(b,wanted);});
            bool born=false;for(auto at:places)if(candidate->spawnChest(at,seed,true)){candidate->chests.back().age=.8f;born=true;break;}
            if(!born)throw std::runtime_error("Latch Key review needs reachable floor");
            ++ordinal;
        }
        Vector3 middle{};for(const auto &chest:candidate->chests)middle=add(middle,chest.position);
        middle=mul(middle,1.f/float(candidate->chests.size()));
        float best=std::numeric_limits<float>::infinity();auto start=candidate->player.position;
        for(auto [x,z]:candidate->arena.floorCells){Vector3 at{(x+.5f)*FloorTile,start.y,(z+.5f)*FloorTile};
            if(candidate->arena.roomAt(at)!=candidate->room||candidate->arena.blocked(at,.6f)||
               std::any_of(candidate->chests.begin(),candidate->chests.end(),[&](const auto &c){return planarDistance(c.position,at)<1.8f;})||
               candidate->arena.path(start,at,.48f).empty())continue;
            const float score=planarDistance(at,middle);if(score<best){best=score;candidate->player.position=at;}}
        candidate->announce("LATCH KEY TEST / TAKE THE UPGRADE / THEN COLLECT THE TWO KEYS",10);
    }
    if(reviewSqueezy) {
        const bool latchAvailable=candidate->latchKey.available;candidate->latchKey.available=false;
        // Explicit CLI fixture in the real expedition. Ordinary generation never
        // adds this source-seed example or the test key.
        candidate->keys=1;candidate->goldenKey=false;
        const auto center=candidate->arena.rooms[size_t(candidate->room)].center;
        int ordinal=0;
        for(int example=0;example<1;++example) {
            uint32_t seed=1;
            for(;seed<10000;++seed){uint32_t pool;auto drops=goldenChestContents(seed,nullptr,nullptr,&pool);if(drops.size()==1&&drops[0].variant==100&&ChestCollectiblePool{}.draw(pool,false,true,true)==196)break;}
            if(seed==10000)throw std::runtime_error("Squeezy review source seed missing");
            const auto wanted=add(center,{float(ordinal)*5.f-2.5f,0,0});
            std::vector<Vector3> places;
            for(auto [x,z]:candidate->arena.floorCells){Vector3 at{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
                if(candidate->arena.roomAt(at)==candidate->room&&!candidate->arena.blocked(at,1.7f)&&
                   !candidate->arena.reservedSupplyCache(at,1)&&!candidate->arena.path(candidate->player.position,at,.48f).empty())places.push_back(at);}
            std::sort(places.begin(),places.end(),[&](auto a,auto b){return planarDistance(a,wanted)<planarDistance(b,wanted);});
            bool born=false;for(auto at:places)if(candidate->spawnChest(at,seed,true)){candidate->chests.back().age=.8f;born=true;break;}
            if(!born)throw std::runtime_error("Squeezy review needs reachable floor");
            ++ordinal;
        }
        Vector3 middle{};for(const auto &chest:candidate->chests)middle=add(middle,chest.position);
        middle=mul(middle,1.f/float(candidate->chests.size()));
        float best=std::numeric_limits<float>::infinity();auto start=candidate->player.position;
        for(auto [x,z]:candidate->arena.floorCells){Vector3 at{(x+.5f)*FloorTile,start.y,(z+.5f)*FloorTile};
            if(candidate->arena.roomAt(at)!=candidate->room||candidate->arena.blocked(at,.6f)||
               std::any_of(candidate->chests.begin(),candidate->chests.end(),[&](const auto &c){return planarDistance(c.position,at)<1.8f;})||
               candidate->arena.path(start,at,.48f).empty())continue;
            const float score=planarDistance(at,middle);if(score<best){best=score;candidate->player.position=at;}}
        candidate->latchKey.available=latchAvailable;
        candidate->announce("SQUEEZY TEST / SHOOT BEFORE AND AFTER / COLLECT THE TWO BLUE HEARTS",10);
    }
    if(reviewWireCoatHanger) {
        // Labelled stacking fixture bypasses history for these two examples only.
        const bool latchAvailable=candidate->latchKey.available;candidate->latchKey.available=false;
        const bool squeezyAvailable=candidate->squeezy.available;candidate->squeezy.available=false;
        const bool history=candidate->sourceChestPoolHistory;candidate->sourceChestPoolHistory=false;
        // Explicit CLI fixture in the real expedition. Ordinary generation never
        // adds these two source-seed examples or the two test keys.
        candidate->keys=2;candidate->goldenKey=false;
        const auto center=candidate->arena.rooms[size_t(candidate->room)].center;
        int ordinal=0;
        for(int example=0;example<2;++example) {
            uint32_t seed=1;
            for(;seed<10000;++seed){uint32_t pool;auto drops=goldenChestContents(seed,nullptr,nullptr,&pool);if(drops.size()==1&&drops[0].variant==100&&sourceTwoCollectibleChoice(pool,32,255)==32)break;}
            if(seed==10000)throw std::runtime_error("Hanger review source seed missing");
            const auto wanted=add(center,{float(ordinal)*5.f-2.5f,0,0});
            std::vector<Vector3> places;
            for(auto [x,z]:candidate->arena.floorCells){Vector3 at{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
                if(candidate->arena.roomAt(at)==candidate->room&&!candidate->arena.blocked(at,1.7f)&&
                   !candidate->arena.reservedSupplyCache(at,1)&&!candidate->arena.path(candidate->player.position,at,.48f).empty())places.push_back(at);}
            std::sort(places.begin(),places.end(),[&](auto a,auto b){return planarDistance(a,wanted)<planarDistance(b,wanted);});
            bool born=false;for(auto at:places)if(candidate->spawnChest(at,seed,true)){candidate->chests.back().age=.8f;born=true;break;}
            if(!born)throw std::runtime_error("Hanger review needs reachable floor");
            ++ordinal;
        }
        Vector3 middle{};for(const auto &chest:candidate->chests)middle=add(middle,chest.position);
        middle=mul(middle,1.f/float(candidate->chests.size()));
        float best=std::numeric_limits<float>::infinity();auto start=candidate->player.position;
        for(auto [x,z]:candidate->arena.floorCells){Vector3 at{(x+.5f)*FloorTile,start.y,(z+.5f)*FloorTile};
            if(candidate->arena.roomAt(at)!=candidate->room||candidate->arena.blocked(at,.6f)||
               std::any_of(candidate->chests.begin(),candidate->chests.end(),[&](const auto &c){return planarDistance(c.position,at)<1.8f;})||
               candidate->arena.path(start,at,.48f).empty())continue;
            const float score=planarDistance(at,middle);if(score<best){best=score;candidate->player.position=at;}}
        candidate->sourceChestPoolHistory=history;candidate->squeezy.available=squeezyAvailable;candidate->latchKey.available=latchAvailable;
        candidate->announce("HANGER STACKING TEST / POOL HISTORY BYPASSED FOR THESE 2 EXAMPLES",10);
    }
    if(reviewWoodenChests) {
        // Explicit CLI fixture in the real expedition. Ordinary generation never
        // adds these five source-seed examples or the two test keys.
        candidate->keys=2;candidate->goldenKey=false;
        const auto center=candidate->arena.rooms[size_t(candidate->room)].center;
        int ordinal=0;
        for(int kind:{3,4,0,1,2}) {
            uint32_t seed=1;
            for(;seed<10000;++seed){int category;woodenChestContents(seed,nullptr,&category);if(category==kind)break;}
            if(seed==10000)throw std::runtime_error("Wooden chest review category missing");
            const auto wanted=add(center,{float(ordinal%3-1)*4.5f,0,float(ordinal/3)*5.f-2.5f});
            std::vector<Vector3> places;
            for(auto [x,z]:candidate->arena.floorCells){Vector3 at{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
                if(candidate->arena.roomAt(at)==candidate->room&&!candidate->arena.blocked(at,1.7f)&&
                   !candidate->arena.reservedSupplyCache(at,1)&&!candidate->arena.path(candidate->player.position,at,.48f).empty())places.push_back(at);}
            std::sort(places.begin(),places.end(),[&](auto a,auto b){return planarDistance(a,wanted)<planarDistance(b,wanted);});
            bool born=false;for(auto at:places)if(candidate->spawnChest(at,seed)){candidate->chests.back().age=.8f;born=true;break;}
            if(!born)throw std::runtime_error("Wooden chest review needs reachable floor");
            ++ordinal;
        }
        Vector3 middle{};for(const auto &chest:candidate->chests)middle=add(middle,chest.position);
        middle=mul(middle,1.f/float(candidate->chests.size()));
        float best=std::numeric_limits<float>::infinity();auto start=candidate->player.position;
        for(auto [x,z]:candidate->arena.floorCells){Vector3 at{(x+.5f)*FloorTile,start.y,(z+.5f)*FloorTile};
            if(candidate->arena.roomAt(at)!=candidate->room||candidate->arena.blocked(at,.6f)||
               std::any_of(candidate->chests.begin(),candidate->chests.end(),[&](const auto &c){return planarDistance(c.position,at)<1.8f;})||
               candidate->arena.path(start,at,.48f).empty())continue;
            const float score=planarDistance(at,middle);if(score<best){best=score;candidate->player.position=at;}}
        candidate->announce("WOODEN LOOT REVIEW / 5 TEST CHESTS / 2 TEST KEYS",10);
    }
    if(reviewStoryModel>=0&&reviewStoryModel<5){
        const int site=candidate->surveyTutorial?candidate->finalRoom():candidate->storyRoomIndex();
        if(site>=0){
            candidate->jumpDebug(site);candidate->clearRoomDebug();
            const auto target=candidate->arena.rooms[size_t(site)].objective;
            auto start=candidate->player.position;float best=1e20f;
            for(auto [x,z]:candidate->arena.floorCells){
                Vector3 p{(x+.5f)*FloorTile,.85f,(z+.5f)*FloorTile};
                if(candidate->arena.roomAt(p)!=site||candidate->arena.blocked(p,.6f)||planarDistance(p,target)<3.f||candidate->arena.path(start,p,.48f).empty())continue;
                const float score=planarDistance(p,add(target,{0,0,3.5f}));
                if(score<best){best=score;candidate->player.position=p;}
            }
            candidate->announce("MODEL REVIEW / Encounter cleared for inspection. Walk to the records and interact. NEXT SCENE visits the next prop.",25);
        }
    }
    // A resumed expedition can have a different river setting from the town.
    const bool river=retry?retrySetup_->river:visualSettings.canyonRiver;
    const RetrySetup setup{candidate->expedition.seed,candidate->arena.theme,river,
                           candidate->surveyTutorial,candidate->expedition.account,candidate->expedition.pacing,
                           !exhibition && candidate->arena.isCanyonFloor()};
    if(tales.active) {
        if(!setup.hubCanyon || setup.account!=tales.account() || !taleUnlocked(tales.book,tales.hero))
            throw std::runtime_error("This printing is unavailable.");
        if(tales.rider()==WitnessAccount::Rourke)candidate->grant(ItemId::Ricochet);
        if(tales.rider()==WitnessAccount::Eleanor)candidate->player.attributes.speed*=1.1f;
        if(tales.rider()==WitnessAccount::Mercer) {
            candidate->grant(ItemId::Rail);
            candidate->player.attributes.speed*=.9f;
        }
        candidate->announce(std::string(signalTitle(setup.account))+"   /   "+tales.name()+"   /   M  Map    J  Notes",5);
    } else if(signalJourney()) {
        if(!ArrivalQuest::testimonyReady(campaign.data().world)||!setup.hubCanyon)throw std::runtime_error("The witness must depart through the gate.");
        candidate->announce(playingMercer()?"Fit the spare at the ruined homestead.     M  Map":
                            playingEleanor()?"Find the camp pipe.     M  Map     J  Journal":
                            "Find Survey Camp.     WASD  Move     M  Map     J  Journal",6);
        auto live=encodeExpedition(*candidate,preset,preset,nextBalancePreset,activeHub,{},true);
        campaign.beginSignal(candidate->summary(),std::move(live));
    } else campaign.begin(setup.seed,candidate->summary().expedition,setup.pacing);
    balancePreset=balanceDraft=preset;retrySetup_=setup;seedText=std::to_string(setup.seed);
    run=std::move(candidate);canyonDust={};
    if(setup.hubCanyon)beginCanyonMode(true);
    buildOpen=balanceOpen=balancePathEditing=false;
    if(signalJourney()) {run->checkpointNeeded=false;lastLiveCheckpoint_=0;}
    else {run->checkpointNeeded=true;checkpoint();}
    walkingToQuest_=false;++audioContext;audioCues.clear();
    missionMenu=walkingToMission=false;town.stop();screen=Screen::Expedition;
    deathTime=0;paused=false;accumulator=0;error.clear();resetArmed=false;
    useDefaultZoom();resetPointerInput();
    std::cout<<"BALANCE secret_access="<<balancePreset.sourceSecretRooms<<" latch_available="<<balancePreset.latchKey.available<<" latch_strength="<<balancePreset.latchKey.luckStrength<<" latch_keys="<<balancePreset.latchKey.keys<<" latch_soul="<<balancePreset.latchKey.soulHalfHearts<<" squeezy_available="<<balancePreset.squeezy.available<<" squeezy_strength="<<balancePreset.squeezy.tearsStrength<<" squeezy_hearts="<<balancePreset.squeezy.soulHearts<<" chest_pool_history="<<balancePreset.sourceChestPoolHistory<<" hanger_available="<<balancePreset.wireCoatHanger.available<<" hanger_strength="<<balancePreset.wireCoatHanger.tearsStrength<<" wooden_chest_source="<<balancePreset.sourceWoodenChestLoot<<" golden_chests="<<balancePreset.goldenChests.enabled<<" golden_chest_cost="<<balancePreset.goldenChests.keyCost<<" grab_bag_enabled="<<balancePreset.grabBags.enabled<<" grab_bag_golden_keys="<<balancePreset.grabBags.goldenKeys<<" grab_bag_bomb_fuse="<<balancePreset.grabBags.bombFuse<<" grab_bag_bomb_movement="<<balancePreset.grabBags.bombMovement<<" grab_bag_price="<<balancePreset.grabBags.price<<" battery_enabled="<<balancePreset.batteries.enabled<<" battery_charges="<<balancePreset.batteries.charges<<" battery_price="<<balancePreset.batteries.price<<" duke="<<balancePreset.duke.enabled<<" duke_hp="<<balancePreset.duke.health<<" duke_movement="<<balancePreset.duke.movement<<" duke_flies="<<balancePreset.duke.flySpeed<<" monstro="<<balancePreset.monstro.enabled<<" boss_policy="<<(balancePreset.seededBosses?"seeded":"fixed")<<" opening_boss="<<openingBossType(run->expedition.floorSeed(0),balancePreset.seededBosses,balancePreset.monstro.enabled,balancePreset.duke.enabled)<<" boss_hp="<<balancePreset.monstro.health<<" boss_movement="<<balancePreset.monstro.movement<<" boss_shots="<<balancePreset.monstro.shotSpeed<<" speed="<<balancePreset.playerSpeed<<" room_size="<<balancePreset.roomSizeScale<<" routes="<<balancePreset.routeLengthScale<<" zoom="<<balancePreset.defaultZoomPercent<<" tears="<<balancePreset.tearsPerSecond<<" shot_speed="<<balancePreset.shotSpeed<<" range="<<balancePreset.rangeTiles<<" shop_level="<<run->shopLevel<<" shop_level_override="<<balancePreset.shopLevelOverride<<" donation_unlocks="<<run->donation.unlocks<<" coin_donation="<<balancePreset.coinDonation.enabled<<" donation_jam="<<balancePreset.coinDonation.jamScale<<" donation_outcome="<<balancePreset.coinDonation.outcome<<" donation_bank="<<run->donation.bank%1000<<" blood_machine_destruction="<<balancePreset.bloodExplosions.destructible<<" blood_machine_drops="<<balancePreset.bloodExplosions.rewards<<" blood_machine_outcome="<<balancePreset.bloodExplosions.outcome<<" keeper_destruction="<<balancePreset.keeper.destructible<<" keeper_rewards="<<balancePreset.keeper.rewards<<" keeper_outcome="<<balancePreset.keeper.outcome<<" card_price="<<balancePreset.temperance.cardPrice<<" blood_cost="<<balancePreset.temperance.healthCost<<" blood_cycle="<<balancePreset.temperance.cycleSpeed<<" blood_outcome="<<balancePreset.temperance.outcome<<" purse_count="<<balancePreset.pills.purseCount<<" pill_strength="<<balancePreset.pills.statStrength<<" pill_key="<<balancePreset.pills.useKey()<<" moms_eye_chance="<<balancePreset.momsEyeChanceMultiplier<<" attack_fly_movement="<<balancePreset.attackFlyMovementMultiplier<<" frowning_movement="<<balancePreset.frowningMovementMultiplier<<" gaper_movement="<<balancePreset.gaperMovementMultiplier<<" spider_movement="<<balancePreset.spiderMovementMultiplier<<" pooter_movement="<<balancePreset.pooterMovementMultiplier<<" pooter_shot="<<balancePreset.pooterShotSpeedMultiplier<<" pooter_delay="<<balancePreset.pooterAttackIntervalMultiplier<<" damage="<<balancePreset.playerDamage<<" regular_hp="<<balancePreset.regularHealthMultiplier<<" bomb_fuse="<<balancePreset.inventoryBombs.fuseMultiplier<<" bomb_radius="<<balancePreset.inventoryBombs.radiusMultiplier<<" bomb_damage="<<balancePreset.inventoryBombs.damage<<" bomb_self="<<balancePreset.inventoryBombs.selfDamageHalfHearts<<" treasure_upgrade="<<balancePreset.sourceTreasureUpgrade<<" treasure_pool="<<balancePreset.treasureCollectiblePool<<" whip_strength="<<balancePreset.trinkets.whipStrength<<" cancer_strength="<<balancePreset.trinkets.cancerStrength<<" trinket_rewards="<<balancePreset.trinkets.clearRewards<<" trinket_key="<<balancePreset.trinkets.keyName()<<" book_duration="<<balancePreset.bookOfShadows.duration<<" book_recharge="<<balancePreset.bookOfShadows.recharge<<" yum_healing="<<balancePreset.yumHeart.healing<<" yum_recharge="<<balancePreset.yumHeart.recharge<<" active_key="<<balancePreset.yumHeart.keyName()<<" halo_orbit_speed="<<balancePreset.haloOfFlies.orbitSpeed<<" halo_orbit_radius="<<balancePreset.haloOfFlies.orbitRadius<<" halo_contact_radius="<<balancePreset.haloOfFlies.contactRadius<<" bobby_movement="<<balancePreset.brotherBobby.movement<<" bobby_interval="<<balancePreset.brotherBobby.interval<<" bobby_damage="<<balancePreset.brotherBobby.damage<<" bobby_shot_speed="<<balancePreset.brotherBobby.shotSpeed<<" cricket_strength="<<balancePreset.cricketHeadStrength<<" onion_strength="<<balancePreset.sadOnionStrength<<" shop_collectible_pool="<<balancePreset.shopCollectiblePool<<" shop_stock="<<balancePreset.sourceShopVariation<<" shop_upgrade_price="<<balancePreset.shopUpgradePrice<<" steam_sale="<<balancePreset.steamSaleDiscounts<<" shop_heart="<<balancePreset.sourceShopHeart<<" shop_key="<<balancePreset.sourceShopKey<<" shop_soul_heart_price="<<balancePreset.shopSoulHeartPrice<<" shop_bomb_price="<<balancePreset.shopBombPrice<<" shop_key_price="<<balancePreset.shopKeyPrice<<" shop_heart_price="<<balancePreset.shopHeartPrice<<" room_locks="<<balancePreset.sourceRoomLocks<<" key_cost="<<balancePreset.keyedDoorCost<<" rock_shielding="<<balancePreset.inventoryBombs.rocksBlockBlast<<" bomb_rewards="<<balancePreset.bombClearRewards<<" key_rewards="<<balancePreset.keyClearRewards<<" chest_rewards="<<balancePreset.chestClearRewards<<" coin_rewards="<<balancePreset.coinClearRewards<<" red_heart_rewards="<<balancePreset.redHeartClearRewards<<" heart_appearance="<<balancePreset.redHeartAppearanceSpeed<<" luck="<<balancePreset.playerLuck<<" room_hearts="<<balancePreset.roomHeartLayouts<<" source_room="<<balancePreset.sourceCombatRoom<<" boss_reward="<<balancePreset.bossRewardItem<<" screw_tears="<<balancePreset.screw.tearsStrength<<" round_worm_cycle="<<balancePreset.roundWorm.cycleSpeed<<" round_worm_shots="<<balancePreset.roundWorm.shotSpeed<<" full_fly_movement="<<balancePreset.fullFly.movement<<" full_fly_shots="<<balancePreset.fullFly.shotSpeed<<" screw_shots="<<balancePreset.screw.shotSpeedStrength<<" revision="<<balancePreset.revision()
             <<" profile="<<(balancePreset.custom()?"custom":"reference-partial")<<'\n';
    if(reviewTrinkets)std::cout<<"TRINKET_REVIEW room="<<run->room+1<<" pickups="<<run->trinketPickups.size()<<" owned="<<run->items.size()<<" held="<<bool(run->heldTrinket)<<" hp="<<run->player.hp<<" god="<<run->godMode<<'\n';
    if(reviewPowerups)std::cout<<"CATEGORY_REVIEW room="<<run->room+1<<" staged_offerings=1,4,8,45 trinket=39 owned="<<run->items.size()<<" hp="<<run->player.hp<<" god="<<run->godMode<<'\n';
    if(reviewRoomIndex)std::cout<<"ROOM_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" god="<<run->godMode<<'\n';
    if(reviewModelBatch)std::cout<<"MODEL_BATCH_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" money="<<run->money()<<" god="<<run->godMode<<'\n';
    if(reviewSupportDetails)std::cout<<"SUPPORT_DETAIL_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" test_coins="<<run->money()<<" beggars="<<run->coinBeggars.size()<<" god="<<run->godMode<<'\n';
    if(reviewMedicineModels)std::cout<<"MEDICINE_MODEL_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" held="<<run->pills.held<<" god="<<run->godMode<<'\n';
    if(reviewSceneModels)std::cout<<"SCENE_MODEL_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" supplied_test_bombs="<<run->suppliedBombs.size()<<" god="<<run->godMode<<'\n';
    if(reviewPickupModels)std::cout<<"PICKUP_MODEL_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" dynamite="<<run->dynamite<<" god="<<run->godMode<<'\n';
    if(reviewBreakableModels)std::cout<<"BREAKABLE_MODEL_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" dynamite="<<run->dynamite<<" god="<<run->godMode<<'\n';
    if(reviewFinalModels)std::cout<<"FINAL_MODEL_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" items="<<run->machineCollectibles.size()<<" trinkets="<<run->trinketPickups.size()<<" god="<<run->godMode<<'\n';
    if(reviewProvisionModels)std::cout<<"PROVISION_MODEL_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" items="<<run->machineCollectibles.size()<<" god="<<run->godMode<<'\n';
    if(reviewSupplyModels)std::cout<<"SUPPLY_MODEL_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" items="<<run->machineCollectibles.size()<<" god="<<run->godMode<<'\n';
    if(reviewFlyModels)std::cout<<"FLY_MODEL_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" items="<<run->machineCollectibles.size()<<" blue_helpers="<<run->blueFlies.size()<<" god="<<run->godMode<<'\n';
    if(reviewCollectibleModels)std::cout<<"COLLECTIBLE_MODEL_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" items="<<run->machineCollectibles.size()<<" trinkets="<<run->trinketPickups.size()<<" god="<<run->godMode<<'\n';
    if(reviewSupportModels)std::cout<<"SUPPORT_MODEL_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" eagle="<<run->brotherBobbies.size()<<" pumps="<<run->bloodMachines.size()<<" god="<<run->godMode<<'\n';
    if(reviewSacrifice)std::cout<<"SACRIFICE_REVIEW room="<<run->arena.sacrificeRoom+1<<" hp="<<run->player.hp<<" cost="<<run->sacrificeTuning.healthCost<<" offerings="<<run->sacrificeState.offerings<<"\n";
    if(reviewBeggarExplosions)std::cout<<"BEGGAR_EXPLOSIONS_REVIEW enabled="<<run->coinBeggarTuning.destructible<<" drops="<<run->coinBeggarTuning.blastRewards<<" outcome="<<run->coinBeggarTuning.blastOutcome<<"\n";
    if(reviewCoinBeggar)std::cout<<"COIN_BEGGAR_REVIEW minimum_test_coins=20\n";
    if(reviewSuperSecretRoom)std::cout<<"SUPER_SECRET_REVIEW room="<<run->room+1<<" secret="<<run->arena.superSecretRoom+1<<" hp="<<run->player.hp<<" god="<<run->godMode<<" enabled="<<run->sourceSuperSecretRooms<<'\n';
    if(reviewSecretRoom)std::cout<<"SECRET_ACCESS_REVIEW room="<<run->room+1<<" secret="<<run->arena.secretRoom+1<<" hp="<<run->player.hp<<" god="<<run->godMode<<" enabled="<<run->sourceSecretRooms<<'\n';
    if(reviewLatchKey)std::cout<<"LATCH_KEY_REVIEW room="<<run->room+1<<" test_chests="<<run->chests.size()<<" keys="<<run->keys<<" available="<<run->latchKey.available<<" hp="<<run->player.hp<<" god="<<run->godMode<<'\n';
    if(reviewSqueezy)std::cout<<"SQUEEZY_REVIEW room="<<run->room+1<<" test_chests="<<run->chests.size()<<" keys="<<run->keys<<" available="<<run->squeezy.available<<" hp="<<run->player.hp<<" god="<<run->godMode<<'\n';
    if(reviewChestPool)std::cout<<"CHEST_POOL_REVIEW room="<<run->room+1<<" test_chests="<<run->chests.size()<<" keys="<<run->keys<<" history="<<run->sourceChestPoolHistory<<" hp="<<run->player.hp<<" god="<<run->godMode<<'\n';
    if(reviewWireCoatHanger)std::cout<<"HANGER_REVIEW room="<<run->room+1<<" test_chests="<<run->chests.size()<<" keys="<<run->keys<<" available="<<run->wireCoatHanger.available<<" hp="<<run->player.hp<<" god="<<run->godMode<<'\n';
    if(reviewWoodenChests)std::cout<<"WOODEN_CHEST_REVIEW room="<<run->room+1<<" test_chests="<<run->chests.size()<<" test_keys="<<run->keys<<" source="<<run->sourceWoodenChestLoot<<" hp="<<run->player.hp<<" god="<<run->godMode<<'\n';
    if(reviewGoldenChest)std::cout<<"GOLDEN_CHEST_REVIEW room="<<run->room+1<<" keys="<<run->keys<<" gold="<<run->goldenKey<<" test_pickups=2 god="<<run->godMode<<'\n';
    if(reviewGoldenKey)std::cout<<"GOLDEN_KEY_REVIEW room="<<run->room+1<<" test_lock="<<run->arena.rooms[size_t(run->room)].passages.front()<<" finite_keys="<<run->keys<<" gold="<<run->goldenKey<<" god="<<run->godMode<<'\n';
    if(reviewShopGrabBag)std::cout<<"GRAB_BAG_REVIEW room="<<run->room+1<<" shop_level="<<run->shopLevel<<" coins="<<run->money()<<" price="<<run->grabBagTuning.price<<" god="<<run->godMode<<'\n';
    if(reviewShopBattery)std::cout<<"BATTERY_REVIEW room="<<run->room+1<<" shop_level="<<run->shopLevel<<" stock="<<run->upgradedShop.size()<<" coins="<<run->money()<<" active_charge="<<run->activeItem->charge<<" charges="<<run->batteryTuning.charges<<" price="<<run->batteryTuning.price<<" god="<<run->godMode<<'\n';
    if(reviewShopStock)std::cout<<"SHOP_STOCK_REVIEW room="<<run->room+1<<" recorded_shop="<<(run->arena.rooms[size_t(run->room)].sourceShopTemplate==0)<<" card_slot="<<run->shopCardSlot<<" shop_level="<<run->shopLevel<<" shop_level_override="<<balancePreset.shopLevelOverride<<" donation_unlocks="<<run->donation.unlocks<<" coin_donation="<<balancePreset.coinDonation.enabled<<" donation_jam="<<balancePreset.coinDonation.jamScale<<" donation_outcome="<<balancePreset.coinDonation.outcome<<" donation_bank="<<run->donation.bank%1000<<" blood_machine_destruction="<<balancePreset.bloodExplosions.destructible<<" blood_machine_drops="<<balancePreset.bloodExplosions.rewards<<" blood_machine_outcome="<<balancePreset.bloodExplosions.outcome<<" keeper_destruction="<<balancePreset.keeper.destructible<<" keeper_rewards="<<balancePreset.keeper.rewards<<" keeper_outcome="<<balancePreset.keeper.outcome<<" card_price="<<run->shopPrice(run->bloodMachineTuning.cardPrice,run->shopCardSlot)<<" upgrade_item="<<run->shopUpgradeItem<<" upgrade_slot="<<run->shopUpgradeSlot<<" key_slot="<<run->shopKeySlot<<" bomb_slot="<<run->shopBombSlot<<" heart_kind="<<(run->shopHeartKind==HeartKind::Soul?"soul":"red")<<" heart_slot="<<run->shopHeartSlot<<" sale_slot="<<run->shopDiscountSlot<<" coins="<<run->money()<<" price="<<run->shopPrice(run->shopUpgradePrice,run->shopUpgradeSlot)<<" god="<<run->godMode<<'\n';
    if(reviewShopKeyPurchase)std::cout<<"SHOP_KEY_REVIEW room="<<run->room+1<<" keys="<<run->keys<<" coins="<<run->money()<<" key_price="<<run->shopKeyPrice<<" heart_price="<<run->shopHeartPrice<<" god="<<run->godMode<<'\n';
    if(reviewShopPurchase)std::cout<<"SHOP_REVIEW room="<<run->room+1<<" hp="<<run->player.hp<<" coins="<<run->money()<<" price="<<run->shopHeartPrice<<" god="<<run->godMode<<'\n';
    if(reviewSourceRoomTemplate) {
        const auto &layout=run->arena.rooms[size_t(run->room)];
        std::cout<<"ROOM_REVIEW requested="<<*reviewSourceRoomTemplate<<" room="<<run->room+1
                 <<" template="<<(layout.sourceShopTemplate>=0?RecordedShopReview:layout.sourceTreasureTemplate>=0?layout.sourceTreasureTemplate:layout.sourceHeartTemplate>=0?layout.sourceHeartTemplate:layout.sourceCombatTemplate)
                 <<" selection_seed="<<layout.sourceRoomSelectionSeed<<" spawn_seed="<<layout.sourceRoomSpawnSeed
                 <<" chest_slots="<<layout.chestSpawns.size()<<" chests="<<run->chests.size()
                 <<" bomb_slots="<<layout.bombSpawns.size()<<" layout_bombs="<<std::count_if(run->bombPickups.begin(),run->bombPickups.end(),[&](const auto &bomb){return bomb.placedInLayout&&bomb.room==run->room;})
                 <<" key_slots="<<layout.keySpawns.size()<<" layout_keys="<<std::count_if(run->keyPickups.begin(),run->keyPickups.end(),[&](const auto &key){return key.placedInLayout&&key.room==run->room;})
                 <<" coin_slots="<<layout.coinSpawns.size()<<" layout_coins="<<std::count_if(run->moneyPickups.begin(),run->moneyPickups.end(),[&](const auto &coin){return coin.placedInLayout&&coin.room==run->room;})
                 <<" hp="<<run->player.hp<<" god="<<run->godMode<<'\n';
    }
}
bool Game::canRetryExpedition() const {
    return retrySetup_&&((run&&run->dead)||(screen==Screen::Summary&&lastSummary.reason==EndReason::Death));
}
std::string Game::storyModelReviewLabel() const {
    static constexpr const char *names[]{"SURVEY CASE","SURVEY CAMP","SPLIT ROCK","RAILWAY EVIDENCE","DRY CREEK EVIDENCE","BLACK CREEK BOARD","FRONTIER BOARD","FORT MERCY BOARD"};
    if(reviewStoryModel<0||reviewStoryModel>=8)return {};
    return std::to_string(reviewStoryModel+1)+" / 8  "+names[reviewStoryModel];
}
void Game::showStoryModelReview(int index) {
    if(index<0||index>=8)return;
    const auto seed=seedText;
    if(run)finish(run->dead?EndReason::Death:EndReason::Retreat);
    seedText=seed;reviewStoryModel=index;
    journalOpen=readingLetter=controlsOpen=buildOpen=balanceOpen=missionMenu=false;
    resetPointerInput();
    if(index<5){launch(true);}
    else {
        screen=Screen::Hub;
        if(!selectHub(Hubs[size_t(index-5)]))return;
        screen=Screen::Hub;town.stop();walkingToMission=walkingToQuest_=false;
        const auto at=town.mission;
        bool found=false;
        for(float radius:{2.5f,3.5f,4.5f})for(int i=0;i<16&&!found;++i){
            const float angle=Pi/2+float(i)*Pi/8;
            auto p=add(at,{radius*std::sin(angle),0,radius*std::cos(angle)});
            if(!town.walkable(p)||!town.findRoute(town.spawn,p))continue;
            p.y=town.height(p)+.85f;town.player.position=p;town.player.facing=unit(horizontal(sub(at,p)));found=true;
        }
        useDefaultZoom();
    }
    paused=true;accumulator=0;snapCamera();
}
void Game::retryExpedition() {
    if(!canRetryExpedition())return;
    if(tales.active) {
        finish(EndReason::Death);
        taleAction(Action::TalePlay);
        return;
    }
    if(reviewStoryModel>=0&&reviewStoryModel<5){nextBalancePreset=balancePreset;showStoryModelReview(reviewStoryModel);return;}
    const auto setup=*retrySetup_;
    if(run)finish(EndReason::Death); // Resolve consequences once; never reset the campaign.
    const int canyonRooms=setup.hubCanyon?
        ExpeditionPlan(setup.seed,setup.tutorial,setup.account,setup.pacing).roomsOnFloor(0):0;
    auto candidate=std::make_unique<Simulation>(setup.seed,campaign.data().nextRunId,campaign.data().world,
        setup.theme,setup.river,setup.tutorial,setup.account,0,setup.pacing,defaultMechanics(),balancePreset.roomSizeScale,balancePreset.roomMinHalfTiles,balancePreset.roomMaxHalfTiles,balancePreset.routeLengthScale,balancePreset.sourceCombatRoom,balancePreset.roomHeartLayouts,balancePreset.coinClearRewards,balancePreset.sourceRoomLocks,balancePreset.sourceTreasureUpgrade,balancePreset.sourceShopHeart,balancePreset.sourceShopKey,balancePreset.sourceShopVariation,balancePreset.shopCollectiblePool,balancePreset.treasureCollectiblePool,balancePreset.monstro,balancePreset.duke,balancePreset.seededBosses,balancePreset.bossRewardItem,balancePreset.roomProps,balancePreset.sourceSecretRooms,balancePreset.sourceSuperSecretRooms,balancePreset.sourceSacrificeRooms,balancePreset.sourceFloorContents,false,false,canyonRooms);
    startExpedition(std::move(candidate),balancePreset,true);
    balanceNotice="Retried the same expedition seed with the applied player, enemy, view and map settings.";
}
bool Game::updateBalanceInput() {
    if(!balanceOpen)return false;
    resetPointerInput();accumulator=0;
    if(!balancePathEditing)return false;
    if(IsKeyPressed(KEY_ESCAPE)) {
        balanceFile=balancePathBeforeEdit_;balancePathEditing=false;return true;
    }
    if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_KP_ENTER)) {balancePathEditing=false;return true;}
    const bool control=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL);
    if(control&&IsKeyPressed(KEY_A))balanceFile.clear();
    if(control&&IsKeyPressed(KEY_C))SetClipboardText(balanceFile.c_str());
    if(control&&IsKeyPressed(KEY_V)) {
        if(const auto *clipboard=GetClipboardText()) {
            const std::string value=clipboard;
            if(value.size()<=1024&&value.find_first_of("\r\n") == std::string::npos)balanceFile=value;
        }
    }
    if((IsKeyPressed(KEY_BACKSPACE)||IsKeyPressedRepeat(KEY_BACKSPACE))&&!balanceFile.empty())balanceFile.pop_back();
    for(int c=GetCharPressed();c;c=GetCharPressed())
        if(!control&&c>=32&&c<127&&balanceFile.size()<1024)balanceFile+=char(c);
    return true;
}
} // namespace dw
