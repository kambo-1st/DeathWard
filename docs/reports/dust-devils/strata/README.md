# Strata · Correcting missing and extra plateau wall columns

[Compare the three failures](compare.html) · [See the playable plateau](perch.png) · [Review all ten decisions](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

On Windows open `E:\Roughshod\canyon-transfer\strata\Play Perch.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/strata --site perch`. Press Esc, walk towards the torches and turn the camera to see the edge from above and below. This checkpoint deliberately clears room 10 of 14 on a dry seed 424 floor at 110% scale. It opens a private copy.

**Play Canyon.cmd** starts or resumes the regular seed 42 expedition. **Play River.cmd**, **Play Boundary.cmd**, **Play Fireplaces.cmd** and **Play Camp.cmd** use the same executable. Keep earlier saves with their original builds. The executable checks the archive's build identity. The previous Gauntlet review is still available.

## What changed

The earlier 36 camera views missed three failures. The Dust Devils rim is a sequence of double precision points. Its wall uses `ceil(length / 1.45)` columns for each edge. Storing the points as floats before that calculation changed which side of an integer a few edge lengths landed on. The extra or missing column also changed the random draws for the remaining columns.

The [formation generator](../../../../src/world/CanyonFormations.hpp) now keeps the full rim and height. The [wall builder](../../../../src/world/CanyonCrossing.cpp) rounds local coordinates at the same stage as Three's Float32BufferAttribute and then applies the group transform. This changes neither the requested room size nor the player's controls. The existing cap subdivides its perimeter to share each edge with the wall.

| Seed | Scale | Old → correct columns | Largest previous position error | Old Linux silhouette differences | Strata Linux / Windows |
| --- | ---: | ---: | ---: | ---: | ---: |
| 424 | 110% | 191 → 192 | 0.72500256 | 1,014 | 13 / 13 |
| 39216 | 111% | 196 → 195 | 0.72500031 | 552 | 14 / 14 |
| 49314 | 75% | 194 → 193 | 0.87000275 | 411 | 17 / 17 |

The old captures used the Linux Gauntlet core at `cb795711` with the new test cases. The counts cover four plateaus per floor. The [gallery verifier](verify.py) checks identical room and camera inputs, source images, source masks and wall arrays. It compares all 1,024,000 silhouette pixels in each pair and verifies lossless image export.

A first repair still displaced 570 entries in six Windows layouts. Substituting a simple axis swap also missed 384 entries on the rotated sections. The two coefficients in Three's quarter turn are 2⁻⁵² and 1. Using those values avoids a platform-dependent trigonometry result. The [diagnostics](checks.txt) retain the failed comparisons.

## What the tests establish

- The [Linux](linux-cliffs.md) and [Windows](win-cliffs.md) comparisons each cover 42 dry camera views on 23 fitted layouts. All 94,932 ordered wall vertex entries match in the 19 elevated layouts, including the bases of 2,637 columns. Both runs checked 56 plateau joins. The separate cap triangulation and the sand clipping still differ.
- Minimum silhouette overlap was 99.991329% on each desktop. Maximum mean absolute channel error on the inner rock surface was 0.432 on Linux and 0.368 on Windows on a 0–255 scale. The colour metric excludes three pixels at the sand boundary. Shadows, colour and some silhouette pixels remain different.
- The [source sweep](checks.txt) compares height, lateral offset and 5,340,267 rim points on 300,015 formations with `trail.js` at `ffc1a9f`. It covers seeds 0 through 59,999 and three high unsigned values. Only the 23 measured layouts were rendered for the dry comparison.
- A first Linux suite run changed one pixel on frame 10 of the helper-off boar check. Both isolated repeats and the final full selection passed with the original zero-pixel threshold. The cause of the one-pixel difference remains unresolved.
- The [Linux](linux.txt) and [Windows](win.txt) runs cover 23 selected suites, actual visitor and editor checks, archive tests and five recorded and replayed campaigns per desktop. The 32 floors include 229 fights and 388 public room visits. The separate [entry comparison](../gauntlet/verify.py) matched 150 entries and eight resumed clears across the two systems. The [two river crossings](../current/compare.html), ground, fireplace damage and presentation choices retain their existing rules.

## Open trail precision check

A second run kept the ordinary trail samples in the precision used by Dust Devils’ `trail.js` before the field is sampled. This changes only the comparison input. The [Linux](linux-source-trails.md) and [Windows](win-source-trails.md) runs each failed the existing 0.00005 world unit limit in eight generated basin surveys. The worst distance was 0.00025474 at 150% on seed 879. All ordered plateau walls and all 42 screenshot thresholds still passed.

In the isolated two-room cases, Linux matched the unrounded trail and Windows matched the float trail. The largest displacement between the two was 0.00000384. Carry both coordinates in double precision into the terrain field. Keep native navigation and gate coordinates separate. Recheck the two river types, dry geometry and campaign outcomes.

## Repeat the dry checks

Build `deathward_gds_tests` and `canyon_formation_samples` in the same configuration as the game. Use a fresh directory for each run. The scripts need the local Dust Devils Git object, its Three and Playwright installation, Chromium, NumPy, Pillow and SciPy.

```sh
out=/mnt/e/Roughshod/canyon-transfer/checks/my-strata-comparison
build/deathward_gds_tests --cliff-floor-audit "$out"
node scripts/canyon-cliff-reference.mjs "$out" ../test-isaac --fitted-trails
python3 scripts/canyon-cliff-metrics.py "$out" --walls
node scripts/canyon-formation-reference.mjs build/canyon_formation_samples ../test-isaac --sweep
```

The [reference adapter](../../../../scripts/canyon-survey-reference.mjs) fits the original survey to Roughshod’s room dimensions and route graph. The [capture script](../../../../scripts/canyon-cliff-reference.mjs) executes the original basin and mesa functions and replays the camera, lighting and cosmetic seeds. The historical Strata comparison uses fitted trail samples. Cutbank makes the unrounded trail coordinates the default. Use `--fitted-trails` with the Strata executable for the first check. Omit that option in a separate capture directory for the original failure case.

These checks do not establish visual approval of the complete game. The playable scene includes Roughshod props, player and ground. The terrain-only comparisons isolate the sandstone.
