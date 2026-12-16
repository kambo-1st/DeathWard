# Mesquite · Shadows along the trail

[Camp in the Windows game](camp.png) · [Compare five scenes](compare.html) · [Ten playable checks](../review.html) · [Plan](../../../dust_devils_transfer.md)

For a quick check open **E:\Roughshod\canyon-transfer\mesquite\Play Camp.cmd** on Windows. On Linux run `python3 scripts/canyon-review.py --root build/mesquite --site camp --short-dev`. Press Esc. Follow the tracks past the wagon, then change vegetation in Game Tuning → View. Grass and shrubs should lose their shadows when they disappear. The rock groups should keep theirs. Use Original visual style. The FPS counter in the scripted screenshot includes capture work.

## What changed

Dust Devils adds short, soft shadows under some scenery. The source at `ffc1a9f` calls `main.js shadow()` once per cluster. The [terrain sampler](../../../../src/world/CanyonJunction.cpp) now carries the diameters from `canyon.js thicket()` and `canyon()` through to the [Synty placements](../../../../src/render/CanyonScene.cpp). Each four-stone group or low shrub gets one disc of width 3s, where s is the original group size before the shrub scale factor. The grass diameter is 1.3 and the cactus diameter is 2.4. Loose pebbles, shelf plants and individual leaves get none.

The [scene](../../../../src/render/WesternScene.cpp) also uses the original five-unit wagon disc and the 3.5-unit cover discs on raised lookouts. A disc follows its root through density changes and culling. It sits 0.012 above its supporting plane. The [actor offset](../../../../src/render/CanyonContact.hpp) still scales with the body. The two use the same [depth-tested pass](../../../../src/render/PostProcess.cpp). Existing soil, tracks, models, colours, configuration and game rules are unchanged.

## Measurements

On the [11 fitted layouts](sites.tsv), the native and source samplers produced 13,799 anchors in the same order. Their positions differ by less than 0.000008 world units. The original controller requested 2,925 scenery shadows on each platform. Maximum diameter error was below 0.0000002. The 2,477 accepted roots kept their shadows. Existing clearance checks omitted 349 at sandstone, 77 on trails, 18 at cargo and four at crossings. Plant masks and the native anchor files matched the preceding build byte for byte. The earlier Plants report used a different survey total. The first run of this report assumed that older count and failed. The current report checks all anchors against fresh Dust Devils output and against Calico.

For each of [22 cameras](views.tsv), we rendered the original shadow planes and removed only those planes for a second exposure. Both native builds used the same cameras, seeds and room dimensions. This isolates the effect around ground plants and rock clusters. It omits the wagon, landmarks, actors and bridge. The [game capture](camp.png) shows the full scene. The controlled measurements do not establish parity for the wagon and raised cover.

| Mean absolute error in brightness, 0–255 | Calico | Mesquite |
| --- | ---: | ---: |
| Shadow contribution, Linux | 6.005 | 3.437 |
| Shadow contribution, Windows | 6.004 | 3.436 |
| Resulting pixels, Linux | 21.901 | 23.387 |
| Resulting pixels, Windows | 21.847 | 23.344 |

The sample includes every pixel where either shadow pass changed brightness by at least one level. The sample sizes were 664,851 on Linux and 664,927 on Windows. All 22 views on both platforms improved on the shadow measurement. **The final brightness difference increased.** The games have different sand colours, trail wear, plant shapes and exclusions. These measurements do not justify changing Roughshod’s selected ground.

## The lantern

[Outlaw](compare.html#coat-lamp) · [Bee](compare.html#bee-lamp) · [All actor measurements](actors.tsv)

The Dust Devils control removes a single shrub and its shadow at (2.6264, −3.1588) relative to the crossing. It leaves the random sequence, bridge opacity and character masks intact. The original crops match Calico’s source captures exactly. The brightness of the outlaw’s seven-pixel surround minus the body goes from +4.67 to +5.86 without that shrub. Roughshod still measures −6.13 on Linux and −5.50 on Windows. Removing the shrub widened the gap. It cannot explain the contrast reversal.

Across 46 views the mean absolute contrast error rose from 15.65 to 15.68 on Linux and from 15.25 to 15.28 on Windows. Only the two camp measurements moved at four decimal places. The unmodified Dust Devils crossing and Roughshod have different room sizes. These actor measurements use matched poses and camera offsets. They are separate from the fitted layout comparison. Character visibility in motion and human review remain open.

## Reproduce

Use the Calico binaries from `be86b624` and the current binaries. Run `deathward_gds_tests --canyon-dressing DIRECTORY` on both desktops. Set `out` to an empty working directory and use subfolders `before-linux`, `before-win`, `after-linux` and `after-win`. Run the current `--canyon-visibility`, `--canyon-firelight` and `--canyon-outlaw` commands under `linux` and `win`, with subfolders `visibility`, `firelight` and `outlaw`.

```sh
mkdir "$out/reference" "$out/lamp"
cp "$out/before-linux/views.json" "$out/reference/"
cp "$out/linux/visibility/actors.json" "$out/lamp/"
node scripts/canyon-cliff-reference.mjs "$out/reference" ../test-isaac
node scripts/canyon-actors-reference.mjs "$out/lamp" ../test-isaac --lamp-control
python3 scripts/canyon-scenery-report.py "$out" "$out/report" \
    --gallery edge-camp-110-floor edge-pass-110-floor mouth-75 \
    --actors docs/reports/dust-devils/calico
ctest --test-dir build -R '^canyon_(visual_geometry|plant_windows|dust)$' --output-on-failure
```

## Gameplay and build checks

[Linux](linux.txt) and [Windows](win.txt) each passed the 26 canyon suites, six save checks, the visitor regression and 24 launches with private copies. Five campaigns per platform covered 32 floors, 229 fights and 388 public room visits. All eleven selected checkpoints reopened. The river tests covered 16 boundary crossings and 20 interior crossings. The contact checks still show a half-heart lost by the player and 10 HP by the spider at a lit fireplace. Spent fireplaces caused neither injury.

The [two additional geometry and plant tests](checks.txt) passed on both platforms. The 96-layout plant sweep checked 13,103 four-rock groups, 9,640 ground shrubs and 9,623 shrubs in the extra vegetation pass. The dressing capture also changed the live density through 0, 100, 250, 500 and back to 250 percent before each survey. We checked the gallery and both copies of the ten-step review at desktop and narrow widths. The older Calico builds and saves are kept separately.
