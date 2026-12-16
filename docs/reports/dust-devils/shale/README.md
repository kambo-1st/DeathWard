# Shale · Stair and chute approaches

[Compare seed 42](compare.html) · [Review all ten areas](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

Open `E:\Roughshod\canyon-transfer\shale\Play Canyon.cmd` on Windows for the campaign. **Play Junction.cmd** starts a private dry run on seed 42 with nine rooms at 110%. On Linux use `python3 scripts/canyon-review.py --root build/shale --layout 42-9-110 --river off`. Press Esc to resume. The river selection applies only to this launch. Game Tuning still edits and exports room settings.

**Play Perch.cmd** starts on a cleared plateau, ready for a walk down the stairs. **Play Cutbank.cmd** opens the 15-room dry layout at 150%. Use **Play River.cmd** and **Play Boundary.cmd** for the two Roughshod river types. **Play Camp.cmd** and **Play Fireplaces.cmd** resume separate checkpoints. Keep old saves with their matching builds.

## What changed

The [previous build](../cutbank/README.md) rounded the road coordinates before selecting the junction at the foot of a stair or chute. The [terrain builder](../../../../src/world/CanyonJunction.cpp) now uses the original road samples and the twelve interpolated clearings from Dust Devils’ `buildCrossing` in `trail.js` at `ffc1a9f`. It rounds the coordinates when supplying the movement path. Hidden mines still leave no public trail.

On the same surveys and cameras, the [earlier Linux build](change.tsv) reproduced all eleven differences. The largest was 0.00000270 world units on seed 42 at 110%. **All 23 dry surveys now match every positive-height vertex position in both directions**, with zero tolerance on [Windows](win-cliffs.md) and [Linux](linux-cliffs.md). Both builds matched the 94,932 wall entries in their original order.

Across 42 matched cameras on each desktop the minimum silhouette overlap was 99.991329%. The largest mean absolute colour error inside the rock was 0.368 out of 255 on Windows and 0.432 on Linux. Measurements exclude a three-pixel strip at the sand boundary. The slider uses lossless copies of the original 1280 × 800 captures. These views isolate dry sandstone on fitted room layouts and omit the gameplay props.

## Where the caps differ

The [cap audit](../../../../scripts/canyon-cliff-caps.py) reads the uploaded triangle positions from both renderers. For each original facet it cancels paired interior edges and checks the remaining boundary against the source corners and intervening wall columns. It also checks winding and the order of the splits. The native mesh test independently checks every shared edge for exactly two opposite uses.

Across [56 plateaus](caps.tsv), all 840 original cap triangles retain their diagonals. Roughshod splits their outside edges so every one of the 2,637 wall edges has a matching cap edge. This produces 2,525 cap triangles. The maximum measured offset between an intermediate wall vertex and the straight source edge was 0.0000090699 world units. The largest change in projected facet area was 0.0000237076 square units. These split points already exist in the source wall, which explains how identical vertex sets can have different triangulation.

## Gameplay checks

The [Windows](win.txt) and [Linux](linux.txt) runs each passed 23 selected suites, visitor and tuning checks, save tests, 18 launcher checks, 16 boundary and 20 interior river crossings, and 14 lit and 14 spent fireplace approaches. On seed 5 a lit fire took half a heart from the player and 10 HP from a spider. The spent fire caused no damage.

The five recorded and replayed campaigns covered 32 floors, 229 fights and 388 public room visits per platform. The recorded actor lists, exits, 150 entry measurements and eight resumed fight outcomes matched Cutbank. The [check log](checks.txt) includes the old geometry failure, comparison checks and launcher results. An interrupted staging run was restarted before testing the launchers.

## What remains

The edge splits and residual shading and silhouette differences prevent a claim of identical rendering. Human review remains open for character contrast, vegetation, both river joins, stair and bridge traversal, the two maps and HUD readability. Try **Play Ambush.cmd** and **Play Late Floors.cmd** for the fights. The Windows **Review.html** collects notes for all ten decisions.

## Reproduce

Use the [Strata prerequisites](../strata/README.md#repeat-the-dry-checks) and an empty output directory. Both comparison commands read the same exports.

```sh
out=/mnt/e/Roughshod/canyon-transfer/checks/my-shale-comparison
build/deathward_gds_tests --cliff-floor-audit "$out"
node scripts/canyon-cliff-reference.mjs "$out" ../test-isaac
python3 scripts/canyon-cliff-metrics.py "$out" --exact
python3 scripts/canyon-cliff-caps.py "$out" --split
```
