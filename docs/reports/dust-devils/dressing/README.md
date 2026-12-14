# Canyon vegetation, debris and campsites

[The latest comparison](../plants/README.md) adds eight camp and underpass views. The measurements below describe the earlier sampler.

**Linux review, 13 December 2026.** [Slide between renders](compare.html) · [Play the floor](../../../short_development_mode.md#vegetation-and-campsite) · [Transfer decisions](../../../dust_devils_transfer.md)

```sh
./build/deathward --short-dev --canyon-floor --seed 42 --fps-cap 60
```

[Opening view](entrance.png) · [15-room entrance](fifteen-entrance.png) · [Measurements](coverage.csv) · [Anchor counts](anchors.csv) · [Checks](suite.txt)

Walk from the wagon toward a cliff and follow its foot into a passage. Inspect the gaps between plants, particularly where rock groups meet a wheel track. Open **Esc → Game Tuning → View** to change the vegetation percentage. The model positions, rock groups and ground stay fixed when the setting changes. **250%** shows one source pass. The saved experiment can be loaded on the next launch using `--overrides`. The FPS number on the automated stills includes time spent in the test between frames.

## What the comparison measures

The [donor harness](../../../../scripts/canyon-cliff-reference.mjs) reads `trail.js`, `canyon.js` and `main.js` from Dust Devils commit `ffc1a9f`. It runs the original Three.js sampler and renderer against the same [survey envelopes, graph and cameras](views.json) as the [native game](../../../../tests/canyon_cliff_checks.hpp). Dust Devils normally draws cosmetic variation from `Math.random`. The comparison feeds both renderers the generator from `trail.js` with a separate seed per room. This makes the draws repeatable without touching gameplay RNG. A separate browser run with uncontrolled randomness will vary.

Both sides use the chosen Roughshod half-extents in place of fixed 12.4 × 8.7. Floor trials scale from 125 in proportion to area. The 33 × 27 shelf window extends by the extra room span on either side. Each shelf sample belongs to the nearest room in the horizontal plane. The [native sampler](../../../../src/world/CanyonJunction.cpp) preserves the source draw order inside `thicket`, `scrub`, `blob`, `canyon` and the cactus callback. The grass anchor represents seven leaves. Each scrub or tree has a single root and 12 or 20 leaf masses. Rocks at the cliff foot keep their original four-member groups.

- Across 11 layouts, the [comparison](comparison.txt) checked 13,079 candidate records for count, order, owner, species, terrain zone, X, Z, width, target height and yaw. Maximum horizontal error was 0.00000762 world units. The game checked the native placements against the roots and checked that every crown shares its root’s density threshold.
- Of those candidates, 11,242 became native roots or rocks. The [exclusion counts](anchors.csv) distinguish 1,689 concealed by sandstone, 6 in crossing geometry, 110 on tracks and 32 in the cargo or camp area. A partially buried cactus can still show its top. The native ground surface determines contact. These checks do not claim identical visible objects.
- In the [14 matched views](coverage.csv), total visible plant area was 103.47% of the reference. The individual ratios range from 93.16% to 110.52%. Median plant mask intersection over union was 75.96%. To measure the gaps, the [script](../../../../scripts/canyon-dressing-metrics.py) also compares 40 × 40 pixel cells with at least 32 visible plant pixels. Median occupied-cell overlap was 87.92%. Both masks retain depth occlusion by terrain and rocks.
- The [first fit](first-fit.csv) used one sparse shrub prefab per root. It covered just 26.72% of the source area overall. The revised fit uses the existing Frontier `SM_Env_Shrub_01` at the branch tips calculated by [the source equations](../../../../src/world/CanyonCliff.hpp). It uses the original three leaf palettes and retains Synty stems, grass, rocks and cacti. The unchanged Western library still supplies ordinary missions. The transfer loads one supplemental 64-triangle [mesh](../../../../assets/western/scrub.mesh) exported from the [original FBX](../../../../assets/frontier/source/Models/SM_Env_Shrub_01.fbx) by [the Blender script](../../../../scripts/export_canyon_crossing.py) with `--scrub-only`.

## Scenes and checks

The [later camp review](../camp/README.md) adds animated flames and a local light. The following description refers to these earlier captures.

The entrance pairs the solid wagon and crate with sacks, a barrel, a lantern, an unlit Black Creek fire ring, woodpile and loose wood. This is a Synty interpretation of the donor wagon and `atmosphere.js` campsite. The ring is cold to distinguish it from the game's damaging fireplaces. No additional enemy, collision body or reward is created. A second composition uses the diagonal spacing from `main.js` landmark 5 for scattered Synty bones and a skull where a combat room has a suitable clear spot. A specific room can omit that scene when blocked.

The initial compact layout on seed 73 had room for the wagon but missed the ring. A second search around the existing wagon corrected this without moving the cart. The final sweep checks the camp, flat support, track clearance, routes and combat seals on 28 generated floors. A separate 20-seed minimum-size probe also found a camp in every case. The real game test starts with the Synty fire ring loaded and runs the opening floor through the boss reward and exit. On the 15-room floor the renderer counted 0, 770 and 1,517 plant roots at 0%, 250% and 500% respectively.

The legacy Western graphics test initially compared 200% to the newer 250% default as if the default were 100%. It now verifies the default separately and explicitly sets 100% before the growth assertions. It also checks the two existing endpoint lanterns at their exact positions before testing the old canyon's scenery restrictions. [Logs](suite.txt) include the initial failures.

**Limits.** The renders omit actors, interactive props, cargo and elevated-room decorations to isolate ground vegetation. The [sandstone audit](../lookouts/metrics.md) and [mesa anchors](../cliffs/README.md#plateau-rocks-and-cacti) cover separate features. Shapes, hue, shadows and occlusion differ between Synty and the original procedural meshes. The comparison covers the listed views. Appearance in motion, human approval and Windows validation remain open.

## Reproduce

Use the configured Linux build, a graphics display and the sibling Dust Devils checkout with its Three.js and Playwright dependencies.

```sh
cmake --build build --parallel 10 --target deathward deathward_gds_tests deathward_western_assets_tests deathward_override_tests deathward_canyon_appearance_tests canyon_formation_samples
./build/deathward_gds_tests --canyon-dressing build/dressing-review
node scripts/canyon-cliff-reference.mjs build/dressing-review ../test-isaac
python3 scripts/canyon-dressing-metrics.py build/dressing-review
./build/deathward_gds_tests --canyon-floor build/floor-dressing
./build/deathward_gds_tests --canyon-floor-sweep
./build/deathward_western_assets_tests
./build/deathward_gds_tests
ctest --test-dir build -R '^(canyon_visual_geometry|development_overrides|canyon_junction|canyon_crossing|canyon_floor|canyon_floor_sweep|canyon_resize)$' --output-on-failure --parallel 2
```
