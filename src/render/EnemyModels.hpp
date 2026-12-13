#pragma once
#include "combat/Simulation.hpp"
#include "platform/Assets.hpp"
#include "render/SkinnedModel.hpp"
#include "render/MountedGunModel.hpp"
#include "rlgl.h"
#include <stdexcept>

namespace dw {
// Presentation only: source identities, collision radii and actor clocks remain
// owned by Simulation. Reuse the shipped pack meshes and embedded clips.
class EnemyModels {
  public:
    static constexpr size_t MaxCachedActors=128, MaxCachedPoseBytes=32*1024*1024;
    struct PoseCacheStats {size_t requests=0,hits=0,deformations=0,bytes=0,entries=0;};
    // Actors must remain immutable for this scope. No cached pose is valid
    // beyond it: simulation steps, ID reuse and camera/room changes are fresh.
    class PoseFrame {
      public:
        explicit PoseFrame(EnemyModels &owner):owner_(owner){owner_.startPoseFrame();}
        ~PoseFrame(){owner_.finishPoseFrame();}
        PoseFrame(const PoseFrame &)=delete;
        PoseFrame &operator=(const PoseFrame &)=delete;
      private: EnemyModels &owner_;
    };
    PoseFrame beginPoseFrame(){return PoseFrame(*this);}
    void setPoseCacheEnabled(bool enabled){cacheEnabled_=enabled;}
    const PoseCacheStats &poseCacheStats() const{return cacheStats_;}
    struct Selection {
        const char *asset; int slot; bool flying; float span; Color tint;
        const char *directory = "animals";
        bool humanoid = false;
        int referenceSlot = -1; // Cropped bodies inherit the full character's scale.
        bool burrower = false;
        bool swarmBoss = false;
        bool hoppingBoss = false;
        bool sentry = false;
        bool charger = false;
    };
    static std::optional<Selection> selection(const Enemy &e) {
        if (e.kind == EnemyKind::Boss && !e.railCarrier && e.monster == monsterId(67) && e.duke)
            return Selection{"bumblebee", 8, true, 2.85f, WHITE, "animals", false, -1, false, true};
        if (e.kind == EnemyKind::Boss && !e.railCarrier && e.monster == monsterId(20) && e.monstro)
            return Selection{"boar", 9, false, 3.8f/1.84615385f, WHITE, "animals", false, -1, false, false, true};
        if (e.kind != EnemyKind::Monster || e.railCarrier) return {};
        if (e.monster == monsterId(12)) {Selection s{"mounted_gun",-1,false,1,WHITE,"enemies/mounted-gun"};s.sentry=true;return s;}
        if (e.monster == monsterId(23)) {Selection s{"buffalo",10,false,1.8f/.6f,WHITE};s.charger=true;return s;}
        if (e.monster == monsterId(85)) return Selection{"spider_red", 0, false, 3.6f, WHITE};
        if (e.monster == monsterId(13)) return Selection{"honeybee", 1, true, 2.3f, {190,207,218,255}};
        if (e.monster == monsterId(18)) return Selection{"honeybee", 1, true, 2.8f, WHITE};
        if (e.monster == monsterId(222)) return Selection{"honeybee", 1, true, 3.2f, {160,200,255,255}};
        if (e.monster == monsterId(14)) return Selection{"bumblebee", 2, true, 2.8f, WHITE};
        if (e.monster == monsterId(249)) return Selection{"bumblebee", 2, true, 3.4f, {255, 130, 105, 255}};
        if (e.monster == monsterId(10, 1)) return Selection{"thug", 3, false, 10.f/3, WHITE, "enemies/western", true};
        if (e.monster == monsterId(10)) return Selection{"thug_02", 4, false, 10.f/3, WHITE, "enemies/western", true};
        if (e.monster == monsterId(244)) return Selection{"meerkat", 7, false, 1.12f/.39f, WHITE, "animals", false, -1, true};
        if (e.monster == monsterId(11) || e.monster == monsterId(11, 1)) {
            // Unmapped Gaper variants keep their procedural family appearance.
            if (e.visualOrigin.type == 10 && e.visualOrigin != monsterId(10) && e.visualOrigin != monsterId(10, 1)) return {};
            const bool second = e.visualOrigin == monsterId(10) ||
                (e.visualOrigin.type != 10 && e.monster.variant == 1);
            return Selection{second ? "thug_02_headless" : "thug_headless", second ? 6 : 5,
                             false, 10.f/3, WHITE, "enemies/western", true, second ? 4 : 3};
        }
        return {};
    }
    void unload() { poseCache_.clear();cacheUsed_=0;installedPose_.fill(NoPose);sentry_.unload(); for (auto &asset : assets_) { asset.model.unload(); asset.span = 1; asset.centerY = asset.groundY = 0; } }
    bool prepare(const Enemy &e) {
        const auto choice = selection(e);
        if (!choice) return false;
        if (choice->sentry) return sentry_.prepare();
        if (choice->referenceSlot >= 0) {
            Enemy parent;
            parent.kind = EnemyKind::Monster;
            parent.monster = monsterId(10, choice->referenceSlot == 3 ? 1 : 0);
            if (!prepare(parent)) return false;
        }
        auto &asset = assets_[size_t(choice->slot)];
        if (!asset.model.attempted()) {
#ifdef __EMSCRIPTEN__
            const auto directory = std::filesystem::path("/assets") / choice->directory;
#else
            auto directory = sourceAssetDirectory() / choice->directory;
            if (!std::filesystem::is_directory(directory))
                directory = std::filesystem::path(GetApplicationDirectory()) / "assets" / choice->directory;
#endif
            if (asset.model.load(directory / (std::string(choice->asset) + ".glb"))) {
                asset.model.pose(0, choice->flying ? 1.f : 0.f);
                if(choice->charger)asset.model.poseBlend("Idle",.25f,"Idle",.25f,0);
                if (choice->burrower)
                    asset.model.poseBlend("IdleStanding",.35f,"IdleStanding",.35f,0);
                if (choice->swarmBoss)
                    asset.model.poseBlend("Fly",.25f,"Fly",.25f,0);
                if (choice->hoppingBoss)
                    asset.model.poseBlend("Idle",.25f,"Idle",.25f,0);
                const auto box = asset.model.bounds({}, {0, 0, 1}, 1);
                asset.span = choice->humanoid || choice->burrower ? std::max(box.max.y-box.min.y, .001f)
                    : std::max({box.max.x-box.min.x, box.max.z-box.min.z, .001f});
                asset.centerY = (box.min.y+box.max.y)*.5f;
                asset.groundY = box.min.y;
                if (choice->referenceSlot >= 0)
                    asset.span = assets_[size_t(choice->referenceSlot)].span;
            }
        }
        return asset.model.loaded();
    }
    bool ready(const Enemy &e) const {
        const auto choice = selection(e);
        return choice && (choice->sentry ? sentry_.ready() : assets_[size_t(choice->slot)].model.loaded());
    }
    std::optional<Box> conservativeBounds(const Enemy &e) const {
        const auto choice=selection(e);
        if(!choice||choice->sentry||!ready(e))return {};
        const auto &asset=assets_[size_t(choice->slot)];
        const float radius=e.statuses&&e.statuses->unshrunkRadius>0?e.statuses->unshrunkRadius:e.radius;
        const float shrink=e.statuses?e.statuses->visualScale:1;
        const float scale=choice->span*radius*e.championVisual*shrink/asset.span;
        const bool locomotion=!(choice->charger||choice->hoppingBoss||choice->swarmBoss||choice->burrower);
        auto bound=asset.model.animationBounds({},e.facing,scale,locomotion);
        if(!bound||scale<0||shrink<0)return {};
        auto b=*bound;auto at=add(e.position,{0,-.85f,0});
        if(choice->hoppingBoss) {
            // Actual placement recentres each posed box and grounds its bottom.
            const auto span=sub(b.max,b.min);
            b={{-span.x*.5f,0,-span.z*.5f},{span.x*.5f,span.y,span.z*.5f}};
            at.y+=(e.lift+.025f)*shrink;
        } else if(choice->swarmBoss) {
            // Both the geometry and the anchoring Root_M joint lie in b.
            const auto span=sub(b.max,b.min);b={mul(span,-1),span};
            at.y+=(radius*e.championVisual*1.6f+e.lift)*shrink;
        } else {
            if(choice->flying)at.y+=(1.1f+e.lift+.08f*std::sin(e.animationTime()*6+float(e.id)))*shrink-asset.centerY*scale;
            else at.y+=e.lift*shrink;
            if(choice->charger)at.y+=.025f*(radius/.6f)*e.championVisual*shrink-asset.groundY*scale;
            if(choice->burrower&&e.roundWorm)b.min.y-=(1-e.roundWorm->visibility())*std::max(0.f,b.max.y);
        }
        b.min=add(b.min,at);b.max=add(b.max,at);
        if(e.headless) {
            const float pad=2*radius*e.championVisual*shrink+.1f*scale;
            b.min=sub(b.min,{pad,pad,pad});b.max=add(b.max,{pad,pad,pad});
        }
        // Grounding/recentring and draw matrices round in a different order.
        const float epsilon=.01f+1e-5f*std::max(length(b.min),length(b.max));
        b.min=sub(b.min,{epsilon,epsilon,epsilon});b.max=add(b.max,{epsilon,epsilon,epsilon});
        return b;
    }
    bool draw(const Enemy &e, Shader shader = {}, Texture2D shadow = {}) {
        if (!prepare(e)) return false;
        if (!visible(e)) return true;
        const auto choice = *selection(e);
        // Per-draw copies in SkinnedModel keep hit flashes/champions from leaking
        // between actors that share a mesh, or into Fort Mercy residents.
        Color tint = choice.tint;
        if (e.champion >= 0) tint = e.champion == 25
            ? ColorFromHSV(std::fmod(e.age*90, 360.f), .6f, .85f) : e.championTint;
        if (e.affectedBy(EnemyStatus::Fear)) tint = ColorLerp(tint, {147,176,188,255}, .4f);
        if (e.affectedBy(EnemyStatus::Confusion)) tint = ColorLerp(tint, {186,142,201,255}, .35f);
        if (e.affectedBy(EnemyStatus::Charm)) tint = ColorLerp(tint, {232,118,161,255}, .6f);
        if (e.affectedBy(EnemyStatus::Slow)) tint = ColorLerp(tint, {177,154,93,255}, .55f);
        if (e.affectedBy(EnemyStatus::Poison)) tint = ColorLerp(tint, {118,177,76,255}, .6f);
        if (e.affectedBy(EnemyStatus::Burn)) tint = ColorLerp(tint, {218,103,48,255}, .55f);
        const bool midas = e.statuses && e.statuses->midas > 0;
        if (midas) tint = {225,175,61,255};
        if (e.affectedBy(EnemyStatus::Freeze)) tint = ColorLerp(tint, {133,204,235,255}, .65f);
        if (e.flash > 0) tint = {245,233,206,255};
        tint = ColorAlpha(tint, e.championVisibility());
        rlDrawRenderBatchActive();
        if (choice.sentry) {sentry_.draw(e,shader,shadow,tint,e.flash>0||midas);return true;}
        auto &asset = assets_[size_t(choice.slot)];
        poseActor(asset,e,choice);
        const auto [position,scale]=placement(asset,e,choice);
        asset.model.draw(position, e.facing, scale, shader, shadow, 0, tint, e.flash > 0 || midas,
                         choice.burrower ? std::optional<float>{e.position.y-.85f} : std::nullopt);
        return true;
    }
    std::optional<Box> bounds(const Enemy &e) {
        if (!prepare(e) || !visible(e)) return {};
        const auto choice = *selection(e);
        if(choice.sentry)return sentry_.bounds(e);
        auto &asset = assets_[size_t(choice.slot)];
        poseActor(asset, e, choice);
        const auto [position, scale] = placement(asset, e, choice);
        auto box = asset.model.bounds(position, e.facing, scale);
        if (choice.burrower) {
            box.min.y = std::max(box.min.y,e.position.y-.85f);
            if (box.max.y <= box.min.y) return {};
        }
        return box;
    }
    void drawEffects(const Enemy &e) {
        if(visible(e)&&e.monster==monsterId(12)&&ready(e)){sentry_.effects(e);return;}
        if (!visible(e) || !e.headless || e.monster != monsterId(11) || !ready(e)) return;
        const auto choice = *selection(e);
        auto &asset = assets_[size_t(choice.slot)];
        poseActor(asset, e, choice);
        const auto [position, scale] = placement(asset, e, choice);
        const auto neck = asset.model.jointPosition("Neck", {0,.04f,0}, position, e.facing, scale);
        if (!neck) return;
        const float radius = (e.statuses && e.statuses->unshrunkRadius > 0 ? e.statuses->unshrunkRadius : e.radius)
            * e.championVisual * (e.statuses ? e.statuses->visualScale : 1.f);
        // Retain Gusher's existing ten-frame continuous cue, attached to the
        // animated collar. It does not signal or produce a gameplay projectile.
        for (int n = 0; n < 3; ++n) {
            const float t = std::fmod(float(e.headless->animationTicks % 10)/10 + float(n)/3, 1.f);
            DrawSphereEx(add(*neck, {0,t*radius*1.5f,0}), radius*.17f*(1-t*.5f), 7, 10,
                         ColorAlpha({153,42,49,255}, e.championVisibility()));
        }
    }
  private:
    struct Asset { SkinnedModel model; float span = 1, centerY = 0, groundY = 0; };
    std::array<Asset, 11> assets_;
    MountedGunModel sentry_;
    struct CachedPose {
        const Enemy *actor=nullptr;
        EntityId id=0;
        int slot=-1;
        SkinnedModel::PoseSnapshot pose;
    };
    static constexpr size_t NoPose=size_t(-1);
    std::vector<CachedPose> poseCache_;
    std::array<size_t,11> installedPose_{};
    size_t cacheUsed_=0;
    bool cacheEnabled_=true,frameActive_=false;
    PoseCacheStats cacheStats_;
    void startPoseFrame() {
        if(frameActive_)throw std::logic_error("Nested enemy pose frame");
        frameActive_=true;cacheUsed_=0;cacheStats_={};installedPose_.fill(NoPose);
    }
    void finishPoseFrame() {
        frameActive_=false;poseCache_.resize(cacheUsed_);installedPose_.fill(NoPose);
        cacheStats_.entries=cacheUsed_;
    }
    void poseActor(Asset &asset,const Enemy &e,const Selection &choice) {
        ++cacheStats_.requests;
        const auto slot=size_t(choice.slot);
        if(frameActive_&&cacheEnabled_)for(size_t i=0;i<cacheUsed_;++i) {
            const auto &entry=poseCache_[i];
            if(entry.actor!=&e||entry.id!=e.id||entry.slot!=choice.slot)continue;
            if(installedPose_[slot]==i||asset.model.restorePose(entry.pose)) {
                installedPose_[slot]=i;++cacheStats_.hits;return;
            }
            break;
        }
        installedPose_[slot]=NoPose;pose(asset,e,choice);++cacheStats_.deformations;
        if(!frameActive_||!cacheEnabled_)return;
        const auto bytes=asset.model.poseByteSize();
        if(cacheUsed_>=MaxCachedActors||bytes>MaxCachedPoseBytes-cacheStats_.bytes)return;
        if(cacheUsed_==poseCache_.size())poseCache_.emplace_back();
        auto &entry=poseCache_[cacheUsed_];
        if(!asset.model.capturePose(entry.pose))return;
        entry.actor=&e;entry.id=e.id;entry.slot=choice.slot;
        installedPose_[slot]=cacheUsed_++;cacheStats_.bytes+=bytes;
    }
    static bool visible(const Enemy &e) {
        return e.alive && e.state != EnemyState::Buried && e.state != EnemyState::Teleporting
            && (!e.roundWorm || e.roundWorm->phase != RoundWormPhase::Hidden);
    }
    static void pose(Asset &asset, const Enemy &e, const Selection &choice) {
        // Actor time already holds during pause/inactive rooms and Freeze, and
        // accounts for Slow. Rendering never advances AI or fires an attack.
        const double phase = e.animationTime() + double(e.id % 31)*.071;
        if(choice.charger) {
            const char *clip=e.state==EnemyState::Charging?"Run":"Walk";
            const float idle=float(std::fmod(phase/std::max(asset.model.clipDuration("Idle"),.001f),1.));
            const float move=float(std::fmod(phase/std::max(asset.model.clipDuration(clip),.001f),1.));
            asset.model.poseBlend("Idle",idle,clip,move,std::clamp(e.animationSpeed()*2,0.f,1.f));
            return;
        }
        if (choice.hoppingBoss) {
            const auto &r = *e.monstro;
            const float frame = float(r.frame);
            const auto smooth=[](float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);};
            // The pack has no jump/spit clips. Reuse its attack for the volley
            // cue and a running stride for the tucked leap/landing posture.
            // Only existing controller frames and e.lift move this presentation.
            if (r.action == MonstroAction::Spit) {
                const float attack = frame <= 21 ? frame/21*.45f : .45f+(frame-21)/21*.55f;
                const float blend = smooth(frame/6)*smooth((54-frame)/12);
                asset.model.poseBlend("Idle",.25f,"Attack",attack,blend);
            } else if (r.action == MonstroAction::Walk) {
                const float stride = .25f+.5f*std::clamp((frame-6)/16,0.f,1.f);
                asset.model.poseBlend("Idle",.25f,"Run",stride,smooth(frame/6)*smooth((30-frame)/8));
            } else if (r.action == MonstroAction::JumpUp)
                asset.model.poseBlend("Idle",.25f,"Run",.25f,smooth(frame/10));
            else if (r.action == MonstroAction::JumpDown) {
                if (frame < 32)
                    asset.model.poseBlend("Run",.25f,"Run",.75f,smooth(frame/32));
                else
                    asset.model.poseBlend("Run",.75f,"Idle",.25f,smooth((frame-32)/12));
            } else {
                const float idle = float(std::fmod(phase/std::max(asset.model.clipDuration("Idle"),.001f),1.));
                asset.model.poseBlend("Idle",idle,"Idle",idle,0);
            }
            return;
        }
        if (choice.swarmBoss) {
            const auto &r = *e.duke;
            const float duration = std::max(asset.model.clipDuration("Fly"), .001f);
            if (r.state != 13 && r.state != 14 && r.state != 8) {
                const float cycle = float(std::fmod(phase/duration, 1.));
                asset.model.poseBlend("Fly",cycle,"Fly",cycle,0);
            } else {
                // The controller increments frame after the event. Align the
                // authored attack pose to its visible post-AI frame and hold it
                // when a birth waits for capacity. Never advance a render clock.
                const float frame = std::clamp(float(r.frame-1), 0.f, 39.f);
                const float event = r.state == 13 ? 20.f : r.state == 14 ? 18.f : 17.f;
                const float attack = frame <= event ? frame/event*.45f
                    : .45f+(frame-event)/(39-event)*.55f;
                const auto smooth=[](float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);};
                const float blend = smooth(frame/6)*smooth((39-frame)/7);
                const float cycle = std::fmod(frame/(30*duration),1.f);
                asset.model.poseBlend("Fly",cycle,"Attack",attack,blend,"Root_M");
            }
            return;
        }
        if (choice.burrower && e.roundWorm) {
            const auto &r = *e.roundWorm;
            const float frame = float(r.frame);
            const auto smooth=[](float t){t=std::clamp(t,0.f,1.f);return t*t*(3-2*t);};
            // Reuse authored standing/attack clips. All phases derive from the
            // existing controller, including a capacity-held shot at frame 38.
            if (r.phase == RoundWormPhase::DigIn)
                asset.model.poseBlend("IdleStanding",0,"IdleStandingOut",frame/17,smooth(frame/4));
            else if (frame < 12)
                asset.model.poseBlend("IdleStandingIn",frame/12,"IdleStanding",0,smooth((frame-8)/4));
            else if (frame < 30)
                asset.model.poseBlend("IdleStanding",(frame-12)/18,"IdleStanding",0,0);
            else if (frame < 48) {
                const float attack = frame <= 38 ? (frame-30)/8*.45f : .45f+(frame-38)/10*.55f;
                asset.model.poseBlend("IdleStanding",0,"Attack",attack,smooth((frame-30)/4));
            } else
                asset.model.poseBlend("Attack",1,"IdleStanding",0,smooth((frame-48)/6));
            return;
        }
        if (choice.humanoid) {
            const bool headless = e.monster.type == 11;
            const float alert = headless ? (e.monster.variant == 0 ? 1.f : 0.f)
                : e.monster.variant == 0 ? (e.gaper ? e.gaper->eyeOpenness : 0.f) : 1.f;
            const float walk = e.gaper ? e.gaper->walkPhase : float(std::fmod(phase / std::max(asset.model.clipDuration("Walk"), .001f), 1.));
            asset.model.posePursuer(phase, walk,
                                   std::clamp(e.animationSpeed()*.5f, 0.f, 1.f), alert);
            return;
        }
        asset.model.pose(phase, choice.flying ? 1.f : std::clamp(e.animationSpeed()*.5f, 0.f, 1.f));
    }
    static std::pair<Vector3, float> placement(const Asset &asset, const Enemy &e, const Selection &choice) {
        const float radius = e.statuses && e.statuses->unshrunkRadius > 0 ? e.statuses->unshrunkRadius : e.radius;
        const float shrink = e.statuses ? e.statuses->visualScale : 1;
        const float scale = choice.span*radius*e.championVisual*shrink/asset.span;
        auto at = add(e.position, {0, -.85f, 0});
        if (choice.hoppingBoss) {
            // Keep the fixed-scale body centered over its planar collider and
            // ground the pose before adding the existing jump height exactly once.
            const auto box = asset.model.bounds({},e.facing,scale);
            at = sub(at,{(box.min.x+box.max.x)*.5f,box.min.y,(box.min.z+box.max.z)*.5f});
            at.y += (e.lift+.025f)*shrink;
            return {at,scale};
        }
        if (choice.swarmBoss) {
            // The pack attack ascends several body lengths. Pin its body joint
            // to the actor, retaining the authored posture but not root travel.
            const auto root = asset.model.jointPosition("Root_M", {}, {}, e.facing, scale);
            at.y += (radius*e.championVisual*1.6f+e.lift)*shrink;
            if (root) at = sub(at,*root);
            return {at,scale};
        }
        if (choice.flying)
            at.y += (1.1f+e.lift+.08f*std::sin(e.animationTime()*6+float(e.id)))*shrink - asset.centerY*scale;
        else at.y += e.lift*shrink;
        if (choice.charger) {
            // The buffalo uses a small source scale. Replace scaled loader
            // padding with world-space clearance, retaining authored stride lift.
            at.y += .025f*(radius/.6f)*e.championVisual*shrink - asset.groundY*scale;
        }
        if (choice.burrower && e.roundWorm) {
            const auto box=asset.model.bounds({}, {0,0,1}, scale);
            at.y -= (1-e.roundWorm->visibility()) * std::max(0.f,box.max.y);
        }
        return {at, scale};
    }
};
} // namespace dw
