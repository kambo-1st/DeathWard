// Separate direct factory checks from actual placements and births.
// This intentionally runs only on a fresh isolated copy of the expedition.
#include "core/Game.hpp"
#include "platform/Assets.hpp"
#include "render/Renderer.hpp"
#include <iostream>

using namespace dw;

static std::ostream &identity(std::ostream &stream, MonsterId id) {
    return stream << id.type << '.' << id.variant << '.' << id.subtype;
}

int main(int argc, char **argv) {
    if (argc != 2 || std::filesystem::exists(argv[1])) return 2;
    SetTraceLogLevel(LOG_ERROR);
    Game game(argv[1]);
    game.loadBalancePreset(sourceAssetDirectory() / "gds/preset.json");
    game.rememberBalancePreset();
    game.seedText = "42";
    game.enableCanyonExpedition(false);
    const auto &run = *game.run;
    EnemyModels models;
    models.setCanyonPresentation(true, nullptr, run.content.get());
    std::cout << "Requested\tMechanics name\tNatural\tBehavior\tSpawned\tSelection\tRadius\tMotion\tAttack\tFlying\tShape\n";
    for (const auto &spec : run.content->monsters()) {
        auto trial = run;
        trial.enemies.clear();
        identity(std::cout, spec.id) << '\t' << spec.name << '\t' << spec.natural << '\t' << spec.behavior << '\t';
        const auto id = trial.spawnMonster(spec.id, trial.player.position);
        if (const auto *actor = id ? trial.findEnemy(id) : nullptr) {
            const auto choice = models.appearance(*actor);
            identity(std::cout, actor->monster) << '\t'
                << (CampfireModel::supports(*actor) ? "campfire" : choice ? choice->asset : "procedural");
        } else std::cout << "-\tno direct spawn";
        std::cout << '\t' << (id ? trial.findEnemy(id)->radius : spec.radius) << '\t' << int(spec.motion)
                  << '\t' << int(spec.attack) << '\t' << spec.flying << '\t' << int(spec.shape) << std::endl;
    }
}
