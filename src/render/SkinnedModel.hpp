#pragma once
#include "core/Types.hpp"
#include "render/ArtWardrobe.hpp"
#include <filesystem>
namespace dw {
// Shared mesh and source clips, sampled independently by each resident.
class SkinnedModel {
  public:
    ~SkinnedModel();
    SkinnedModel() = default;
    SkinnedModel(const SkinnedModel &) = delete;
    SkinnedModel &operator=(const SkinnedModel &) = delete;
    bool load(const std::filesystem::path &path, bool alternateIdle = false);
    void unload();
    bool loaded() const { return asset_.model.meshCount > 0; }
    bool attempted() const { return asset_.attempted; }
    bool pose(double phase, float walking, float alternate = 0);
    // Render-only humanoid posture; caller supplies existing locomotion/alert state.
    bool posePursuer(double idleSeconds, float walkCycle, float walking, float alert, float throwLift = 0);
    bool poseSequence(double seconds, const std::vector<std::string> &clips, float speed = 1);
    // Stateless, clamped clip phases for presentation driven by a gameplay clock.
    // Optional body root retains the first clip's translation/orientation while
    // descendant joints blend normally (e.g. a flying actor's attack posture).
    bool poseBlend(const char *first, float firstPhase, const char *second, float secondPhase, float blend,
                   const char *anchoredRoot = nullptr);
    bool poseCinematic(double seconds, bool seated, bool walking, bool talking, float seatAmount = 1);
    const std::vector<std::string> &clipNames() const { return asset_.names; }
    float clipDuration(const std::string &name) const;
    void draw(Vector3 position, Vector3 facing, float scale, Shader shader = {}, Texture2D shadowMap = {},
              int costume = 0, Color tint = WHITE, bool solidTint = false, std::optional<float> clipFloor = {});
    Box bounds(Vector3 position, Vector3 facing, float scale) const;
    // Conservative envelope over clip interpolation and joint rotations; no
    // animation sampling, vertex deformation or GPU upload is required.
    std::optional<Box> animationBounds(Vector3 position, Vector3 facing, float scale,
                                       bool locomotionOnly = false) const;
    std::optional<Vector3> jointPosition(const char *name, Vector3 offset, Vector3 position, Vector3 facing, float scale) const;
    const Model &model() const { return asset_.model; }
    const std::vector<Transform> &bonePose() const { return asset_.world; }
    static void applyPose(Model model, const Transform *pose);
    static void correctAnimationScale(ModelAnimation &animation);
    // Exact CPU pose snapshots for render-pass reuse. Mesh buffers are shared
    // by this model, so restoring a different actor also restores GPU buffers.
    struct PoseSnapshot {
        struct MeshData { std::vector<float> positions, normals; };
        std::vector<Transform> bones;
        std::vector<MeshData> meshes;
        const SkinnedModel *owner = nullptr;
        uint64_t generation = 0;
    };
    size_t poseByteSize() const;
    bool capturePose(PoseSnapshot &snapshot) const;
    bool restorePose(const PoseSnapshot &snapshot);
  private:
    uint64_t generation_ = 0;
    std::array<ArtWardrobe, 4> wardrobe_;
    friend struct CanyonActorChecks;
    friend class EnemyModels;
    struct Clip { std::vector<std::vector<Transform>> frames; float duration = 0; };
    struct Asset {
        Model model{};
        std::vector<Clip> clips;
        std::vector<std::string> names;
        std::array<int, 3> slots{-1, -1, -1};
        std::vector<Transform> world;
        float floor = 0;
        float motionRadius = -1, locomotionRadius = -1;
        bool attempted = false;
    } asset_;
    void unload(Asset &asset);
    Transform sample(const Clip &clip, double seconds, size_t bone) const;
    float motionRadius(bool locomotionOnly) const;
};
}
