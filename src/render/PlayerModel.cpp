#include "render/PlayerModel.hpp"
#include "render/CanyonFooting.hpp"
#include "world/CanyonAppearance.hpp"
#include "platform/Assets.hpp"
#include "raymath.h"
#include "rlgl.h"
#include <cstring>
#include <set>

namespace dw {
namespace {
// SM_Wep_Rifle_01 points along +Z. The upper tube is the barrel.
constexpr Vector3 BarrelTip = {0, .05058f, .68185025f};
constexpr Vector3 Stock = {0, -.06f, -.264f};
constexpr float RifleScale = 1.10f;
// Centre of the +Z bore on SM_Wep_Revolver_01, separate from the front sight.
constexpr Vector3 RevolverTip{0,.0642f,.3329843f};
constexpr float RevolverScale=1.23f;
constexpr float GripTime = .15f;

// Bend the elbow toward the outside of the coat, preserving the lengths
// and twist of both animated arm segments. Only the rendered pose changes.
void reachGrip(Transform &shoulder, Transform &elbow, Transform &hand, Vector3 target, Vector3 bend) {
    const auto upper = sub(elbow.translation, shoulder.translation);
    const auto lower = sub(hand.translation, elbow.translation);
    const auto axis = unit(sub(target, shoulder.translation));
    const auto pole = unit(sub(bend, mul(axis, dot(bend, axis))));
    const float span = distance(target, shoulder.translation);
    const float along = (dot(upper, upper) - dot(lower, lower) + span * span) / (2 * span);
    const float depth = std::sqrt(std::max(0.f, dot(upper, upper) - along * along));
    const auto joint = add(shoulder.translation, add(mul(axis, along), mul(pole, depth)));
    auto turn = [](Vector3 from, Vector3 to, Quaternion rotation) {
        return QuaternionMultiply(QuaternionFromVector3ToVector3(unit(from), unit(to)), rotation);
    };
    shoulder.rotation = turn(upper, sub(joint, shoulder.translation), shoulder.rotation);
    elbow.rotation = turn(lower, sub(target, joint), elbow.rotation);
    elbow.translation = joint;
    hand.translation = target;
}

// The Western bandit shares a single atlas sample between the near-vertical
// rim and the felt. Mark the existing facets once, in bind space. Using the
// posed normals here would move the trim as the head tips during a roll.
void tagCanyonHat(Mesh &mesh) {
    constexpr int channel=RL_DEFAULT_SHADER_ATTRIB_LOCATION_TEXCOORD2;
    if(!mesh.texcoords2 || !mesh.texcoords || !mesh.normals || !mesh.vboId || !mesh.vboId[channel])return;
    enum Panel { Underside=2, Edge, Felt, Band, Brass };
    // UV1 is empty on the hat only. Reserve values 2..6 outside the atlas.
    for(int i=0;i<mesh.vertexCount;++i) {
        // The boots use the felt swatch too.
        if(mesh.vertices[3*i+1]<1.65f || mesh.texcoords2[2*i]!=0 || mesh.texcoords2[2*i+1]!=1)continue;
        const auto swatch=[&](float u,float v) {
            return std::abs(mesh.texcoords[2*i]-u)<.5f/2048 && std::abs(mesh.texcoords[2*i+1]-v)<.5f/2048;
        };
        const float up=mesh.normals[3*i+1];
        auto &panel=mesh.texcoords2[2*i];
        if(swatch(.09099309f,.74549639f)) {
            const float radius=std::hypot(mesh.vertices[3*i],mesh.vertices[3*i+2]);
            if(up<-.75f)panel=Underside;
            else if(radius>.2f && std::abs(up)<.6f)panel=Edge;
            else panel=Felt;
        } else if(swatch(.32332203f,.65445566f)) {
            panel=up>.69f ? Brass : Band;
        }
    }
    UpdateMeshBuffer(mesh,channel,mesh.texcoords2,2*mesh.vertexCount*int(sizeof(float)),0);
}

// The pinned raylib 5.5 glTF loader samples animation poses every 17 ms.
constexpr float SampleSeconds = 0.017f;
Transform localTransform(const Transform &parent, const Transform &world) {
    const auto inverse = QuaternionInvert(parent.rotation);
    return {Vector3Divide(
                Vector3RotateByQuaternion(Vector3Subtract(world.translation, parent.translation), inverse),
                parent.scale),
            QuaternionMultiply(inverse, world.rotation), Vector3Divide(world.scale, parent.scale)};
}
Transform worldTransform(const Transform &parent, const Transform &local) {
    return {Vector3Add(
                parent.translation,
                Vector3RotateByQuaternion(Vector3Multiply(local.translation, parent.scale), parent.rotation)),
            QuaternionMultiply(parent.rotation, local.rotation), Vector3Multiply(parent.scale, local.scale)};
}
Transform blend(const Transform &from, const Transform &to, float amount) {
    return {Vector3Lerp(from.translation, to.translation, amount),
            QuaternionSlerp(from.rotation, to.rotation, amount), Vector3Lerp(from.scale, to.scale, amount)};
}
void skin(Model &model,std::vector<Transform> &pose) {
    Transform *frame=pose.data();
    ModelAnimation mixed{};
    mixed.boneCount=model.boneCount;
    mixed.frameCount=1;
    mixed.bones=model.bones;
    mixed.framePoses=&frame;
    UpdateModelAnimation(model,mixed,0);
}

} // namespace

const char *PlayerModel::animationName(PlayerAnimation animation) {
    static constexpr std::array<const char *, size_t(PlayerAnimation::Count)> names{
        "Idle", "Walk", "Run", "Fire", "DodgeSlide", "DodgeForward", "DodgeStanding", "Death", "DeathRifle"};
    return names.at(size_t(animation));
}
std::filesystem::path PlayerModel::assetPath() {
    const auto relative = std::filesystem::path("bandit") / "bandit.glb";
    const auto packaged = std::filesystem::path(GetApplicationDirectory()) / "assets" / relative;
    if (std::filesystem::is_regular_file(packaged))
        return packaged;
    return sourceAssetDirectory() / relative;
}
PlayerModel::~PlayerModel() {
    unload();
}
void PlayerModel::unload() {
    rifle_.unload();
    revolver_.unload();
    wardrobe_.unload();
    for(Model *body:{&model_,&cowgirl_}) {
        // raylib's UnloadModel deliberately leaves textures owned by the caller.
        std::set<unsigned int> textures;
        for (int i = 0; i < body->materialCount; ++i)
            for (int map = MATERIAL_MAP_ALBEDO; map <= MATERIAL_MAP_BRDF; ++map) {
                const auto texture = body->materials[i].maps[map].texture;
                if (texture.id && texture.id != rlGetTextureIdDefault() && textures.insert(texture.id).second)
                    UnloadTexture(texture);
            }
        if (body->meshCount)
            UnloadModel(*body);
        *body = {};
    }
    clips_ = {};
    pose_.clear();
    worldPose_.clear();
    blendFrom_.clear();
    upperBody_.clear();
    lastRun_ = nullptr;
    lastTime_ = -1;
    attempted_ = false;
    right_ = left_ = {};
    fingers_.clear();
    head_ = -1;
}
bool PlayerModel::load(const std::filesystem::path &path) {
    unload();
    attempted_ = true;
    if (!std::filesystem::is_regular_file(path)) {
        TraceLog(LOG_WARNING, "BANDIT: Missing player asset: %s", path.string().c_str());
        return false;
    }
    model_ = LoadModel(path.string().c_str());
    int count = 0;
    ModelAnimation *animations = LoadModelAnimations(path.string().c_str(), &count);
    bool valid =
        model_.meshCount > 0 && model_.boneCount > 0 && model_.bones && model_.bindPose && animations;
    for (int i = 0; valid && i < model_.boneCount; ++i)
        valid = model_.bones[i].parent >= -1 && model_.bones[i].parent < i;
    for (int i = 0; valid && i < count; ++i) {
        const auto &animation = animations[i];
        valid = animation.frameCount >= 2 && IsModelAnimationValid(model_, animation);
        for (int bone = 0; valid && bone < model_.boneCount; ++bone)
            valid = std::strcmp(model_.bones[bone].name, animation.bones[bone].name) == 0;
        if (!valid)
            break;
        for (size_t clip = 0; clip < clips_.size(); ++clip) {
            if (std::strcmp(animation.name, animationName(PlayerAnimation(clip))) != 0)
                continue;
            auto &destination = clips_[clip];
            destination.duration = float(animation.frameCount - 1) * SampleSeconds;
            destination.frames.resize(size_t(animation.frameCount));
            for (int frame = 0; frame < animation.frameCount; ++frame) {
                auto &pose = destination.frames[size_t(frame)];
                pose.resize(size_t(model_.boneCount));
                for (int bone = 0; bone < model_.boneCount; ++bone) {
                    const int parent = model_.bones[bone].parent;
                    const auto &world = animation.framePoses[frame][bone];
                    pose[size_t(bone)] =
                        parent < 0 ? world : localTransform(animation.framePoses[frame][parent], world);
                }
            }
        }
    }

    for (const auto &clip : clips_)
        valid = valid && !clip.frames.empty();
    for (int i = 0; valid && i < model_.meshCount; ++i)
        valid = model_.meshes[i].boneIds && model_.meshes[i].boneWeights && model_.meshes[i].animVertices;
    if(valid) {
        for(int i=0;i<model_.meshCount;++i)tagCanyonHat(model_.meshes[i]);
        // Measure the skinned idle pose once. GetModelBoundingBox returns
        // the bind pose, whose hat and soles have a different separation.
        for(int i=0;i<count;++i) {
            if(std::strcmp(animations[i].name,animationName(PlayerAnimation::Idle))!=0) continue;
            UpdateModelAnimation(model_,animations[i],0);
            float low=1e6f,high=-1e6f;
            for(int j=0;j<model_.meshCount;++j) {
                const auto &mesh=model_.meshes[j];
                for(int v=0;v<mesh.vertexCount;++v) {
                    const float y=mesh.animVertices[3*v+1];
                    low=std::min(low,y);
                    high=std::max(high,y);
                }
            }
            // ffc1a9f frontier.js model(0), after pose(0) and main.js scale.
            constexpr float height=2.399046f;
            canyonFit_.scale=height/std::max(.1f,high-low);
            canyonFit_.floorOffset=.000315f-low*canyonFit_.scale;
            break;
        }
    }
    if(animations) UnloadModelAnimations(animations,count);
    if (!valid) {
        TraceLog(LOG_WARNING, "BANDIT: Invalid mesh, skeleton or animation set: %s", path.string().c_str());
        unload();
        attempted_ = true;
        return false;
    }
    const auto bounds = GetModelBoundingBox(model_);
    scale_ = 2.05f / std::max(0.1f, bounds.max.y - bounds.min.y);
    floorOffset_ = 0.025f - bounds.min.y * scale_;
    ordinaryFit_={scale_,floorOffset_};
    pose_ = clips_[size_t(PlayerAnimation::Idle)].frames.front();
    worldPose_.resize(pose_.size());
    blendFrom_ = pose_;
    upperBody_.resize(pose_.size());
    for (int i = 0; i < model_.boneCount; ++i) {
        const int parent = model_.bones[i].parent;
        upperBody_[size_t(i)] =
            std::strcmp(model_.bones[i].name, "Spine_01") == 0 || (parent >= 0 && upperBody_[size_t(parent)]);
        if (std::strcmp(model_.bones[i].name, "Head") == 0) head_ = i;
        if (std::strcmp(model_.bones[i].name, "Hand_R") == 0) right_.hand = i;
        if (std::strcmp(model_.bones[i].name, "Hand_L") == 0) left_.hand = i;
    }
    const auto armChain = [&](Arm &arm) {
        if (arm.hand < 0) return false;
        arm.elbow = model_.bones[arm.hand].parent;
        if (arm.elbow < 0) return false;
        arm.shoulder = model_.bones[arm.elbow].parent;
        return arm.shoulder >= 0;
    };
    if (armChain(right_) && armChain(left_) && rifle_.prepare("props/actor-models/rifle.glb"))
        fitRifle();
    else
        TraceLog(LOG_WARNING, "BANDIT: Missing arm chain or Western rifle model");
    for (int material = 0; material < model_.materialCount; ++material) {
        const auto texture = model_.materials[material].maps[MATERIAL_MAP_DIFFUSE].texture;
        if (texture.id && texture.id != rlGetTextureIdDefault())
            SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    }
    TraceLog(LOG_INFO, "BANDIT: Ready, %d bones and %d animation clips", model_.boneCount,
             int(clips_.size()));
    return true;
}
void PlayerModel::fitRifle() {
    // The exported hand joints are wrists. Sample the two closed hands from
    // Firing Rifle once and register each palm against the same rigid prop.
    idleHead_ = QuaternionIdentity();
    for (int bone = head_; bone >= 0; bone = model_.bones[bone].parent)
        idleHead_ = QuaternionMultiply(pose_[bone].rotation, idleHead_);
    const auto fit = [&](Arm &arm, Vector3 palm, Vector3 grip, float pitch) {
        auto wrist = QuaternionIdentity();
        for (int bone = arm.hand; bone >= 0; bone = model_.bones[bone].parent)
            wrist = QuaternionMultiply(sample(PlayerAnimation::Fire, GripTime, bone, false).rotation, wrist);
        arm.wristRotation = QuaternionMultiply(QuaternionFromEuler(pitch, 0, 0), wrist);
        arm.wristOffset = sub(mul(grip, RifleScale), Vector3RotateByQuaternion(palm, arm.wristRotation));
    };
    fit(right_, {-.090f, .026f, .011f}, {0, -.021f, .009f}, .53f);
    fit(left_, {.084f, -.037f, .003f}, {0, .027f, .270f}, 0);
    for (int i = 0; i < model_.boneCount; ++i) {
        for (int parent = model_.bones[i].parent; parent >= 0; parent = model_.bones[parent].parent) {
            if (parent == left_.hand || parent == right_.hand) {
                fingers_.emplace_back(i, sample(PlayerAnimation::Fire, GripTime, i, false));
                break;
            }
        }
    }
}

void PlayerModel::poseRifle(const Player &player, bool firing, bool dodge, float targetYaw) {
    const bool pistol=sidearm();
    const auto right = worldPose_[right_.shoulder].translation;
    const auto left = worldPose_[left_.shoulder].translation;
    const auto aim = sub(player.aim, player.position);
    const auto bearing = firing ? QuaternionFromEuler(-std::atan2(aim.y, std::hypot(aim.x, aim.z)),
                                                      std::atan2(aim.x, aim.z) - targetYaw, 0)
                                : QuaternionIdentity();
    // Keep the muzzle on target from the first shot. Lower the rifle across
    // the chest on release and tuck it closer during the slide.
    const float raised = dodge ? 0.f : firing ? 1.f : firingBlend_;
    const bool sliding = current_ == PlayerAnimation::DodgeSlide;
    // Bring both ends above the rails while walking out of a diagonal slide.
    const auto carry = sliding ? QuaternionFromEuler(.06f, 1.12f, 0)
                               : QuaternionFromEuler(.45f - .60f * carryBlend_, 1.28f, 0);
    const auto low = pistol ? QuaternionFromEuler(sliding?.13f:.86f,sliding?1.f:.32f,0) : carry;
    const auto rotation = QuaternionSlerp(low, bearing, raised);
    const auto rotate = [&](Vector3 v) { return Vector3RotateByQuaternion(v, rotation); };
    const auto rest = add(Vector3Lerp(right, left, .5f),
                          sliding ? Vector3{-.12f, -.07f, .27f} : Vector3{-.15f, -.30f + .11f * carryBlend_, .24f});
    const auto shouldered = sub(add(right, {.030f, -.045f, .063f}), rotate(mul(Stock, RifleScale)));
    auto origin = Vector3Lerp(rest, shouldered, raised);
    if(pistol) {
        // One-handed draw. Retreat along the bore after each real shot so
        // the flash stays aligned, even on a full-speed directional volley.
        const float kick=std::clamp((player.shootPose-.22f)*10,0.f,1.f);
        const auto hip=add(right,sliding?Vector3{.03f,-.21f,.31f}:Vector3{-.06f,-.36f,.28f});
        origin=Vector3Lerp(hip,add(right,{.04f,-.035f,.64f}),raised);
        origin=sub(origin,rotate({0,0,kick*(player.nextRound==1?.085f:.05f)}));
    }

    // In a long stride the support shoulder can trail the stock. Pull the
    // whole weapon back within reach instead of stretching the forearm.
    for (const auto *arm : {&left_, &right_}) {
        if(pistol && arm==&left_)continue;
        const auto shoulder = worldPose_[arm->shoulder].translation;
        const auto elbow = worldPose_[arm->elbow].translation;
        const float reach = distance(shoulder, elbow) + distance(elbow, worldPose_[arm->hand].translation);
        const auto offset = sub(add(origin, rotate(arm->wristOffset)), shoulder);
        if (length(offset) > reach - .005f)
            origin = add(origin, mul(unit(offset), reach - .005f - length(offset)));
    }
    for (const auto *arm : {&left_, &right_}) {
        auto &hand = worldPose_[arm->hand];
        if(pistol && arm==&left_) {
            // Brace the free hand near the belt instead of gripping an absent fore-end.
            if(raised>0) {
                const auto shoulder=worldPose_[arm->shoulder].translation;
                const auto target=Vector3Lerp(hand.translation,add(shoulder,{-.08f,-.43f,.24f}),raised);
                reachGrip(worldPose_[arm->shoulder],worldPose_[arm->elbow],hand,target,{.8f,-1,-.28f});
            }
            continue;
        }
        reachGrip(worldPose_[arm->shoulder], worldPose_[arm->elbow], hand,
                  add(origin, rotate(arm->wristOffset)), {arm == &left_ ? .55f : -.85f, -1, -.28f});
        hand.rotation = QuaternionMultiply(rotation, arm->wristRotation);
    }
    for (const auto &[bone, grip] : fingers_)
        worldPose_[bone] = worldTransform(worldPose_[model_.bones[bone].parent], grip);
    const float scale=pistol?RevolverScale:RifleScale;
    riflePose_ = MatrixMultiply(MatrixScale(scale,scale,scale),QuaternionToMatrix(rotation));
    riflePose_ = MatrixMultiply(riflePose_, MatrixTranslate(origin.x, origin.y, origin.z));
}

float PlayerModel::duration(PlayerAnimation animation) const {
    return clips_.at(size_t(animation)).duration;
}
Transform PlayerModel::sample(PlayerAnimation animation, float seconds, int bone, bool loop) const {
    const auto &clip = clips_[size_t(animation)];
    const float time =
        loop ? std::fmod(std::max(0.0f, seconds), clip.duration) : std::clamp(seconds, 0.0f, clip.duration);
    const float frame = time / SampleSeconds;
    const size_t first = std::min(size_t(frame), clip.frames.size() - 1);
    const size_t next = std::min(first + 1, clip.frames.size() - 1);
    return blend(clip.frames[first][size_t(bone)], clip.frames[next][size_t(bone)], frame - float(first));
}
void PlayerModel::update(const Simulation &run, float deathTime) {
    update(run.player, run.stats.duration + deathTime, &run, run.dead, deathTime);
    if(run.arena.isCanyonJunction()) {
        scale_=canyonFit_.scale;
        floorOffset_=canyonFit_.floorOffset;
        if(loaded() && run.arena.isCanyonCrossing()) {
            const auto &basin=*run.arena.canyon->basin();
            const auto at=add(run.player.position,{0,floorOffset_-.85f,0});
            const bool sliding=current_==PlayerAnimation::DodgeSlide;
            const auto support=CanyonFooting::at(&*basin.crossing,run.player.position,
                                                 basin.ford?&*basin.ford:nullptr,sliding);
            if(sliding && support.fitsLegs()) {
                const bool passing=std::abs(dot(run.player.dodgeDirection,support.downhill))<.4f;
                const bool wide=std::abs(support.lateral(at))>support.halfWidth;
                if((passing || wide) && dot(at,support.downhill)>support.foot &&
                   !support.reachesTread(model_,drawTransform(run.player)))return;
                stairTilt_=support.slideTilt(at,phase_/duration(current_),run.player.dodgeDirection,yaw_);
            }
            if(support)floorOffset_+=support.lift(model_,at,drawTransform(run.player),run.player.dodge>0);
            if(support.fitsLegs() && !run.dead)
                floorOffset_+=canyonRig::plantFeet(model_,worldPose_,support,drawTransform(run.player),skin);
        }
    }
}
void PlayerModel::update(const Player &player, double time, const void *context, bool dead, float deathTime) {
    if (!attempted_)
        load();
    scale_=ordinaryFit_.scale;
    floorOffset_=ordinaryFit_.floorOffset;
    stairTilt_.reset();
    if (!loaded())
        return;
    const bool reset = lastRun_ != context || lastTime_ < 0 || time < lastTime_;
    const float dt = reset ? 0 : float(time - lastTime_);
    lastRun_ = context;
    lastTime_ = time;
    const float speed = length(player.velocity);
    const bool firing = player.shootPose > 0 && !dead;
    PlayerAnimation desired = speed > 3.5f   ? PlayerAnimation::Run
                              : speed > 0.1f ? PlayerAnimation::Walk
                                             : PlayerAnimation::Idle;
    if (firing && speed <= 0.1f)
        desired = PlayerAnimation::Fire;
    if (player.dodge > 0)
        desired = player.dodgeMoving ? PlayerAnimation::DodgeSlide : PlayerAnimation::DodgeStanding;
    if (dead)
        desired = player.shootPose > 0 ? PlayerAnimation::DeathRifle : PlayerAnimation::Death;
    const bool dodge = desired == PlayerAnimation::DodgeSlide || desired == PlayerAnimation::DodgeForward ||
                       desired == PlayerAnimation::DodgeStanding;
    if (reset) {
        current_ = desired;
        phase_ = firePhase_ = 0;
        firingBlend_ = firing && !dodge ? 1.f : 0.f;
        transition_ = 1;
        yaw_ = std::atan2(player.facing.x, player.facing.z);
    } else if (current_ != desired) {
        blendFrom_ = pose_;
        current_ = desired;
        phase_ = 0;
        transition_ = 0;
    }
    const float playback = current_ == PlayerAnimation::Walk  ? std::clamp(speed / 2.2f, 0.5f, 1.8f)
                           : current_ == PlayerAnimation::Run ? std::clamp(speed / 6.0f, 0.5f, 1.8f)
                                                              : 1.0f;
    phase_ += dt * playback;
    if (dodge)
        phase_ = duration(current_) * std::clamp(1 - player.dodge / 0.22f, 0.0f, 1.0f);
    if (dead)
        phase_ = duration(current_) * std::clamp(deathTime / PlayerDeathSeconds, 0.0f, 1.0f);
    transition_ = std::min(1.0f, transition_ + dt / (dodge ? 0.035f : 0.12f));
    firePhase_ = firing ? firePhase_ + dt : 0;
    firingBlend_ = std::clamp(firingBlend_ + (firing ? 1 : -1) * dt / 0.10f, 0.0f, 1.0f);
    const float moving = std::clamp(speed / 2.f, 0.f, 1.f);
    carryBlend_ = reset ? moving : carryBlend_ + std::clamp(moving - carryBlend_, -dt * 8, dt * 8);
    const bool movingShot = !dodge && !dead && current_ != PlayerAnimation::Fire && firingBlend_ > 0;
    const float targetYaw = std::atan2(player.facing.x, player.facing.z);
    for (int bone = 0; bone < model_.boneCount; ++bone) {
        // The rifle clip includes a stride. Keep stationary feet planted and
        // use the same aiming bones as a moving shot.
        Transform target = current_ == PlayerAnimation::Fire && !upperBody_[size_t(bone)]
                               ? clips_[size_t(PlayerAnimation::Idle)].frames.front()[size_t(bone)]
                               : sample(current_, phase_, bone, !dodge && !dead);
        if (movingShot && upperBody_[size_t(bone)])
            target = blend(target, sample(PlayerAnimation::Fire, firePhase_, bone, true), firingBlend_);
        pose_[size_t(bone)] = reset ? target : blend(blendFrom_[size_t(bone)], target, transition_);
        const int parent = model_.bones[bone].parent;
        worldPose_[size_t(bone)] = parent < 0
                                       ? pose_[size_t(bone)]
                                       : worldTransform(worldPose_[size_t(parent)], pose_[size_t(bone)]);
        // The source clip looks down into the stock after retargeting the
        // hips. Recover a level gaze before posing the face and hat.
        if (bone == head_ && rifle_.ready() && !dodge && !dead && firingBlend_ > 0) {
            auto &head = worldPose_[bone].rotation;
            head = QuaternionSlerp(head, idleHead_, firingBlend_ * .72f);
        }
    }
    if ((guide || eleanor) && rifle_.ready())revolver_.prepare("props/actor-models/revolver.glb");
    if (!passenger && !dead && rifle_.ready())
        poseRifle(player, firing, dodge, targetYaw);
    // Both Western bodies use the same bind pose. Keep combat, IK and clip timing on one rig.
    if(eleanor && !cowgirl_.meshCount) {
        const auto path=assetPath().parent_path().parent_path()/"cowgirl"/"cowgirl.glb";
        cowgirl_=LoadModel(path.string().c_str());
        if(!cowgirl_.meshCount || !cowgirl_.bones || cowgirl_.boneCount!=model_.boneCount)
            throw std::runtime_error("Missing or incompatible Eleanor model");
        for(int i=0;i<model_.boneCount;++i)
            if(cowgirl_.bones[i].parent!=model_.bones[i].parent ||
               std::strcmp(cowgirl_.bones[i].name,model_.bones[i].name))
                throw std::runtime_error("Incompatible Eleanor skeleton");
    }
    skin(eleanor?cowgirl_:model_,worldPose_);
    yaw_ += std::remainder(targetYaw - yaw_, 2 * Pi) * (firing || dodge ? 1.0f : 1 - std::exp(-18 * dt));
}
Vector3 PlayerModel::worldPoint(Vector3 point, const Player &player) const {
    auto local=rotateY(mul(point,scale_),yaw_);
    if(stairTilt_)local=Vector3Transform(local,*stairTilt_);
    return add({player.position.x, player.position.y - .85f + floorOffset_, player.position.z},local);
}
Matrix PlayerModel::rifleTransform(const Player &player) const {
    return MatrixMultiply(riflePose_, drawTransform(player));
}
Vector3 PlayerModel::muzzlePosition(const Player &player) const {
    if (!rifle_.ready())
        return add(player.position, mul(unit(sub(player.aim, player.position)), .7f));
    return Vector3Transform(sidearm()?RevolverTip:BarrelTip, rifleTransform(player));
}
void PlayerModel::draw(const Simulation &run) const {
    draw(run.player, run.dead);
}
Matrix PlayerModel::drawTransform(const Player &player) const {
    auto local=MatrixMultiply(MatrixScale(scale_,scale_,scale_),MatrixRotateY(yaw_));
    if(stairTilt_)local=MatrixMultiply(local,*stairTilt_);
    const auto p=player.position;
    return MatrixMultiply(model_.transform,MatrixMultiply(local,MatrixTranslate(p.x,p.y-.85f+floorOffset_,p.z)));
}
void PlayerModel::draw(const Player &player, bool dead, Shader shader, Texture2D shadowMap) const {
    if (!loaded())
        return;
    const auto transform=drawTransform(player);
    const Model &body=eleanor&&cowgirl_.meshCount?cowgirl_:model_;
    for (int i = 0; i < body.meshCount; ++i) {
        auto material = body.materials[body.meshMaterial[i]];
        // raylib 5.5 DrawMesh reads all 12 slots, including the reserved slot after BRDF.
        std::array<MaterialMap, 12> maps;
        std::copy_n(material.maps, maps.size(), maps.begin());
        material.maps = maps.data();
        if (shader.id) {
            material.shader = shader;
            maps[MATERIAL_MAP_METALNESS].texture = shadowMap;
        }
        if (player.hurt > 0) {
            maps[MATERIAL_MAP_ALBEDO].color.g *= 155.0f / 255;
            maps[MATERIAL_MAP_ALBEDO].color.b *= 135.0f / 255;
        }
        DrawMesh(body.meshes[i], material, transform);
    }
    if (passenger)return;
    if (!eleanor && (artPoc || guide || mercer))
        wardrobe_.draw(model_, worldPose_, transform, shader, shadowMap, mercer ? 6 : guide ? 5 : 1);
    if (!dead && rifle_.ready())
        (sidearm()?revolver_:rifle_).draw(rifleTransform(player), shader, shadowMap);
}
} // namespace dw
