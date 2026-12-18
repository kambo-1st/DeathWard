#pragma once
#include "combat/Simulation.hpp"
#include <unordered_map>

namespace dw {

// A projectile's gameplay origin is the centre of its owner. Keep its visual
// launch in world space so turning or moving cannot drag a fired shot around.
class PlayerGunfire {
    struct Launch {
        Vector3 muzzle;
        bool active = false;
        bool blocked = false;
    };
    std::unordered_map<EntityId, Launch> bullets_;
    std::unordered_map<uint32_t, Launch> bursts_;
    const Simulation *run_ = nullptr;
    double time_ = -1;
    int room_ = -1;

    static bool primary(const Projectile &p) {
        const auto &c = p.context;
        return !p.hostile && p.kind == ProjectileKind::Bullet && !p.ghost && !p.returning &&
               !c.familiarAttack && !c.sourceEntity && !c.sourceItem && c.generation == 0 &&
               p.bounces == p.attack.bounces;
    }
    static float outboundRange(const Projectile &p) {
        const auto &a = p.attack;
        const float reach = a.canonicalFlight ? a.maxDistance : a.speed * a.life;
        return a.returnRange > 0 ? std::min(reach, a.returnRange) : reach;
    }

  public:
    struct Tracer {
        Vector3 position, axis, tail;
        float radius, stretch;
        bool visible = true;
    };

    void prepare(const Simulation &run, Vector3 muzzle) {
        if (run_ != &run || time_ > run.stats.duration || room_ != run.room) {
            bullets_.clear();
            bursts_.clear();
        }
        run_ = &run;
        time_ = run.stats.duration;
        room_ = run.room;
        for (auto &[id, launch] : bullets_) launch.active = false;
        for (auto &[id, launch] : bursts_) launch.active = false;
        for (const auto &burst : run.particleBursts) {
            if (burst.kind != ParticleEffect::PlayerMuzzle) continue;
            // Do not move an old puff to the current barrel on loading a save.
            const auto tip = burst.age < .1f ? muzzle : burst.position;
            bursts_.try_emplace(burst.seed, Launch{tip}).first->second.active = true;
        }
        for (const auto &p : run.projectiles) {
            if (!primary(p)) continue;
            auto it = bullets_.find(p.id);
            if (it == bullets_.end()) {
                // A resumed projectile may already be well into its flight.
                if (p.attack.life - p.life >= .1f) continue;
                it = bullets_.emplace(p.id, Launch{muzzle}).first;
            }
            auto &launch = it->second;
            launch.active = true;
            // A long barrel can poke through close cover. Suppress the tracer
            // there instead of showing it on the far side of the obstruction.
            const float reach = outboundRange(p);
            if (reach <= 0) continue;
            const float remaining = std::max(0.f, 1 - p.traveled / reach);
            const auto forward = add(p.position, mul(sub(launch.muzzle, p.origin), remaining));
            launch.blocked = !p.noWallCollision && run.arena.trace(p.position, forward, p.radius).hit;
        }
        std::erase_if(bullets_, [](const auto &entry) { return !entry.second.active; });
        std::erase_if(bursts_, [](const auto &entry) { return !entry.second.active; });
    }

    Vector3 emission(const ParticleBurst &burst) const {
        if (burst.kind == ParticleEffect::PlayerMuzzle)
            if (auto it = bursts_.find(burst.seed); it != bursts_.end()) return it->second.muzzle;
        return burst.position;
    }

    Tracer tracer(const Projectile &p, int shotSize) const {
        const float scale = std::clamp(shotSize, 15, 100) * .01f;
        const float radius = (p.playerFlight ? p.radius * 2 : p.radius) * scale;
        const float stretch = p.attack.rail ? 3.5f : 2.4f;
        float trail = (p.attack.rail ? 1.f : .6f) * scale;
        auto at = p.position;
        auto axis = unit(p.velocity);
        if (auto it = bullets_.find(p.id); it != bullets_.end()) {
            const auto &launch = it->second;
            // A straight shot runs from the muzzle to the original range
            // endpoint. A linear offset preserves uniform motion and lets
            // actual changes in velocity (e.g. homing) steer the round.
            const auto offset = sub(launch.muzzle, p.origin);
            const float reach = outboundRange(p);
            const auto path = sub(mul(axis, reach), offset);
            if (launch.blocked || reach <= 0 || dot(path, axis) <= radius * stretch)
                return {at, axis, at, radius, stretch, false};
            axis = unit(path);
            const auto start = add(offset, mul(axis, radius * stretch));
            at = add(p.position, mul(start, std::max(0.f, 1 - p.traveled / reach)));
            trail = std::min(trail, distance(at, launch.muzzle));
        } else if (p.playerFlight) at.y = reviewTearVisualY(*p.playerFlight, at.y);
        return {at, axis, sub(at, mul(axis, trail)), radius, stretch};
    }
};
} // namespace dw
