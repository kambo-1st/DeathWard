# Switchback · road lengths and stair access

14 December 2026 · [Transfer plan](../../../dust_devils_transfer.md) · [Visual review](../review.html) · [Previous cliff comparison](../survey/compare.html)

## Play the landing

In Windows Explorer, open `%LOCALAPPDATA%\Roughshod\canyon-transfer\switchback`. **Play Canyon.cmd** starts or resumes seed 42. **Play Stair.cmd** makes a private copy of a test save at the foot of the west stair. Press **Esc** and walk left up the steps. Watch the transition from dirt to wood and whether the character stays visible. On Linux, run either command from the repository root.

```sh
./build/deathward --canyon-expedition --seed 42 --short-dev --save "$PWD/build/switchback-review.save"
python3 scripts/canyon-review.py --landing --short-dev --root build/switchback
```

The stair setup skips the first three floors and clears the lower room for inspection. It uses seed 15, displayed floor 4, nominal size 20 tiles at 150%. The separate normal campaigns below include combat. Keep older builds with their own saves.

| Approach | Climb |
| --- | --- |
| [![Open path from the lower room](approach.png)](approach.png) | [![Player climbing the stairs](ascent.png)](ascent.png) |

## What failed

Of 480 travel checks, [one originally failed](initial.txt). The route from the room centre to the approach was clear. A solid pile blocked the next step from that point to the stair. Both endpoints were valid, but the pathfinder returned zero steps.

[The placement check](../../../../src/world/CanyonLandings.hpp) now tests the lower approach to the foot and the foot to the upper lip, allowing for the player's radius and contact margin. It applies to ground entrances of stairs and one-way descents. The affected solid candidates are tried elsewhere during generation. The original pile with ID 3489660929 remains in the same room. [Linux](linux-stair.txt) and [Windows](windows-stair.txt) recorded the same new bounds and 193 successful crossings on that route.

The [Linux sweep](walks.tsv) repeats seeds 1–240 at 75% with size 10 and 150% with size 20. It passed 480 runs, 2,820 floors, 34,204 public room visits and 65,708 crossings. The other 479 travel logs were byte-identical to their pre-fix logs. The travel driver uses invulnerability and debug clears. It walks the public routes, collects keys and pays locks. This isolates reachability from difficulty and excludes secret rooms. The sweep samples the extremes and cannot guarantee every possible seed or intermediate dimension.

## Road lengths

[The comparison](../../../../scripts/canyon-road-reference.mjs) reads `trail.js` from Dust Devils commit `ffc1a9f`. It runs the original growth loop with the requested ground-room budget, stopping before river, role and elevation assignment. All 1,024 proposed graphs matched the sites and neighbors for 256 seeds at each of four budgets. Roughshod requires a loop and retries the 117 proposals without one. It retains its own special rooms and configurable dimensions.

For actual layouts of 9–15 rooms, the comparison recovers the matching source random sequence, reconstructs the bend draws and runs the original road survey. The four settings are 75% at 10 tiles, 110% and 111% at 14–18 tiles, and 150% at 20 tiles. The native bend is checked against the reconstruction. [Linux](linux-roads.txt) and [Windows](windows-roads.txt) agree on 28 layouts, 264 ground roads and 16,060 centre and width samples.

| Measurement | Largest absolute difference in world units |
| --- | ---: |
| Road centre against Dust Devils | 0.00000804 or less |
| Width against Dust Devils | Below 0.000000000001 |
| Facing edge gap against Dust Devils | Below 0.000000000001 |
| Collision-checked walk across four sizes | 0.170085 or less |

The last row measures resize drift in Roughshod. [The travel driver](../../../../tests/canyon_road_checks.hpp) follows actual ground paths both ways and counts only the part between facing room edges. That gave 528 directed walks with a test limit of 0.25 units. The measured walk can exceed the direct gap on bends. This comparison excludes elevated paths and combat. The [generated cliff views](../survey/README.md) cover the corresponding visual checks.

## Campaigns and saves

[Linux and Windows matched](replays.tsv) on the same 17 campaigns, including 103 floors, 740 fights, 1,253 visits and 4,050 actor observations. [Seven alternate input choices](campaigns.txt) were required. Both builds [reopened 292 saved moments](restored.txt). [The nest replay](nest.txt) also matched. These are selected successful inputs and give no measure of player difficulty.

Seed 81 was the only campaign whose comparison row changed from [Summit](../survey/replays.tsv). Combat finished but the [old capture schedule](preview-81.txt) missed a rabbit that had already gone. Four preview times were moved to the current jump, landing, separated bird and reunion. The tests still require those actors and poses. Try `python3 scripts/canyon-review.py tether --short-dev --root build/switchback` or replace `tether` with `cottontail`.

All 31 selected [Linux tests](linux-suite.txt) passed. The [first Windows run](windows-suite.txt) passed 30. The Windows build mirror was missing a test CSV for ordinary room props. The original fixtures were copied from the repository and the [unchanged Windows test passed](windows-retest.txt). The [Linux](linux-resume.txt) and [Windows](windows-resume.txt) game processes loaded the test save. [Launcher checks](launcher.txt) cover separate save locations and repeated starts. Two rapid starts originally produced the same name. The batch launcher now reserves an independent folder before copying. The first window probe failed to collect an exit code, and a private copy advanced in another probe. The repeated test observed both windows close with exit code zero and the stair copy still identical to the preserved original. The [review page checks](gallery.txt) exercise navigation, commands, links, notes and JSON download at two sizes. Human visual review is open.

## Map and HUD

[Compare the minimap](compare.html), [terrain map](compare.html#map) and [HUD](compare.html#hud). The images use the current nine-room seed 42 layout. The [reference script](../../../../scripts/canyon-atlas-reference.mjs) runs the original SVG, fog, path and meter code against the exported native graph and terrain photograph. It remaps three objective indices to this smaller floor. Roughshod keeps the chosen item, heart, font and room rules. The five map and five HUD comparisons in the gallery use the Linux captures.

[Linux measurements](linux-map.json) and [Windows measurements](windows-map.json) cover ten minimap states on two backgrounds and five full terrain views. All 20 native minimap crops match pixel for pixel between these two builds. The following differences are against the Dust Devils reference.

| Measurement | Result on both platforms |
| --- | ---: |
| Maximum difference in minimap position or size | Under 0.0163 px |
| Mean absolute channel difference across full minimap crops | 0.407 / 255 |
| Mean absolute difference on drawn pixels including shadows | 3.127 / 255 |
| Lowest overlap of drawn pixels including shadows | 91.85% at 640 × 480 on dark cliffs |
| Lowest overlap of the fog boundary masks | 99.846% rounded |
| Largest displacement on the 159-point uphill route | Under 0.000073 px |

The [earlier atlas](../atlas/README.md) measured its own 175-point route. The current native and source routes both have 159 points. The checks compare each point independently. The [Linux](linux-map.txt) and [Windows](windows-map.txt) HUD logs include half-heart damage, pickup and item use, a dodge and boss defeat. The measured cooldown and boss fills are within one pixel. Thin outlines, shadows and fog edges still show rasterization differences. Visual approval remains open.

## Reproduce

From the repository root with the sibling Dust Devils checkout and a configured Linux build, use a fresh output directory for each sweep. The campaign comparison requires the two generated review folders.

```sh
cmake --build build --target deathward_canyon_travel_tests deathward_gds_tests
node scripts/canyon-road-reference.mjs build/deathward_canyon_travel_tests ../test-isaac
build/deathward_canyon_travel_tests --walk 15 150 20
python3 scripts/canyon-road-sweep.py build/new-walks --run build/deathward_canyon_travel_tests --jobs 4
build/deathward_gds_tests --canyon-landing build/new-landing
build/deathward_gds_tests --canyon-atlas build/new-map
node scripts/canyon-atlas-reference.mjs build/new-map ../test-isaac
python3 scripts/canyon-atlas-metrics.py build/new-map
python3 docs/reports/dust-devils/survey/verify.py build/switchback /mnt/c/Users/bohus/AppData/Local/Roughshod/canyon-transfer/switchback
```

To stage a Windows review, place [Play Canyon.cmd](../../../../scripts/play-canyon.cmd) and [Play Stair.cmd](../../../../scripts/play-canyon-stair.cmd) beside the `cmake` folder, with the matching game and assets in `cmake/Release`. Generate the stair save with that build's test executable using `--canyon-landing` and an output path of `landing` beside the shortcuts.
