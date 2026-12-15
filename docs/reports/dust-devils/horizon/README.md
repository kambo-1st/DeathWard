# Horizon · 15 December

[Compare the map edges](compare.html) · [Review all ten decisions](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play the rebuilt scenes

Open `E:\Roughshod\canyon-transfer\horizon`. Each launcher opens the rebuilt Windows game at `cmake\Release\deathward.exe` with its own copy of the starting save. Press **Esc** to play. The [four launch checks](four.txt) cover real window creation, private saves, clean exits and unchanged originals. The earlier Waterline folders remain available.

| Windows | Linux site | In the game |
| --- | --- | --- |
| Play Boundary.cmd | `inlet` | Near the waterfall, press **M** and follow both ends of the bridge. |
| Play River.cmd | `ford` | Cross by the wagon and check the map on either bank. |
| Play Camp.cmd | `camp` | Walk into the entrance fire. A hit costs half a heart. |
| Play Fireplaces.cmd | `fires` | Try a lit fireplace and then an extinguished one after the cooldown. |

On Linux run `python3 scripts/canyon-review.py --root build/horizon --short-dev --site inlet` and substitute the desired site.

## What changed on the full map

Waterline lost some blur near the edge of the survey. The renderer now carries both intermediate filter passes past the boundary. Horizontal trail edges use quarter-row coverage measured at [65 offsets](coverage.tsv) in the original browser renderer. The map uses the photograph's alpha before drawing the glow and sizes the background grid to the fitted viewport. Changing either window dimension refreshes the map.

Each browser comparison runs Dust Devils' `atlas.js` at `ffc1a9f` with the same Roughshod survey, photograph and extra local bridge strokes. The test compares the visible area at half opacity using intersection over union. The existing thresholds apply to every image individually, above 99.7% overlap and below 0.03 mean absolute alpha error on a 0–255 scale.

| Discovery | [Waterline](../waterline/linux-maps.tsv) | [Horizon Linux](linux-maps.tsv) and [Windows](win-maps.tsv) | Peak alpha difference after compositing |
| --- | ---: | ---: | ---: |
| [West end](compare.html#west) | 99.774% | 99.871% | 2 |
| [Wide floor](compare.html#wide) | 99.718% | 99.798% | 4 |
| [East end near the key](compare.html#key) | 99.445% | 99.827% | 2 |
| [Interior bend](compare.html#bend) | 99.791% | 99.791% | 2 |

The raw mask differs by up to 34 alpha units where the browser has already applied the translucent photo. After the same composition, the maximum difference is four. Developer reveal restored the prior view outside the running FPS counter. The [Linux](linux-atlas.txt) and [Windows](win-atlas.txt) surveys found no clipped, hidden, prematurely revealed or covered spans in 36 cases each.

The [grid comparison](grid.tsv) samples the same empty strip of the map on Linux at five sizes. At 640 × 480, mean RGB error fell from 0.945 to 0.485 and the count of pixels with error over three fell from 2,571 to zero. All five strip means improved. The [earlier and current terrain captures](terrain.txt) have identical layout metadata. Water reflections vary with capture time, with differences up to five channel levels.

## Verification and limits

* [Before and after](controls.txt) and [browser measurements](reference.txt) cover the five original discovery states and 404 quick-map comparisons per platform. The quick-map measurements stayed identical. The original fog minimum remains 99.815%. Mean raw alpha error for the cleared state rose from 0.013776 to 0.013784. On Windows, map-field error increased by about 0.002 in the half and all states.
* The lowest quick-map overlap remains 94.118%. The 640-pixel return route with shadow measures 85.924%. Curves, antialiasing, shadows, labels and fitted panels still differ. The measurements do not establish pixel identity. Visual approval remains open.
* [Windows](win.txt) and [Linux](linux.txt) passed 21 canyon tests each, eleven saved starts and two layouts. Campaign replays for seeds 42, 38 and 81 matched the Waterline exit and combat summaries. The entrance fire and all seven lit fireplaces removed one player half-heart and ten enemy HP in the contact tests. Spent fireplaces caused no damage. Combat values and saves retain their existing formats.
* The first Windows build wrapper exited early. After its build finished, an extra incremental link encountered LNK1104 because the travel test was running. All three projects linked successfully in an isolated output directory. [Comparison](link-check.txt) found only the two copies of each linker timestamp differed. The staged executable matches the tested build. Defender reported no detections for the three current files.
* The review page and comparison viewer passed 20 steps, two note exports and 54 image comparisons at desktop and mobile widths.

## Repeat the river comparisons

From the repository root with the game and test targets built, the local Dust Devils checkout, Playwright, Pillow and NumPy installed, run the following.

```sh
out=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/map-edge.XXXXXXXX)
build/deathward_canyon_travel_tests --river-atlas
build/deathward_gds_tests --canyon-bank-map "$out/river"
node scripts/canyon-atlas-reference.mjs "$out/river" ../test-isaac --rivers
python3 scripts/canyon-atlas-metrics.py "$out/river" --rivers
python3 docs/reports/dust-devils/waterline/verify.py "$out/river"
node docs/reports/dust-devils/horizon/coverage.mjs ../test-isaac
```

[Grid measurements](compare.py) take the earlier and current `--canyon-routes` capture directories. The current directory also needs the browser reference produced with `--routes`.
