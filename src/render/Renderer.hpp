#pragma once
#include "core/Game.hpp"
#include "render/AnimalModels.hpp"
#include "render/EnemyModels.hpp"
#include "render/CoinBeggarModel.hpp"
#include "render/SupportModels.hpp"
#include "render/CollectibleModels.hpp"
#include "render/BreakableModels.hpp"
#include "render/FloorHazardModels.hpp"
#include "render/PedestalModel.hpp"
#include "render/BombModels.hpp"
#include "render/StaticPropModel.hpp"
#include "render/StoryPropModels.hpp"
#include "render/PickupModels.hpp"
#include "render/PillModels.hpp"
#include "render/FlyHelperModels.hpp"
#include "render/TownActorModels.hpp"
#include "render/PlayerModel.hpp"
#include "render/PostProcess.hpp"
#include "render/TownScene.hpp"
#include "render/WesternScene.hpp"
#include "render/CanyonBarricades.hpp"
#include "render/ChestModel.hpp"
#include "render/CampfireModel.hpp"
#include "render/ShopCartModel.hpp"
#include "render/MinePortalModel.hpp"
#include "render/KeyModel.hpp"
#include "render/BatteryModel.hpp"
#include "render/GrabBagModel.hpp"
#include "render/DonationModel.hpp"
#include "render/MainFont.hpp"
#include "render/TrailerPlayer.hpp"

namespace dw {
class Renderer {
  public:
    Action draw(const Game &game);
    bool artPoc = false;
    VisualStyle visualStyle = VisualStyle::Original;
    int shotSize = 35;
    CanyonBarricades barricades;
    void setSandstormStrength(float strength) { sandstormStrength_=std::clamp(strength,0.f,1.f); }
    bool keyModelReady() const { return keyModel_.ready(); }
    bool mainFontReady() const { return mainFont_.ready(); }
    bool attractVideoPlaying() const { return trailer_.playing(); }
    // Diagnostic A/B switch; does not change gameplay or saved preferences.
    void setEnemyPoseCacheEnabled(bool enabled) { enemyModels_.setPoseCacheEnabled(enabled); }
    const EnemyModels::PoseCacheStats &enemyPoseCacheStats() const { return enemyModels_.poseCacheStats(); }
    struct EnemyVisibilityStats {size_t considered=0,retained=0,skipped=0,shadowOnly=0;};
    void setEnemyVisibilityEnabled(bool enabled){enemyVisibilityEnabled_=enabled;}
    const EnemyVisibilityStats &enemyVisibilityStats() const{return enemyVisibilityStats_;}
    bool minePortalModelReady() const { return minePortalModel_.ready(); }
    bool shopCartModelReady() const { return shopCartModel_.ready(); }
    bool campfireModelReady() const { return campfireModel_.ready(); }
    bool chestModelReady() const { return chestModel_.ready(); }
    bool missionShadowsReady() const {
        return westernScene_.lighting().ready();
    }
    int missionDecorationCount(int room = -1) const {
        return westernScene_.decorationCount(room);
    }
    int missionVegetationCount() const {
        return westernScene_.vegetationCount();
    }
    void setGroundDetail(bool enabled) {
        westernScene_.setGroundDetail(enabled);
    }
    const ParticleEffects &missionEffects() const { return missionEffects_; }
    bool insideBuilding() const { return townScene_.interior().has_value(); }
    const ParticleEffects &townEffects() const { return townScene_.effects(); }
    std::optional<RayCollision> pickScenery(const Simulation &run, const Camera3D &camera, Ray ray);
    void reloadTown() {
        townScene_.unload();
        loadedHub_.reset();
    }
    void drawWorld(const Simulation &run, const Camera3D &camera, bool collisions, EntityId hoveredEnemy = 0,
                   float deathTime = 0, float sandstorm = 0, bool visualHelpers = false,
                   double dustTime = 0, double sceneTime = 0, bool mastFlash = false);
    void unload() {
        trailer_.stop();
        if (surveyTexture_.id) UnloadTexture(surveyTexture_);
        surveyTexture_={};
        if (surveyRoute_.texture.id) UnloadTexture(surveyRoute_.texture);
        surveyRoute_={};
        atlasStyle_.unload();
        if(miniTexture_.id) UnloadTexture(miniTexture_);
        miniTexture_={};
        mainFont_.unload();
        grabBagModel_.unload();batteryModel_.unload();keyModel_.unload();donationModel_.unload();
        campfireModel_.unload();chestModel_.unload();shopCartModel_.unload();minePortalModel_.unload();
        playerModel_.unload();
        animalModels_.unload();
        enemyModels_.unload();
        coinBeggarModel_.unload();
        collectibleModels_.unload();
        breakableModels_.unload();
        floorHazardModels_.unload();
        pedestalModel_.unload();
        lanternPostModel_.unload();
        canoeModel_.unload();
        barricades.unload();
        shopDebrisModel_.unload();
        storyPropModels_.unload();
        bombModels_.unload();
        pickupModels_.unload();
        pillModels_.unload();
        flyHelperModels_.unload();
        coffinKeeperModel_.unload();bloodPumpModel_.unload();eagleFamiliarModel_.unload();
        characterModels_.unload();
        westernScene_.unload();
        townScene_.unload();
        postProcess_.unload();
        missionEffects_.unload();
        particlesAttempted_ = false;
        loadedHub_.reset();
    }

  private:
    friend struct CanyonCameraChecks;
    friend struct CanyonDustChecks;
    friend struct CanyonCampChecks;
    friend struct CanyonAtlasChecks;
    Action drawContent(const Game &game);
    bool exhibitionPresentation_=false;
    std::string displayText(const std::string &value) const;
    MainFont mainFont_;
    TrailerPlayer trailer_;
    float sx_ = 1, sy_ = 1;
    float sandstormStrength_ = 0;
    Action keyboardFocus_ = Action::None;
    CampfireModel campfireModel_;
    ChestModel chestModel_;
    ShopCartModel shopCartModel_;
    MinePortalModel minePortalModel_;
    BatteryModel batteryModel_;
    GrabBagModel grabBagModel_;
    KeyModel keyModel_;
    DonationModel donationModel_;
    PlayerModel playerModel_;
    AnimalModels animalModels_;
    EnemyModels enemyModels_;
    bool enemyVisibilityEnabled_=true;
    EnemyVisibilityStats enemyVisibilityStats_;
    CoinBeggarModel coinBeggarModel_;
    CollectibleModels collectibleModels_;
    BreakableModels breakableModels_;
    FloorHazardModels floorHazardModels_;
    PedestalModel pedestalModel_;
    StaticPropModel lanternPostModel_;
    StaticPropModel canoeModel_;
    StaticPropModel shopDebrisModel_;
    StoryPropModels storyPropModels_;
    BombModels bombModels_;
    PickupModels pickupModels_;
    PillModels pillModels_;
    FlyHelperModels flyHelperModels_;
    CoffinKeeperModel coffinKeeperModel_;
    BloodPumpModel bloodPumpModel_;
    EagleFamiliarModel eagleFamiliarModel_;
    TownActorModels characterModels_;
    PostProcess postProcess_;
    WesternScene westernScene_;
    TownScene townScene_;
    ParticleEffects missionEffects_;
    bool particlesAttempted_ = false;
    std::optional<HubKind> loadedHub_;
    void text(const std::string &value, float x, float y, int size, Color color, float maxWidth = 0) const;
    void wrap(const std::string &value, float x, float y, float width, int size, Color color) const;
    void panel(float x, float y, float w, float h, Color color) const;
    bool button(Action action, const std::string &title, float x, float y, float w, float h, bool primary = false) const;
    void floorExitMarker(const Game &game);
    void itemIcon(ItemId item, Rectangle rect) const;
    Action buildStrip(const Game &game);
    Action buildDetails(const Game &game);
    Action hub(const Game &game);
    void signalSketch(float y,bool corrected=false,float move=1) const;
    void signalExchange(float seconds) const;
    Action taleShelf(const Game &game) const;
    void drainPage(StoryRoom site,float seconds,const char *rider) const;
    void wheelPage(StoryRoom site,const Game &game,OilOrder order) const;
    Action questUI(const Game &game);
    Action expedition(const Game &game);
    Action exhibitionPanel(const Game &game);
    Action summary(const Game &game, const RunSummary &summary, bool history);
    void debugPanel(const Game &game);
    void dungeonMap(const Game &game);
    void quickCanyonMap(const Simulation &run,bool mines=false);
    void drawCanyonMap(const Game &game);
    Image captureSurvey(const Game &game,int resolution,bool numbered);
    Texture2D surveyTexture_{},miniTexture_{};
    std::weak_ptr<const CanyonTerrain> miniTerrain_;
    std::string miniKey_;
    std::weak_ptr<const CanyonTerrain> surveyTerrain_;
    std::string surveyKey_, surveyMessage_, surveyPhotoKey_;
    std::vector<Color> surveyPhoto_;
    struct SurveyRoute {
        Texture2D texture{};
        int x=0,y=0,width=0,height=0,from=-1;
        std::vector<int> links;
    } surveyRoute_;
    struct AtlasStyle {
        struct Badge {
            Texture2D texture{};
            float x=0,y=0,rx=0,ry=0,em=0;
            int symbol=0;
            bool selected=false;
        };
        std::vector<Badge> badges;
        std::array<Texture2D,2> panels{};
        Shader lettering{};
        GlyphInfo *glyphs=nullptr;
        AtlasStyle()=default;
        AtlasStyle(const AtlasStyle&)=delete;
        AtlasStyle &operator=(const AtlasStyle&)=delete;
        ~AtlasStyle() { unload(); }
        void unload();
        void box(Rectangle bounds,bool primary=false,bool enabled=true);
        void pin(Vector2 center,Vector2 radii,bool selected,int index,int symbol);
    } atlasStyle_;
    Action audioPanel(const Game &game);
    Action balancePanel(const Game &game);
};
} // namespace dw
