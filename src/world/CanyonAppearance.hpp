#pragma once
#include "world/CanyonLandscape.hpp"
#include "world/CanyonTerrain.hpp"
#include "world/CanyonCrossing.hpp"
#include "world/CanyonFord.hpp"
#include "world/CanyonCanoe.hpp"
#include <filesystem>
#include <memory>
namespace dw {
class CanyonSurfaceCuts;
struct CanyonVisualParameters {
    bool enabled = true;
    bool irregularFacets = true;
    bool polygonFacets = true;
    bool extendCliffs = true;
    float minHeight = 2.4f, maxHeight = 6.8f, heightVariation = .85f;
    int terraces = 3;
    float terraceWidth = 1.4f, silhouette = .9f, facets = .35f;
    float debris = .85f, floorVegetation = .35f, baseVegetation = .9f, terraceVegetation = 1.2f,
          plateauVegetation = .85f;
    float extent = 24;
    float composition = .85f;
    int candidatesPerRoom = 360, maxDecorations = 5500;
    // Retain the original 0–200% candidate prefix; extra capacity belongs only
    // to the newly supported vegetation tiers.
    int baseDecorationLimit() const { return std::min(maxDecorations,2200); }
    static CanyonVisualParameters load(const std::filesystem::path &path);
    void validate() const;
};
enum class CanyonZone { Floor, CliffBase, Terrace, Plateau };
enum class CanyonDecorationKind { Rock, Grass, Shrub, Cactus, Tree };
struct CanyonDecoration {
    CanyonDecorationKind kind;
    CanyonZone zone;
    Vector3 position{};
    float span = 0, height = 0, yaw = 0;
    int room = -1;
    int vegetationTier = 0; // 0: baseline; 1–4: additions through 200–500%.
    // Keep source anchors even where a native track or solid occupies the site.
    enum class Exclusion { None, Sandstone, Crossing, Track, Cargo };
    Exclusion excluded = Exclusion::None;
    uint32_t crownSeed = 0; // Replay the branch tips when the Synty pack loads.
    float contactWidth = 0; // One source shadow per cluster, attached to its root.
};
// Cosmetic copy only. Arena::canyon remains the authoritative gameplay field.
struct CanyonSurfaceTriangle {
    std::array<Vector3, 3> vertices;
    bool rock = false;
    Color tint = WHITE;
    float gain = 1; // Linear-light multiplier, kept separate from the sRGB palette.
    // Both halves of a shelf split at the walking plane refer to one visual
    // face. Zero leaves the native facet in charge of both surfaces.
    uint32_t shelf = 0;
};
struct CanyonAppearance {
    CanyonTerrain surface;
    std::optional<CanyonCrossing> crossing;
    std::optional<CanyonFord> ford;
    std::vector<CanoeRoute> canoes;
    // The dry sandstone over the inaccessible head of an interior stream.
    // Kept with the spillway art, outside the bed and its collision index.
    CanyonCrossing::Section spillwayCliff;
    // Keep the native contact planes intact. The visual copy uses the same
    // bed with additional vertices along existing edges to close pixel gaps.
    std::shared_ptr<const CanyonSurfaceCuts> bankCuts;
    void stitchBanks();
    std::vector<unsigned char> waterCells;
    bool nearWater(Vector3 p) const;
    bool clearWater(Vector3 a,Vector3 b) const;
    // The logical survey precedes canyon.js's cosmetic rock displacement.
    // The same clearings feed the mesh and trail.js movement projection.
    struct Clearing { double x,z,w,h; };
    std::vector<Clearing> clearings;
    CanyonLandscape landscape;
    bool insideSurvey(Vector3 p) const;
    void constrain(Vector3 &p) const;
    struct Camp {
        static constexpr float Radius=.82f;
        Vector3 ring,wood;
        Vector3 contact() const { return add(ring,{0,.85f,0}); }
    };
    std::optional<Camp> camp;
    // Only the visual surface joins the surveyed roads through clearings.
    void joinWagonTracks(const Arena &arena, float phase);
    CanyonVisualParameters parameters;
    uint64_t seed = 0;
    size_t cliffTopologyPatches=0, cliffTopologyFallbacks=0;
    size_t cliffQuads=0, cliffNgons=0, cliffChips=0;
    std::vector<float> distanceToFloor, distanceToRock;
    std::vector<CanyonDecoration> decorations;
    // Separate polygon caps and extruded walls, indexed by original source cell.
    std::vector<CanyonSurfaceTriangle> triangles;
    struct Shelf {
        std::array<Vector3,3> vertices;
        Color tint;
        float gain;
        bool carved = false;
    };
    std::vector<Shelf> shelves;
    std::vector<size_t> cellOffsets;
    // Render order stays stable; these bins index the actual displaced triangles.
    std::vector<size_t> spatialOffsets, spatialTriangles;
    // Decorative support keeps the pre-detail surface; aiming uses visible facets.
    std::vector<CanyonSurfaceTriangle> supportTriangles;
    std::vector<size_t> supportOffsets, supportIndices;
    size_t queryBegin(size_t cell) const {
        return spatialOffsets.empty() ? cellOffsets[cell] : spatialOffsets[cell];
    }
    size_t queryEnd(size_t cell) const {
        return spatialOffsets.empty() ? cellOffsets[cell + 1] : spatialOffsets[cell + 1];
    }
    size_t queryTriangle(size_t entry) const {
        return spatialOffsets.empty() ? entry : spatialTriangles[entry];
    }
    float height(float x, float z) const;
    SegmentHit trace(Vector3 from, Vector3 to, float radius = 0,bool waterPlane=false) const;
    void indexFacets();
    bool supports(Vector3 p, float radius, float tolerance = .18f) const;
};
void carveSurveyRiver(Arena &arena,CanyonAppearance &mesh);
CanyonAppearance buildCanyonAppearance(const Arena &arena, const CanyonVisualParameters &parameters = {});
} // namespace dw
