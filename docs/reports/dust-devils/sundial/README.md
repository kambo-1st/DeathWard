# Sundial · Minimap placement and thin outlines

[Compare the builds](compare.html#42-9-110-upper-1368-dark) · [All 404 readings](pairs.tsv) · [Review all ten decisions](../review.html)

## Play the map

Open `%LOCALAPPDATA%\Roughshod\canyon-transfer\sundial\Play Layout.cmd` on Windows. Choose **1** for seed 42 or **8** for the largest layout. For a persistent seed 42 expedition use **Play Canyon.cmd**. The Windows executable is `cmake\Release\deathward.exe` under that folder. On Linux, run these from the repository root.

```sh
python3 scripts/canyon-review.py --layout 42-9-110 --root build/sundial
python3 scripts/canyon-review.py --layout 879-15-150 --root build/sundial
```

Look at the upper-right corner as the floor is discovered. Click the minimap or press **M** to open the terrain map. Press **Esc** to return. Compare discovered trails over sand and dark cliffs. For an exaggerated view, turn on **Enlarge pixels** in the comparison. The first pair shows a controlled discovery state on the plateau. A new game starts at the entrance. Review the labels and shapes at your normal window size before zooming in.

Sundial uses the existing controls and all eight exported experiments. To change the floor without restarting, open **Game Tuning → Rooms → Size and routes**, make a change, then use **Apply & rebuild floor**. Save a named experiment to reuse it. Every menu choice starts a private run. Keep each version’s development saves with the executable that created them.

## What moved a pixel

Dust Devils at `ffc1a9f` uses the CSS rule for `#map` in [index.html](../../../../../test-isaac/index.html) and the SVG from [mapView()](../../../../../test-isaac/main.js). The right margin is 3% of the window width. The side is 11% clamped to 77–155 pixels. The top offset is 3.5% of the height plus 47 pixels.

At a width of 1368, the previous calculation placed the map at 1176.48 and drew the first column at 1176. Chromium resolves the right margin and width to 1/64-pixel units individually before subtraction. They become 41.03125 and 150.46875, putting the left edge at 1176.5. The first column is **1177**. The [shared bounds](../../../../src/core/CanyonMap.hpp) now use that layout calculation for the map and its pointer target. [Drawing](../../../../src/render/CanyonMap.cpp) snaps only the origin to a whole pixel.

The [native painter](../../../../src/render/CanyonMapInk.hpp) keeps the projected routes, widths, colours and dash spacing from the source. It samples final straight edges on a grid of 1/64 pixel horizontally and 1/4 pixel vertically. Triangle and circle outlines thinner than one pixel now use the same adjacent-pixel coverage as very thin trails. A circular outline in that branch uses 16 chords. At a radius of 5.5 pixels the largest radial difference is below 0.106 pixel. A different shadow blur and polygonal replacements for the filled circles made some comparisons worse and were discarded. **The rasterizer still differs from Chromium.** The measurements support the layout correction. Exact visual parity and human approval remain open.

## Matched captures

The [native test](../../../../tests/canyon_atlas_checks.hpp) records the public graph, visit state, trail samples, viewport and actual rendered pixels. The [reference runner](../../../../scripts/canyon-atlas-reference.mjs) loads the pinned source and applies its SVG and CSS to the same inputs. Each layout has entrance and plateau captures against two solid colours. The source and native images are compared inside the same rectangle with no offset search, image registration or scaling.

| Cases per desktop | Previous outside limits | Current outside limits | Mean colour error before → after | Lowest overlap before → after |
| --- | ---: | ---: | ---: | ---: |
| 192 at widths 768, 968, 1118, 1368, 1417, 1917 | 192 | 0 | 31.423 → 2.088 | 48.059% → 90.749% |
| 192 at widths 640, 700, 701, 1111, 1409, 1410 | 0 | 0 | 3.220 → 2.126 | 90.247% → 90.749% |
| 20 original discovery and window cases | 0 | 0 | 2.684 → 1.797 | 92.560% → 93.460% |

The new widths deliberately select cases where the old origin was wrong. Their failure rate cannot be extrapolated to arbitrary windows. Across all 404 cases each measured rectangle matched the CSS rectangle. The Linux and Windows minimap pixels matched one another. The highest mean error on drawn pixels compared with Dust Devils was 3.995 on a 0–255 scale. See [summary](summary.txt) and [verification code](verify.py). The original limits apply to all three groups. A pixel counts as drawn if any colour channel differs from the background by more than 12. Mean absolute error must be below 8 across the union of drawn pixels and below 0.8 across the whole crop. The intersection must exceed 90% of the union.

The 404 crops use 202 pairs of Linux and Windows inputs, each drawn on two backgrounds. The verifier checks the room data, discovery, links, trail coordinates on the ground, horizontal positions and map bounds exactly. The largest sampled elevation difference was 0.000000477 world units. The largest vertical displacement on the map was 0.0000305 pixel. The test allows less than 0.000001 world units and 0.0001 pixel respectively. Deliberate changes to a room's discovery, an open link, the trail length, coordinates, a walking point or the map box all failed the check.

The gallery includes 92 representative selections. [Browser checks](browser.txt) covered both builds, all 276 images and the layout commands at widths 360 and 1290. Initially rapid selection changes interrupted three image requests, and a wrapped caption put one image lower on a phone. Waiting for each image to decode and using a shorter mobile caption allowed exact top-edge checks.

## Gameplay and saves

The [game window](focused-play.png) and [terrain map](focused-map.png) show the same seed 42 entrance at 1368 × 797. In the [Linux input check](input.txt) we sent a click at (1251, 150), **Esc**, **M**, then **Esc** directly to the game window. The two terrain captures matched exactly below the FPS strip. Both returns showed the player back in the same clearing. This checks the focused window only. An earlier virtual display showed the HUD over a blank scene. A run without restoring focus showed the pause menu after closing the map. The final test sent focus events to the game before testing the returns.

All eight canyon suites passed on [Linux](linux-suite.txt) and [Windows](windows-suite.txt). The separate GDS, short-development and tuning checks passed on [Linux](linux-gds.txt) and [Windows](windows-gds.txt). All [eight layouts on both desktops](launches.tsv) started with the selected seed and the same embedded settings. The [review page checks](portal.txt) cover the ten decisions, local links, notes export and layout menu. The browser test now waits for the previous page's images to decode before navigating away and checks the first of the two launch panels.

The [17 recorded campaigns](replays.tsv) covered 103 floors, 740 fights, 1,253 room visits and 4,050 actor observations per desktop. Seven fights across four seeds needed the existing [alternate test inputs](../routes/campaigns.txt). Both systems reopened [all 292 checkpoints](restored.txt). The replay table and restored state summaries match the earlier [Ridge checks](../minimap/README.md). These are regression tests for Roughshod gameplay. They do not measure difficulty for a human player.

**Build and runner issues.** The initial Windows incremental build reused stale objects. We rebuilt the affected game and renderer units before the final checks. The Linux wrapper expected a different CTest summary line, so we checked the passing suite output and ran the GDS checks separately. The Windows campaign wrapper stopped reporting after 13 exit notifications. All 17 final record and replay logs matched Linux. The nest launch, landing and resume check passed separately. The [diagnostics](diagnostics.txt) include the seven seeds with chain or projectile limits. Their Windows warnings were byte-identical to Timber's. No balance or capacity settings changed.

## Reproduce

Build the main game and `deathward_gds_tests` for both desktops. Set `run` to a new capture directory. Run the three native commands with the corresponding executable on each operating system. The source commands need Node, Chromium via Playwright and the sibling Dust Devils checkout. The metrics use Python with NumPy and Pillow.

```sh
./build/deathward_gds_tests --canyon-map-snap "$run/snap-map"
./build/deathward_gds_tests --canyon-map-range "$run/range-map"
./build/deathward_gds_tests --canyon-atlas "$run/map"
for group in snap-map range-map
do
  node scripts/canyon-atlas-reference.mjs "$run/$group" ../test-isaac --range
  python3 scripts/canyon-atlas-metrics.py "$run/$group" --range
done
node scripts/canyon-atlas-reference.mjs "$run/map" ../test-isaac
python3 scripts/canyon-atlas-metrics.py "$run/map"
```

Use the [verifier](verify.py) with the two current capture directories, the old Timber capture root and the old six-width captures. The pre-fix test executable used production sources from `7e2e34f0` with the six new test widths, before adding the half-pixel assertion. The old run intentionally failed the image limits. Both the old executable and its captures are retained locally under `build/inkstone`.

```sh
python3 docs/reports/dust-devils/sundial/verify.py build/sundial "$windows" build/timber build/inkstone/before
```

Use `--publish` to refresh the comparison files after verifying the captures.
