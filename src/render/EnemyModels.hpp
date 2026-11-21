#pragma once
#include "combat/Simulation.hpp"
#include "platform/Assets.hpp"
#include "render/SkinnedModel.hpp"
#include "rlgl.h"

namespace dw {
// Presentation only: source identities, collision radii and actor clocks remain
// owned by Simulation. Reuse the shipped Polyperfect meshes and embedded clips.
class EnemyModels {
  public:
    struct Selection { const char *asset; int slot; bool flying; float span; Color tint; };
    static std::optional<Selection> selection(const Enemy &e) {
        if (e.kind != EnemyKind::Monster || e.railCarrier) return {};
        if (e.monster == monsterId(85)) return Selection{"spider_red", 0, false, 3.6f, WHITE};
        if (e.monster == monsterId(18)) return Selection{"honeybee", 1, true, 2.8f, WHITE};
        if (e.monster == monsterId(14)) return Selection{"bumblebee", 2, true, 2.8f, WHITE};
        if (e.monster == monsterId(249)) return Selection{"bumblebee", 2, true, 3.4f, {255, 130, 105, 255}};
        return {};
    }
    void unload() { for (auto &asset : assets_) { asset.model.unload(); asset.span = 1; asset.centerY = 0; } }
    bool prepare(const Enemy &e) {
        const auto choice = selection(e);
        if (!choice) return false;
        auto &asset = assets_[size_t(choice->slot)];
        if (!asset.model.attempted()) {
#ifdef __EMSCRIPTEN__
            const auto directory = std::filesystem::path("/assets/animals");
#else
            auto directory = sourceAssetDirectory() / "animals";
            if (!std::filesystem::is_directory(directory))
                directory = std::filesystem::path(GetApplicationDirectory()) / "assets/animals";
#endif
            if (asset.model.load(directory / (std::string(choice->asset) + ".glb"))) {
                asset.model.pose(0, choice->flying ? 1.f : 0.f);
                const auto box = asset.model.bounds({}, {0, 0, 1}, 1);
                asset.span = std::max({box.max.x-box.min.x, box.max.z-box.min.z, .001f});
                asset.centerY = (box.min.y+box.max.y)*.5f;
            }
        }
        return asset.model.loaded();
    }
    bool ready(const Enemy &e) const {
        const auto choice = selection(e);
        return choice && assets_[size_t(choice->slot)].model.loaded();
    }
    bool draw(const Enemy &e, Shader shader = {}, Texture2D shadow = {}) {
        if (!prepare(e)) return false;
        if (!visible(e)) return true;
        const auto choice = *selection(e);
        auto &asset = assets_[size_t(choice.slot)];
        pose(asset, e, choice);
        const auto [position, scale] = placement(asset, e, choice);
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
        asset.model.draw(position, e.facing, scale, shader, shadow, 0, tint, e.flash > 0 || midas);
        return true;
    }
    std::optional<Box> bounds(const Enemy &e) {
        if (!prepare(e) || !visible(e)) return {};
        const auto choice = *selection(e);
        auto &asset = assets_[size_t(choice.slot)];
        pose(asset, e, choice);
        const auto [position, scale] = placement(asset, e, choice);
        return asset.model.bounds(position, e.facing, scale);
    }
  private:
    struct Asset { SkinnedModel model; float span = 1, centerY = 0; };
    std::array<Asset, 3> assets_;
    static bool visible(const Enemy &e) {
        return e.alive && e.state != EnemyState::Buried && e.state != EnemyState::Teleporting;
    }
    static void pose(Asset &asset, const Enemy &e, const Selection &choice) {
        // Actor time already holds during pause/inactive rooms and Freeze, and
        // accounts for Slow. Rendering never advances AI or fires an attack.
        const double phase = e.animationTime() + double(e.id % 31)*.071;
        asset.model.pose(phase, choice.flying ? 1.f : std::clamp(e.animationSpeed()*.5f, 0.f, 1.f));
    }
    static std::pair<Vector3, float> placement(const Asset &asset, const Enemy &e, const Selection &choice) {
        const float radius = e.statuses && e.statuses->unshrunkRadius > 0 ? e.statuses->unshrunkRadius : e.radius;
        const float shrink = e.statuses ? e.statuses->visualScale : 1;
        const float scale = choice.span*radius*e.championVisual*shrink/asset.span;
        auto at = add(e.position, {0, -.85f, 0});
        if (choice.flying)
            at.y += (1.1f+e.lift+.08f*std::sin(e.animationTime()*6+float(e.id)))*shrink - asset.centerY*scale;
        else at.y += e.lift*shrink;
        return {at, scale};
    }
};
} // namespace dw
