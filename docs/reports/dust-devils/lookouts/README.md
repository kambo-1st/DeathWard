# Seeded plateaus and lookout encounters

**Linux review, 13 December 2026.** [Playable route](../../../short_development_mode.md#five-elevated-fights) · [Cliff comparison slider](../cliffs/compare.html) · [Transfer decisions](../../../dust_devils_transfer.md)

```sh
./build/deathward --short-dev --canyon-floor --seed 42 --overrides docs/reports/dust-devils/floor/fifteen.json --fps-cap 60
```

This loads the existing 15-room, 2× population experiment in the main game. The two-mesa crossing is always present. I allocated one extra lookout to the 13-room floor, two to the 14-room floor and all three to the 15-room floor. They count toward the chosen total. The original nine-room seed 42 route remains playable without the overrides file.

![Seed 42 with all 15 rooms revealed](map.png)

| Lookout | Public map route from the entrance | Height | Gameplay capture |
| --- | --- | ---: | --- |
| Signal Ridge | 1 → 2 → 7 → 9 | 3.8 | [Water tower and stairs](lookout-0.png) |
| Smuggler’s Perch | 1 → 2 → 10 | 3.5 | [West-facing stairs and cart](lookout-13.png) |
| Sun Temple | 1 → 2 → 7 → 8 → 11 | 3.1 | [Stone arch and causeway](lookout-9.png) |

**Review points.** Check the footing at the top and bottom of the Synty stairs, sight lines through the stone arch, and visibility of each group during combat. The added landmark props are decorative. The FPS readout in the automated frames includes periods when the test advances gameplay without rendering.

## What was transferred

- [Survey growth](../../../../src/world/CanyonSurveyGraph.hpp) runs the `trail.js` frontier and loop algorithm. [Formation generation](../../../../src/world/CanyonFormations.hpp) replays the original survey including discarded attempts, the river, role shuffles, reserved cells and bend draws. This recovers the source RNG state for `buildRises()` and `buildCrossing()`. The original room roles and river stay inside this calculation. Roughshod retains its own count, economy and encounters.
- [Layout](../../../../src/world/CanyonPlan.hpp) reserves an empty cell north or west of an ordinary clearing. The parent’s edge determines the stair foot, adapting the source centre offset to Roughshod’s custom half extents. The stair run stays six units. Choosing reservations against the smallest legal envelope before expanding rows and columns keeps the room graph stable across size edits.
- [Heights and surfaces](../../../../src/world/CanyonCrossing.cpp) now vary by seed. The same profiles drive the visible mesh, movement, click targets, floor lookup, projectile tests and the fit of each Synty stair, bridge and chute. Separate encounters use the existing Roughshod combat template and configurable population. The original three lookout heights, local rims, stair orientations and the sagging deck equation come from Dust Devils. The additional lookout props are a Synty interpretation of `main.js` scenes.
- The full map uses the source corner positions for the progress panel, selected room and Return button. Controls and click detection share the same screen coordinates. The marker radius follows the original CSS clamp. The map retains room numbers for this review. A control coverage check protects the selectable area of every public pin at 800 × 450, 1024 × 768, 1280 × 800, 1440 × 900, 1920 × 1080 and 2560 × 1080 on each surveyed floor.

## Evidence and limits

[Source profiles and resize regression](profiles.txt) · [Screenshot and vertex measurements](metrics.md) · [Camera and layout inputs](views.json) · [Gameplay trace](playthrough.txt) · [Suite results](suite.txt)

- The reference runner executes Dust Devils `trail.js` from `ffc1a9f`. At seeds 0–255 and three high unsigned values, all 1,295 profiles matched the original heights and lateral offsets. All 23,051 local points matched after conversion to 32-bit game coordinates. The worst conversion error was below 0.00000048.
- The resize regression generated 11,200 layouts. It checked 400 seeds at each of seven room counts and four size settings. It compares roles, neighbours, levels, selected crossing and lookout parents, bends and axial distances between clearing edges. The gameplay suite separately measures walked distance through the underpass at four scales.
- All 18 paired views and 11 full geometry comparisons passed the existing thresholds. The four generated views cover the three lookouts and a road bend. The minimum rock-mask overlap was 99.990568%. The worst bidirectional vertex distance was 0.00001666. Both engines received the selected room envelopes, trail inputs and camera. Each independently generated the terrain using the same controlled cosmetic random sequences. The reference uses the original `field`, `basin`, `mesa` and lens. The comparison excludes actors, props and Synty staircase geometry. These checks cover the sampled views and layouts. The two games have different grounds, assets and room budgets.
- The [28-floor sweep](routes.csv) checked 366 non-secret links, 80 plateau meshes and 3,740 shared wall-to-cap edges. The gameplay test completed the nine-room route, then tested the extra encounters on the 15-room floor. For the latter it used developer travel to each parent and cleared the parent for setup. It walked up each staircase, shot the enemies with test invulnerability, descended and returned to check for respawns. The three upper encounters took 34, 15 and 24 shots. This does not measure human difficulty.
- The sweep also checked that combat seals shut the route and leave the approach clear. Two additional geometry probes passed 338 and 640 sealed approaches respectively. They use overlapping samples. The main game test applied `source_room_locks=0` to exercise the alternate two-key upgrade door on seed 42. One key left it closed and the balance unchanged. Starting with three keys left one after entering and returning. The ordinary first-floor upgrade remains free.
- A separate 1440 × 900 Linux game process loaded the saved experiment and rendered 1,288 vegetation instances at 250%. The setting was also checked at 0% and 500%. Campaign migration, Windows verification and human visual approval remain open.

## Problems found during verification

The first live climb to Smuggler’s Perch left the player inside the closing seal. A concave outline extended past the stair lip. Combat now waits until the player clears the actual gate, and the test checks that the player remains free to move. The first generated comparison also found three out-of-tolerance vertex positions on distant ledges. Translating to local coordinates before float conversion reduced the worst difference from 0.00010693 to below the original 0.00005 limit.

The first resize sweep showed that changing the dimensions could cause a different map attempt to be selected. Reservations now precede expansion. A fixed crossing assertion also used the old, rounded west height and failed by one float step. The test now compares against the actual source value. The final map review exposed a boss marker hidden by the old left panel, prompting the control placement check.

The initial 338 approach checks found 14 routes through closed gates. A straight interpolation between the ground and the upper landing could rise above the seal. Route checks now follow the actual stair height. Six more failures at small room sizes placed the approach inside the barrier. The lower landings now keep at least one unit of perpendicular clearance. These checks cover pathfinding from the sampled approaches. Manual approaches from other angles still warrant review.

## Reproduce

Run from the Roughshod checkout with its configured Linux build, graphics display and the sibling Dust Devils checkout.

```sh
cmake --build build --parallel 10 --target canyon_formation_samples deathward_gds_tests deathward deathward_override_tests deathward_canyon_appearance_tests
node scripts/canyon-formation-reference.mjs build/canyon_formation_samples ../test-isaac
./build/deathward_gds_tests --cliff-audit build/lookout-audit
node scripts/canyon-cliff-reference.mjs build/lookout-audit ../test-isaac
python3 scripts/canyon-cliff-metrics.py build/lookout-audit
./build/deathward_gds_tests --canyon-floor build/lookout-review
ctest --test-dir build -R '^(canyon_visual_geometry|development_overrides|canyon_junction|canyon_crossing|canyon_floor|canyon_floor_sweep|canyon_resize)$' --output-on-failure --parallel 2
```
