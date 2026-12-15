# Tracer · 15 December

[Playtest](../review.html) · [Compare the quick map](compare.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

Open `E:\Roughshod\canyon-transfer\tracer\Review.html` for the ten Windows screenshots, matching launcher names and exportable review notes. The [repository review](../review.html) also links to the earlier comparisons and identifies the build behind each picture.

**Play Canyon.cmd** starts the expedition. **Play Route.cmd** opens a private copy after six clears. Resume with **Esc**, press **M**, select **Bandit Bluff** and press **Enter**. Watch the little gold dashes near the stair fork and on the way back to **Entrance**. Try **Play Boundary.cmd** and **Play River.cmd** for the two river types. **Play Camp.cmd** and **Play Fireplaces.cmd** start near fire.

On Linux use `python3 scripts/canyon-review.py --root build/tracer --short-dev --site route`. The corresponding river and fire sites are `inlet`, `ford`, `camp` and `fires`. Earlier saves belong with their earlier builds.

## Quick map

Dust Devils at `ffc1a9f` draws a continuous SVG polyline in `main.js` with a width of 2.5, dashes of length 3, gaps of 2 and flat ends. Roughshod previously rounded each segment and filled the corner separately. [The renderer](../../../../src/render/CanyonMapInk.hpp) now joins the two outside edges at a shared point before rounding. Very tight bends use the SVG bevel fallback beyond four stroke radii. The inner edges stay in place to avoid inverting a short dash.

[All 404 pairs](pairs.tsv) · [Results](results.txt) · [Five gameplay views](gameplay.tsv) · [Verification script](verify.py)

| Measure | Spur | Tracer |
| --- | ---: | ---: |
| Mean absolute colour error on the map out of 255 | 1.222 | 1.149 |
| Largest case mean | 2.823 | 2.766 |
| Lowest overlap | 94.118% | 94.353% |
| Mean error across the crop | 0.130 | 0.125 |
| Largest individual channel difference | 55 | 64 |

The [browser runner](../../../../scripts/canyon-atlas-reference.mjs) executes the original SVG and CSS against each native public graph. The 404 cases span 9–15 rooms, dark and sand backgrounds, discovery states and sizes around the CSS width limits. We count a pixel if any channel differs from the background by more than 12. Overlap divides the intersection of the two drawings by their union. The mean map error uses that union. The two desktops produced identical controlled crops and matching references.

Colour error fell in 365 cases, tied in 30 and rose in nine. The largest increase was 0.037 on seed 72 at width 701. Overlap increased in 188, tied in 112 and fell in 104. The largest loss was 0.398 percentage points on seed 879 at width 968. All five Linux gameplay comparisons had lower mean error with two small overlap losses. The remaining differences include edge shading and shadow coverage. Visual acceptance is open.

## Full map

The five Linux discovery masks were byte-identical to the control. Against the browser the minimum fog overlap was 99.815% on both desktops. The [twenty Linux frame comparisons](maps.tsv) exclude the live FPS display. The survey includes [moving water](../../../../src/render/CanyonWater.cpp). The largest channel difference between builds was five levels. The full-map route still shows differences at small sizes. At 640 pixels the return stroke including its shadow overlapped the reference by 85.924% on Linux and 86.135% on Windows.

| Desktop | Discovery and board | 15 routes | 86 pins | Controls |
| --- | --- | --- | --- | --- |
| Linux | [Measurements](linux-atlas.txt) | [Trails](linux-routes.tsv) | [Markers](linux-markers.tsv) | [Panels](linux-panels.tsv) |
| Windows | [Measurements](win-atlas.txt) | [Trails](win-routes.tsv) | [Markers](win-markers.tsv) | [Panels](win-panels.tsv) |

## Checks

[Linux](linux.txt) and [Windows](win.txt) each passed the 13 selected tests and 13 launcher checks. Four campaign replays per desktop covered 24 floors and 171 fights. For seeds 42, 38 and 81 the recorded enemy and floor-exit rows matched [Spur](../spur/README.md). Seed 2 ran in the six-floor test. Each desktop also checked 30 individual fire contacts including lit and extinguished fireplaces and the campfire. The player lost a half-heart on campfire contact and the spider lost 10 HP.

[Review checks](review.txt) covered ten commands, screenshot loading, exported notes and eight comparisons at 1290 and 390 pixels. The initial narrow gallery overflowed. Constraining the selector and images fixed the repeat check.

## Reproduction

Use separate capture roots named `control`, `linux` and `win`. For the Linux control build use `269ce316` for both translation units that include the ink header, `tests/gds_tests.cpp` and `src/render/CanyonMap.cpp`. The first diagnostic replaced only one object. We discarded it after discovering that the linked test still used the new drawing code. The replacement verified the header in both dependency files.

Run the four GDS test modes `--canyon-map-range`, `--canyon-map-snap`, `--canyon-atlas` and `--canyon-routes`, each followed by its corresponding output folder under that root. Use folder names `map-range`, `map-snap`, `atlas` and `routes`. Follow the [browser procedure](../ink/README.md#checks) on both desktop captures and the control atlas. Run `python3 docs/reports/dust-devils/tracer/verify.py CAPTURE_ROOT` to check the three sets. Add `--publish` to refresh the tables and the eight unmodified PNG triplets.
