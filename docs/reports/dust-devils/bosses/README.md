# Quarry bosses in the canyon

[Compare the fights and character scale](compare.html) · [Transfer decisions](../../../dust_devils_transfer.md) · [Full expedition controls](../../../short_development_mode.md#persistent-canyon-expedition)

## Play a specific fight

Each checkpoint starts at the entrance to a live fight in the main game. The test player earned the health, inventory and money on the way there. **Esc** resumes from [the pause screen](paused.png). Use a copy so that the original remains available after death or saving. The first example opens the rail yard.

| Seed | Displayed floor | Check |
| ---: | ---: | --- |
| 10 | 3 | Follow the rider between the gates. Watch the wheels and the edges of the pits. After the cart breaks, follow the operator on foot. |
| 42 | 3 | Find the supply box, then watch a loaded cart lose its ore. The lead locomotive remains distinct from the cars. |
| 42 | 5 | Watch the bandit disappear and return. Check readability against sand and rock. |
| 42 | 7 | Watch the miner and the two independent lamps. This is a low-health endgame checkpoint. |

From the repository on Linux, set the seed and floor in the first line.

```sh
seed=10 floor=3
session=$(mktemp -d "$PWD/build/quarry-review-XXXXXX") &&
cp "build/canyon-play-$seed/floor-$floor-boss.save" "$session/campaign.save" &&
./build/deathward --canyon-expedition --save "$session/campaign.save"
```

For Windows, use the matching Release build in PowerShell.

```powershell
$seed = 10
$floor = 3
$root = Join-Path $env:LOCALAPPDATA 'Roughshod\canyon-transfer'
$session = New-Item -ItemType Directory -Path (Join-Path $root ([guid]::NewGuid().ToString()))
$save = Join-Path $session.FullName 'campaign.save'
Copy-Item (Join-Path $root "canyon-play-$seed\floor-$floor-boss.save") $save -ErrorAction Stop
& (Join-Path $root 'cmake\Release\deathward.exe') --canyon-expedition --save $save
```

To start the whole floor instead, drop `-boss` from the filename. Whole-floor saves begin at floor two. The files are local test output. Each build checks its own source and compiler fingerprint. Regenerate the saves after rebuilding or on another computer.

## What changed in the game

The [canyon model selection](../../../../src/render/EnemyModels.hpp) uses Roughshod’s existing rigs, clips, CPU skinning and pose cache. The [vehicle and prop layer](../../../../src/render/CanyonEnemyProps.hpp) shares placements across bounds, shadows and colour. The changes apply to the generated canyon. The other modes keep their previous mappings. The first bosses already use the boar and queen.

| Native encounter | Presentation | State to watch |
| --- | --- | --- |
| 19.2 and 19.3 | Synty Town locomotive and Frontier carts | The lead follows the head flag, including promotion. Losing armour removes the ore at the original cart pivot and changes the body tint. The shell variant keeps its protected lead. The stationary supplier uses a crate and bundle. |
| 68.0 and 68.1 | Western miner with the two existing lamp props | Each palm releases its lamp when the corresponding component spawns. Detached lamps use their own positions. |
| 69.0 and 69.1 | Frontier bandit and the second Western outlaw | Different silhouettes identify the two halves. Neither draws while teleporting. |
| 906.0 and 906.1 | Miner in the Frontier cart, with a warmer decoy | The riding position subtracts the controller’s actual centre offset and adds the rail crown. The walking phase drops the cart. The Frontier mine frame surrounds the opening doors. |

The [Blender exporter](../../../../scripts/export_canyon_bosses.py) isolates the locomotive and cart prefabs from the existing Town and Frontier scenes. The [manifest](../../../../assets/enemies/quarry/manifest.json) records the source files, objects, sizes and output hashes. No external model pack was added.

## Why the rail yard needed a separate check

A complete uninterrupted run on seed 10 passed while opening its third-floor save failed with `Generated surface does not match the saved floor`. Legacy rail preparation flattened a rectangular height field and rewrote the navigation cells after the canyon survey. The restore path correctly rejected that mismatched grid. The [rail setup](../../../../src/world/RailArena.cpp) now preserves the generated survey. The live blockers continue to handle pits and destructible rocks. The original rectangular layout still uses its existing preparation.

The first rail screenshot showed decorative rocks on the ties and continuous sand above blocking pits. The visual floor and its underlying sand now share pit openings. The initial cut also removed sections of the surrounding cliff. The corrected pass preserves the rock triangles and only opens sand. The test compares every rock vertex and gain in sequence and samples the tracks across their width. The decorative clearance pass runs after the source placement stream. It keeps the original anchors and excludes those over the tracks. The rail doors follow their authored locations. A gate beside a connecting road can stand away from a cliff. Moving that gate would change the track endpoint used by the boss.

## Evidence and limits

### Appearance

The [gallery](compare.html) pairs the old and current seed 42 renders at combat tick 150. The armour and dismount comparisons show different moments. The last four comparisons use matched camera positions and crops from the running Dust Devils source at `ffc1a9f` and the Roughshod renderer. The [crop and controls check](gallery.txt) verifies the crops against the raw frames and exercises all ten views. In a separate replay, [six gameplay captures](replay-pixels.txt) differed by at most one RGB level.

| Character | Target and measured standing height | Dust Devils contrast | Linux contrast | Windows contrast |
| --- | ---: | ---: | ---: | ---: |
| Miner | 4.22329 | 49.1 | 50.7 | 50.8 |
| Bandit | 4.22329 | 42.7 | 36.6 | 36.7 |
| Partner | 4.22329 | 49.1 | 52.3 | 52.3 |
| Rail operator | 2.31468 | 55.4 | 48.6 | 48.9 |

These are absolute differences between mean luminance inside the character mask and a seven-pixel ring around it, on a 0–255 scale. The [first pass](prior-actors.md) measured only 17.1 and 12.0 on the two miners. Cooler, darker clothing improved the contrast. The check allows eight levels of difference for these four characters. [Linux](linux-actors.md) and [Windows](windows-actors.md) measurements use the reference [role measurements](donor.json) and the [main-game positions](actors.json). The rider uses the ranged role height to fit the cart. The other three use the boss role. The native body area across eight directions is 58–70% of the reference. This is a deliberate trade-off for the retained Synty proportions. It does not establish identical silhouettes or visibility on every background.

The [Linux](linux-rigs.txt) and [Windows](windows-rigs.txt) pose tests exercise armour loss, both hand releases, independent components, the supplier, both bandits, mounting, dismounting, the decoy, hidden states and conservative bounds. The earlier 840 pose checks remain. The rail passenger carts still use their earlier drawing code. Character choices, exposed-cart tint, lamp readability, timber gates and difficulty need a human check.

The [cliff rerun](cliffs.md) covers 18 matched source views. The lowest silhouette overlap is 99.990568%. Seed 10 has 12 pit cells. Four centres fall on exposed sand and show the pit floor. The rest are under the original rim. Of 11,940 samples across eight rail routes, 57 meet the rock within 1.5 units of a track end. The test rejects such intersections further from the entrances. It also checks ties against decorative props. The full rail yard is a Roughshod encounter with no matching Dust Devils fight.

### Combat and saves

[Linux](linux-replay.txt) and [Windows](windows-replay.txt) each completed seeds 3, 13, 2, 42, 879 and 10. The six runs cover 36 floors, 436 public room visits and 258 fights before replay. A second game repeated each run and compared the full encoded state before each exit. The tests now also decode and re-encode every recorded boss entry. The player forecasts incoming damage on disposable copies of the simulation. The first rail attempt missed a moving cart repeatedly. The test now aims at an intercept when the cart outruns a shot. The game’s movement, damage, firing rules and rewards are unchanged.

The first direct-fight export carried the pending-write flag. Closing the paused game on Windows cleared one payload byte and changed the checksum. The exporter now clears the flag on the copy, as the normal game does before saving. [Linux](linux-resume.txt) and [Windows](windows-resume.txt) each opened the four fights listed above in separate processes with a conflicting seed argument, confirmed the correct floor and closed with unchanged saves.

Two [initial failures](parent.txt) also reproduced on the pre-transfer commit `e20c8aa9`. The shell test asked an inactive Mine fixture to pay an expedition reward. Its payout case now selects an active band, keeping the checks on surviving offspring and duplicate rewards. The starting-kit test player for the jumping boss died at 42.63 seconds on both versions. Simply closing the distance made it die at 21.55 seconds. The test now stops to fire in range and uses the same [evasive input planner](../../../../tests/canyon_test_combat.hpp) as the expedition replay. It retains the six half-heart units, 24-damage kit, time budget and no grants. The checks still require defeating both variants.

An [additional seed 5 probe](extra-seed.txt) timed out against a surviving orbiting enemy in room 6 on floor 3. Leading its movement cleared that room, then another orbiting enemy outlasted the test in room 7. Neither timeout is counted as a win. The [subsequent seed 5 investigation](../containment/README.md) found the escape and a separate birth across a closed gate. Both have a regression test and a playable checkpoint.

### Regression checks

The [Linux suite](linux-suites.txt) and [focused rerun](linux-focused.txt) cover 39 distinct passing tests. The [Windows suite](windows-suites.txt) and [focused rerun](windows-focused.txt) cover 28. The two full expeditions on seeds 10 and 42 appear in both batches on each platform and are counted once. Both starting-kit variants finished with all six health units in the test arena. The [asset checks](assets.txt) cover the exported models and the reused runtime files. The snapshot schema remains at 236 records and 2,457 fields.

## Reproduce

From the repository root with the sibling Dust Devils checkout at `../test-isaac`, run the following. On Windows run the two completion commands with the matching Release test program and use the output folders in the PowerShell example.

```sh
cmake --build build --parallel 10 --target deathward deathward_gds_tests
./build/deathward_gds_tests --canyon-completion 42 build/canyon-play-42
./build/deathward_gds_tests --canyon-completion 10 build/canyon-play-10
./build/deathward_gds_tests --canyon-actors build/quarry-cast
node scripts/canyon-actors-reference.mjs build/quarry-cast ../test-isaac
python3 scripts/canyon-actor-metrics.py build/quarry-cast
ctest --test-dir build -R '^canyon_(actors|completion|rail_completion)$' --output-on-failure
```
