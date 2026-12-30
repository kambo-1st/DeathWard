#include "world/BlindBend.hpp"
#include "world/plateau/Surface.hpp"
#include "render/CanyonSlope.hpp"
#include "render/WesternScene.hpp"
#include "render/CanyonLight.hpp"
#include "render/CanyonCactusValley.hpp"
#include "render/CanyonRiverPlants.hpp"
#include "render/CanyonStoneDeposits.hpp"
#include "render/PostProcess.hpp"
#include "world/CanyonEncounter.hpp"
#include "world/CanyonMesaDressing.hpp"
#include "platform/Assets.hpp"
#include "raymath.h"
#include "render/ShaderPlatform.hpp"
#include "rlgl.h"
#include <fstream>
#include <bit>
#include <set>

namespace dw {
namespace {
void groundPlateauProps(const highRoutes::Surface& routes,const CanyonAppearance& source,
                        std::vector<WesternPlacement>& placements){
    float parent=0;
    bool omit=false;
    using A=WesternAsset;
    for(auto& o:placements){
        auto raise=[&](float dy){
            o.bounds.min.y+=dy;o.bounds.max.y+=dy;o.contact.center.y+=dy;
        };
        if(isCrown(o.asset)){raise(parent);o.hiddenByTerrain|=omit;continue;}
        parent=0;omit=false;
        if(o.hiddenByTerrain||o.lamp!=WesternPlacement::Lamp::Unlit||o.asset==A::Sandstone)continue;
        auto p=mul(add(o.bounds.min,o.bounds.max),.5f);
        auto size=sub(o.bounds.max,o.bounds.min);
        float support=routes.bare->height(p.x,p.z),native=source.height(p.x,p.z);
        float change=support-native;
        if(o.bounds.min.y>native+1.2f)continue;
        float width=std::max(size.x,size.z),height=size.y;
        auto reject=[&]{omit=o.hiddenByTerrain=true;};
        if(routes.nearTimber(p,width*.5f,o.bounds.max.y+change)){reject();continue;}
        if(std::abs(change)<.008f)continue;
        bool stone=o.asset==A::RockA||o.asset==A::RockB;
        bool trunk=o.asset==A::CactusA||o.asset==A::CactusB||o.asset==A::FlowerCactus||o.asset==A::DesertTree;
        bool solid=(stone&&width>=.77f&&height>=.38f)||(trunk&&height>=.76f);
        if(solid&&!routes.hasSolid(p)){reject();continue;}
        if(!stone&&!isVegetation(o.asset)&&width>.75f){reject();continue;}
        float lo=support,hi=support;
        float radius=solid?(trunk?std::clamp(.24f*width,.15f,.46f):.39f*width):.25f*std::min(width,.7f);
        for(int i=0;i<8;i++){
            float y=routes.bare->height(p.x+radius*cosf(i*Pi/4),p.z+radius*sinf(i*Pi/4));
            lo=std::min(lo,y);hi=std::max(hi,y);
        }
        if(!solid&&hi-lo>.25f){reject();continue;}
        float base=o.bounds.min.y+change;
        if(stone||trunk)base=std::min(base,lo-.012f);
        if(solid)o.vegetationLevel=0;
        parent=base-o.bounds.min.y;
        raise(parent);
    }
}
}

namespace {
constexpr std::array<const char *, size_t(WesternAsset::Scrub)> Names{
    "crate",       "barrel",   "sacks",      "woodpile",     "lantern",      "coffin",
    "cart",        "fence",    "saloon",     "jail",         "church",       "station",
    "water_tower", "well",     "rail",       "ground",       "rock_a",       "rock_b",
    "cactus_a",    "cactus_b", "floor",      "cliff_wall",   "cliff_pillar", "cliff_cap",
    "sandstone",   "grass_a",  "grass_b",    "stick_a",      "stick_b",      "skull",
    "bones",       "bush",     "green_bush", "desert_grass", "desert_tree",  "flower_cactus"};
constexpr const char *VertexShader = R"GLSL(#version 330
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
// Reserve the same four attributes in color/depth programs. raylib retains
// instance attributes on the mesh VAO between passes.
layout(location=8) in mat4 instanceTransform;
uniform mat4 mvp;
out vec2 uv;
out vec3 normal;
out vec3 world;
void main() {
    uv = vertexTexCoord;
    normal = normalize(transpose(inverse(mat3(instanceTransform))) * vertexNormal);
    vec4 p = instanceTransform * vec4(vertexPosition, 1.0);
    world = p.xyz;
    gl_Position = mvp * p;
}
)GLSL";
constexpr const char *FragmentShader = R"GLSL(#version 330
in vec2 uv;
in vec3 normal;
in vec3 world;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform int canyonAccent;
uniform int lanternPass;
out vec4 finalColor;
void main() {
    if(lanternPass!=0) {
        // main.js lantern(): dark housing, a lit core, then the two
        // independent glow sprites. Reuse the Synty glass submesh.
        bool glass=colDiffuse.a<1.;
        vec3 base=glass?vec3(255.,207.,104.):vec3(36.,23.,29.);
        vec3 emission=glass?cliffLinear(vec3(255.,190.,65.)/255.):vec3(0.);
        vec3 n=normalize(normal);
        vec3 lit=canyonRadiance(n,world,cliffLinear(base/255.),canyonVisibility(world,n),emission);
        float alpha=playerOcclusionSurface(world,vec4(1.)).a;
        finalColor=vec4(lanternPass==2?lit*alpha:canyonDisplay(lit),alpha);
        return;
    }
    vec4 surface = texture(texture0, uv) * colDiffuse;
    if(canyonAccent == 1) surface.rgb=mix(surface.rgb,vec3(.70,.56,.16),.8);
    if(canyonAccent == 2) surface.rgb=mix(surface.rgb,vec3(.33,.43,.12),.35);
    if(canyonAccent == 3)surface.rgb=basinSun!=0 ?
        mix(surface.rgb,vec3(.78,.34,.17),.79) : mix(surface.rgb,vec3(.5,.34,.22),.4);
    if(canyonAccent >= 6) {
        vec3 base=canyonAccent==6 ? vec3(.36,.39,.16) : canyonAccent==7 ? vec3(.45,.46,.20) : vec3(.69,.34,.125);
        vec3 tip=canyonAccent==6 ? vec3(.69,.64,.17) : canyonAccent==7 ? vec3(.92,.71,.19) : vec3(1.,.73,.16);
        surface=vec4(mix(base,tip,smoothstep(.35,1.,uv.y)),1.);
    }
    if(canyonAccent == 5)surface.rgb=mix(surface.rgb,vec3(.53,.58,.18),.58);
    if(canyonAccent == 4)surface.rgb=mix(surface.rgb,vec3(.24,.38,.10),.78);
    surface.rgb = groundSurface(surface.rgb,world);
    if (surface.a < 0.02) discard;
    surface = playerOcclusionSurface(world,surface);
    vec3 litNormal = gl_FrontFacing ? normalize(normal) : -normalize(normal);
    float shade=missionVisibility(world,litNormal);
    if(basinSun==1) {
        finalColor=vec4(canyonScenery(surface.rgb,world,litNormal,shade),surface.a);
        return;
    }
    finalColor = vec4(worldSurfaceColor(surface.rgb) * (westernDaylight(litNormal,missionSun,shade)+missionFireLight(world,litNormal)), surface.a);
    finalColor.rgb=campOnWestern(finalColor.rgb,worldSurfaceColor(surface.rgb),world,litNormal);
}
)GLSL";
int desertAccentFor(WesternAsset asset,bool basin) {
    if(isCrown(asset)) return 6+int(asset)-int(WesternAsset::Scrub);
    if (basin && asset==WesternAsset::Bush) return 5;
    if (asset == WesternAsset::GrassB)
        return 1;
    if(asset==WesternAsset::DesertGrass)return 4;
    if (asset == WesternAsset::GreenBush || asset == WesternAsset::DesertTree ||
        asset == WesternAsset::DesertGrass)
        return 2;
    if (asset == WesternAsset::RockA || asset == WesternAsset::RockB)
        return 3;
    return 0;
}
bool overlaps(Box a, Box b, float margin = 0) {
    return a.min.x < b.max.x + margin && a.max.x > b.min.x - margin && a.min.z < b.max.z + margin &&
           a.max.z > b.min.z - margin;
}
bool finite(Vector3 p) {
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}
} // namespace

std::filesystem::path WesternScene::assetDirectory() {
    const auto packaged = std::filesystem::path(GetApplicationDirectory()) / "assets/western";
    return std::filesystem::is_regular_file(packaged / "western.glb")
               ? packaged
               : sourceAssetDirectory() / "western";
}
WesternScene::~WesternScene() {
    unload();
}
void WesternScene::unload() {
    canyonProps_.unload();
    clearTerrain();
    ground_.unload();
    lighting_.unload();
    std::set<unsigned int> textures;
    for (int i = 0; i < model_.materialCount; ++i)
        for (int map = MATERIAL_MAP_ALBEDO; map <= MATERIAL_MAP_BRDF; ++map) {
            const auto texture = model_.materials[i].maps[map].texture;
            if (texture.id && texture.id != rlGetTextureIdDefault() && textures.insert(texture.id).second)
                UnloadTexture(texture);
        }
    if(scrub_.meshCount) UnloadModel(scrub_);
    scrub_={};
    if (model_.meshCount)
        UnloadModel(model_);
    if (shader_.id)
        UnloadShader(shader_);
    model_ = {};
    shader_ = {};
    assets_ = {};
    placements_.clear();
    allPlacements_.clear();
    occluders_.clear();
    for (auto &batch : batches_)
        batch.clear();
    lastArena_ = nullptr;
    attempted_ = false;
    occlusion_ = {};
}
bool WesternScene::load(const std::filesystem::path &directory) {
    unload();
    attempted_ = true;
    std::ifstream catalog(directory / "western.catalog");
    std::string magic;
    int version = 0;
    if (!(catalog >> magic >> version) || magic != "DEATHWARD_WESTERN" || version != 1 ||
        !std::filesystem::is_regular_file(directory / "western.glb")) {
        TraceLog(LOG_WARNING, "WESTERN: Asset pack unavailable; using primitive scenery");
        return false;
    }
    std::array<bool, Names.size()> found{};
    std::string name;
    bool valid = true;
    int expectedMeshes = 0;
    while (catalog >> name) {
        Asset asset;
        if (!(catalog >> asset.firstMesh >> asset.meshCount >> asset.bounds.min.x >> asset.bounds.min.y >>
              asset.bounds.min.z >> asset.bounds.max.x >> asset.bounds.max.y >> asset.bounds.max.z)) {
            valid = false;
            break;
        }
        const auto it = std::find(Names.begin(), Names.end(), name);
        if (it == Names.end() || asset.firstMesh != expectedMeshes || asset.meshCount <= 0 ||
            !finite(asset.bounds.min) || !finite(asset.bounds.max) ||
            asset.bounds.max.x <= asset.bounds.min.x || asset.bounds.max.z <= asset.bounds.min.z ||
            asset.bounds.max.y < asset.bounds.min.y) {
            valid = false;
            break;
        }
        const auto index = size_t(it - Names.begin());
        if (found[index]) {
            valid = false;
            break;
        }
        found[index] = true;
        assets_[index] = asset;
        expectedMeshes += asset.meshCount;
    }
    valid = valid && std::all_of(found.begin(), found.end(), [](bool v) { return v; });
    if (valid) {
        model_ = LoadModel((directory / "western.glb").string().c_str());
        valid = model_.meshCount == expectedMeshes;
    }
    for (size_t iAsset=0;iAsset<Names.size();++iAsset) {
        const auto &asset=assets_[iAsset];
        if (!valid)
            break;
        BoundingBox actual = GetMeshBoundingBox(model_.meshes[asset.firstMesh]);
        for (int i = asset.firstMesh; i < asset.firstMesh + asset.meshCount; ++i) {
            const auto &mesh = model_.meshes[i];
            if (!mesh.vertices || !mesh.normals || !mesh.texcoords || model_.meshMaterial[i] <= 0 ||
                model_.meshMaterial[i] >= model_.materialCount) {
                valid = false;
                break;
            }
            const auto bounds = GetMeshBoundingBox(mesh);
            actual.min = Vector3Min(actual.min, bounds.min);
            actual.max = Vector3Max(actual.max, bounds.max);
        }
        valid = valid && finite(actual.min) && finite(actual.max) &&
                distance(actual.min, asset.bounds.min) < 0.01f &&
                distance(actual.max, asset.bounds.max) < 0.01f;
    }
    if (valid) {
        auto fragment = withPlayerOcclusion(
            MissionLighting::withShadows(GroundSurface::withDetail(FragmentShader).c_str()).c_str());
        fragment.insert(fragment.find("void main()"),CanyonMaterial);
        shader_ = loadWorldShader(VertexShader, fragment.c_str());
        shader_.locs[SHADER_LOC_MAP_METALNESS] = GetShaderLocation(shader_, "shadowMap");
        shader_.locs[SHADER_LOC_MAP_OCCLUSION] = GetShaderLocation(shader_, "groundSoil");
        valid = shader_.id && shader_.id != rlGetShaderIdDefault();
    }
    if (!valid) {
        TraceLog(LOG_WARNING, "WESTERN: Invalid asset catalog, model or shader; using primitive scenery");
        unload();
        attempted_ = true;
        return false;
    }
    shader_.locs[SHADER_LOC_MATRIX_MODEL] = GetShaderLocationAttrib(shader_, "instanceTransform");
    for (int i = 0; i < model_.materialCount; ++i) {
        model_.materials[i].shader = shader_;
        auto &texture = model_.materials[i].maps[MATERIAL_MAP_ALBEDO].texture;
        if (texture.id && texture.id != rlGetTextureIdDefault()) {
            GenTextureMipmaps(&texture);
            SetTextureFilter(texture, TEXTURE_FILTER_TRILINEAR);
        }
    }
    TraceLog(LOG_INFO, "WESTERN: Ready, %d textured assets in %d mesh batches", int(assets_.size()),
             model_.meshCount);
    return true;
}
Matrix WesternScene::placementTransform(Box source, const WesternPlacement &placement) {
    const Vector3 sourceSize = sub(source.max, source.min),
                  size = sub(placement.bounds.max, placement.bounds.min);
    const bool quarterTurn = std::abs(std::sin(placement.yaw)) > 0.5f;
    Vector3 scale{(quarterTurn ? size.z : size.x) / sourceSize.x,
                  sourceSize.y > 0.001f ? size.y / sourceSize.y : 1,
                  (quarterTurn ? size.x : size.z) / sourceSize.z};
    if (placement.naturalScale > 0)
        scale = {placement.naturalScale, placement.naturalScale, placement.naturalScale};
    const Vector3 origin{(source.min.x + source.max.x) / 2, source.min.y, (source.min.z + source.max.z) / 2};
    const Vector3 position{(placement.bounds.min.x + placement.bounds.max.x) / 2, placement.bounds.min.y,
                           (placement.bounds.min.z + placement.bounds.max.z) / 2};
    auto transform = MatrixMultiply(MatrixTranslate(-origin.x, -origin.y, -origin.z),
                                    MatrixScale(scale.x, scale.y, scale.z));
    transform = MatrixMultiply(transform, MatrixRotateY(placement.yaw));
    return MatrixMultiply(transform, MatrixTranslate(position.x, position.y, position.z));
}
void WesternScene::prepare(const Arena &arena) {
    if (!attempted_)
        load();
    if (!loaded() && !arena.canyon)
        return;
    // A live resize retains the expedition seed and Arena address. Mine rooms
    // have no terrain pointer to invalidate their geometry cache.
    uint64_t layoutSignature=14695981039346656037ULL;
    for(const auto &room:arena.rooms)for(float coordinate:{room.bounds.min.x,room.bounds.min.z,room.bounds.max.x,room.bounds.max.z})
        {layoutSignature^=std::bit_cast<uint32_t>(coordinate);layoutSignature*=1099511628211ULL;}
    // The mine planner reserves the plants actually shown at this density.
    if (arena.isCanyonFloor() && arena.rails)
        layoutSignature ^= uint64_t(vegetationDensity_);
    if (lastLayoutSignature_!=layoutSignature || lastArena_ != &arena || lastSeed_ != arena.visualSeed || lastTheme_ != arena.theme ||
        terrainField_ != arena.canyon ||
        (arena.isCanyonFloor() && canyonAppearance_ && canyonAppearance_->parameters.extendCliffs != extendCliffs_)) {
        lighting_.setBasinSun(arena.isCanyonJunction());
        GroundPlan plan;
        generate(arena, plan);
        std::vector<Box> groundRocks;
        for (const auto &p : placements_)
            if ((p.asset == WesternAsset::RockA || p.asset == WesternAsset::RockB) && p.bounds.min.y < .2f)
                groundRocks.push_back(p.bounds);
        ground_.prepare(arena, groundRocks, plan.trails.deposits);
        // The extra sediment belongs to the soil atlas only. Existing prop
        // and plant planners must see the same creek with either setting.
        plan.trails.deposits.resize(plan.trails.deposits.size() - plan.basinSamples);
        if (terrainMaterial_.maps) {
            terrainMaterial_.maps[MATERIAL_MAP_OCCLUSION].texture = ground_.texture();
            terrainMaterial_.maps[MATERIAL_MAP_HEIGHT].texture = ground_.slideTexture();
            terrainMaterial_.maps[MATERIAL_MAP_EMISSION].texture = ground_.trailTexture();
        }
        Random densityRandom(arena.visualSeed ^ 0x7665676574617465ULL);
        Random extraDensityRandom(arena.visualSeed ^ 0x64656e7365353030ULL);
        int plantThreshold=0;
        for (auto &p : placements_)
            if (isCrown(p.asset)) {
                // Leaves immediately follow their root. Density hides the
                // whole group, including shadows, without another RNG draw.
                p.vegetationLevel=plantThreshold;
            } else if (arena.isCanyonJunction() && isVegetation(p.asset)) {
                const bool extra = p.vegetationLevel > 100;
                const int threshold = (extra ? 251 : 1) + int((extra ? extraDensityRandom : densityRandom).bounded(250));
                // Thin valley plants after the normal roll. Every later plant keeps
                // its seeded threshold and every crown follows its own root.
                plantThreshold=p.vegetationLevel=int(std::ceil(threshold/p.plantDensity));
            } else if (isVegetation(p.asset))
                p.vegetationLevel = (p.vegetationLevel ? p.vegetationLevel : 1) +
                    int((p.vegetationLevel>200?extraDensityRandom:densityRandom).bounded(100));
        // Reuse the rolled density thresholds, including for any new shrub leaves.
        if (arena.isCanyonFloor() && canyonAppearance_ && canyonAppearance_->parameters.enabled &&
            canyonAppearance_->crossing) {
            if (creekStyles_.riverbankPlants && canyonAppearance_->ford)
                CanyonRiverPlants(arena, *canyonAppearance_, *this, placements_).apply();
            if (creekStyles_.cliffStones || creekStyles_.riverbankStones) {
                // Stone groups use the original trail footprints so a bend cannot reroll the scenery.
                const auto trails = std::span(plan.trails.deposits).first(plan.beforeBend);
                CanyonStoneDeposits(arena, *canyonAppearance_, *this, placements_, trails).apply(creekStyles_);
            }
        }
        allPlacements_ = std::move(placements_);
        const auto bend=BlindBend::read(arena);
        const Box reserved=bend?bend->reservation():Box{};
        applyVegetationDensity();
        canyonProps_.clear();
        if (arena.isCanyonFloor() && canyonAppearance_ && canyonAppearance_->parameters.enabled) {
            std::vector<Box> scenery;
            if(bend)scenery.push_back(reserved);
            for (const auto &p : placements_)
                if (!isCrown(p.asset) && p.bounds.min.y <= 2.9f && p.bounds.max.y >= .245f)
                    scenery.push_back(p.bounds);
            const auto stops = CanyonMineApproach::plan(arena, *canyonAppearance_, plan.trails.deposits, scenery);
            for (const auto &stop : stops) {
                const float r = CanyonMineApproach::radius(stop.stage);
                scenery.push_back({sub(stop.position, {r,0,r}), add(stop.position, {r,3,r})});
            }
            // Reserve even dormant plants so live density changes cannot grow
            // a cactus through a wreck or move the props beside the player.
            for (const auto &p : allPlacements_)
                if (p.vegetationLevel > vegetationDensity_ && !isCrown(p.asset) &&
                    p.bounds.min.y <= 2.9f && p.bounds.max.y >= .245f)
                    scenery.push_back(p.bounds);
            const auto sites = CanyonTrailScenes::plan(arena, *canyonAppearance_, plan.trails, scenery);
            canyonProps_.prepare(stops, sites);
            int cactusRoom = -1;
            if (creekStyles_.cactusValley) {
                auto plants = CanyonCactusValley(arena, *canyonAppearance_, *this, plan.trails.deposits,
                                                 vistas_, canyonProps_, allPlacements_).plan();
                if (!plants.empty()) cactusRoom = plants.front().decorationRoom;
                allPlacements_.insert(allPlacements_.end(), plants.begin(), plants.end());
                applyVegetationDensity();
            }
            if (loaded() && (creekStyles_.collapsedCanyon || creekStyles_.desertOasis ||
                             creekStyles_.erodedSandstone || creekStyles_.abandonedSettlement ||
                             creekStyles_.ancientRuins))
                addRoomScenery(arena, plan, cactusRoom);
        }
        // Add wind pockets last. Their grasses have independent density
        // thresholds, and their stones must not reserve other scenery sites.
        if (!plan.windDetails.empty()) {
            allPlacements_.insert(allPlacements_.end(),plan.windDetails.begin(),plan.windDetails.end());
            applyVegetationDensity();
        }
        if(auto* routes=highRoutes::get(arena)){
            groundPlateauProps(*routes,*canyonAppearance_,allPlacements_);
            applyVegetationDensity();
        }
        // Junction generation skips the legacy story-prop pass. Structural
        // cover must follow collision bounds, never a scenery-only height shift.
        if(bend) {
            // Remove only local cosmetic dressing after all density rolls.
            // Structural cover is drawn and picked at its exact collision faces.
            const auto *routes=highRoutes::get(arena);
            std::erase_if(allPlacements_,[&](const WesternPlacement &p){
                if(routes && routes->hasSolid(mul(add(p.bounds.min,p.bounds.max),.5f)))return false;
                return (p.decorationRoom>=0 || isVegetation(p.asset)) && overlaps(p.bounds,reserved);
            });
            applyVegetationDensity();
        } else if (loaded() && arena.isCanyonJunction() && !arena.storyProps.empty()) {
            for (const auto &prop : arena.storyProps)
                if (prop.kind == StoryPropKind::SplitRock)
                    allPlacements_.push_back({WesternAsset::RockA, prop.bounds});
            applyVegetationDensity();
        }
        lastArena_ = &arena;
        lastSeed_ = arena.visualSeed;
        lastLayoutSignature_=layoutSignature;
        lastTheme_ = arena.theme;
        if (arena.canyon) {
            int triangles = terrainBase_.triangleCount;
            for (const auto &chunk : terrain_)
                triangles += chunk.mesh.triangleCount;
            TraceLog(LOG_INFO,
                     "CANYON_RENDER: enabled=%d triangles=%d chunks=%d instances=%d vegetation=%d density=%d",
                     canyonAppearance_ && canyonAppearance_->parameters.enabled, triangles,
                     int(terrain_.size()), int(placements_.size()), vegetationCount(), vegetationDensity_);
        }
    }
}
void WesternScene::setVegetationDensity(int percent) {
    percent = std::clamp(percent, 0, VisualSettings::MaxVegetation);
    if (vegetationDensity_ == percent)
        return;
    vegetationDensity_ = percent;
    // The distant plants are baked into the bank and its static shadow.
    if(hasVista())lastArena_=nullptr;
    applyVegetationDensity();
}
void WesternScene::applyVegetationDensity() {
    contacts_.clear();
    placements_.clear();
    for (const auto &p : allPlacements_)
        if (!p.hiddenByTerrain && p.vegetationLevel <= vegetationDensity_)
            placements_.push_back(p);
    occluders_.clear();
    for (auto &batch : batches_)
        batch.clear();
    lighting_.invalidate();
}
int WesternScene::vegetationCount() const {
    return int(std::count_if(placements_.begin(), placements_.end(),
                             [](const auto &p) { return isVegetation(p.asset) && !isCrown(p.asset); }));
}
void WesternScene::generate(const Arena &arena, GroundPlan &plan) {
    placements_.clear();
    clearTerrain();
    lighting_.invalidate();
    if (arena.theme == MissionTheme::Canyon && arena.canyon) {
        generateCanyon(arena, plan);
        if (arena.isCanyonJunction()) {
            if (!loaded()) return;
            auto place = [&](WesternAsset asset,Vector3 base,float yaw,float scale,int owner=0) {
                const auto size = mul(sub(assetBounds(asset).max,assetBounds(asset).min),scale);
                const float c=std::abs(std::cos(yaw)),s=std::abs(std::sin(yaw));
                const Vector3 pad{(size.x*c+size.z*s)*.5f,0,(size.z*c+size.x*s)*.5f};
                const bool solid=owner==0 && (asset==WesternAsset::Cart || asset==WesternAsset::Crate);
                placements_.push_back({asset,{sub(base,pad),add(add(base,pad),{0,size.y,0})},yaw,false,solid?-1:owner,scale});
            };
            if (arena.isCanyonCrossing()) {
                using C=CanyonCrossing;
                const auto &crossing=*arena.canyon->basin()->crossing;
                const auto lamp=assetBounds(WesternAsset::Lantern);
                // generateCanyon registered the four river lights alongside
                // their supports. The trestle and mesa lamps follow below.
                for(const auto &light:crossingLanterns_) {
                    place(WesternAsset::Lantern,sub(light.center,{0,.31f*light.size,0}),0,
                          .69f*light.size/(lamp.max.y-lamp.min.y),-1);
                    placements_.back().lamp=WesternPlacement::Lamp::Fixed;
                }
                auto lantern=[&](Vector3 center,float size,int owner,float yaw) {
                    const float height=.69f*size;
                    place(WesternAsset::Lantern,sub(center,{0,.31f*size,0}),yaw,height/(lamp.max.y-lamp.min.y),owner);
                    placements_.back().lamp=WesternPlacement::Lamp::Fixed;
                    crossingLanterns_.push_back({center,size,yaw});
                };
                if(const auto &pier=canyonAppearance_->ford;pier && pier->landing()) {
                    // A small freight stop against the back of the landing.
                    // The turning apron and both moorings remain unobstructed.
                    const auto &f=*pier;
                    const float yaw=std::atan2(f.across.x,f.across.z);
                    for(const auto &load:CanyonFord::cargo) {
                        using Cargo=CanyonFord::Cargo;
                        const auto asset=load.kind==Cargo::Barrel?WesternAsset::Barrel:
                                         load.kind==Cargo::Sacks?WesternAsset::Sacks:WesternAsset::Crate;
                        auto at=f.at(load.x,f.halfSpan+load.z);
                        at.y=canyonAppearance_->height(at.x,at.z);
                        const auto bounds=assetBounds(asset);
                        place(asset,at,yaw+load.yaw,load.height/(bounds.max.y-bounds.min.y),f.room);
                        placements_.back().contact=CanyonContact::scenery(at,load.height*1.35f);
                        if(load.lantern)lantern(add(at,{0,load.height+.31f*.88f,0}),.88f,f.room,yaw+.3f);
                    }
                }
                // The source centres each light 1.4 above the bridge at
                // the outer posts. Fit the existing lantern to the flat cut.
                for(float x:{-6.f,6.f}) for(float z:{-1.56f,1.56f}) {
                    const float y=crossing.deck(x);
                    place(WesternAsset::Lantern,{x,y+1.13f,z},0,.69f*.78f/(lamp.max.y-lamp.min.y),-1);
                    placements_.back().lamp=WesternPlacement::Lamp::Deck;
                    crossingLanterns_.push_back({{x,y+1.4f,z},.78f});
                }
                const auto* routes=highRoutes::get(arena);
                auto detail=[&](int room,Vector3 p,float yaw,const MesaAnchor &anchor) {
                    if(routes&&routes->inLanding(room,p,anchor.radius))return;
                    const bool cactus=anchor.kind==MesaDetail::Cactus;
                    const auto asset=cactus ? WesternAsset::FlowerCactus : WesternAsset::RockA;
                    const auto bounds=assetBounds(asset);
                    const auto size=sub(bounds.max,bounds.min);
                    // Source rock centres sit at cap height. Bury each
                    // native base to expose the corresponding upper half.
                    const float scale=cactus ? anchor.height/size.y : 2*anchor.radius/std::max(size.x,size.z);
                    if(cactus) p.y-=.12f;
                    else p.y+=anchor.height-scale*size.y;
                    place(asset,p,anchor.yaw+yaw,scale,room);
                };
                if(routes)for(const auto& rock:routes->talus)
                    detail(-2,rock.p,0,{MesaDetail::RimRock,{},rock.r,rock.r*.91f,rock.yaw});
                if(routes)for(auto& link:routes->links)for(int side:{0,1})for(float z:{-1.56f,1.56f}){
                    auto& part=link.end(side);
                    auto p=part.point(side?part.length:0,z);
                    place(WesternAsset::Lantern,add(p,{0,1.13f,0}),0,.69f*.78f/(lamp.max.y-lamp.min.y),-1);
                    placements_.back().lamp=WesternPlacement::Lamp::Deck;
                    crossingLanterns_.push_back({add(p,{0,1.4f,0}),.78f});
                }
                float cactusYaw=0;
                for (auto room : {C::West,C::East}) {
                    auto centre=arena.rooms[room].center;
                    centre.y-=.85f;
                    const float yaw=dressMesa(crossing,arena.visualSeed,room,[&](MesaAnchor anchor) {
                        detail(room,add(centre,anchor.local),0,anchor);
                    });
                    if(room==C::East)cactusYaw=yaw;
                }
                for(const auto &r:crossing.rises) {
                    const float yaw=r.turn()?Pi*.5f:0;
                    const float h=r.profile.height;
                    for(int stair=0;stair<r.stairCount();++stair)for(int side:{-1,1})
                        lantern(r.stairWorld(stair,side*canyonSlope::LanternOffset,h+1.03f,r.lip()),.7f,r.room,
                                stair?-Pi*.5f:yaw);
                    dressLookout(r,arena.visualSeed,[&](MesaAnchor a) {
                        detail(r.room,r.world(a.local.x,h,a.local.z),yaw,a);
                    },[&](float u,float v,float rotation,float length) {
                        if(routes&&routes->inLanding(r.room,r.world(u,h,v),length*.5f))return;
                        const auto asset=WesternAsset::Fence;
                        const auto box=assetBounds(asset);
                        place(asset,r.world(u,h-.05f,v),yaw+rotation,length/(box.max.x-box.min.x),r.room);
                    });
                    for(auto site:canyonEncounter::cover(r.kind)) {
                        const auto asset=site.x>0?WesternAsset::Barrel:WesternAsset::RockA;
                        placements_.push_back({asset,canyonEncounter::coverBox(r,site),yaw,false,r.room});
                        placements_.back().contact=CanyonContact::scenery(r.site(site.x,h,site.y),3.5f);
                    }
                    if(r.kind==0) {
                        // The tank is a four-sided cone of radius 2.25 with
                        // a 45 degree turn. Fit the Synty tower to its span.
                        const float half=2.25f/std::sqrt(2.f);
                        const auto base=r.site(-3,h,-4.94f);
                        placements_.push_back({WesternAsset::WaterTower,
                            {sub(base,{half,0,half}),add(base,{half,4.85f,half})},yaw,false,r.room});
                        lantern(r.site(-2,h+3.4f,-3.94f),1,r.room,yaw);
                    }
                    if(r.kind==13) {
                        // main.js wagon(top,-3.3,-4.55,.65). The last
                        // argument is the local rotation in radians. The
                        // Synty two-wheel cart's bed is .56 behind its pivot.
                        const float heading=yaw+.65f;
                        const auto base=r.site(-3.3f,h,-4.55f);
                        auto at=[&](Vector3 p){return add(base,rotateY(p,heading));};
                        const float fit=std::min(1.f,r.scale);
                        const float scale=1.68f*fit,bed=.62f*scale;
                        place(WesternAsset::Cart,at({0,0,.56f*scale}),heading,scale,r.room);
                        placements_.back().contact=CanyonContact::scenery(base,5);
                        place(WesternAsset::Barrel,at({0,bed,-.55f*fit}),heading,1.15f*fit,r.room);
                        place(WesternAsset::Crate,at({0,bed,.83f*fit}),heading,1.32f*fit,r.room);
                        lantern(at(mul({.89f,2,1.59f},fit)),fit,r.room,heading);
                        for(int i=0;i<4;++i) {
                            const auto p=r.site(1.8f+i*1.17f,h,-4.74f+i*.39f);
                            placements_.push_back({WesternAsset::Barrel,
                                {sub(p,{.58f*fit,0,.58f*fit}),add(p,{.58f*fit,1.37f*fit,.58f*fit})},yaw,false,r.room});
                        }
                    }
                    if(r.kind==9) {
                        // main.js lookout() stone causeway and lintel. Fit the
                        // native sandstone blocks and lanterns to the cap.
                        auto block=[&](float x,float y,float z,float w,float height,float depth) {
                            const auto p=r.world(x,h+y,z);
                            const Vector3 half{w*.5f,height*.5f,depth*.5f};
                            placements_.push_back({WesternAsset::Sandstone,{sub(p,half),add(p,half)},0,false,r.room});
                        };
                        // Add or remove rows, keeping the road at the
                        // same width on a smaller plateau.
                        const auto post=canyonEncounter::TemplePost;
                        for(int side:{-1,1}) {
                            for(int j=-int(std::round(10*r.scale));j<=canyonSlope::lastRow(r,0);++j)
                                block(side*.83f,.015f,j*1.1f,1.59f,.055f,1.04f);
                            if(r.west>=0)for(int j=2;j<=canyonSlope::lastRow(r,1);++j)
                                block(-j*1.1f,.015f,r.turnZ()+side*.83f,1.04f,.055f,1.59f);
                            for(int j=0;j<3;++j) block(side*2.85f*r.scale,.28f+j*.55f,-11.5f*r.scale,1.23f,.56f,1.2f);
                            lantern(r.site(side*2.85f,h+1.68f,-11.5f),1,r.room,yaw);
                            for(int j=0;j<5;++j) block(side*post.x*r.scale,.36f+j*.72f,post.y*r.scale,1.4f,.72f,1.4f);
                        }
                        block(0,3.98f,post.y*r.scale,2*post.x*r.scale+1.5f,.76f,1.4f);
                    }
                }
                // main.js buildTrestle() adds these after the scatter. They
                // are scenery, like the source barrels outside blocks[].
                // Keep the crate out of the solid story-prop and loot paths.
                auto cargo=[&](int room,WesternAsset asset,float x,float z,float width,float height) {
                    const auto foot=add(arena.rooms[room].center,{x,-.85f,z});
                    const Vector3 half{width*.5f,0,width*.5f};
                    placements_.push_back({asset,{sub(foot,half),add(add(foot,half),{0,height,0})},0,false,room});
                };
                cargo(C::West,WesternAsset::Barrel,-5.3f,2.5f,1.16f,1.37f);
                cargo(C::East,WesternAsset::Crate,4.8f,-2.6f,1.62f,1.7f);
                cargo(C::East,WesternAsset::Barrel,4.9f,-1,1.16f,1.37f);
                // Keep the density draws for the existing desert and rims
                // in their original order. This cactus is the last root.
                detail(C::East,add(arena.rooms[C::East].center,{4.7f,-.85f,3.5f}),0,
                       {MesaDetail::Cactus,{},.88f,3.8f*.88f,cactusYaw});
            }
            for (const auto &prop : arena.floorProps) {
                if (prop.kind == StoryPropKind::Rail)
                    continue; // Isolated remnants. The boss yard owns its connected rails.
                auto p=mul(add(prop.bounds.min,prop.bounds.max),.5f);
                p.y=0;
                if (prop.kind==StoryPropKind::Cart) {
                    place(WesternAsset::Cart,p,Pi*.5f,1);
                    placements_.back().contact=CanyonContact::scenery(p,5);
                    place(WesternAsset::Barrel,add(p,{-.46f,.55f,0}),0,.75f);
                    place(WesternAsset::Sacks,add(p,{.42f,0,1.14f}),-.18f,.93f);
                } else if (prop.kind==StoryPropKind::Crate) {
                    place(WesternAsset::Crate,p,0,1);
                    place(WesternAsset::Lantern,add(p,{0,.844f,0}),.34f,1);
                } else {
                    const auto asset=prop.kind==StoryPropKind::Timber?WesternAsset::Woodpile:WesternAsset::RockA;
                    placements_.push_back({asset,prop.bounds});
                }
            }
            if(const auto &camp=canyonAppearance_->camp) {
                place(WesternAsset::Woodpile,camp->wood,.12f,.31f);
                const auto toward=unit(sub(camp->wood,camp->ring));
                const auto twig=add(camp->ring,mul(toward,1.08f));
                place(WesternAsset::StickA,twig,.78f,.51f);
                place(WesternAsset::StickB,add(twig,{.18f,0,.11f}),-.46f,.44f);
            }
            if(arena.isCanyonFloor()) {
                // main.js landmark(5) groups an animal's remains along a
                // diagonal. Keep each whole scene off active pads and trails.
                for(int room=5;room<arena.roomCount();++room) {
                    const auto &r=arena.rooms[room];
                    if(r.secret || r.kind!=RoomKind::Combat || r.center.y>2.85f) continue;
                    const Vector3 center{r.center.x-6,0,r.center.z-4};
                    auto clear=[&](int i) {
                        auto p=add(center,{.94f*i,0,.28f*i});
                        const auto road=canyonAppearance_->surface.roadSample(p);
                        return road.distance>road.width+1 && canyonAppearance_->supports(p,.94f,.03f) &&
                               !arena.blocked({p.x,.85f,p.z},.94f) && planarDistance(p,r.reward)>2 &&
                               std::none_of(arena.breakables.begin(),arena.breakables.end(),[&](const auto &b) {
                                   return sphereBox(p,.94f,b.bounds);
                               });
                    };
                    if(!clear(-2) || !clear(-1) || !clear(0) || !clear(1) || !clear(2)) continue;
                    for(int i=-2;i<=1;++i) {
                        auto p=add(center,{.94f*i,0,.28f*i});
                        place(WesternAsset::Bones,p,-.29f+i*.17f,.8f,room);
                    }
                    place(WesternAsset::Skull,add(center,{1.88f,0,.56f}),1.23f,1.29f,room);
                    break;
                }
                const auto p=arena.exit;
                placements_.push_back({WesternAsset::Lantern,
                    {{p.x-.22f,1.96f,p.z-.14f},{p.x+.22f,2.61f,p.z+.14f}}});
            }
            return;
        }
        auto props=arena.storyProps;props.insert(props.end(),arena.floorProps.begin(),arena.floorProps.end());
        for(const auto &prop:props) {
            if (prop.kind == StoryPropKind::Rail) continue;
            const auto asset=prop.kind==StoryPropKind::Cart?WesternAsset::Cart:
                prop.kind==StoryPropKind::SplitRock?WesternAsset::RockA:
                prop.kind==StoryPropKind::Timber?WesternAsset::Woodpile:WesternAsset::Crate;
            placements_.push_back({asset,prop.bounds});
        }
        generateRoomDecorations(arena);
        // Canyon generation returns before the mine dressing below. Keep the
        // two endpoint lantern bodies present above their existing supports.
        for(auto p:{arena.entrance,arena.exit})
            placements_.push_back({WesternAsset::Lantern,
                {{p.x-.22f,1.96f,p.z-.14f},{p.x+.22f,2.61f,p.z+.14f}}});
        return;
    }
    Random random(arena.visualSeed ^ 0x7765737465726e31ULL);
    auto place = [&](WesternAsset asset, Box box, float yaw = 0, bool exterior = false) {
        placements_.push_back({asset, box, yaw, exterior});
    };
    for (auto floor : arena.floors) {
        floor.min.y = floor.max.y = -0.015f;
        place(WesternAsset::Floor, floor);
    }
    for (const auto &wall : arena.boundaryWalls) {
        const auto size = sub(wall.max, wall.min);
        const bool alongX = size.x > size.z;
        const float span = alongX ? size.x : size.z;
        const int panels = std::max(1, int(std::ceil(span / 3.2f)));
        for (int i = 0; i < panels; ++i) {
            Box panel = wall;
            panel.min.y = 0;
            if (alongX) {
                panel.min.x = wall.min.x + span * float(i) / panels;
                panel.max.x = wall.min.x + span * float(i + 1) / panels;
            } else {
                panel.min.z = wall.min.z + span * float(i) / panels;
                panel.max.z = wall.min.z + span * float(i + 1) / panels;
            }
            place(WesternAsset::Fence, panel, alongX ? 0 : Pi / 2);
        }
    }
    for (const auto &cover : arena.obstacles) {
        const auto size = sub(cover.max, cover.min);
        // Fill the existing solid cover volume with fitted crate stacks. Material,
        // rotation and stack divisions vary without changing collision or navigation.
        const int nx = std::max(1, int(std::round(size.x / 1.4f)));
        const int nz = std::max(1, int(std::round(size.z / 1.4f)));
        const int ny = std::max(1, int(std::round(size.y / 1.2f)));
        for (int x = 0; x < nx; ++x)
            for (int z = 0; z < nz; ++z)
                for (int y = 0; y < ny; ++y) {
                    Box cell{{cover.min.x + size.x * x / nx, cover.min.y + size.y * y / ny,
                              cover.min.z + size.z * z / nz},
                             {cover.min.x + size.x * (x + 1) / nx, cover.min.y + size.y * (y + 1) / ny,
                              cover.min.z + size.z * (z + 1) / nz}};
                    place(WesternAsset::Crate, cell, float(random.bounded(4)) * Pi / 2);
                }
    }
    for (const auto &passage : arena.passages) {
        const auto direction = unit(sub(passage.to, passage.from));
        const bool alongX = std::abs(direction.x) > 0.5f;
        const float span = distance(passage.from, passage.to);
        const int segments = std::max(1, int(std::ceil(span / 9.8f)));
        for (int i = 0; i < segments; ++i) {
            const auto center = add(passage.from, mul(direction, span * (float(i) + 0.5f) / segments));
            const float half = span / segments / 2;
            Box rail{{center.x - (alongX ? half : 1.65f), 0.005f, center.z - (alongX ? 1.65f : half)},
                     {center.x + (alongX ? half : 1.65f), 0.19f, center.z + (alongX ? 1.65f : half)}};
            place(WesternAsset::Rail, rail, alongX ? Pi / 2 : 0);
        }
        const Vector3 side{-direction.z, 0, direction.x};
        for (auto end : {passage.from, passage.to})
            for (float offset : {-3.5f, 3.5f}) {
                const auto p = add(end, mul(side, offset));
                place(WesternAsset::Lantern,
                      {{p.x - 0.22f, 1.96f, p.z - 0.14f}, {p.x + 0.22f, 2.61f, p.z + 0.14f}});
            }
    }
    for (auto p : {arena.entrance, arena.exit})
        place(WesternAsset::Lantern, {{p.x - 0.22f, 1.96f, p.z - 0.14f}, {p.x + 0.22f, 2.61f, p.z + 0.14f}});
    std::vector<Box> exterior;
    auto outside = [&](Box box) {
        for (const auto &floor : arena.floors)
            if (overlaps(box, floor, 0.65f))
                return false;
        for (const auto &other : exterior)
            if (overlaps(box, other, 0.6f))
                return false;
        return true;
    };
    auto exteriorPiece = [&](WesternAsset asset, Vector3 center, float scale, float yaw) {
        auto size = mul(sub(assetBounds(asset).max, assetBounds(asset).min), scale);
        if (std::abs(std::sin(yaw)) > 0.5f)
            std::swap(size.x, size.z);
        Box box{{center.x - size.x / 2, -0.02f, center.z - size.z / 2},
                {center.x + size.x / 2, size.y - 0.02f, center.z + size.z / 2}};
        if (!outside(box))
            return false;
        place(asset, box, yaw, true);
        exterior.push_back(box);
        return true;
    };
    constexpr std::array landmarks{WesternAsset::Saloon, WesternAsset::Jail, WesternAsset::Church,
                                   WesternAsset::Station, WesternAsset::WaterTower};
    constexpr std::array props{WesternAsset::Barrel, WesternAsset::Sacks, WesternAsset::Woodpile,
                               WesternAsset::Coffin, WesternAsset::Cart,  WesternAsset::Well,
                               WesternAsset::RockA,  WesternAsset::RockB, WesternAsset::CactusA,
                               WesternAsset::CactusB};
    for (const auto &room : arena.rooms) {
        for (int side = 0; side < 2; ++side) {
            const auto asset = landmarks[random.bounded(uint32_t(landmarks.size()))];
            const float scale = random.real(0.7f, 0.9f), yaw = side ? Pi / 2 : 0;
            const auto size = mul(sub(assetBounds(asset).max, assetBounds(asset).min), scale);
            for (int attempt = 0; attempt < 5; ++attempt) {
                auto center = room.center;
                if (side) {
                    center.x = room.bounds.min.x - size.z / 2 - 1.6f;
                    center.z += random.real(-8, 8);
                } else {
                    center.z = room.bounds.min.z - size.z / 2 - 1.6f;
                    center.x += random.real(-8, 8);
                }
                if (exteriorPiece(asset, center, scale, yaw))
                    break;
            }
        }
        for (int i = 0; i < 14; ++i) {
            const auto asset = props[random.bounded(uint32_t(props.size()))];
            auto center = room.center;
            const int side = int(random.bounded(4));
            if (side < 2) {
                center.x = (side ? room.bounds.max.x + 4 : room.bounds.min.x - 4);
                center.z = random.real(room.bounds.min.z - 3, room.bounds.max.z + 3);
            } else {
                center.z = (side == 2 ? room.bounds.max.z + 4 : room.bounds.min.z - 4);
                center.x = random.real(room.bounds.min.x - 3, room.bounds.max.x + 3);
            }
            exteriorPiece(asset, center, random.real(0.8f, 1.3f), float(random.bounded(4)) * Pi / 2);
        }
    }
    // Extra cacti use their own stream after all baseline scenery is fixed.
    Random extraCacti(arena.visualSeed ^ 0x6578747261636163ULL);
    const size_t baseline = placements_.size();
    for(int tier=1;tier<VisualSettings::MaxVegetation/100;++tier)
    for (size_t i = 0; i < baseline; ++i) {
        const auto original = placements_[i];
        if (original.asset != WesternAsset::CactusA && original.asset != WesternAsset::CactusB)
            continue;
        for (int attempt = 0; attempt < 12; ++attempt) {
            auto center = mul(add(original.bounds.min, original.bounds.max), .5f);
            center.x += extraCacti.real(-4, 4);
            center.z += extraCacti.real(-4, 4);
            if (exteriorPiece(original.asset, center, extraCacti.real(.8f, 1.3f),
                              float(extraCacti.bounded(4)) * Pi / 2)) {
                placements_.back().vegetationLevel = tier*100+1;
                break;
            }
        }
    }
    generateRoomDecorations(arena);
}
int WesternScene::decorationCount(int room) const {
    return int(std::count_if(placements_.begin(), placements_.end(), [&](const auto &p) {
        return !isCrown(p.asset) && p.decorationRoom >= 0 && (room < 0 || p.decorationRoom == room);
    }));
}
void WesternScene::generateRoomDecorations(const Arena &arena) {
    if (!loaded())
        return;
    const bool canyon = bool(arena.canyon);
    if (canyon && canyonAppearance_ && canyonAppearance_->parameters.enabled)
        return; // Terrain-aware candidates replace legacy floor dressing.
    auto distanceXZ = [](Vector3 a, Vector3 b) { return std::hypot(a.x - b.x, a.z - b.z); };
    auto routeDistance = [&](Vector3 p, Vector3 a, Vector3 b) {
        a.y = b.y = p.y = 0;
        const auto delta = sub(b, a);
        const float t = std::clamp(dot(sub(p, a), delta) / std::max(.001f, dot(delta, delta)), 0.f, 1.f);
        return distanceXZ(p, add(a, mul(delta, t)));
    };
    for (int index = 0; index < arena.roomCount(); ++index) {
        const auto &room = arena.rooms[size_t(index)];
        // A separate stream per room never consumes encounter, loot, terrain or
        // exterior-scenery randomness. Collected keys and open gates don't affect it.
        Random random(arena.visualSeed ^ 0x6465636f72617465ULL ^
                      (uint64_t(index + 1) * 0x9e3779b97f4a7c15ULL) ^ uint64_t(arena.theme));
        std::vector<Vector3> routes{room.entry, room.exit, room.objective};
        for (int link : room.passages) {
            const auto &passage = arena.passages[size_t(link)];
            routes.push_back(arena.doorPosition(link, passage.rooms[0] == index ? 0 : 1));
        }
        auto reserved = [&](Vector3 p, float radius) {
            if (canyon) {
                const auto road = arena.canyon->roadSample(p);
                if (road.distance < road.width + radius + .55f)
                    return true;
            }
            if (distanceXZ(p, room.center) < 3.5f + radius || distanceXZ(p, room.objective) < 3.5f + radius ||
                distanceXZ(p, arena.entrance) < 3 + radius || distanceXZ(p, arena.exit) < 3 + radius)
                return true;
            for (auto end : routes)
                if (distanceXZ(p, end) < 2.6f + radius || routeDistance(p, room.center, end) < 1.2f + radius)
                    return true;
            for (const auto &key : arena.keys)
                if (key.room == index && distanceXZ(p, key.position) < 2 + radius)
                    return true;
            const Box footprint{{p.x - radius, 0, p.z - radius}, {p.x + radius, 1, p.z + radius}};
            if (arena.supplyCache.room >= 0 && overlaps(footprint,arena.supplyCache.bounds,.5f))return true;
            for (const auto &prop:arena.breakables)if(overlaps(footprint,prop.bounds,.45f))return true;
            for (int link : room.passages)
                if (overlaps(footprint, arena.passages[size_t(link)].floor, 1.2f))
                    return true;
            return false;
        };
        auto ground = [&](Vector3 p, float halfX, float halfZ, float &height) {
            const Box footprint{{p.x - halfX - .15f, 0, p.z - halfZ - .15f},
                                {p.x + halfX + .15f, 1, p.z + halfZ + .15f}};
            if (footprint.min.x < room.bounds.min.x || footprint.max.x > room.bounds.max.x ||
                footprint.min.z < room.bounds.min.z || footprint.max.z > room.bounds.max.z)
                return false;
            for (const auto &cover : room.obstacles)
                if (overlaps(footprint, cover))
                    return false;
            for (const auto &wall : arena.boundaryWalls)
                if (overlaps(footprint, wall))
                    return false;
            float low = 100, high = -100;
            for (float x : {footprint.min.x, p.x, footprint.max.x})
                for (float z : {footprint.min.z, p.z, footprint.max.z}) {
                    if (!arena.contains({x, .85f, z}))
                        return false;
                    const float h = canyon ? arena.canyon->height(x, z) : -.015f;
                    if (canyon && h < -.015f)
                        return false; // Dry vegetation and litter stay out of water, including fords.
                    low = std::min(low, h);
                    high = std::max(high, h);
                }
            height = low - .012f;
            return high - low < .045f;
        };
        // Jittered candidates favour sheltered edges and cover. This avoids a
        // uniform carpet, and finite candidates bound generation time in any layout.
        std::vector<Vector3> edges, open;
        for (float x = room.bounds.min.x + 1; x < room.bounds.max.x - 1; x += 1.7f)
            for (float z = room.bounds.min.z + 1; z < room.bounds.max.z - 1; z += 1.7f) {
                const Vector3 p{x + random.real(-.6f, .6f), 0, z + random.real(-.6f, .6f)};
                float h = 0;
                if (reserved(p, .65f) || !ground(p, .6f, .6f, h))
                    continue;
                bool edge = false;
                for (auto offset : {Vector3{3, 0, 0}, {-3, 0, 0}, {0, 0, 3}, {0, 0, -3}}) {
                    const auto near = add(p, offset);
                    edge = edge || !arena.contains(near) || near.x < room.bounds.min.x ||
                           near.x > room.bounds.max.x || near.z < room.bounds.min.z ||
                           near.z > room.bounds.max.z;
                }
                for (const auto &cover : room.obstacles) {
                    const Vector3 nearest{std::clamp(p.x, cover.min.x, cover.max.x), 0,
                                          std::clamp(p.z, cover.min.z, cover.max.z)};
                    edge = edge || distanceXZ(p, nearest) < 3;
                }
                (edge ? edges : open).push_back(p);
            }
        auto shuffle = [&](auto &points) {
            for (size_t i = points.size(); i > 1; --i)
                std::swap(points[i - 1], points[random.bounded(uint32_t(i))]);
        };
        shuffle(edges);
        shuffle(open);
        edges.insert(edges.end(), open.begin(), open.end());
        const int patches = std::clamp(int(std::round(room.usableArea() / 80)), 5, 16);
        std::vector<Vector3> clusters;
        std::vector<Box> footprints;
        bool skull = false, bones = false;
        std::vector<WesternPlacement> grasses;
        auto placeMember = [&](WesternAsset asset, Vector3 anchor, int extra) {
            const auto source = sub(assetBounds(asset).max, assetBounds(asset).min);
            float span = random.real(.45f, .85f), maxHeight = .3f;
            if (asset == WesternAsset::GrassA || asset == WesternAsset::GrassB) {
                span = random.real(.75f, 1.3f);
                maxHeight = .65f;
            } else if (asset == WesternAsset::StickA || asset == WesternAsset::StickB) {
                span = random.real(.65f, 1.05f);
                maxHeight = .26f;
            }
            const float scale = std::min(span / std::max(source.x, source.z), maxHeight / source.y);
            const float yaw = random.real(0, 2 * Pi);
            const float c = std::abs(std::cos(yaw)), s = std::abs(std::sin(yaw));
            const float halfX = scale * (source.x * c + source.z * s) / 2;
            const float halfZ = scale * (source.x * s + source.z * c) / 2;
            for (int attempt = 0; attempt < (extra ? 32 : 10); ++attempt) {
                const float angle = random.real(0, 2 * Pi);
                const float radius = extra ? random.real(1, 3) : random.real(0, 1.25f);
                const auto p = add(anchor, {std::cos(angle) * radius, 0, std::sin(angle) * radius});
                float h = 0;
                if (reserved(p, std::hypot(halfX, halfZ)) || !ground(p, halfX, halfZ, h))
                    continue;
                const Box box{{p.x - halfX, h, p.z - halfZ},
                              {p.x + halfX, h + source.y * scale, p.z + halfZ}};
                if (std::any_of(footprints.begin(), footprints.end(),
                                [&](auto other) { return overlaps(box, other, .1f); }))
                    continue;
                placements_.push_back({asset, box, yaw, false, index, scale, extra ? extra*100+1 : 0});
                if (!extra && isVegetation(asset))
                    grasses.push_back(placements_.back());
                footprints.push_back(box);
                skull = skull || asset == WesternAsset::Skull;
                bones = bones || asset == WesternAsset::Bones;
                return true;
            }
            return false;
        };
        for (auto anchor : edges) {
            if (int(clusters.size()) >= patches)
                break;
            if (std::any_of(clusters.begin(), clusters.end(),
                            [&](auto other) { return distanceXZ(anchor, other) < 2.6f; }))
                continue;
            const auto before = footprints.size();
            const auto river = canyon ? arena.canyon->riverSample(anchor) : RiverSample{};
            const bool bank = river.distance < river.width + 4.f;
            const int pieces = 3 + int(random.bounded(3));
            for (int member = 0; member < pieces; ++member) {
                const int choice = int(random.bounded(100));
                WesternAsset asset;
                if (choice < (bank ? 18 : canyon ? 46 : 25))
                    asset = random.bounded(2) ? WesternAsset::GrassA : WesternAsset::GrassB;
                else if (choice < (bank ? 80 : canyon ? 74 : 50))
                    asset = random.bounded(3) ? WesternAsset::RockA : WesternAsset::RockB;
                else if (choice < 93)
                    asset = random.bounded(2) ? WesternAsset::StickA : WesternAsset::StickB;
                else
                    asset = choice < 96 ? WesternAsset::Skull : WesternAsset::Bones;
                if ((asset == WesternAsset::Skull && skull) || (asset == WesternAsset::Bones && bones))
                    asset = WesternAsset::RockA;
                placeMember(asset, anchor, false);
            }
            if (footprints.size() > before)
                clusters.push_back(anchor);
        }
        // Add candidates through 500% only after baseline debris and vegetation
        // are fixed. Lower settings are stable subsets of this same candidate pool.
        for(int tier=1;tier<VisualSettings::MaxVegetation/100;++tier)
        for (const auto &grass : grasses) {
            const auto anchor = mul(add(grass.bounds.min, grass.bounds.max), .5f);
            placeMember(grass.asset, anchor, tier);
        }
    }
}
void WesternScene::updateDrawState(Vector3 focus) {
    updateTerrainOcclusion();
    occluders_.clear();
    contacts_.clear();
    litLamps_.clear();
    deckLamps_.clear();
    if (!loaded())
        return;
    for (auto &batch : batches_)
        batch.clear();
    const bool fadedDeck=std::any_of(terrain_.begin(),terrain_.end(),[](const auto &chunk) {
        return chunk.deck && chunk.faded;
    });
    for (const auto &placement : placements_) {
        const auto &box = placement.bounds;
        const Vector3 nearest{std::clamp(focus.x, box.min.x, box.max.x), focus.y,
                              std::clamp(focus.z, box.min.z, box.max.z)};
        if (!lighting_.survey() && distance(nearest, focus) > 75)
            continue;
        // The four trestle fixtures are children of the deck. Looking for
        // a plank under each post can miss one at an edge or a board gap.
        if(placement.lamp==WesternPlacement::Lamp::Deck && lighting_.originalCanyonView()) {
            const auto &asset=assets_[size_t(placement.asset)];
            (fadedDeck?deckLamps_:litLamps_).push_back(placementTransform(asset.bounds,placement));
            continue;
        }
        bool blocked = false;
        if (lastTheme_ == MissionTheme::Canyon) {
            const Vector3 base{(box.min.x + box.max.x) * .5f, 32, (box.min.z + box.max.z) * .5f};
            // Props on a faded cliff share its opacity instead of appearing to float above it.
            blocked = std::any_of(terrain_.begin(), terrain_.end(), [&](const auto &section) {
                return section.faded && !section.decorative && section.approach!=TerrainChunk::Approach::WindArch &&
                       base.x >= section.bounds.min.x && base.x <= section.bounds.max.x &&
                       base.z >= section.bounds.min.z && base.z <= section.bounds.max.z &&
                       GetRayCollisionMesh({base, {0, -1, 0}}, section.mesh, MatrixIdentity()).hit;
            });
        }
        const auto index = size_t(placement.asset);
        const auto &asset = assets_[index];
        const auto transform = placementTransform(asset.bounds, placement);
        if (occlusion_.intersects(box))
            for (int mesh = asset.firstMesh; mesh < asset.firstMesh + asset.meshCount && !blocked; ++mesh)
                blocked = occlusion_.blocks(modelFor(placement.asset).meshes[mesh], transform);
        if (blocked)
            occluders_.push_back(&placement);
        else if(lighting_.originalCanyonView() &&
                (placement.lamp==WesternPlacement::Lamp::Fixed ||
                 (placement.asset==WesternAsset::Lantern && lighting_.storyLead()==WitnessAccount::Eleanor)))
            litLamps_.push_back(transform);
        else {
            batches_[index].push_back(transform);
            if(placement.contact.width>0)contacts_.push_back(placement.contact);
        }
    }
}
void WesternScene::draw(Vector3 focus,double sceneTime) {
    updateDrawState(focus);
    drawTerrain(focus,sceneTime);
    water_.draw(focus, lighting_);
    if (loaded()) {
        drawBatches(false);
        drawLitLamps(litLamps_,false,false,false);
    }
    canyonProps_.draw(lighting_, occlusion_, focus, false, creekStyles_, ground_.enabled);
}
RayCollision WesternScene::pick(Ray ray, Vector3 focus) {
    // Classify with the caller's current camera/player, including a rotation
    // before this frame has rendered. Drawing uses the exact same classification.
    updateDrawState(focus);
    RayCollision nearest{};
    nearest.distance = std::numeric_limits<float>::infinity();
    auto couldHit = [&](Box bounds) {
        const auto hit = GetRayCollisionBox(ray, {bounds.min, bounds.max});
        return hit.hit && hit.distance < nearest.distance;
    };
    auto meshHit = [&](const Mesh &mesh, Matrix transform) {
        const auto hit = GetRayCollisionMesh(ray, mesh, transform);
        if (hit.hit && hit.distance < nearest.distance)
            nearest = hit;
    };
    for (auto &chunk : terrain_) {
        if (chunk.elevated || chunk.decorative) continue;
        if (chunk.pickVertices.empty()) {
            if (!chunk.faded && couldHit(chunk.bounds)) meshHit(chunk.mesh, MatrixIdentity());
        } else if (!chunk.pickFaded && couldHit(chunk.pickBounds)) {
            Mesh original{};
            original.vertexCount = int(chunk.pickVertices.size() / 3);
            original.triangleCount = original.vertexCount / 3;
            original.vertices = chunk.pickVertices.data();
            meshHit(original, MatrixIdentity());
        }
    }
    if (loaded())
        for (const auto &placement : placements_) {
            if (placement.decorationRoom >= 0 ||
                (lastTheme_ == MissionTheme::Canyon && placement.asset == WesternAsset::Lantern))
                continue; // Cosmetic detail and canyon endpoint lamps never steal a movement/aim ray.
            const auto &box = placement.bounds;
            const Vector3 closest{std::clamp(focus.x, box.min.x, box.max.x), focus.y,
                                  std::clamp(focus.z, box.min.z, box.max.z)};
            if (distance(closest, focus) > 75 || !couldHit(box) ||
                std::find(occluders_.begin(), occluders_.end(), &placement) != occluders_.end())
                continue;
            const auto &asset = assets_[size_t(placement.asset)];
            const auto transform = placementTransform(asset.bounds, placement);
            for (int mesh = asset.firstMesh; mesh < asset.firstMesh + asset.meshCount; ++mesh)
                if (model_.materials[model_.meshMaterial[mesh]].maps[MATERIAL_MAP_ALBEDO].color.a == 255)
                    meshHit(model_.meshes[mesh], transform);
        }
    return nearest;
}
void WesternScene::drawGlass() {
    if (!loaded())
        return;
    // Draw after actors and lantern lights. Glass must not write depth and hide
    // the light inside the fixture or later particles behind its surface.
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    drawBatches(true);
    rlEnableDepthMask();
}
void WesternScene::prepareLighting(const Camera3D &camera,
                                   const std::function<void(Shader, Shader)> &actors, float surveyWidth) {
    if (lighting_.basinSun()) {
        lighting_.setBasinFocus(occlusion_.player,surveyWidth);
    }
    const auto lead=lighting_.storyLead();
    const auto climate=CanyonLight::at(occlusion_.player,lead,lighting_.storyProgress());
    const int mode=int(lead);
    const float clock=lighting_.storyTime();
    std::array<Vector3,8> lamps{};
    int count=0;
    if(lead==WitnessAccount::Eleanor || lead==WitnessAccount::Rourke) {
        // Keep the closest lamps as the camera travels. The meshes, instances
        // and static depth pass belong to the unchanged generated canyon.
        for(const auto &prop:placements_) {
            if(prop.asset!=WesternAsset::Lantern || prop.hiddenByTerrain)continue;
            const auto p=mul(add(prop.bounds.min,prop.bounds.max),.5f);
            const float distanceToLamp=distance(camera.target,p);
            if(distanceToLamp>38)continue;
            int at=count;
            while(at>0 && distance(camera.target,lamps[at-1])>distanceToLamp) {
                if(at<int(lamps.size()))lamps[at]=lamps[at-1];
                --at;
            }
            if(at<int(lamps.size())) {
                lamps[at]=p;
                count=std::min(count+1,int(lamps.size()));
            }
        }
    }
    const auto bindClimate=[&](Shader shader) {
        if(!lighting_.basinSun() || !shader.id)return;
        climate.bind(shader,camera);
        SetShaderValue(shader,GetShaderLocation(shader,"storyLead"),&mode,SHADER_UNIFORM_INT);
        SetShaderValue(shader,GetShaderLocation(shader,"storyClock"),&clock,SHADER_UNIFORM_FLOAT);
        SetShaderValue(shader,GetShaderLocation(shader,"storyLampCount"),&count,SHADER_UNIFORM_INT);
        if(count)SetShaderValueV(shader,GetShaderLocation(shader,"storyLamps[0]"),lamps.data(),SHADER_UNIFORM_VEC3,count);
    };
    lighting_.prepare(
        camera,
        [&](Shader instanceDepth, Shader meshDepth) {
            // Use complete visual geometry, independently of the camera's occlusion fade and
            // distance culling. Off-screen cliffs still block the sun.
            if (terrainMaterial_.maps) {
                auto material = terrainMaterial_;
                material.shader = meshDepth;
                for (const auto &chunk : terrain_)
                    if (lighting_.contains(chunk.bounds)) {
                        if (chunk.sandstone) {
                            rlEnableBackfaceCulling();
                            rlSetCullFace(RL_CULL_FACE_FRONT);
                        }
                        DrawMesh(chunk.mesh, material, MatrixIdentity());
                        if (chunk.sandstone) {
                            rlSetCullFace(RL_CULL_FACE_BACK);
                            rlDisableBackfaceCulling();
                        }
                    }
            }
            canyonProps_.drawShadows(meshDepth, lighting_, creekStyles_, ground_.enabled);
            std::array<std::vector<Matrix>, size_t(WesternAsset::Count)> batches;
            for (const auto &placement : placements_)
                if (lighting_.contains(placement.bounds))
                    batches[size_t(placement.asset)].push_back(
                        placementTransform(assets_[size_t(placement.asset)].bounds, placement));
            for (size_t i = 0; i < assets_.size(); ++i) {
                const auto &asset = assets_[i];
                const auto &batch = batches[i];
                if (batch.empty())
                    continue;
                for (int j = asset.firstMesh; j < asset.firstMesh + asset.meshCount; ++j) {
                    const auto &source=modelFor(WesternAsset(i));
                    auto material = source.materials[source.meshMaterial[j]];
                    if (material.maps[MATERIAL_MAP_ALBEDO].color.a < 255)
                        continue;
                    material.shader = instanceDepth;
                    DrawMeshInstanced(source.meshes[j], material, batch.data(), int(batch.size()));
                }
            }
        },
        actors);
    // The wash lies beyond the 38-unit player shadow map. Its cliffs and
    // stones stay fixed. Only rebake their shadows when the sun changes.
    if (hasVista() && !vistaShadowAttempted_ && lighting_.ready()) {
        vistaShadowAttempted_ = true;
        int enabled=0;
        for(size_t i=0;i<vistas_.size();++i) {
            Matrix projection{};
            auto &shadow=vistaShadows_[i];
            if(shadow.id)UnloadRenderTexture(shadow);
            const auto &site=vistas_[i];
            const auto focus=site.world({0,-4*site.depthScale(),site.along(19+site.retreat*.5f)});
            const float span=site.valley ? 108.f : std::max(72.f, (72.f+std::max(2*site.flank,site.retreat))*site.span());
            shadow=lighting_.bakeLandscape(focus,span,projection,[&](Shader depth) {
                auto material=terrainMaterial_;
                material.shader=depth;
                for(const auto &chunk:terrain_)
                    if(chunk.sandstone)DrawMesh(chunk.mesh,material,MatrixIdentity());
            });
            terrainMaterial_.maps[i ? MATERIAL_MAP_NORMAL : MATERIAL_MAP_ROUGHNESS].texture=shadow.depth;
            if(!shadow.id)continue;
            SetShaderValueMatrix(terrainShader_,GetShaderLocation(terrainShader_,i?"vistaVP2":"vistaVP"),projection);
            enabled|=1<<i;
        }
        SetShaderValue(terrainShader_,GetShaderLocation(terrainShader_,"vistaShadowEnabled"),&enabled,SHADER_UNIFORM_INT);
    }
    lighting_.bind(shader_);
    lighting_.bind(terrainShader_);
    bindClimate(shader_);
    bindClimate(terrainShader_);
    bindClimate(water_.shader());
    bindClimate(lighting_.actorShader());
}
void WesternScene::drawBatches(bool transparent) {
    lighting_.bind(shader_);
    occlusion_.bind(shader_, false);
    for (size_t i = 0; i < assets_.size(); ++i) {
        const auto &batch = batches_[i];
        if (batch.empty())
            continue;
        const auto &asset = assets_[i];
        const bool floor = i == size_t(WesternAsset::Floor);
        int tone =
            canyonAppearance_ && canyonAppearance_->parameters.enabled ? desertAccentFor(WesternAsset(i),terrainField_ && terrainField_->basin()) : 0;
        SetShaderValue(shader_, GetShaderLocation(shader_, "canyonAccent"), &tone, SHADER_UNIFORM_INT);
        ground_.bind(shader_, floor);
        const bool cliff = i == size_t(WesternAsset::CliffWall) || i == size_t(WesternAsset::CliffCap) ||
                           i == size_t(WesternAsset::CliffPillar) || i == size_t(WesternAsset::GrassA) ||
                           i == size_t(WesternAsset::GrassB) || i == size_t(WesternAsset::DesertGrass) ||
                           i == size_t(WesternAsset::GreenBush) || i == size_t(WesternAsset::DesertTree);
        // Unity cliff faces are open at the back. Orbiting can see them from
        // either side; draw both sides instead of exposing holes and slivers.
        // Grass blades also need their reverse faces visible when orbiting.
        if (cliff)
            rlDisableBackfaceCulling();
        for (int mesh = asset.firstMesh; mesh < asset.firstMesh + asset.meshCount; ++mesh) {
            const auto &source=modelFor(WesternAsset(i));
            const auto &material = source.materials[source.meshMaterial[mesh]];
            if ((material.maps[MATERIAL_MAP_ALBEDO].color.a < 255) != transparent)
                continue;
            std::array<MaterialMap, 12> maps;
            std::copy_n(material.maps, maps.size(), maps.begin());
            auto surface = material;
            if (floor)
                maps[MATERIAL_MAP_OCCLUSION].texture = ground_.texture();
            surface.maps = maps.data();
            lighting_.drawInstanced(source.meshes[mesh], surface, batch.data(), int(batch.size()));
        }
        if (cliff)
            rlEnableBackfaceCulling();
    }
}
void WesternScene::drawLitLamps(std::span<const Matrix> instances,bool faded,bool deck,bool linear) {
    if(instances.empty())return;
    const auto &asset=assets_[size_t(WesternAsset::Lantern)];
    const int pass=linear?2:1,off=0;
    const int location=GetShaderLocation(shader_,"lanternPass");
    SetShaderValue(shader_,location,&pass,SHADER_UNIFORM_INT);
    occlusion_.bind(shader_,faded,deck);
    for(int j=asset.firstMesh;j<asset.firstMesh+asset.meshCount;++j) {
        const auto &material=model_.materials[model_.meshMaterial[j]];
        lighting_.drawInstanced(model_.meshes[j],material,instances.data(),int(instances.size()));
    }
    SetShaderValue(shader_,location,&off,SHADER_UNIFORM_INT);
    occlusion_.bind(shader_,faded);
}
void WesternScene::drawWindArch(const TerrainChunk &chunk,int pass) {
    const int slot=GetShaderLocation(terrainShader_,"archPass"),off=0;
    SetShaderValue(terrainShader_,slot,&pass,SHADER_UNIFORM_INT);
    lighting_.draw(chunk.mesh,terrainMaterial_,MatrixIdentity());
    SetShaderValue(terrainShader_,slot,&off,SHADER_UNIFORM_INT);
}
void WesternScene::drawOccluders(PostProcess *lens) {
    if (!occlusion_.enabled)
        return;
    struct Surface {
        const TerrainChunk *terrain;
        const WesternPlacement *placement;
        float depth;
    };
    std::vector<Surface> surfaces;
    const auto forward = unit(sub(occlusion_.camera.target, occlusion_.camera.position));
    auto depth = [&](Box bounds) {
        return dot(sub(mul(add(bounds.min, bounds.max), .5f), occlusion_.camera.position), forward);
    };
    for (const auto &section : terrain_)
        if (section.faded)
            surfaces.push_back({&section, nullptr, depth(section.bounds)});
    for (const auto *placement : occluders_)
        surfaces.push_back({nullptr, placement, depth(placement->bounds)});
    // Terrain and its props share one back-to-front pass after actors, without depth writes.
    std::sort(surfaces.begin(), surfaces.end(),
              [](const auto &a, const auto &b) { return a.depth > b.depth; });
    rlDrawRenderBatchActive();
    rlDisableDepthMask();
    ground_.bind(terrainShader_);
    ground_.bind(shader_, false);
    if (loaded())
        occlusion_.bind(shader_, true);
    int tone = 0;
    if (loaded())
        SetShaderValue(shader_, GetShaderLocation(shader_, "canyonAccent"), &tone, SHADER_UNIFORM_INT);
    for (const auto &surface : surfaces) {
        if (surface.terrain) {
            occlusion_.bind(terrainShader_,true,surface.terrain->deck);
            if (surface.terrain->approach==TerrainChunk::Approach::WindArch) {
                drawWindArch(*surface.terrain,2);
                continue;
            }
            auto draw=[&]{lighting_.draw(surface.terrain->mesh, terrainMaterial_, MatrixIdentity());};
            // Only the trestle uses main.js fadeTrestle. Keep rotated
            // stair guards, ordinary occluders and direct rendering intact.
            if(surface.terrain->deck && lens && lens->drawTrestle([&]{
                const int location=GetShaderLocation(terrainShader_,"linearTrestle");
                const int on=1,off=0;
                SetShaderValue(terrainShader_,location,&on,SHADER_UNIFORM_INT);
                draw();
                SetShaderValue(terrainShader_,location,&off,SHADER_UNIFORM_INT);
                drawLitLamps(deckLamps_,true,true,true);
            }))continue;
            draw();
            if(surface.terrain->deck)drawLitLamps(deckLamps_,true,true,false);
        } else {
            const auto *placement = surface.placement;
            const auto &asset = assets_[size_t(placement->asset)];
            int accent = canyonAppearance_ && canyonAppearance_->parameters.enabled
                             ? desertAccentFor(placement->asset,terrainField_ && terrainField_->basin())
                             : 0;
            SetShaderValue(shader_, GetShaderLocation(shader_, "canyonAccent"), &accent, SHADER_UNIFORM_INT);
            const auto transform = placementTransform(asset.bounds, *placement);
            if(placement->lamp==WesternPlacement::Lamp::Fixed && lighting_.originalCanyonView()) {
                drawLitLamps({&transform,1},true,false,false);
                continue;
            }
            const bool cliff =
                placement->asset == WesternAsset::CliffWall || placement->asset == WesternAsset::CliffCap ||
                placement->asset == WesternAsset::CliffPillar || placement->asset == WesternAsset::GrassA ||
                placement->asset == WesternAsset::GrassB || placement->asset == WesternAsset::DesertGrass ||
                placement->asset == WesternAsset::GreenBush || placement->asset == WesternAsset::DesertTree;
            if (cliff)
                rlDisableBackfaceCulling();
            for (int j = asset.firstMesh; j < asset.firstMesh + asset.meshCount; ++j) {
                const auto &source=modelFor(placement->asset);
                const auto &material = source.materials[source.meshMaterial[j]];
                lighting_.drawInstanced(source.meshes[j], material, &transform, 1);
            }
            if (cliff)
                rlEnableBackfaceCulling();
        }
    }
    canyonProps_.draw(lighting_, occlusion_, occlusion_.player, true, creekStyles_, ground_.enabled);
    drawTerrainOutlines();
    rlEnableDepthMask();
}
} // namespace dw
