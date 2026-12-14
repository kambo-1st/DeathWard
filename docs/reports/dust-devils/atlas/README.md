# Canyon trails in the main game

[Compare the minimap, terrain map and HUD](compare.html) · [Open the numbered export](legend.png) · [Play the route](../../../short_development_mode.md#canyon-map-and-hud)

**Linux review, 13 December 2026.** The nine-room seed 42 floor runs in the main Roughshod executable. Click the minimap or press **M**. The first map shows your own clearing. The minimap already shows paths out of it. Follow the road to 5, then climb to 3 and cross to 4. After the second upper fight the bridge changes from gold to teal. Descend to 1, select Bandit Bluff and press **Enter**. Walking back up follows 1 → 5 → 3 → 4 because the slide runs one way.

## What was measured

The reference runs Dust Devils at `ffc1a9f` in Chromium. Both renderers take the same Roughshod world coordinates, heights, trails, room state and camera inputs. The comparison isolates the overlays. It does not establish that the generated nine-room floor has the same geography as the donor's full floor.

- **Minimap.** `mapView()` and `#map` run on the native graph. Twenty pairs cover six discovery states at 1280 × 800 and a nearly explored floor at 640 × 480, 1024 × 768, 1440 × 900 and 1920 × 1080. Each state uses sand and dark backgrounds. Both captures include a margin around the transparent SVG for the shadow. Roughshod draws its own supersampled paths and caches the result by terrain, discovery, clear state, current room and size.
- **Projection.** The reference reruns the orthographic part of `surveyMap()` in Three.js using the actual world heights for each sample. It uses its own projected coordinates for the fog, route and pins. Native survey framing follows the same centre and margins. Oversized custom clearings may widen the survey to keep a walkable edge out of the printable key.
- **Atlas.** The original `revealTerrain()`, `showAtlas()`, `itinerary()` and CSS operate on a clean native terrain photograph. The three donor task indices are redirected to rooms on this smaller graph. The reference uses its rest marker at the native trading post. Roughshod uses a coin and its own room names, objectives, active locks and font. The path test follows a legal crossing. Separate input tests cover locks, combat, developer reveal, walking and cancellation.
- **HUD.** The CSS meters are measured using the same actual dodge and boss fractions. The comparison overlays the source HUD on a second draw of the same native scene. The donor retains its health meter and named boss. The game retains half hearts, ward hearts, counters, charge, zoom and FPS, and omits the boss name. The lower-right map button yields to held items. The minimap and M stay available.

| Measurement | Result |
| --- | ---: |
| Largest difference in minimap position or dimensions | 0.0163 px |
| Mean absolute RGB difference across the 20 crops | 0.394 / 255 |
| Mean absolute RGB difference on the drawn pixels and shadow | 2.994 / 255 |
| Lowest overlap of drawn pixels including shadow | 92.48% |
| Maximum pin or trail projection error | 0.000087 px |
| Maximum projection error on the 175-point ascent | 0.000083 px |
| Lowest fog overlap at alpha 128 | 99.846% |
| Largest mean absolute alpha error over a survey | 0.0135 / 255 |
| Largest mean absolute RGB error over the terrain and pin area | 1.734 / 255 |
| Largest mean absolute RGB error including controls and text | 5.301 / 255 |
| Actual boss bar before damage, after damage and after defeat | 636, 494, 0 px |
| Dodge meter at 1280 px before use, on use and halfway through recovery | 141, 0, 71 px |

[Per-view measurements](metrics.json) and [live meter samples](hud.tsv) accompany the captures. The minimap ink mask includes pixels with a channel more than 12 levels from the background. Colour error uses the union of both ink masks. Overlap is intersection divided by union. The terrain-only measurement omits the top strip, log and bottom panels. The whole-frame value includes all of them.

An early version snapped the SVG width to whole pixels, which caused a visible subpixel shift at 1024 × 768. Keeping the fractional width reduced dark-background ink error there from 26.27 to 5.03. Earlier checks also caught an incorrect expectation that moving between two windows above the width cap must regenerate the sprite. They now verify reuse. An initial browser HUD probe used a module-local lookup outside the page module. The corrected probe resolves the actual DOM elements.

## Gameplay checks

The atlas test sets discovery states directly to isolate drawing. The separate junction, crossing and floor tests use the game input and movement code. They exercise map opening, temporary reveal, a one-way return, travel during combat, disabled travel through locks, clean and numbered exports and click handling. The full survey uses the actual terrain. Exports are 3172 × 1984, with surface-only numbering, a trail key on the numbered version and no actors, fog or selection overlays.

The HUD test grants a charged healing item, takes a half heart of damage, collects a coin, a key and dynamite at the player, uses the item and dodges. It checks full, empty and recovering meters against screen pixels. It sets nine red hearts and three ward hearts for a width stress test. It jumps to the actual generated boss, uses invulnerability for the fight and shoots through defeat. The measured bar follows aggregate boss health, including the 77.6% sample. These fixtures do not assess difficulty.

The thirteen selected Linux tests passed, including the generated-floor sweep, six map panel sizes, override handling, camera, encounters and native shot motion. Player and Western asset checks passed. The separate ordinary GDS suite passed its visitor, controls, fullscreen, trailer, short-development and tuning regressions. The snapshot check still reports 236 records and 2,457 fields. Repeating the 18 isolated cliff comparisons after the survey framing change gave the same minimum silhouette overlap of 99.990568%. The local comparison page loaded all 26 pairs and fit a 375-pixel viewport.

## Reproduce

Run from the Roughshod repository with the sibling checkout, its Three.js and Playwright dependencies, Chromium, Pillow, NumPy and an active display.

```sh
cmake --build build --parallel 10 --target deathward_gds_tests deathward
build/deathward_gds_tests --canyon-atlas build/map-review
node scripts/canyon-atlas-reference.mjs build/map-review ../test-isaac
python3 scripts/canyon-atlas-metrics.py build/map-review
ctest --test-dir build -R '^canyon_(atlas|junction|crossing|floor|floor_sweep|resize)$' --output-on-failure
./build/deathward --short-dev --canyon-floor --seed 42 --fps-cap 60
```

## Remaining differences

The drawing is not pixel-identical. Chromium and the native rasterizer differ around strokes, shadows, text and the fog boundary. The native route uses round caps and layered shadow strokes. The survey background and vignette are sampled on the cached survey grid. Panels can shift to avoid covering pins. The comparison uses Roughshod's approved font, models and pickups. Visual acceptance remains open.

The secret-room filter hides concealed links and off-map pockets even during developer reveal. The [subsequent mine review](../mines/README.md) connects the existing revealing-artifact flag to the Prospector’s Key. It checks both generated entrances, save and return. The default GDS booth, ordinary campaign, user saves and release packages remain separate.
