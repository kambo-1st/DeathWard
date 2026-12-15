# Stencil · Full-map route previews

[Compare the 30 paired views](compare.html) · [Canyon playtest](../review.html) · [Transfer decisions](../../../dust_devils_transfer.md)

## Play

On Windows open `E:\Roughshod\canyon-transfer\stencil\Play Route.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/stencil --short-dev --site route`. Resume with Esc, press M and select Bandit Bluff. Look for pale dashes on the stairs and trestle. Press Enter to walk. From Outlaw Heights, preview the return to Entrance. The 640 × 480 sample is below the usual minimum window size, so use the comparison for that view.

## What changed

Dust Devils at `ffc1a9f` draws a polyline in a 1586 × 992 SVG. The source in `index.html` sets the map width to the lesser of 100 viewport width units and 159.88 viewport height units. The [native renderer](../../../../src/render/CanyonMap.cpp) keeps the resulting fractional inset after sizing the box. It uses the original five-unit pale line, six units on and eleven off, rounded ends, 3 px shadow and 1 px downward offset.

The browser draws into fractional pixels. Roughshod previously rounded each edge to one of eight horizontal samples in each pixel row. It now measures the horizontal length of the stroke inside each pixel on eight subrows and combines overlapping segments before applying the shadow. Short curves keep their control points until subdivision. Other curves align them to quarter pixels. Those are native rasterization choices. They still differ from the browser. The canvas path used by numbered PNG exports, the terrain photograph, map clicks, discovery and travel rules retain their existing code.

## Standard views

[Linux table](linux-routes.tsv) · [Windows table](win-routes.tsv)

The two builds are **Current** at `80f285a8` and **Stencil**. Each pair uses the same room graph, camera, selected route, discovery state and backing terrain. The source runs its actual SVG, CSS and map functions with that data. The test compares the pixel change when a route is selected, excluding the outlines of the pins. It counts a pixel when any channel changes by more than 12 out of 255. Overlap is the intersection divided by the union. The light-only check counts positive changes. All 15 trips and sizes have equal weight per desktop.

| Measure | Linux previous | Linux new | Windows previous | Windows new |
| --- | ---: | ---: | ---: | ---: |
| Mean RGB error out of 255 | 1.2313 | 0.9728 | 1.2310 | 0.9725 |
| Mean line and shadow overlap | 96.84% | 97.17% | 96.86% | 97.19% |
| Mean light stroke overlap | 97.98% | 98.59% | 97.98% | 98.59% |
| Lowest line and shadow overlap | 91.26% | 92.79% | 91.48% | 93.02% |

Colour error fell in all 30 comparisons. On the [640-pixel return](compare.html#win-return-640), light stroke overlap rose from 94.61% to 97.58% on both platforms. On the [1920-pixel descent](compare.html#win-drop-1920), combined overlap rose from 96.99% to 97.55%. The first native trial reversed the aspect ratio in the height calculation. All 15 colour errors rose and that version was discarded.

Three of the 15 cases on each desktop lost combined overlap. Inspect the [640-pixel descent](compare.html#win-drop-640), [1280-pixel return](compare.html#win-return-1280) and [1368-pixel climb](compare.html#win-climb-1368). The 640-pixel descent had perfect light-only overlap before the change and now reaches 97.67%. The [1024-pixel descent](compare.html#win-drop-1024) has the largest remaining colour error. Exact rendering parity and visual approval remain open.

The light stroke also lost a smaller amount on the 1368-pixel climb, from 98.48% to 98.37%. The strict per-view `--baseline` test in the route measurement script would reject these results because it requires every combined overlap to increase. That constraint remains unchanged.

## Five additional display sizes

[Linux](linux-displays.tsv) · [Windows](win-displays.tsv) · [Linux control](previous-linux-displays.tsv)

The additional set uses 1280 × 720, 1366 × 768, 1440 × 900, 2560 × 1440 and 3840 × 2160. The first Windows attempt stopped at the four-corner back-buffer check when resizing to 2560 × 1440. Setting the hidden test window's maximum tracking dimensions explicitly allowed both larger sizes. The game window retains its normal behaviour. The first Linux build of the extended test was interrupted. The rebuilt test and final repeat produced identical measurements.

| Measure | Linux control | Linux release | Windows release |
| --- | ---: | ---: | ---: |
| Mean RGB error out of 255 | 1.0300 | 0.8209 | 0.8208 |
| Mean line and shadow overlap | 98.34% | 98.64% | 98.64% |
| Mean light stroke overlap | 98.41% | 99.04% | 99.04% |

The Linux control links the previous map renderer from `80f285a8` with the extended test. The additional sizes were evaluated after selecting the new renderer. All 15 Linux colour errors fell. The 720p descent and the 4K climb and return lost combined overlap. Windows has no previous control at these extra sizes. Each release passed the real route selection, deselection, travel, reveal, close and input checks at every size. These captures test the renderer in a hidden window. Physical 4K monitor appearance and performance remain unverified.

## Gameplay checks

[Windows](win.txt) · [Linux](linux.txt) · [Offline review](review.txt)

Both systems passed 22 selected suites and the exhibition regression. Four campaign runs per platform covered 24 floors and 171 fights. For seeds 42, 38 and 81 the recorded body and exit lines matched Current exactly. Seed 2 passed a separate six-floor replay. Both river types and the lit and spent fire checks passed. The snapshot schema still has 236 records and 2,457 fields. All 22 Windows launchers opened, including two options in Play Layout. Linux passed 19 launches. Both versions of the review page passed the ten-step check and each comparison page loaded all 90 pair choices at desktop and narrow widths. The first gallery check encountered a missing report link before this page existed. The rerun passed.

The [Linux map and HUD measurements](linux-atlas.txt) and [Windows results](win-atlas.txt) accompany [Linux pins](linux-markers.tsv), [Windows pins](win-markers.tsv), [Linux controls](linux-panels.tsv) and [Windows controls](win-panels.tsv). These remain separate from the route masks. Readability and the appearance of the route, characters and river joins still require review.

## Reproduce

Run `python3 docs/reports/dust-devils/stencil/check.py` to validate the saved tables and list losses. For new captures, use the built game test target with the normal assets and the pinned Dust Devils repository. Choose a fresh output directory for each set because the two 1280-wide viewports have different heights.

```sh
build/deathward_gds_tests --canyon-routes "$out/routes"
node scripts/canyon-atlas-reference.mjs "$out/routes" ../test-isaac --routes
python3 scripts/canyon-route-metrics.py "$out/routes"

build/deathward_gds_tests --canyon-routes "$out/displays" --displays
node scripts/canyon-atlas-reference.mjs "$out/displays" ../test-isaac --routes --displays
python3 scripts/canyon-route-metrics.py "$out/displays" --displays

build/deathward_gds_tests --canyon-atlas "$out/atlas"
node scripts/canyon-atlas-reference.mjs "$out/atlas" ../test-isaac
```

For the standard paired comparison, place each set of `routes` files under `$root/before/linux`, `$root/before/win`, `$root/linux` and `$root/win`. Run `python3 docs/reports/dust-devils/thread/verify.py "$root" --paired`. To produce updated tables and lossless crops, add `--publish --output "$new_directory"` with an existing empty destination. The verifier checks the route and reference inputs and compares the lossless files with the original pixels.
