# Waypoint · Full-map markers

16 December 2026 · [Switch between three matched views](compare.html) · [Transfer plan](../../../dust_devils_transfer.md) · [Previous build](../duster/README.md)

For the [complete playtest](review.md) open **Play Review.cmd** in the same folder and choose **9** for the map. The added checkpoints use this same executable.

On Windows open `E:\Roughshod\canyon-transfer\waypoint\Play Northwest.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/waypoint --site northwest`. Resume with Esc, press M and select Clearing 6. The white ring should surround the check mark. Press Enter to walk back. **Compare Maps.html** in the build folder works offline. Use 1, 2 and 3 to switch between Dust Devils in Chrome, Duster and Waypoint.

For a fresh run, open **Play Canyon.cmd** or use `build/waypoint/deathward --canyon-expedition --seed 42 --short-dev`. Use the checkpoints supplied with this build. The transfer is available in the main game's canyon expedition. The hub and the GDS exhibition route keep their existing layouts.

## What changed

At 640 × 480, Dust Devils renders the check mark and current location in 20 × 23 pixel buttons. The triangle and dot fit in 20 × 20 pixels. The old renderer sized every marker as a circle. Chrome uses the text line plus borders as a minimum height, even with a preferred square aspect ratio.

[The shared map code](../../../../src/core/CanyonMap.hpp) now uses the CSS layout grid, button width and separate text metrics for the two groups of symbols. The metrics were measured against the Windows Chrome rendering of Dust Devils at `ffc1a9f`. They model the sampled fallbacks and can differ on other fonts, browser engines or untested widths. The game keeps its own lettering. Shop and mine icons remain custom drawings. Neither of the browser's fonts is needed to run the game.

The [renderer](../../../../src/render/CanyonMap.cpp) draws each axis separately and caches both dimensions. Hover and [click selection](../../../../src/core/Game.cpp) use the same ellipse, including the selected scale on click. Room controls and mine placement reserve the taller clearance. An actual pointer event near a compact marker's lower edge now selects the destination outside the former circular target. [Tests](../../../../tests/canyon_atlas_checks.hpp) also check the 850/851 CSS breakpoint, a short landscape window, native symbols and 4K. These calculations follow the viewport and add no new tunable setting.

## Measurements

[Full-map markers](buttons.tsv) cover six routes, both selection states and ten viewport sizes on each platform. Across the 600 visible check marks and current-location stars per platform, the largest difference from the browser's bounding boxes was 0.000031 pixels in either centre coordinate and 0.000050 pixels in either dimension. Those are layout numbers. Rasterized pixels still differ.

Each row below averages absolute channel error from 0 to 255 inside the source ellipses, including symbols, borders, active outlines and a two-pixel margin. Each of the twelve views per size carries equal weight. Both platforms agree to the displayed precision.

| Window | Duster | Waypoint |
| --- | ---: | ---: |
| 640 × 480 | 30.91 | 9.63 |
| 1024 × 768 | 31.29 | 12.96 |
| 1280 × 720 | 22.38 | 10.96 |
| 1280 × 800 | 20.33 | 10.82 |
| 1366 × 768 | 16.15 | 11.32 |
| 1368 × 797 | 16.32 | 11.47 |
| 1440 × 900 | 20.69 | 12.46 |
| 1920 × 1080 | 9.16 | 9.33 |
| 2560 × 1440 | 9.27 | 9.43 |
| 3840 × 2160 | 8.91 | 9.12 |
| All 120 views | 18.54 | 10.75 |

All 84 smaller views improved. All 36 views at 1920 pixels and wider regressed slightly. Those buttons already had a 40 × 40 layout. Snapping and scaling still affect their painted edges. Glyph weight and outline appearance need a visual check.

[Trail measurements](trails.tsv) retain the previous circular exclusion for continuity. It includes a few pixels of the ring around a selected destination. The weakest case, inbound at 640 × 480, rose from 77.61% to 83.08% overlap by that measure. The new `--isolate-trail` measurement uses Chrome's actual transformed width and height in both states, excluding both focus rings in both builds. With that mask the same route went from **83.61% to 83.15%** overall and from **95.12% to 93.98%** on light pixels alone. The Windows average for 60 routes went from 97.220% to 97.216%. The shadow still differs. The route drawing code did not change.

[Quick minimap results](mini.tsv) cover two sets of 96 states against dark and sand backgrounds. All 384 checks per platform passed against desktop Chrome. Minimum overlap was 96.24%. The [earlier software-renderer differences](../glass/README.md) remain outside this desktop comparison.

## Game checks

[Windows](win.txt) and [Linux](linux.txt) passed the same [15 targeted tests](suite.tsv), the campaign save suite and a separate camp test. The first Linux CTest process ended with signal 15 before finishing. The entire group passed on retry without a source change. These are focused results for Waypoint. The earlier full 40-test run and campaign replays are documented in [Projection](../projection/README.md).

Both platforms verified contact damage to the player and an enemy. Three ordinary shots extinguished the entrance fire. A partial save retained damage, the extinguished save retained the spent state, and the light went out. Both river crossings resumed from disk. Each staged executable matches its tested build and has 19 room saves plus the landing. The Windows folder contains 22 launchers. The self-contained comparison passed all three keyboard selections at 1180 and 370 pixels wide. An initial test of the separate local HTML and image files hit Chrome's cross-origin canvas read restriction. The standalone page embeds the same three captures.

## Reproduction

1. Run `node geometry.cjs PATH_TO_DUST_DEVILS` from this folder using Windows Node, Playwright and installed desktop Chrome. The [measured rows](geometry.txt) give viewport width and height, font size, button width, then the total height and text range height for each symbol. The repeated probe produced the same output.
2. Use Duster at `0ca3f622` and Waypoint in separate build folders. Run `deathward_gds_tests --canyon-routes OUT` for the centre and add `--perimeter` for the northwest. Run each again with `--displays` in another output directory. Copy each input JSON and land.png to a clean reference directory. Run `node scripts/canyon-atlas-reference.mjs REF PATH_TO_DUST_DEVILS --routes --chrome` with the matching flags for the group. The browser replays the reference against the same floor and discovery state.
3. From the repository root run `python3 scripts/canyon-button-metrics.py BEFORE AFTER REF` and `python3 scripts/canyon-route-metrics.py AFTER --reference REF`. The latter takes the same group flags. Repeat for BEFORE, then run both with `--isolate-trail`. The unmodified scoring method gave identical Duster results before and after the browser measurement change.
4. [summarize.py](summarize.py) accepts a measurement root. Under `win-boxes` and `boxes` (Linux) each reference directory is called `rim`, `center`, `rim-extra` or `center-extra`. Store the sibling tables with those prefixes and the suffixes `-buttons.tsv`, `-before.tsv`, `-after.tsv`, `-isolate-before.tsv` and `-isolate-after.tsv`. With `--mini` the script also reads `win-gpu` and `gpu` with `range` and `snap` measurements as in [Glass](../glass/README.md).
