# Ridge · Canyon minimap and playable layouts

14 December 2026 · [Transfer decisions](../../../dust_devils_transfer.md) · [All ten reviews](../review.html)

**[Compare the minimaps](compare.html)** at their actual size first. Use **Previous renderer** to see how much of a thin road disappeared or brightened on a small display. The source and native images are real captures. The [terrain map](atlas.html#map) and [HUD](atlas.html#hud) have a separate comparison.

## Play it

On Windows open `%LOCALAPPDATA%\Roughshod\canyon-transfer\ridge\Play Wide Canyon.cmd`. On Linux from the repository root run

```sh
./build/ridge/deathward --short-dev --canyon-expedition --seed 879 \
  --overrides build/ridge/presets/879-15-150.json --save "$PWD/build/ridge/wide-review.save"
```

This starts a real eight-floor expedition at its entrance, with 15 sites on the first floor, 150% size and a nominal 20-tile span. Use **Esc** if paused. Follow the tracks, check the top right map on sand and near a cliff, then click it or press **M**. **Esc** returns to the game. [Before](wide-play.png) · [Map at the entrance](wide-map.png) · [After](wide-return.png). The small revealed patch and the three outgoing paths are intentional. The initial expedition leaves undiscovered rooms hidden.

Every layout in the [gallery](compare.html) has a matching seed and [editable experiment](presets). The full public graph on the upper mesa is a controlled comparison state. The play commands keep normal discovery and never reveal hidden mines. Use **Game Tuning → Rooms** to change the layout and save a named experiment. A resume restores its own settings. For a different seed or file use a new save path. The exported review profiles use uncapped rendering. Add `--fps-cap 60` for a capped run.

## What changed

The reference runs Dust Devils' `mapView()` and its CSS from `ffc1a9f` on the same public graph, visit state and recorded trail points. It uses room IDs when hidden sites leave gaps in the public list. This isolates map rendering from differences in which rooms a game generates.

[The native painter](../../../../src/render/CanyonMapInk.hpp) now composites strokes separately, preserves the first encounter order of markers and draws visible mines last. It joins dash segments through bends and weights narrow paths by their projected width and covered length. The previous renderer combined overlapping samples and could interrupt a dash at every bend. The reference projection, stroke widths, dashes and colours are retained. The native antialiasing and shadow filters still differ from the browser. **This is measured agreement within limits. Exact visual parity and human approval remain open.** No new meshes or gameplay rules were needed for this pass.

## Measurements

| Same inputs on both desktops | Outside limits | Mean colour error on ink | Worst colour error on ink | Lowest overlap | Mean crop error |
| --- | ---: | ---: | ---: | ---: | ---: |
| 192 extra crops, previous | 26 | 4.312 | 15.730 | 72.352% | 0.366 |
| 192 extra crops, Ridge | 0 | 3.220 | 5.950 | 90.247% | 0.301 |
| 20 original crops, previous | 0 | 3.127 | 6.726 | 91.852% | 0.407 |
| 20 original crops, Ridge | 0 | 2.684 | 5.382 | 92.560% | 0.360 |

The [comparison](verify.py) counts a pixel as ink if any channel is more than 12 levels from its background. On a 0–255 scale the mean absolute error across the union must stay below 8 and across the full crop below 0.8. The two masks must overlap by more than 90% of their union. The viewport error limit is 0.025 pixels. The Linux and Windows crops were identical across all 212 pairs. Minimum terrain fog overlap was 99.846% rounded. [Summary](summary.txt) · [Linux](linux-map.txt) · [Windows](windows-map.txt) · [Gallery checks](gallery.txt).

* Eight actual Game exports cover 9–15 rooms at 75%, 110%, 111% and 150%. The checks start a new campaign from each export and compare settings, room roles, centres, hidden sites and every trail point. [Profile results](presets.txt)
* Each layout has two discovery states and two backgrounds. Widths 640, 700 and 701 at height 481 and widths 1111, 1409 and 1410 at height 797 cover both ends of CSS sizing. The original cases retain six discovery states and four additional window sizes.
* The [Linux](linux-suite.txt) and [Windows](windows-suite.txt) canyon suites and the ordinary GDS controls on [Linux](linux-gds.txt) and [Windows](windows-gds.txt) passed. The wide run started and resumed in both production executables. [Linux launch](linux-launch.txt) · [Windows launch](windows-launch.txt)

[Seventeen campaigns](replays.tsv) matched across Linux, Windows and the previous recorded results. The checks cover 103 floors, 740 fights, 1,253 visits, 4,050 actor observations and seven alternate input sequences. Both builds [reopened 292 saved moments](restored.txt). Each build generated its own saves. The comparison checks the resulting game state and recorded actions. Three interrupted Linux campaigns were replayed in full before comparison.

## Checks that caught problems

The initial expansion exposed a sparse room index, an old frame immediately after an X11 resize and a stale Windows map object. The test now waits for the requested framebuffer dimensions and checks a corner pixel before capture. The Windows object was rebuilt and the actual crop pixels compared. A [first pass](thin-before.json) still missed the limits on 18 cases. Correcting subpixel coverage brought them inside the existing limits. Changing the shadow blur made some cases worse, so that experiment was discarded.

An unfocused window paused the first live input check. A software display then captured only the HUD over a blank background. The linked gameplay images come from the focused, hardware-rendered Linux game using M and Esc in a separate save. They show input and visibility at the entrance. The controlled discovery checks above cover the larger graph.

## Repeat the comparison

Use the main repository root with the desktop test executable, Python with NumPy and Pillow, and the sibling Dust Devils checkout containing `ffc1a9f`, Three.js and Playwright with Chromium. Choose fresh output directories. Run the same driver with the corresponding Windows executable for a second platform.

```sh
r=build/check-canyon-map
mkdir -p "$r/map" "$r/range-map"
./build/deathward_gds_tests --canyon-atlas "$r/map"
node scripts/canyon-atlas-reference.mjs "$r/map" ../test-isaac
python3 scripts/canyon-atlas-metrics.py "$r/map"
./build/deathward_gds_tests --canyon-map-range "$r/range-map"
node scripts/canyon-atlas-reference.mjs "$r/range-map" ../test-isaac --range
python3 scripts/canyon-atlas-metrics.py "$r/range-map" --range
```

The previous range renderer was built with the same driver and the painter from `e3af3ada`. The original 20 previous captures are in [Switchback](../routes). The verifier requires identical range inputs before comparing versions. With the retained outputs on this machine, run

```sh
python3 docs/reports/dust-devils/minimap/verify.py build/ridge \
  /mnt/c/Users/bohus/AppData/Local/Roughshod/canyon-transfer/ridge build/ridge/previous-map
```
