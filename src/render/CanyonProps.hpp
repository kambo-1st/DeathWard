#pragma once
#include "render/CanyonMineApproach.hpp"
#include "render/CanyonTrailScenes.hpp"
#include "render/MissionLighting.hpp"
#include "render/PlayerOcclusion.hpp"
#include "render/StaticPropModel.hpp"

namespace dw {
// Render-only groups share the same shadow, occlusion and model lifetime.
class CanyonProps {
    using Stop = CanyonMineApproach::Stop;
    using Stage = CanyonMineApproach::Stage;
    enum ModelId { Crate, Pan, Trough, Logs, Lantern, Wagon, Sacks, Tree, Barrel, Table, Bed, Seat, Cup, WaterTrough, HitchingPost, Count };
    enum class Group { Mine, Wreck, Snag, Station, Camp, Watering };
    struct Piece {
        Group group;
        ModelId id;
        Matrix transform;
        Box bounds;
        bool faded = false;
    };
    std::array<StaticPropModel, Count> models_;
    std::vector<Piece> pieces_;
    float place(Group group, ModelId id, Vector3 p, float yaw, float size) {
        auto shape = MatrixMultiply(MatrixScale(size, size, size), MatrixRotateY(yaw));
        auto transform = MatrixMultiply(shape, MatrixTranslate(p.x, p.y, p.z));
        const auto box = models_[id].bounds(transform);
        pieces_.push_back({group, id, transform, box});
        return box.max.y;
    }
    bool load(ModelId id) {
        static constexpr const char *names[Count] = {
            "crate.glb", "gold-pan.glb", "wood-box.glb", "mine-timbers.glb", "lantern.glb",
            "wagon-wreck.glb", "spilled-sacks.glb", "fallen-tree.glb", "broken-barrel.glb", "screening-table.glb",
            "camp-bed.glb", "log-seat.glb", "camp-cup.glb", "water-trough.glb", "hitching-post.glb"
        };
        return models_[id].prepare(std::filesystem::path("props/actor-models") / names[id]);
    }
    void pair(Group group, const std::optional<CanyonTrailScenes::Site> &site, ModelId body, ModelId cargo) {
        if (!site || !load(body) || !load(cargo)) return;
        // The wagon bows and the bottom of the tree root are buried in the
        // source meshes. Use their ground pivots to keep the trunks grounded.
        const auto &main = site->main, &spill = site->cargo;
        place(group, body, main.position, main.yaw, main.scale);
        place(group, cargo, spill.position, spill.yaw, spill.scale);
    }
    void station(const std::optional<CanyonTrailScenes::Station> &site) {
        if (!site || !load(Table) || !load(Trough) || !load(Pan)) return;
        auto put = [&](ModelId id, const CanyonTrailScenes::Piece &piece) {
            auto p = piece.position;
            p.y -= piece.scale * models_[id].bounds().min.y;
            place(Group::Station, id, p, piece.yaw, piece.scale);
        };
        put(Table, site->table);
        put(Trough, site->box);
        put(Pan, site->pan);
    }
    void camp(const std::optional<CanyonTrailScenes::Camp> &site) {
        if (!site || !load(Bed) || !load(Seat) || !load(Cup)) return;
        const auto &bed = site->bed, &seat = site->seat;
        place(Group::Camp, Bed, bed.position, bed.yaw, bed.scale);
        place(Group::Camp, Seat, seat.position, seat.yaw, seat.scale);
        // Local top of SM_Prop_LogSeat_01 at either end of its split face.
        // Set the cup base just into the wood, with its handle toward the cot.
        const Vector3 rest{-.9f * site->side, site->side > 0 ? .266f : .268f, 0};
        auto cup = add(seat.position, rotateY(mul(rest,seat.scale), seat.yaw));
        place(Group::Camp, Cup, cup, seat.yaw + 1.25f, 1.12f);
    }
    static bool visible(Group group, const CreekStyles &styles, bool detail) {
        if (group == Group::Watering) return detail && styles.wateringStop;
        if (group == Group::Wreck) return detail && styles.wagonWreck;
        if (group == Group::Snag) return detail && styles.floodDebris;
        if (group == Group::Camp) return styles.overnightCamp;
        if (group == Group::Station) return styles.prospector;
        return styles.mineApproach;
    }
    void compose(const Stop &site) {
        auto put = [&](ModelId id, float x, float z, float yaw, float size, float height = 0.f) {
            auto p = add(site.position, Vector3Transform({x, 0, z}, MatrixRotateY(site.yaw)));
            p.y = height - size * models_[id].bounds().min.y;
            return place(Group::Mine, id, p, site.yaw + yaw, size);
        };
        switch (site.stage) {
        case Stage::Pan: {
            const float top = put(Crate, -.28f, .23f, .16f, 1.12f);
            put(Pan, -.21f, .31f, -.2f, 1.58f, top - .011f);
            put(Trough, .31f, 1.15f, -.1f, .9f);
            break;
        }
        case Stage::Timbers: {
            put(Logs, 0, -.62f, .035f, .53f);
            const float top = put(Crate, -.68f, .38f, -.16f, 1.02f);
            put(Lantern, -.61f, .41f, .19f, 1.16f, top);
            break;
        }
        }
    }
  public:
    void clear() { pieces_.clear(); }
    void unload() {
        clear();
        for (auto &model : models_)
            model.unload();
    }
    bool nearScenery(Vector3 p, float radius) const {
        for (const auto &piece : pieces_)
            if (planarDistance(p, Vector3Clamp(p, piece.bounds.min, piece.bounds.max)) < radius)
                return true;
        return false;
    }
    void prepare(std::span<const Stop> stops, const CanyonTrailScenes &sites) {
        clear();
        pair(Group::Wreck, sites.wreck, Wagon, Sacks);
        pair(Group::Snag, sites.snag, Tree, Barrel);
        station(sites.station);
        camp(sites.camp);
        if (sites.watering && load(WaterTrough) && load(HitchingPost)) {
            const auto &trough = sites.watering->trough, &post = sites.watering->post;
            place(Group::Watering, WaterTrough, trough.position, trough.yaw, trough.scale);
            place(Group::Watering, HitchingPost, post.position, post.yaw, post.scale);
        }
        if (!stops.empty() && load(Crate) && load(Pan) && load(Trough) && load(Logs) && load(Lantern))
            for (const auto &stop : stops)
                compose(stop);
    }
    void drawShadows(Shader depth, const MissionLighting &light, const CreekStyles &styles, bool detail) const {
        for (const auto &p : pieces_)
            if (visible(p.group, styles, detail) && light.contains(p.bounds))
                models_[p.id].draw(p.transform, depth);
    }
    void draw(const MissionLighting &light, const PlayerOcclusion &occlusion, Vector3 focus, bool faded,
              const CreekStyles &styles, bool detail) {
        for (auto &p : pieces_) {
            if (!visible(p.group, styles, detail)) continue;
            if (!faded)
                p.faded = occlusion.intersects(p.bounds) && models_[p.id].blocks(occlusion, p.transform);
            if (p.faded != faded || (!light.survey() && planarDistance(p.bounds.min, focus) > 75))
                continue;
            models_[p.id].draw(p.transform, light.actorShader(), light.texture(), faded ? Color{255,255,255,56} : WHITE);
        }
    }
    friend struct CanyonCameraChecks;
};
} // namespace dw
