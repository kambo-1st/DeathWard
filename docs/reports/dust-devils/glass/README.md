# Glass · Desktop map review

16 December 2026 · [Switch between the three captures](compare.html) · [Plan](../../../dust_devils_transfer.md) · [Rimrock baseline](../rimrock/maps/README.md)

**Windows** — Open `E:\Roughshod\canyon-transfer\glass\Play Northwest.cmd`. Press Esc, M, select Clearing 6 under the gold marker and press Enter. Walk back via the map. **Play Canyon.cmd** starts a separate seed 42 campaign. **Compare Maps.html** in the same folder includes all nine pictures offline.

**Linux** — Run `python3 scripts/canyon-review.py --root build/glass --site northwest`. Use the checkpoints supplied with Glass. The save system includes a source fingerprint. Rimrock remains available with its own saves and full set of scenarios.

## What changed

Dust Devils at `ffc1a9f` provides the SVG shapes, layout, dashes, colours and CSS filters. The earlier implementation matched the software browser more closely. The new [minimap](../../../../src/render/CanyonMapInk.hpp) and [selected route](../../../../src/render/CanyonMap.cpp) target the installed Windows Chrome renderer. Both use the same native C++ implementation. The game has no browser dependency.

An isolated white trail on black in Chrome 158.0.8127.108 with D3D11 on an RTX 4070 Ti SUPER produced nonzero levels of 64, 127, 191 and 255. We measured the four sample locations by comparing the projected paths in both orientations. Paths retain their fractional widths, including strokes thinner than one pixel. Round room markers use distance coverage. The CSS drop shadows use a Gaussian blur on the combined alpha of each overlay.

For the full-map round caps, 1,024 horizontal lines at different pixel offsets in a test SVG gave the best matches with 3, 3, 4, 4, 5 and 6 segments at radii of 1.01, 1.61, 2.01, 2.72, 3.63 and 5.45 pixels. A quarter-pixel chord error gives this sequence. The [regression checks](../../../../tests/canyon_atlas_checks.hpp) cover these six cases, the four coverage levels and coincident strokes. These are measured browser behaviours. Exact renderer equivalence remains unproven.

## Results

The [minimap comparison](mini.tsv) covers two sets of 96 states, each over sand and dark backgrounds. All 384 native crops matched byte for byte between Windows and Linux under WSL. Every crop improved in both mean colour error and overlap against desktop Chrome.

| Minimap against desktop Chrome | Rimrock | Glass |
| --- | ---: | ---: |
| Failures per platform | 155 / 384 | 0 / 384 |
| Average overlap | 92.77% | 99.09% |
| Lowest overlap | 75.34% | 96.24% |
| Mean absolute channel error on drawn pixels out of 255 | 7.007 | 0.554 |

**Software browser tradeoff.** The same native minimap images fail 164 of 384 comparisons with software Chromium, up from zero. Mean overlap falls from 98.08% to 92.87%. The separate Chromium control used a Linux build immediately before the full-map cap change. All of its native minimap crops were verified byte-identical to both final builds. The software full map was not remeasured.

The [selected trail measurements](routes.tsv) cover six trips at ten sizes per desktop. All 120 comparisons improved in colour error and combined overlap. The light line improved in 118 and tied in two. All projected route coordinates stayed within 0.0001 map pixels of the reference.

| Full map against desktop Chrome | Rimrock | Glass |
| --- | ---: | ---: |
| Mean overlap with shadow | 86.13% | 96.22% |
| Mean overlap of the bright line | 95.56% | 97.99% |
| Lowest overlap with shadow from 1280 pixels wide | 82.12% | 95.32% |
| Lowest overlap with shadow at any size | 60.76% | 76.47% |

The weakest Glass result is the Windows northwest return at 640 × 480. The light line alone overlaps by 94.12% there. These figures measure the change caused by selecting a destination, excluding marker outlines. They cannot establish parity for the fog, text or whole map. The scene and projections remain unchanged. Review small markers, trail shadows and fog in play.

## Checks

[Windows](win.txt) and [Linux](linux.txt) passed the same seven focused CTest suites, the save checks and actual travel from room 9 to room 6 and back. The two test executables captured all six map datasets on each platform. The full 40-test run belongs to Rimrock. The Glass comparison pages passed all three keyboard selections and image checks. The staged game launchers were not opened interactively.

For a new comparison, generate separate output folders with the native `deathward_gds_tests` modes `--canyon-map-range`, `--canyon-map-snap` and `--canyon-routes`. Run the latter with all four combinations of `--perimeter` and `--displays`. Use Windows Node and Chrome for the [browser capture](../../../../scripts/canyon-atlas-reference.mjs). Pass the output directory, Dust Devils checkout, then `--range --chrome` or `--routes` with the matching options followed by `--chrome`. Verify GPU rasterization in the log. Follow with the [minimap metrics](../../../../scripts/canyon-atlas-metrics.py) using `--range` or [route metrics](../../../../scripts/canyon-route-metrics.py) with the matching perimeter and display options. The [thresholds and overlap definitions](../rimrock/maps/README.md#results) are unchanged.
