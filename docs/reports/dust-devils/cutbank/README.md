# Cutbank · Trail precision on generated floors

[Compare the seed 879 plateau and entrance](compare.html) · [Review all ten areas](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

Open `E:\Roughshod\canyon-transfer\cutbank\Play Cutbank.cmd` on Windows. On Linux run `python3 scripts/canyon-review.py --root build/cutbank --layout 879-15-150 --river off`. Press Esc. This starts a private game on the largest dry test floor, with seed 879, 15 rooms, 150% size and both nominal half-spans at ten tiles. Pause to edit the room settings in Game Tuning and save an experiment. The dry setting applies only to this launch.

Use **Play Canyon.cmd** for the campaign. **Play Perch.cmd** starts on the cleared seed 424 plateau. **Play River.cmd**, **Play Boundary.cmd**, **Play Camp.cmd** and **Play Fireplaces.cmd** resume their own checkpoints. Leave old saves with their matching builds. Strata remains in its own folder.

## What changed

Eight generated floor comparisons in [Strata](../strata/README.md#open-trail-precision-check) exceeded 0.00005 world units when using the original precision of the trail samples. A rounded point used for movement had also been used to shape the surrounding cliffs.

The [terrain builder](../../../../src/world/CanyonJunction.cpp) now carries the double precision coordinates of each ordinary trail clearing through to the basin field. It rounds only the positions supplied to the gameplay path and gates. The same calculation serves both the two-room passage and full floors. The [reference script](../../../../scripts/canyon-survey-reference.mjs) now uses the original trail coordinate precision by default. It runs the Dust Devils field and basin code at `ffc1a9f` on the fitted Roughshod survey.

| Measurement | Strata with original trail precision | Cutbank |
| --- | ---: | ---: |
| Surveys exceeding the existing distance limit | 8 | 0 |
| Seed 879 at 150%, maximum distance | 0.00025474 | 0 |
| Largest distance over 23 surveys | 0.00025474 | 0.00000270 |
| Displaced wall vertex entries out of 94,932 | 0 | 0 |

[Windows captures](win-cliffs.md) and [Linux captures](linux-cliffs.md) each cover 42 dry views. Silhouette overlap is at least 99.991329%. Maximum mean absolute channel error inside the rock surface is 0.368 on Windows and 0.432 on Linux, on a 0–255 scale. The [earlier wall gallery](../strata/compare.html) retains the original before and after comparisons.

## Gameplay checks

[Windows](win.txt) and [Linux](linux.txt) each passed the final selection of 23 suites, actual visitor and editor checks, archive tests and 17 launch checks including the [new seed 879 start](checks.txt). The five recorded and replayed campaigns covered 32 floors, 229 fights and 388 public room visits on each desktop. Their actor and exit records match Strata exactly. The 150 measured entry records and eight resumed fight outcomes also match. Neither river type changed its rules. The 16 boundary and 20 interior crossing checks passed, as did 14 lit and 14 spent fireplace approaches.

The first Linux actor test failed on a single changed pixel. The complete rerun passed the original zero-pixel threshold. A separate diagnostic repeated 40 renders on the Linux D3D12 backend. The pixel at (1081, 480) lies on yellow foliage. Its green channel shifted from 175 to 176 in an unchanged ready pose and again during windup. This reproduces the variation without enabling any guide. The [raw observations](checks.txt) include both the failure and the control draws. The intermittent variation remains open. The game and threshold were unchanged for the rerun.

## What remains

The stricter comparison fails on both platforms. **12 of 23** vertex sets match exactly. Eleven generated basin surfaces differ by up to 0.00000270 world units on seed 42 at 110%. The exact wall test passes on all 19 elevated layouts. The cap still uses extra perimeter splits. Exact geometry of the whole basin, pixel identity and visual acceptance of the game remain open.

Review character visibility, stairs and bridges in motion, both river joins, the full and quick maps, HUD legibility and the last three floors. **Review.html** in the Windows folder keeps notes for each decision and exports them together. The human review remains separate from the automated results.

## Reproduce

Use the [Strata prerequisites](../strata/README.md#repeat-the-dry-checks) and a fresh output directory. The default comparison uses the unrounded trail coordinates. The last command deliberately reports the remaining differences and exits with status 1.

```sh
out=/mnt/e/Roughshod/canyon-transfer/checks/my-cutbank-comparison
build/deathward_gds_tests --cliff-floor-audit "$out"
node scripts/canyon-cliff-reference.mjs "$out" ../test-isaac
python3 scripts/canyon-cliff-metrics.py "$out" --walls
python3 scripts/canyon-cliff-metrics.py "$out" --exact
```
