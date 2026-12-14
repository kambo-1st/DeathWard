# Full canyon expeditions with normal damage

Seed 42 finished with [one half-heart, 18 items and 147 coins](linux-replay.txt). The [victory screen](victory.png) records 283 kills in 31 minutes and 44 seconds of game time. The first run used a test player that can predict damage. A fresh game replayed its commands from the start without predictions. The serialized expedition matched at all seven exits. A human difficulty check is still needed.

## Play a later floor

These pictures preserve the earlier boss models. [The current comparison](../bosses/compare.html) shows those fights with the new models. The [updated commands](../bosses/README.md#play-a-specific-fight) also let you start a fight directly.

On Linux the current build has earned starts for floors 2–7. From the repository root, copy one into an isolated directory and press **Esc** for **Keep Going**. This example starts floor five with three full hearts, nine items and 68 coins.

```sh
session=$(mktemp -d "$PWD/build/earned-XXXXXX") &&
cp build/canyon-play-42/floor-5.save "$session/campaign.save" &&
./build/deathward --canyon-expedition --save "$session/campaign.save"
```

On Windows use PowerShell with the matching Release build. Each invocation makes a new copy.

```powershell
$root = Join-Path $env:LOCALAPPDATA 'Roughshod\canyon-transfer'
$session = New-Item -ItemType Directory -Path (Join-Path $root ([guid]::NewGuid().ToString()))
$save = Join-Path $session.FullName 'campaign.save'
Copy-Item (Join-Path $root 'canyon-play-42\floor-5.save') $save
& (Join-Path $root 'cmake\Release\deathward.exe') --canyon-expedition --save $save
```

These files belong to their local build. They contain the ordinary campaign checkpoint written on descent, before the next room has been explored. The commands below regenerate them from the start on a new build. Use a fresh output directory to keep the previous captures.

| Start | Health in half-hearts | Items | Coins | Encounter to inspect |
| --- | ---: | ---: | ---: | --- |
| 2 | 8 | 2 | 8 | First fight in room 5 at the canyon edge |
| 3 | 8 | 4 | 30 | [Armored segments and the pickup prompt](floor-3-boss.png) |
| 4 | 6 | 6 | 47 | Second segmented encounter |
| 5 | 6 | 9 | 68 | [Spread attack and floor visibility](floor-5-boss.png) |
| 6 | 6 | 12 | 86 | Boar and a longer route |
| 7 | 3 | 15 | 109 | [Final encounter with orbiting threats](floor-7-boss.png) |

These are full gameplay captures at tick 150 of each boss fight using the accepted zoom. The replay updates the camera at capture time. It does not measure continuous camera following. The procedural bosses in the three linked screens are a remaining visual gap in decision 6. The [actor comparisons](../actors/README.md) cover the shipped skinned models. The [camera comparison](../camera/README.md) covers the separate follow test.

## What was measured

| Seed | Floors | Public rooms | Encounters | Commands | Dodge presses | Final half-hearts | Coins banked |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 3 | 4 | 48 | 29 | 94,596 | 14 | 6 | 76 |
| 13 | 5 | 61 | 36 | 79,187 | 12 | 8 | 72 |
| 2 | 6 | 72 | 43 | 105,858 | 28 | 2 | 100 |
| 42 | 7 | 84 | 49 | 114,638 | 29 | 1 | 147 |
| 879 | 8 | 99 | 58 | 130,290 | 24 | 4 | 192 |

The [Linux runs](linux-replay.txt) cover 30 floors, 364 public rooms and 215 encounters before counting the second playthrough. The [Windows seed 42 run](windows-42.txt) and [other four Windows recordings](windows-additional.txt) matched all reported per-floor values. Byte equality is asserted between the two games within each build. Platform-specific save identities are retained.

- The [test player](../../../../tests/canyon_completion_checks.hpp) starts a new non-development Game with the ordinary preset, six half-hearts, one enemy population and no grants. It uses no invulnerability, debug clears, teleports, restores or edits to simulation state.
- During recording it chooses among eight movement directions, aims, fires and dodges. Every seven combat ticks it forecasts the next 20 ticks on copies of the simulation. It sees enemy positions and velocities, chooses routes with map knowledge and can anticipate hits. Those advantages make the test useful for reachability. They prevent drawing conclusions about human difficulty.
- The second Game starts with an empty campaign. It receives the recorded simulation inputs, click destinations, door requests and reward actions in order. It runs neither route selection nor the combat planner. Both games use the normal E key events at exits. They require a single victory entry, no pending expedition and the correct campaign bank.
- Each exit compares the complete encoded expedition, including inventory, pending rewards, combat state and generator state. The trace includes sizes and outcomes. The command list stays in memory. This test exercises game and simulation APIs directly. Keyboard and mouse handling are checked separately in the [encounter](../encounters/README.md) and [atlas](../atlas/README.md) tests.
- Seed 3 reaches the existing projectile capacity and seed 13 reaches the effect-chain generation limit in the test logs. The five wins include the normal limits. The tests do not prove every optional shop, mine, item combination or user-defined layout works.

## Why an empty room stayed sealed

On floor two, room 5 of seed 42, [a slower controller](investigation.txt) killed the visible enemies and waited. The last required spider was still queued. Its parent stood 0.045 units inside the nominal room rectangle. The spider radius was 0.4. Every candidate arc failed at its first point, even when the mesh, landing and inward route were clear.

The new [throw sweep](../../../../src/world/FlightNavigation.cpp) lets the existing footprint retract from a survey boundary when its centre is already inside the correct generated ground room. It keeps normal flight limits for other entities, rejects a step farther outside and retains the terrain, gate, body, 3D cover and landing tests. It consumes no additional random numbers and leaves the required birth in place. The same 12-tick controller now clears the room and reaches floor three, where it dies in combat. The successful recordings use the seven-tick controller.

The [travel test](../../../../tests/canyon_travel_tests.cpp) checks all four sides, outward movement, an external start, walls and ordinary arenas. The completion test also checks the actual failing coordinates. The original [two-floor survival check](../motion/README.md) remains independent.

## Reproduce

```sh
cmake --build build --parallel 8 --target deathward deathward_gds_tests deathward_canyon_travel_tests
build/deathward_gds_tests --canyon-completion 42 build/canyon-play-42
for seed in 3 13 2 879
do
  build/deathward_gds_tests --canyon-completion "$seed" || exit 1
done
ctest --test-dir build -R '^(canyon_travel|canyon_expedition|canyon_completion)$' --output-on-failure
```

Use the equivalent Release executable on Windows with `--canyon-completion 42` and an output path. The default CTest uses seed 42 and skips screen exports.

The [first resume probe](investigation.txt) used a quick incremental test executable whose compatibility ID predated the full build. The new executable correctly refused the file. The recordings were regenerated after full configuration, keeping the compatibility check intact. Fresh [Linux game processes](linux-resume.txt) opened floors 2–7 and retained the exact checkpoint bytes when closed in pause. The [Windows release executable](windows-resume.txt) did the same with Windows-generated files on floors 3, 5 and 7. A first Windows script printed all four additional victories but lost the process exit codes. A second run held each process handle and confirmed four zero exits.

## Regression checks

The [31 focused Linux tests](linux-suites.txt) passed. The [initial Windows run](windows-initial.txt) passed 16 of 20, including all 13 canyon checks. Three movement checks could not find the native CSVs in the separate Windows source mirror. Copying the original spider and pooter fixtures restored them. The other failure revealed that the black globin test dereferenced an empty optional during flight. Its ground controller is created on landing. The test now verifies both phases and the contact behavior. The [four Windows reruns and corrected Linux test](rechecks.txt) passed. The three historical [legacy expedition failures](../expedition/baseline.txt) were outside this focused selection.
