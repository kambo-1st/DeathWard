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

// Keep the authored hip, knee bend direction and boot orientation. Solve
// the triangle from hip to ankle using the lengths in this animation frame.
struct Leg {
    int thigh,shin,ankle,ball,toes;
    static Leg find(const Model &model,const char *name) {
        int toe=-1;
        for(int i=0;i<model.boneCount;++i)
            if(std::strcmp(model.bones[i].name,name)==0) {toe=i;break;}
        auto parent=[&](int i){return i>=0?model.bones[i].parent:-1;};
        const int ball=parent(toe),ankle=parent(ball),shin=parent(ankle);
        return {parent(shin),shin,ankle,ball,toe};
    }
    bool supports(int bone) const {
        return bone==shin || bone==ankle || bone==ball || bone==toes;
    }
    void raise(std::vector<Transform> &pose,Vector3 lift) const {
        const auto hip=pose[thigh].translation,knee=pose[shin].translation,foot=pose[ankle].translation;
        const auto upper=sub(knee,hip),lower=sub(foot,knee);
        const float a=length(upper),b=length(lower);
        const auto target=sub(add(foot,lift),hip);
        if(std::min(a,b)<.0001f || length(target)<.0001f)return;
        const auto original=unit(sub(foot,hip)),axis=unit(target);
        const auto bend=sub(upper,mul(original,dot(upper,original)));
        const auto pole=sub(bend,mul(axis,dot(bend,axis)));
        if(length(pole)<.0001f)return;
        const float span=std::clamp(length(target),std::abs(a-b)+.0001f,a+b-.0001f);
        const float along=(a*a-b*b+span*span)/(2*span);
        const float depth=std::sqrt(std::max(0.f,a*a-along*along));
        const auto newKnee=add(hip,add(mul(axis,along),mul(unit(pole),depth)));
        const auto end=add(hip,mul(axis,span));
        auto swing=[](Vector3 from,Vector3 to,Transform &joint) {
            const auto rotation=QuaternionFromVector3ToVector3(unit(from),unit(to));
            joint.rotation=QuaternionMultiply(rotation,joint.rotation);
        };
        swing(upper,sub(newKnee,hip),pose[thigh]);
        swing(lower,sub(end,newKnee),pose[shin]);
        pose[shin].translation=newKnee;
        for(int i:{ankle,ball,toes})pose[i].translation=add(pose[i].translation,sub(end,foot));
    }
};

float plantFeet(Model &model,std::vector<Transform> &pose,const CanyonFooting &stairs,Matrix transform) {
    const Leg legs[]={Leg::find(model,"Toes_L"),Leg::find(model,"Toes_R")};
    if(legs[0].thigh<0 || legs[1].thigh<0)return 0;
    float lift[2]{};
    auto contact=[&](bool fit) {
        float remaining=0;
        for(int i=0;i<model.meshCount;++i) {
            const auto &m=model.meshes[i];
            for(int j=0;j<m.vertexCount;++j) {
                const auto *v=m.animVertices+j*3;
                const auto p=Vector3Transform({v[0],v[1],v[2]},transform);
                if(p.y>stairs.height+.04f)continue;
                const float need=stairs.treadSurface(p)-p.y;
                if(need<=0)continue;
                remaining=std::max(remaining,need);
                if(!fit)continue;
                const auto *weights=m.boneWeights+4*j;
                const int bone=m.boneIds[4*j+(std::max_element(weights,weights+4)-weights)];
                for(int side:{0,1})if(legs[side].supports(bone))lift[side]=std::max(lift[side],need);
            }
        }
        return remaining;
    };
    const float initial=contact(true);
    if(lift[0]==0 && lift[1]==0)return initial;
    auto linear=transform;
    linear.m12=linear.m13=linear.m14=0;
    const auto up=Vector3Transform({0,1,0},MatrixInvert(linear));
    for(int side:{0,1})if(lift[side]>0)legs[side].raise(pose,mul(up,lift[side]));
    skin(model,pose);
    // A sliding knee or hand can still touch a higher tread. Only the
    // remaining overlap after the leg moves needs a whole-body correction.
    return contact(false);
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
    wardrobe_.unload();
    // raylib's UnloadModel deliberately leaves textures owned by the caller.
    std::set<unsigned int> textures;
    for (int i = 0; i < model_.materialCount; ++i)
        for (int map = MATERIAL_MAP_ALBEDO; map <= MATERIAL_MAP_BRDF; ++map) {
            const auto texture = model_.materials[i].maps[map].texture;
            if (texture.id && texture.id != rlGetTextureIdDefault() && textures.insert(texture.id).second)
                UnloadTexture(texture);
        }
    if (model_.meshCount)
        UnloadModel(model_);
    model_ = {};
    clips_ = {};
    pose_.clear();
    worldPose_.clear();
    blendFrom_.clear();
    upperBody_.clear();
    lastRun_ = nullptr;
    lastTime_ = -1;
    attempted_ = false;
    hand_ = finger_ = -1;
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
        if (std::strcmp(model_.bones[i].name, "Hand_R") == 0)
            hand_ = i;
        if (std::strcmp(model_.bones[i].name, "IndexFinger_01_1") == 0)
            finger_ = i;
    }
    for (int material = 0; material < model_.materialCount; ++material) {
        const auto texture = model_.materials[material].maps[MATERIAL_MAP_DIFFUSE].texture;
        if (texture.id && texture.id != rlGetTextureIdDefault())
            SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
    }
    TraceLog(LOG_INFO, "BANDIT: Ready, %d bones and %d animation clips", model_.boneCount,
             int(clips_.size()));
    return true;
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
            if(sliding && support.centre>0) {
                const bool passing=std::abs(dot(run.player.dodgeDirection,support.downhill))<.4f;
                const bool wide=std::abs(support.lateral(at))>support.halfWidth;
                if((passing || wide) && dot(at,support.downhill)>support.foot &&
                   !support.reachesTread(model_,drawTransform(run.player)))return;
                stairTilt_=support.slideTilt(at,phase_/duration(current_),run.player.dodgeDirection,yaw_);
            }
            if(support)floorOffset_+=support.lift(model_,at,drawTransform(run.player),run.player.dodge>0);
            if(support.treads && !run.dead)
                floorOffset_+=plantFeet(model_,worldPose_,support,drawTransform(run.player));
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
        phase_ = firePhase_ = firingBlend_ = 0;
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
    const bool movingShot = !dodge && !dead && current_ != PlayerAnimation::Fire && firingBlend_ > 0;
    for (int bone = 0; bone < model_.boneCount; ++bone) {
        Transform target = sample(current_, phase_, bone, !dodge && !dead);
        if (movingShot && upperBody_[size_t(bone)])
            target = blend(target, sample(PlayerAnimation::Fire, firePhase_, bone, true), firingBlend_);
        pose_[size_t(bone)] = reset ? target : blend(blendFrom_[size_t(bone)], target, transition_);
        const int parent = model_.bones[bone].parent;
        worldPose_[size_t(bone)] = parent < 0
                                       ? pose_[size_t(bone)]
                                       : worldTransform(worldPose_[size_t(parent)], pose_[size_t(bone)]);
    }
    skin(model_,worldPose_);
    const float targetYaw = std::atan2(player.facing.x, player.facing.z);
    yaw_ += std::remainder(targetYaw - yaw_, 2 * Pi) * (firing || dodge ? 1.0f : 1 - std::exp(-18 * dt));
}
Vector3 PlayerModel::worldPoint(Vector3 point, const Player &player) const {
    auto local=rotateY(mul(point,scale_),yaw_);
    if(stairTilt_)local=Vector3Transform(local,*stairTilt_);
    return add({player.position.x, player.position.y - .85f + floorOffset_, player.position.z},local);
}
Vector3 PlayerModel::muzzlePosition(const Player &player) const {
    const auto direction = unit(sub(player.aim,player.position));
    if (hand_ < 0 || !loaded()) return add(player.position,mul(direction,.7f));
    return add(worldPoint(worldPose_[size_t(hand_)].translation,player),mul(direction,.48f*accessoryScale()));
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
    for (int i = 0; i < model_.meshCount; ++i) {
        auto material = model_.materials[model_.meshMaterial[i]];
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
        DrawMesh(model_.meshes[i], material, transform);
    }
    if (artPoc)
        wardrobe_.draw(model_, worldPose_, transform, shader, shadowMap, 1);
    if (hand_ < 0 || dead)
        return;
    const Vector3 hand = worldPoint(worldPose_[size_t(hand_)].translation, player);
    Vector3 forward = player.shootPose > 0 ? unit(sub(player.aim, player.position))
                      : finger_ >= 0
                          ? unit(sub(worldPoint(worldPose_[size_t(finger_)].translation, player), hand))
                          : Vector3{0, -1, 0};
    const float s=accessoryScale();
    const Vector3 muzzle = add(hand, mul(forward, 0.48f*s));
    DrawCylinderEx(hand, muzzle, 0.055f*s, 0.045f*s, 6, Color{160, 167, 169, 255});
    DrawSphereEx(add(hand, mul(forward, 0.12f*s)), 0.09f*s, 4, 6, Color{75, 78, 80, 255});
}
} // namespace dw
