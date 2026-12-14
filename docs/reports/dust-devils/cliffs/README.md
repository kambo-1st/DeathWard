# Canyon cliffs and plateau joins

The [expanded audit](../lookouts/README.md) adds two seeds and the generated 15-room floor. The original measurements below cover the two isolated routes.

**13 December 2026 · Linux · seed 42.** All ten controlled views and all eight terrain comparisons passed the numerical checks below. These fixtures cover two isolated paths. Human review of the revised lighting and cliffs remains open. This test makes no claim about a generated floor or byte-identical frames.

[Open the comparison slider](compare.html) locally. The left side shows Dust Devils and the right side shows Roughshod. Choose **Passage** or **West plateau**, then drag the divider. Home and End show each image in full. The slider also works with the keyboard.

| View | Dust Devils at `ffc1a9f` | Roughshod |
| --- | --- | --- |
| Passage, 110% | [![Source passage](mouth-110-dust-devils.png)](mouth-110-dust-devils.png) | [![Native passage](mouth-110-roughshod.png)](mouth-110-roughshod.png) |
| West plateau, 110% | [![Source plateau](west-110-dust-devils.png)](west-110-dust-devils.png) | [![Native plateau](west-110-roughshod.png)](west-110-roughshod.png) |

See the actual game with actors, props and interface at the [passage](entrance-110.png) and on the [bridge](deck.png). The FPS readout in the automated screenshots includes test setup and image capture.

## How to play

From the repository root, run either command.

```sh
./build/deathward --short-dev --canyon-junction
./build/deathward --short-dev --canyon-crossing
```

If the game paused on focus loss, press Esc. Follow the tracks through the gap. Turn the camera with the middle mouse button, then try **Game Tuning → Rooms → Apply & rebuild floor** at 110% and 111%. Compare the exposed rims and the base of each wall. On the [crossing route](../../../short_development_mode.md#elevated-crossing), inspect the west stair landing, far edge of the deck and chute. Neither review changes the default booth floor.

## What changed

- The basin now uses the run seed for weathering, clips each shelf against the original grid triangle and displaces the lowest band before cutting it at sand height. The old cut changed the base of the cliff. The sand and rock triangles share their cut vertices.
- The crossing uses the signed distance to the source rim and the swept stair approach. The plateau follows the source triangulation. Each outer edge of a cap triangle splits at the adjacent wall vertices without changing its surface colour.
- The rock shader uses linear palette variation, the source daylight interpolation, hemisphere and rim lighting, and the roughness-one dielectric response from Three. The lookup comes from Three's [MIT-licensed shader data](../../../../licenses/three.txt). Roughshod supplies the shadow buffer, static and actor passes. The canyon uses the player-centred light projection, with source shadow filtering on sandstone. The lens uses the reference contact shading, 16 shadow samples for haze, glow, grade and two-sample scene target.
- The comparison catches material selection as well as silhouette. An early pass classified the Synty bridge and stairs as sandstone and missed over 39,000 pixels in a west view. Those meshes now use their own material. A separate 111% survey discrepancy came from reconstructing widths by subtracting rounded world bounds. The manifest now records the configured half-width before translation.

## What is compared

The [native capture](../../../../tests/canyon_cliff_checks.hpp) runs the main game's terrain and post-processing code after applying the room size. The [reference capture](../../../../scripts/canyon-cliff-reference.mjs) reads `trail.js`, `canyon.js` and `main.js` directly from the Dust Devils git object at `ffc1a9f`. It runs the original Three renderer under Chromium, using the same [views](views.json), zoom, positions, 1280 × 800 viewport, clock and patch bounds. It generates its own rock meshes.

Only the two surveyed edges are present. The river and unrelated rises are excluded. The source fixture keeps their selected curves, lobes, mesa shapes and heights while adapting the lower room dimensions and positions. Both runs replace the source's unseeded cosmetic draws with the same repeatable sequence for each mesh. The native game also uses that sequence so retry and rebuild can reproduce the colours.

The controlled views omit actors, vegetation and structures. The source receives a plain sand plane to intersect the lowest band at zero. Roughshod keeps the selected ground surface and wagon tracks. Ground colour, HUD, actors, props and their shadows are outside this comparison. The normal gameplay captures above show them together.

## Measured differences

The [measurement script](../../../../scripts/canyon-cliff-metrics.py) compares independent rock masks at the original resolution, with no registration. IoU is intersection divided by union. Colour error is absolute channel error on a 0–255 scale in the shared mask, excluding three pixels against the sand. Internal facets and shadows remain in the measurement. The regression thresholds chosen for this audit are at least 99.99% overlap, mean error at most 1, and 99th percentile at most 8. The images retain small rasterization and shading differences.

The second table counts positive-height vertex entries including duplicates. Native sand clipping and watertight perimeter subdivision produce extra entries. Every entry from each renderer is compared to the nearest vertex from the other, including off-camera surfaces. The maximum accepted distance is 0.00005 world units. The largest observed distance is 0.00001073.

| View | Rock pixels (union) | Unmatched | IoU | Mean RGB error | 99th percentile |
| --- | ---: | ---: | ---: | ---: | ---: |
| mouth-110 | 489169 | 25 | 99.994889% | 0.386 | 7.0 |
| shelves-110 | 520119 | 21 | 99.995962% | 0.432 | 7.0 |
| mouth-75 | 532803 | 24 | 99.995496% | 0.406 | 7.0 |
| mouth-111 | 487565 | 28 | 99.994257% | 0.381 | 6.0 |
| mouth-150 | 452600 | 30 | 99.993372% | 0.333 | 5.0 |
| west-110 | 662437 | 24 | 99.996377% | 0.307 | 5.0 |
| east-110 | 739967 | 26 | 99.996486% | 0.292 | 5.0 |
| west-75 | 739193 | 30 | 99.995942% | 0.315 | 5.0 |
| west-111 | 660700 | 18 | 99.997276% | 0.309 | 5.0 |
| west-150 | 605683 | 24 | 99.996038% | 0.316 | 5.0 |

| Survey | Dust Devils vertices | Roughshod vertices | Max distance in either direction |
| --- | ---: | ---: | ---: |
| mouth-110 | 315275 | 315629 | 0.00000239 |
| mouth-75 | 258236 | 258498 | 0.00000238 |
| mouth-111 | 315119 | 315489 | 0.00000219 |
| mouth-150 | 364272 | 364759 | 0.00000384 |
| west-110 | 336554 | 337228 | 0.00000394 |
| west-75 | 307812 | 308411 | 0.00001073 |
| west-111 | 336520 | 337194 | 0.00000394 |
| west-150 | 372225 | 373014 | 0.00000394 |

## Plateau rocks and cacti

The [trestle decoration pass](../../../../src/world/CanyonMesaDressing.hpp) now uses the original 190 pebble attempts per side, the signed distance to the rim, the exclusions around the stairs and deck, a 40% cactus roll at eligible corners and four boulders on the outside of each mesa. Roughshod fits Synty rock and flowering cactus models to the resulting anchors. These objects are cosmetic. The [west landing](west.png) and [bridge](deck.png) show the revised spacing.

The reference runner extracts the original `main.js` rock, cactus and trestle loops. With fixed cosmetic draws, all 358 positions, object categories and rotations agree in order with the actual native placements at 250% vegetation. Distances are world units and angles are radians. The height check compares the exposed rock height and the full height of the cactus, including 0.12 units embedded in the rim for root support. Every model's bounds were also checked against the plateau height and rim at all four room scales. This comparison covers placement. The Synty meshes have different silhouettes. The separate lower-floor vegetation pass still needs a density review.

| Plateau | Rocks | Cacti | Max X/Z error | Max height error | Max yaw error |
| --- | ---: | ---: | ---: | ---: | ---: |
| West | 173 | 4 | 0.00000125 | 0.00000037 | 0.00000024 |
| East | 174 | 7 | 0.00000113 | 0.00000026 | 0.00000024 |

## Gameplay and topology

The [native tests](../../../../tests/canyon_junction_checks.hpp) found exactly 45 wall-to-cap joins on the west plateau and 43 on the east at all four scales. They require two opposite uses of every edge above the base, upward-facing cap triangles, and cap area equal to the surveyed polygon. The junction checks require a single perimeter and paired interior edges. At 110%, 164,608 internal edges passed.

The actual-game checks exercised both directions of the pass, clearing and revisit, lower and upper routes, independent encounters, reward collection and checkpoint restoration. The combat driver briefly uses invincibility. Interactive play starts with ordinary health. Game Tuning, the ordinary visitor/reset checks and the 236-record, 2,457-field save schema check passed. An intermediate incremental build linked an old lighting library and failed shader compilation. The subsequent full build and captures use the rebuilt library.

## Repeat the audit

Use a display with native OpenGL, a built sibling Dust Devils checkout with its installed Three, Playwright and Chromium, and Python with NumPy, Pillow and SciPy. The scripts do not write to the source repository. Raw masks, vertex buffers and additional scales stay in the local build directory.

```sh
cmake --build build --parallel 10 --target deathward_gds_tests deathward deathward_override_tests deathward_canyon_appearance_tests
./build/deathward_gds_tests --cliff-audit build/rock-audit
node scripts/canyon-cliff-reference.mjs build/rock-audit ../test-isaac
python3 scripts/canyon-cliff-metrics.py build/rock-audit
./build/deathward_gds_tests --canyon-junction build/cliff-junction
./build/deathward_gds_tests --canyon-crossing build/cliff-crossing
ctest --test-dir build -R '^(canyon_visual_geometry|development_overrides|canyon_junction|canyon_crossing)$' --output-on-failure --parallel 2
./build/deathward_gds_tests build/cliff-gds
```

The two 110% image pairs, manifest and gameplay captures are included here. The other views regenerate from the commands above. This run covers Linux. A separate Windows graphics check remains open.
