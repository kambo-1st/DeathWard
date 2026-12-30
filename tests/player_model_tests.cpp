#include "render/PlayerModel.hpp"
#include "render/PlayerGunfire.hpp"
#include <iostream>
#include <stdexcept>

namespace dw {
struct PlayerModelChecks {
    static bool armed(const PlayerModel &model) {
        return model.left_.hand >= 0 && model.right_.hand >= 0 && model.rifle_.ready();
    }
    static bool attached(const PlayerModel &model, const Player &player) {
        const auto gun = model.rifleTransform(player);
        const auto palm = [&](int hand, Vector3 offset) {
            const auto &wrist = model.pose()[hand];
            return model.worldPoint(add(wrist.translation, Vector3RotateByQuaternion(offset, wrist.rotation)), player);
        };
        const auto triggerHand = palm(model.right_.hand, {-.090f, .026f, .011f});
        if(model.guide)
            return model.sidearm() && model.revolver_.meshCount()==4 &&
                   distance(triggerHand,Vector3Transform({0,-.019f,.008f},gun))<.001f &&
                   distance(model.muzzlePosition(player),Vector3Transform({0,.0642f,.3329843f},gun))<.0001f;
        const auto supportHand = palm(model.left_.hand, {.084f, -.037f, .003f});
        return distance(triggerHand, Vector3Transform({0, -.021f, .009f}, gun)) < .0001f &&
               distance(supportHand, Vector3Transform({0, .027f, .270f}, gun)) < .0001f &&
               distance(model.muzzlePosition(player), Vector3Transform({0, .05058f, .68185025f}, gun)) < .0001f;
    }
    static bool armsIntact(const PlayerModel &model) {
        for (const auto &arm : {model.right_, model.left_}) {
            for (int bone : {arm.elbow, arm.hand}) {
                const auto &parent = model.pose()[model.model().bones[bone].parent];
                const float original = length(Vector3Multiply(model.pose_[bone].translation, parent.scale));
                if (std::abs(distance(parent.translation, model.pose()[bone].translation) - original) > .0001f)
                    return false;
            }
        }
        return true;
    }
    static float stockGap(const PlayerModel &model, const Player &player) {
        const auto stock = Vector3Transform({0, -.06f, -.264f}, model.rifleTransform(player));
        return distance(stock, model.worldPoint(model.pose()[model.right_.shoulder].translation, player));
    }
    static Vector3 barrel(const PlayerModel &model, const Player &player) {
        const auto gun = model.rifleTransform(player);
        return unit(sub(model.muzzlePosition(player), Vector3Transform({0, model.guide?.0642f:.05058f, 0}, gun)));
    }
};
} // namespace dw

namespace {
using namespace dw;
void check(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}
BoundingBox animatedBounds(const Model &model) {
    BoundingBox result{{1000, 1000, 1000}, {-1000, -1000, -1000}};
    for (int mesh = 0; mesh < model.meshCount; ++mesh)
        for (int vertex = 0; vertex < model.meshes[mesh].vertexCount; ++vertex) {
            const float *point = model.meshes[mesh].animVertices + vertex * 3;
            for (int axis = 0; axis < 3; ++axis)
                check(std::isfinite(point[axis]), "skinned vertices stay finite");
            result.min.x = std::min(result.min.x, point[0]);
            result.min.y = std::min(result.min.y, point[1]);
            result.min.z = std::min(result.min.z, point[2]);
            result.max.x = std::max(result.max.x, point[0]);
            result.max.y = std::max(result.max.y, point[1]);
            result.max.z = std::max(result.max.z, point[2]);
        }
    return result;
}
float poseDifference(const std::vector<Transform> &a, const std::vector<Transform> &b) {
    float difference = 0;
    for (size_t i = 0; i < a.size(); ++i)
        difference += distance(a[i].translation, b[i].translation);
    return difference;
}
void verifyRifle(PlayerModel &model) {
    check(PlayerModelChecks::armed(model), "packaged Synty rifle loads with both arms");
    Player p;
    p.position = {7, 2.85f, -4};
    double time = 0;
    const auto step = [&] {
        model.update(p, time, &p);
        time += Tick;
        check(PlayerModelChecks::armsIntact(model), "weapon pose preserves arm lengths");
        check(PlayerModelChecks::attached(model, p), "grip and flash stay registered to the weapon");
    };
    p.facing = {0, 0, 1};
    step();
    check(PlayerModelChecks::barrel(model, p).y < -.35f && model.muzzlePosition(p).y > p.position.y - .85f,
          "idle rifle points down and clears the floor");
    for (float speed : {0.f, 2.f, 6.f}) {
        p.velocity.z = speed;
        p.shootPose = 0;
        for (int i = 0; i < 20; ++i) step();
        p.shootPose = .32f;
        for (int i = 0; i < 8; ++i) {
            p.facing = rotateY({0, 0, 1}, i * Pi / 4);
            for (float height : {0.f, 2.f, -2.f}) {
                p.aim = add(p.position, mul(p.facing, 8));
                p.aim.y += height;
                step();
                check(distance(PlayerModelChecks::barrel(model, p), unit(sub(p.aim, p.position))) < .0001f,
                      "barrel follows all eight firing directions and target elevation");
            }
        }
    }
    p.shootPose = 0;
    for (bool moving : {true, false}) {
        p.dodgeMoving = moving;
        for (int i = 0; i < 48; ++i) {
            p.dodge = .22f * (1 - i / 48.f);
            step();
            check(model.muzzlePosition(p).y > p.position.y - .85f, "barrel clears the flat floor during dodge");
        }
    }
}
void verifyRifleLaunch(PlayerModel &model) {
    Simulation run(715, 1, {}, MissionTheme::Mine);
    run.godMode = true;
    run.enemies.clear();
    run.canonicalShooting = true;
    PlayerGunfire shots;
    Input input;
    input.fire = true;
    input.aimDirection = Vector3{1, 0, 0};
    run.step(input);
    model.update(run);
    check(run.projectiles.size() == 1, "one primary rifle shot");
    auto &p = run.projectiles.front();
    const auto origin = p.origin;
    const auto muzzle = model.muzzlePosition(run.player);
    const auto burst = std::find_if(run.particleBursts.begin(), run.particleBursts.end(),
        [](const auto &b) { return b.kind == ParticleEffect::PlayerMuzzle; });
    check(burst != run.particleBursts.end(), "player flash and smoke emitted");
    shots.prepare(run, muzzle);
    for (int size : {15, 35, 100}) {
        const auto tracer = shots.tracer(p, size);
        const auto back = sub(tracer.position, mul(tracer.axis, tracer.radius * tracer.stretch));
        check(tracer.visible && distance(back, muzzle) < .0001f &&
              dot(sub(tracer.tail, muzzle), tracer.axis) >= -.0001f,
              "bullet and trail emerge at the rifle tip");
    }
    check(distance(shots.emission(*burst), muzzle) < .0001f, "flash and smoke start at rifle tip");
    check(distance(p.position, origin) < .0001f && distance(origin, run.player.position) < .0001f,
          "rifle presentation preserves collision origin");
    const auto first = shots.tracer(p, 35);
    const auto turned = add(muzzle, {0, 1, -3});
    shots.prepare(run, turned);
    check(distance(shots.tracer(p, 35).position, first.position) < .0001f &&
          distance(shots.emission(*burst), muzzle) < .0001f, "turning cannot drag a shot or its smoke");
    // Sample the whole shot. Checking only forward motion missed a mid-flight
    // dip and speed change when the muzzle offset and the old drop overlapped.
    const auto initial = p;
    for (const Vector3 velocity : {initial.velocity, add(initial.velocity, {0, 0, 2}),
                                   add(initial.velocity, {0, 2, 0}), add(initial.velocity, {0, -2, 0})}) {
        p = initial;
        p.noWallCollision = true; // Sample beyond the fixture wall. Cover is tested separately below.
        p.velocity = velocity;
        const auto end = add(origin, mul(unit(velocity), p.attack.maxDistance));
        const auto line = unit(sub(end, muzzle));
        for (int tick = 0; tick <= 80; ++tick) {
            const float fraction = tick / 80.f;
            p.traveled = fraction * p.attack.maxDistance;
            p.position = Vector3Lerp(origin, end, fraction);
            if (tick) advancePlayerTear(*p.playerFlight, Tick * p.playerFlight->reviewClockScale);
            shots.prepare(run, turned);
            for (int size : {15, 35, 100}) {
                const auto shot = shots.tracer(p, size);
                const auto start = add(muzzle, mul(line, shot.radius * shot.stretch));
                check(shot.visible && distance(shot.position, Vector3Lerp(start, end, fraction)) < .0001f,
                      "rifle travels straight at uniform speed to the original range endpoint");
                check(distance(shot.axis, line) < .0001f &&
                      distance(unit(sub(shot.position, shot.tail)), line) < .0001f,
                      "tracer and trail stay aligned with the flight path");
            }
        }
    }
    p = initial;
    p.playerFlight.reset();
    const auto unchanged = [&] {
        shots.prepare(run, muzzle);
        check(distance(shots.tracer(p, 35).position, origin) < .0001f, "independent shot keeps its own origin");
    };
    p.hostile = true; unchanged(); p.hostile = false;
    p.context.familiarAttack = true; unchanged(); p.context.familiarAttack = false;
    p.context.generation = 1; unchanged(); p.context.generation = 0;
    p.context.sourceItem = ItemKey{"isaac", ItemKind::Collectible, 55}; unchanged(); p.context.sourceItem.reset();
    p.returning = true; unchanged(); p.returning = false;
    run.arena.walls.push_back({add(origin, {.4f, -2, -1}), add(origin, {.6f, 2, 1})});
    shots.prepare(run, muzzle);
    check(!shots.tracer(p, 35).visible, "close cover cannot show a bullet beyond the wall");
}
void verifyHeldFire(PlayerModel &model) {
    Simulation run(715, 1, {}, MissionTheme::Mine);
    run.godMode = true;
    run.enemies.clear();
    run.player.attributes.tearsPerSecond = 1.9272734f; // GDS preset
    model.update(run);
    const auto standing = model.pose();
    std::vector<int> ankles;
    for (int i = 0; i < model.model().boneCount; ++i) {
        const std::string_view name = model.model().bones[i].name;
        if (name == "Ankle_L" || name == "Ankle_R") ankles.push_back(i);
    }
    check(ankles.size() == 2, "standing pose has two ankle joints");
    Input input;
    input.aimDirection = Vector3{1, 0, 0};
    const auto step = [&] {
        run.step(input);
        model.update(run);
    };
    input.fire = true;
    for (int i = 0; i < 180; ++i) {
        step();
        if(!model.guide)check(PlayerModelChecks::stockGap(model, run.player) < .14f, "stock stays at the firing shoulder");
        check(PlayerModelChecks::attached(model, run.player), "grip stays locked through the cooldown");
        check(model.animation() == PlayerAnimation::Fire, "held fire never drops to idle between shots");
        for (const int ankle : ankles)
            check(distance(model.pose()[ankle].translation, standing[ankle].translation) < .0001f,
                  "stationary held fire does not step in place");
        check(distance(PlayerModelChecks::barrel(model, run.player), *input.aimDirection) < .0001f,
              "aim stays level across the cooldown");
    }
    check(run.stats.shots == 6, "holding the pose does not fire extra rounds");
    input.fire = false;
    step();
    check(model.animation() == PlayerAnimation::Idle, "releasing between shots lowers the gun");

    input.fire = true;
    input.movement = {0, 0, 1};
    for (int i = 0; i < 45; ++i) {
        step();
        if (i > 8)
            check(model.firingBlend() > .99f, "moving fire stays blended through the cooldown");
    }
    input.dodge = true;
    step();
    check(model.animation() == PlayerAnimation::DodgeSlide, "dodge takes priority over held fire");
    input.dodge = false;
    for (int i = 0; i < 24; ++i) step();
    check(model.firingBlend() > .99f && model.animation() != PlayerAnimation::DodgeSlide,
          "aim resumes after the slide");
    input = {};
    for (int i = 0; i < 40; ++i) step();
    check(model.animation() == PlayerAnimation::Idle && model.firingBlend() == 0, "release clears firing blend");
}
void verifyModel() {
    PlayerModel model;
    const auto path = PlayerModel::assetPath();
    check(std::filesystem::equivalent(path.parent_path().parent_path().parent_path(),
                                      GetApplicationDirectory()),
          "runtime model is packaged beside the executable");
    const auto previousDirectory = std::filesystem::current_path();
    std::filesystem::current_path(std::filesystem::temp_directory_path());
    check(model.load(), "model loads independently of the current working directory");
    std::filesystem::current_path(previousDirectory);
    for(bool guide:{false,true}) {
        model.guide=guide;
        verifyRifle(model);
        verifyRifleLaunch(model);
        verifyHeldFire(model);
        std::cout<<(guide?"Guide revolver":"Ordinary rifle")<<" grip, muzzle, eight directions and six-shot timing passed\n";
    }
    model.guide=false;
    check(model.model().boneCount == 48 && model.model().meshCount == 1,
          "converted asset has one mesh and the original 48-bone skeleton");
    bool textured = false;
    for (int i = 0; i < model.model().materialCount; ++i) {
        const auto texture = model.model().materials[i].maps[MATERIAL_MAP_DIFFUSE].texture;
        textured = textured || (texture.width == 2048 && texture.height == 2048);
    }
    check(textured, "original embedded texture is present");
    for (int i = 0; i < int(PlayerAnimation::Count); ++i)
        check(model.duration(PlayerAnimation(i)) > 0.2f, "all nine source clips are available");
    for (int m = 0; m < model.model().meshCount; ++m) {
        const auto &mesh = model.model().meshes[m];
        for (int v = 0; v < mesh.vertexCount; ++v) {
            float weight = 0;
            for (int i = 0; i < 4; ++i) {
                weight += mesh.boneWeights[v * 4 + i];
                check(mesh.boneIds[v * 4 + i] < model.model().boneCount, "skin references valid bones");
            }
            check(std::abs(weight - 1) < 0.001f, "skin weights are normalized");
        }
    }

    Simulation run(1866, 1, {});
    run.player.position = {0, 0.85f, 0};
    model.update(run);
    check(model.animation() == PlayerAnimation::Idle, "standing uses breathing idle");
    const auto first = model.pose();
    run.stats.duration += 0.7;
    model.update(run);
    check(poseDifference(first, model.pose()) > 0.001f, "idle skeleton is animated, not a static mesh");
    auto bounds = animatedBounds(model.model());
    check(bounds.max.y - bounds.min.y > 1.6f && bounds.max.y - bounds.min.y < 2.2f,
          "animation and mesh use the same meter scale");
    const auto paused = model.pose();
    for (int i = 0; i < 20; ++i)
        model.update(run);
    check(poseDifference(paused, model.pose()) < 0.00001f, "paused simulation freezes the animation");

    run.player.velocity = {0, 0, 2};
    run.stats.duration += 0.2;
    model.update(run);
    check(model.animation() == PlayerAnimation::Walk, "slow movement selects walking");
    run.player.velocity.z = 6;
    run.stats.duration += 0.2;
    model.update(run);
    check(model.animation() == PlayerAnimation::Run, "normal movement selects running");
    const auto runStart = model.pose();
    for (int i = 0; i < 180; ++i) {
        run.stats.duration += Tick;
        model.update(run);
        check(std::abs(model.pose()[0].translation.x) < 0.001f &&
                  std::abs(model.pose()[0].translation.z) < 0.001f,
              "looping animation cannot drift away from the gameplay position");
    }
    check(poseDifference(runStart, model.pose()) > 0.01f, "running advances through different poses");
    const float beforeSlowTick = model.animationTime();
    run.stats.duration += Tick * 0.2f;
    model.update(run);
    check(std::abs(model.animationTime() - beforeSlowTick - Tick * 0.2f) < 0.0001f,
          "animation respects slowed simulation time");
    run.player.shootPose = 0.32f;
    run.stats.duration += 0.2;
    model.update(run);
    check(model.animation() == PlayerAnimation::Run && model.firingBlend() > 0.99f,
          "shooting while moving blends firing over locomotion");
    run.player.velocity = {};
    run.stats.duration += 0.2;
    model.update(run);
    check(model.animation() == PlayerAnimation::Fire, "stationary attacks use the firing clip");
    run.player.shootPose = 0;
    run.player.dodge = 0.11f;
    run.player.dodgeMoving = true;
    run.stats.duration += 0.1;
    model.update(run);
    check(model.animation() == PlayerAnimation::DodgeSlide, "moving dodge uses Running Slide");
    run.player.dodgeMoving = false;
    run.stats.duration += 0.05;
    model.update(run);
    check(model.animation() == PlayerAnimation::DodgeStanding, "dodge from rest uses Jumping");
    run.player.dodge = 0;
    run.dead = true;
    model.update(run, 1);
    check(model.animation() == PlayerAnimation::Death, "ordinary death uses its supplied clip");
    model.update(run, 2);
    const auto corpse = model.pose();
    model.update(run, 3);
    check(poseDifference(corpse, model.pose()) < 0.00001f, "death holds its final pose without looping");
    run.player.shootPose = 0.32f;
    model.update(run, 3.1f);
    check(model.animation() == PlayerAnimation::DeathRifle, "death while firing uses Rifle Death");
    bounds = animatedBounds(model.model());
    check(bounds.max.x - bounds.min.x < 3 && bounds.max.y - bounds.min.y < 3 &&
              bounds.max.z - bounds.min.z < 3,
          "mixed skin remains bounded through action transitions");
    Simulation next(1866, 2, {});
    model.update(next);
    check(model.animation() == PlayerAnimation::Idle && model.animationTime() == 0,
          "a new expedition resets the previous animation");
    check(!model.load(path.parent_path() / "missing.glb") && !model.loaded(),
          "missing asset fails safely for the procedural fallback");
    check(model.load(path), "asset can be reloaded after cleanup or failure");
    check(PlayerModelChecks::armed(model), "reloading restores the rifle");
    model.update(next);
    model.unload();
    check(!PlayerModelChecks::armed(model), "cleanup releases the rifle");
    model.unload();
}
} // namespace

int main() {
    try {
        SetTraceLogLevel(LOG_ERROR);
        SetConfigFlags(FLAG_WINDOW_HIDDEN);
        InitWindow(640, 480, "Bandit model verification");
        check(IsWindowReady(), "a graphics display is required");
        verifyModel();
        CloseWindow();
        std::cout
            << "PASS packaged bandit and rifle, grip, aim, tracer launch, muzzle, nine clips, blending, timing and cleanup\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        if (IsWindowReady())
            CloseWindow();
        return 1;
    }
}
