# Umber · Route edges and shadows

Open [the comparison](compare.html) or run `E:\Roughshod\canyon-transfer\umber\Play Northwest.cmd`. Press Esc, then M. Select the pin below the boss. Press Enter to walk to it, then choose the boss room to return. On Linux use `python3 scripts/canyon-review.py --root build/umber --site northwest --short-dev`.

This changes the rounded ends and edges of the cream dashes on the full map. The original dash pattern, width, colour, blur and gradient stay in place. The quick map, map export, selection, walking and combat are unchanged.

## Comparison with Dust Devils

[All routes](routes.tsv) · [Light and shadow samples](shadows.tsv) · [Previous build](../mesquite/README.md)

Each row below averages the per-view results across both desktops and ten window sizes from 640 × 480 to 3840 × 2160. The shaded region is a subset of the northwest road. RGB error is the average absolute difference in the colour change when selecting a route, on a scale of 0 to 255. Overlap is the intersection divided by the union of pixels that changed by more than 12 in at least one channel. Measurements exclude the pins and selection rings. The gallery shows the full crops with pins.

| Group | Views | RGB error before → after | Stroke and shadow overlap | Light stroke overlap |
| --- | ---: | ---: | ---: | ---: |
| Northwest | 60 | 1.065 → 0.935 | 96.31% → 96.80% | 98.62% → 98.99% |
| Shaded northwest | 60 | 1.162 → 1.028 | 94.92% → 95.47% | 98.51% → 98.95% |
| Center | 60 | 0.897 → 0.734 | 97.91% → 98.28% | 98.82% → 99.25% |
| All full routes | 120 | 0.981 → 0.834 | 97.11% → 97.54% | 98.72% → 99.12% |

**Remaining differences.** Colour error fell in 114 full views. The six increases were the 1280 × 800 trip from the boss, the 1920 × 1080 trip to the boss and the 1920 × 1080 climb on each desktop. The largest increase was 0.0157. Combined overlap improved in 110 views and fell in ten, by at most 0.269 percentage points. The weakest case is still [the outward trip at 640 × 480](compare.html#win-outbound-640x480), with 86.03% overlap overall and 80.74% in the shaded region. At widths of at least 1280, combined overlap across the 96 full views was at least 95.91%. The light stroke now matches the descent mask at 640 × 480 on both platforms. On the central return at that size, overlap with shadow fell to 92.60% on Linux and 92.83% on Windows.

On just the shaded northwest pixels made lighter by Dust Devils, mean error fell from 2.163 to 1.845. On original shadow pixels it fell from 0.568 to 0.548. The former improved in 56 views and the latter in 37. The route and shadow are still distinguishable from the reference. The map without a selection matched Mesquite in all 120 captures outside the live frame counter. All eight terrain images and all route inputs matched.

## How to reproduce

Use the [Inkwell capture procedure](../inkwell/README.md#reproduce-the-northwest-comparisons) with Mesquite (`21197fdb`) as the baseline. The source checks render the actual SVG from Dust Devils `ffc1a9f` over the matching terrain and camera. Our renderer uses the same SVG dimensions, dash lengths and stroke radius. For the native quadratic approximation we used the subpixel conventions in [Skia’s analytic edge rasterizer](https://raw.githubusercontent.com/google/skia/bfb86041879c5552e8a138f7d703bde059e2f3a3/src/core/SkAnalyticEdge.cpp) at the [Chromium dependency revision](https://raw.githubusercontent.com/chromium/chromium/160.0.8195.19/DEPS). The upper endpoint sets the scan row. Intermediate heights keep the original curve increments. Edge slopes use 1/64 pixel horizontal displacements. The native renderer still integrates horizontal spans on eight subrows.

With the matching `before` and `after` trees, run the following from the repository root.

```sh
python3 docs/reports/dust-devils/inkwell/compare.py --umber "$out"
```

The offline viewer uses the canvas difference operation and increases brightness sixfold on the two outer panels. Black indicates an exact match. An initial version tried to read pixels back from local files, which the browser blocked. The corrected viewer passed both desktop and narrow window checks with local-file protections enabled.

For the fixed pixel table, run `scripts/canyon-route-metrics.py` with `--perimeter --shaded --components` for each build. Use `--reference` with the corresponding Mesquite directory. Add `--displays` for the extra set. A light pixel has a source channel increase above 12. A shadow pixel has at least one source channel decrease above 12 and no channel increase. Join the two tables by platform, view and height. Both builds use the same source masks.

## Gameplay checks

[Windows](win.txt) · [Linux](linux.txt)

Each build passed the 26 canyon suites, six save checks, editor and visitor checks, and 24 launches with private copies. All eleven selected checkpoints reopened. The five normal-damage campaigns on each platform covered 32 floors, 229 fights and 388 public room visits. Recorded actors, exits, 150 entry measurements and eight resumed fight outcomes matched Mesquite. The checks include 16 boundary crossings, 20 interior crossings and 14 approaches each to burning and spent fireplaces. In the first fireplace sample, a lit fire took the player from six to five half-hearts and the spider from 20.8 to 10.8 HP. The same contacts at a spent fire left both unchanged.

The browser checks covered the ten review steps, command paths, file links, exported notes and all 60 comparison choices at widths of 1290 and 390. The wrapper for the offline viewer exited with status 143 after it logged both viewport passes. Direct checks of the files and a separate run of the offline viewer confirmed the result.

Both builds passed the additional geometry and plant tests, bringing the selected total to 28 per desktop. The 96-layout plant checks covered 13,103 four-rock groups, 9,640 ground shrubs and 9,623 extra shrubs. The verified build hashes are in the platform logs. The previous Mesquite executables still match their recorded hashes.
