#pragma once
#include "core/VisualSettings.hpp"
#include "render/CanyonContact.hpp"
#include "render/CanyonLantern.hpp"
#include "render/CanyonProps.hpp"
#include "render/CanyonRiverMotion.hpp"
#include "render/CanyonWater.hpp"
#include "render/CanyonVista.hpp"
#include "render/GroundSurface.hpp"
#include "render/MissionLighting.hpp"
#include "render/PlayerOcclusion.hpp"
#include "world/CanyonAppearance.hpp"
#include "world/Dungeon.hpp"
#include <filesystem>
#include <span>

namespace dw {
class PostProcess;
enum class WesternAsset {
    Crate,
    Barrel,
    Sacks,
    Woodpile,
    Lantern,
    Coffin,
    Cart,
    Fence,
    Saloon,
    Jail,
    Church,
    Station,
    WaterTower,
    Well,
    Rail,
    Ground,
    RockA,
    RockB,
    CactusA,
    CactusB,
    Floor,
    CliffWall,
    CliffPillar,
    CliffCap,
    Sandstone,
    GrassA,
    GrassB,
    StickA,
    StickB,
    Skull,
    Bones,
    Bush,
    GreenBush,
    DesertGrass,
    DesertTree,
    FlowerCactus,
    // These are three palette entries for one optional Frontier mesh.
    Scrub, ScrubGold, ScrubRust,
    Count
};
inline bool isCrown(WesternAsset asset) {
    return asset>=WesternAsset::Scrub && asset<=WesternAsset::ScrubRust;
}
inline bool isVegetation(WesternAsset asset) {
    return isCrown(asset) || asset == WesternAsset::GrassA || asset == WesternAsset::GrassB || asset == WesternAsset::CactusA ||
           asset == WesternAsset::CactusB || asset == WesternAsset::Bush ||
           asset == WesternAsset::GreenBush || asset == WesternAsset::DesertGrass ||
           asset == WesternAsset::DesertTree || asset == WesternAsset::FlowerCactus;
}
struct WesternPlacement {
    enum class Lamp { Unlit, Fixed, Deck };
    WesternAsset asset;
    Box bounds;
    float yaw = 0;
    bool exterior = false;
    int decorationRoom = -1; // Small cosmetic props: no collision or mouse-aim surface.
    float naturalScale = 0;  // Positive: preserve native proportions at any yaw.
    int vegetationLevel = 0; // Visible at this density percentage; 0 is non-vegetation.
    CanyonContact contact{};
    Lamp lamp=Lamp::Unlit;
    float plantDensity = 1.f;
    bool hiddenByTerrain = false;
};

// Static, instanced scenery; generated gameplay geometry remains authoritative.
class WesternScene {
    friend class CanyonBarricades;
    friend struct CanyonCliffCapture;
    friend struct CanyonCameraChecks;
    friend struct CanyonLightCheck;
  public:
    WesternScene() = default;
    ~WesternScene();
    WesternScene(const WesternScene &) = delete;
    WesternScene &operator=(const WesternScene &) = delete;
    bool load(const std::filesystem::path &directory = assetDirectory());
    void unload();
    void prepare(const Arena &arena);
    void setVegetationDensity(int percent);
    void setCliffExtension(bool enabled) { extendCliffs_ = enabled; }
    void setPassageScenery(PassageScenery mode, CreekStyles styles) {
        // The prop groups have no terrain footprint. Only its static shadows need refreshing.
        if (creekStyles_.mineApproach != styles.mineApproach || creekStyles_.wagonWreck != styles.wagonWreck ||
            creekStyles_.floodDebris != styles.floodDebris || creekStyles_.prospector != styles.prospector ||
            creekStyles_.overnightCamp != styles.overnightCamp || creekStyles_.wateringStop != styles.wateringStop) {
            creekStyles_.wateringStop = styles.wateringStop;
            creekStyles_.overnightCamp = styles.overnightCamp;
            creekStyles_.prospector = styles.prospector;
            creekStyles_.wagonWreck = styles.wagonWreck;
            creekStyles_.floodDebris = styles.floodDebris;
            creekStyles_.mineApproach = styles.mineApproach;
            lighting_.invalidate();
        }
        if (passageScenery_ == mode && creekStyles_ == styles) return;
        passageScenery_ = mode;
        creekStyles_ = styles;
        lastArena_ = nullptr;
    }
    void setBackgroundCliffLift(int percent) {
        if (backgroundCliffLift_ == percent) return;
        backgroundCliffLift_ = percent;
        lastArena_ = nullptr; // Rebuild the visual mesh on the next prepare, keeping the live floor.
    }
    void setFireLights(const std::vector<ParticleLight> &lights,Vector4 camp={}) { lighting_.setFireLights(lights,camp); }
    void setVisualStyle(VisualStyle style) { lighting_.setVisualStyle(style); }
    void setStoryLight(WitnessAccount lead,float progress,float time) {
        // The sun changes the distant shadow maps, never the canyon meshes.
        if(lighting_.setStoryLight(lead,progress,time))vistaShadowAttempted_=false;
    }
    void setGroundDetail(bool enabled) {
        if (ground_.enabled != enabled) {
            lighting_.invalidate();
            if (creekStyles_.dryRiverBasin) lastArena_ = nullptr;
        }
        ground_.enabled = enabled;
    }
    void draw(Vector3 focus,double sceneTime=0);
    void prepareLighting(const Camera3D &camera, const std::function<void(Shader, Shader)> &actors = {},
                         float surveyWidth=0);
    const MissionLighting &lighting() const {
        return lighting_;
    }
    RayCollision pick(Ray ray, Vector3 focus);
    void drawGlass();
    void setPlayerOcclusion(const Camera3D &camera, Vector3 player, bool enabled = true) {
        occlusion_.set(camera, player);
        occlusion_.enabled = enabled;
    }
    void drawOccluders(PostProcess *lens=nullptr);
    bool loaded() const {
        return model_.meshCount > 0;
    }
    const CanyonVistaLife &vistaLife() const { return vistaLife_; }
    bool hasVista() const { return !vistas_.empty(); }
    float vistaBackdrop() const {
        float y=-16.f;
        for(const auto &site:vistas_)y=std::min(y,site.bed()-4.f);
        return y;
    }
    const CanyonVista *eagleSite() const {
        if(!creekStyles_.vistas.eagle || vistas_.empty())return nullptr;
        for(const auto &site:vistas_)if(site.kind==VistaKind::Canyon)return &site;
        return &vistas_.front();
    }
    bool terrainReady() const {
        return !terrain_.empty();
    }
    const CanyonAppearance *canyonAppearance() const {
        return canyonAppearance_ ? &*canyonAppearance_ : nullptr;
    }
    const auto &crossingLanterns() const { return crossingLanterns_; }
    const auto &contacts() const { return contacts_; }
    const auto &terrainChunks() const {
        return terrain_;
    }
    const std::vector<WesternPlacement> &placements() const {
        return placements_;
    }
    int decorationCount(int room = -1) const;
    int vegetationCount() const;
    const Model &model() const {
        return model_;
    }
    Box assetBounds(WesternAsset asset) const {
        return assets_[size_t(asset)].bounds;
    }
    static std::filesystem::path assetDirectory();
    static Matrix placementTransform(Box source, const WesternPlacement &placement);

  private:
    struct Asset {
        int firstMesh = 0, meshCount = 0;
        Box bounds{};
    };
    Model model_{},scrub_{};
    void loadScrub();
    const Model &modelFor(WesternAsset type) const { return isCrown(type)?scrub_:model_; }
    Shader shader_{};
    std::array<Asset, size_t(WesternAsset::Count)> assets_{};
    std::array<std::vector<Matrix>, size_t(WesternAsset::Count)> batches_;
    std::vector<Matrix> litLamps_, deckLamps_;
    std::vector<WesternPlacement> placements_;
    std::vector<CanyonLantern> crossingLanterns_;
    std::vector<CanyonContact> contacts_;
    std::vector<WesternPlacement> allPlacements_;
    int vegetationDensity_ = VisualSettings{}.vegetation;
    std::vector<const WesternPlacement *> occluders_;
    const Arena *lastArena_ = nullptr;
    uint64_t lastSeed_ = 0, lastLayoutSignature_ = 0;
    MissionTheme lastTheme_ = MissionTheme::Mine;
    bool attempted_ = false;
    bool extendCliffs_ = true;
    PassageScenery passageScenery_ = VisualSettings{}.passageScenery;
    CreekStyles creekStyles_;
    CanyonProps canyonProps_;
    int backgroundCliffLift_ = VisualSettings::MaxBackgroundCliffLift;
    PlayerOcclusion occlusion_;
    struct TerrainChunk {
        enum class Approach { None, Surface, Guard, WindArch };
        Mesh mesh{};
        Box bounds{};
        // Only sectors lowered into a vista need a copy of the original
        // click surface. The real cliff still stops movement and shots.
        std::vector<float> pickVertices;
        Box pickBounds{};
        bool pickFaded = false;
        std::vector<std::array<Vector3, 2>> floorOutline;
        bool rock = false, sandstone = false, faded = false, elevated = false, deck = false;
        bool oasis = false, eroded = false, settlement = false, ruins = false;
        bool decorative = false; // Rendered and shadowed, never a mouse target.
        Approach approach = Approach::None;
    };
    std::vector<TerrainChunk> terrain_;
    void drawWindArch(const TerrainChunk &chunk,int pass);
    Mesh terrainBase_{};
    std::vector<CanyonVista> vistas_;
    CanyonVistaLife vistaLife_;
    Mesh windRotor_{};
    std::array<RenderTexture2D,2> vistaShadows_{};
    bool vistaShadowAttempted_ = false;
    std::shared_ptr<const CanyonTerrain> terrainField_;
    std::optional<CanyonAppearance> canyonAppearance_;
    std::vector<int> terrainSections_;
    Shader terrainShader_{};
    Material terrainMaterial_{};
    MissionLighting lighting_;
    GroundSurface ground_;
    CanyonWater water_;
    crossingArt::RiverMotion riverMotion_;
    Mesh riverDetails_{};
    double riverTime_=-1;
    struct VistaCreek {
        std::vector<RiverPoint> course;
        crossingArt::RiverMotion motion;
        crossingArt::RiverMotion::Falls falls{};
        Mesh details{};
        double time=-1;

        template<class Emit> void pose(double t,Emit emit) const {
            motion.pose(course,falls,t,[&](Vector3 p,float size){
                return size*std::clamp(planarDistance(p,falls.origin)-1.9f*falls.width,0.f,1.f);
            },emit);
        }
    };
    // First two slots are for distant valleys. The last is the walkable spring.
    std::array<VistaCreek,3> creeks_;
    void clearTerrain();
    struct GroundPlan {
        CanyonTrailDetail trails;
        size_t beforeBend = 0;
        size_t basinSamples = 0;
        int basinRoom = -1;
        CanyonCrossing::Section springBlock;
        std::vector<WesternPlacement> windDetails;
    };
    void generateCanyon(const Arena &arena, GroundPlan &plan);
    void addRoomScenery(const Arena &arena, const GroundPlan &plan, int cactusRoom);
    void drawTerrain(Vector3 focus,double sceneTime);
    void updateTerrainOcclusion();
    void updateDrawState(Vector3 focus);
    void drawTerrainOutlines();
    void generate(const Arena &arena, GroundPlan &plan);
    void generateRoomDecorations(const Arena &arena);
    void applyVegetationDensity();
    void drawBatches(bool transparent);
    void drawLitLamps(std::span<const Matrix> instances,bool faded,bool deck,bool linear);
};
} // namespace dw
