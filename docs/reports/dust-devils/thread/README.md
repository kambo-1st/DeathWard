# Thread · 15 December

[Compare the map](compare.html) · [Ten-area review](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

On Windows open `E:\Roughshod\canyon-transfer\thread\Play Route.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/thread --short-dev --site route`. Resume with **Esc**, press **M** and select **Bandit Bluff**. Follow the dashes up the stairs and across the bridge, then press **Enter** to travel. From **Outlaw Heights**, preview the return to **Entrance**. Try the steps again after resizing the window.

The [gallery](compare.html) shows the previous build, the new build and the original Dust Devils renderer for each. The 640 × 480 captures exercise a size below the game's usual minimum window of 1024 × 640. Use the gallery for those. The [full screenshot](climb.png) shows an ascent at 1280 × 800 on Windows.

## What changed

Dust Devils at `ffc1a9f` draws the selected route with the SVG `#thread` polyline. The CSS specifies a five-unit pale line with six units on, eleven off, rounded caps and a three-pixel shadow one pixel down. Those values and the original path were already present. The old renderer ended every dash with two whole discs. [The renderer](../../../../src/render/CanyonMap.cpp) now follows the dash direction at both ends, splits the curves at vertical extrema and samples them on the same grid as the stroke. The shadow comes from the resulting coverage. This approximates the browser's curve rasterization. The separate numbered PNG export still uses the canvas stroke.

The shadow lies over the actual terrain, so different sampling of the terrain also changes the measured footprint of the shadow. The [31-width test](landscape.tsv) isolates the source image before colour filters and fog. At 640 pixels the RGB error of a 192 × 130 crop fell from 4.2224 to 0.9111 out of 255 by snapping the image corners and using a half-size texture. Above 793 pixels the full-size texture won in every measurement. The game now snaps the displayed background and averages each 2 × 2 block on a disposable copy below half scale. The full-size survey, marker coordinates, route coordinates, travel controls, quick map, saves, balance settings and exports are unchanged.

## Measurements

[Linux routes](linux-routes.tsv) · [Windows routes](win-routes.tsv)

The browser runs the original SVG and CSS against each corresponding game's survey and public graph. The 159-point ascent, 43-point descent and 102-point return use the same path inputs before and after the change. The projection discrepancy stayed below 0.00008 survey units. The [route test](../../../../scripts/canyon-route-metrics.py) measures the change from selecting a destination, excluding pins and their selection outlines. It counts pixels changing by more than 12 channel levels and divides the intersection by the union. The light-only test counts positive changes. Each trip and size contributes equally to the averages.

| Measure | Linux before | Linux current | Windows before | Windows current |
| --- | ---: | ---: | ---: | ---: |
| Mean line and shadow overlap | 95.00% | 96.82% | 95.03% | 96.86% |
| Mean light stroke overlap | 97.02% | 97.99% | 97.02% | 97.98% |
| Mean colour error out of 255 | 1.562 | 1.244 | 1.564 | 1.243 |
| Lowest line and shadow overlap | 85.92% | 91.26% | 86.13% | 91.48% |

Colour error fell in 14 of 15 views on each platform. Combined overlap rose in 13 Linux and 12 Windows cases. On the [640-pixel return](compare.html#win-return-640) the light stroke alone slipped from 95.78% to 94.61%. On the [1920-pixel descent](compare.html#win-drop-1920) Windows combined overlap fell from 97.49% to 96.99% and mean error rose from 1.435 to 1.465. Linux shows the same direction. Inspect the edges and shadows in both views. The browser and native images still differ.

The five discovery states retained at least 99.815% fog overlap. The largest mean error on the Linux map field fell from 1.624 to 0.720 out of 255. The earlier start, climb and clear fields had slightly lower errors, by up to 0.030. These comparisons include moving water and filtered scenery. See the [previous Linux measurements](boardwalk-atlas.txt), [Linux atlas](linux-atlas.txt), [Windows atlas](win-atlas.txt), 86 markers per desktop on [Linux](linux-markers.tsv) and [Windows](win-markers.tsv), and the [Linux](linux-panels.tsv) and [Windows](win-panels.tsv) controls.

## Checks and limits

[Linux](linux.txt) and [Windows](win.txt) each passed the 13 selected canyon tests, 30 fire contact checks, five saved preview reloads and 13 private launches. Four normal-damage campaigns replayed 24 floors and 171 fights per platform. The recorded enemy and exit rows for seeds 38, 42 and 81 matched Boardwalk. Fire contact still cost the player one half-heart and the spider 10 HP. Spent fireplaces caused zero damage. The prior playable, saves and presets remain in place.

A separate [3840 × 2160 check](high-resolution.txt) exercised the high-resolution cap subdivision. It ran the extracted native stroke and shadow code against the original SVG on transparent backgrounds with the same three paths. The sum of absolute alpha differences divided by the sum of browser alpha was between 0.526% and 0.546%. Individual edge pixels differed by up to 64 alpha levels. This isolated diagnostic omits rendering the game window and terrain at 4K.

The [gallery and playtest checks](review.txt) covered both repository and Windows copies at 1290 and 390 pixels. Each size checked three image pairs on all 30 platform and route combinations, plus all ten playtest scenes and exportable notes. The first gallery run timed out on a second same-tab link. Handling changes to the URL fragment fixed that case. Human approval is open.

## Reproduce

Use four fresh capture directories under the same root. Use `before` and `previous` for the Linux and Windows builds of `034b3607`, then `linux` and `win` for the new builds. Run the following for each, supplying the actual path and desktop executable. On Windows use the native test executable with Windows output paths. The browser and Python checks can run on Linux against both platforms' files.

```sh
report=docs/reports/dust-devils/thread
build/deathward_gds_tests --canyon-routes "$out/routes"
node scripts/canyon-atlas-reference.mjs "$out/routes" ../test-isaac --routes
python3 scripts/canyon-route-metrics.py "$out/routes"
build/deathward_gds_tests --canyon-atlas "$out/atlas"
node scripts/canyon-atlas-reference.mjs "$out/atlas" ../test-isaac
python3 scripts/canyon-atlas-metrics.py "$out/atlas"
python3 scripts/canyon-marker-metrics.py "$out" --panels "$out/panels.tsv"
```

With all four route captures ready, run `python3 "$report/verify.py" "$root"`. Add `--publish` to replace the tables and the lossless crop strips. The verifier checks the geometry, source metadata and exact decoded crop bytes. The browser sizing test uses `node "$report/landscape.mjs" "$root/before/routes" ../test-isaac` and `python3 "$report/landscape.py" "$root/before/routes"`. It uses the original HTML and CSS with the other visual layers hidden for that test.
