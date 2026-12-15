# Switchback · 15 December

[Diagonal slides](compare.html) · [Ten-area review](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

On Windows open `E:\Roughshod\canyon-transfer\switchback\Play Stair.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/switchback-stairs --short-dev --landing`. Press **Esc**, move toward the flag, then dodge onto the steps at an angle. Slide down again, starting about two units before the bottom. Try both sides. Finally slide across the sand just past the last board.

The playable landing uses seed 61. The [viewer](compare.html) uses seed 42 with 15 rooms. Start at Signal Ridge on tick 69, where the trailing boot used to drop through the bottom board. For the rail, look at ticks 10 and 11 on the west stair. Use the right selector to compare against Foothold, the other desktop or the original Dust Devils stair. For a fresh expedition use **Play Canyon.cmd**.

## What changed

On a diagonal descent, the player's centre can clear the bottom corner a few frames before the trailing leg does. The stair now checks the uncorrected leg position over the last tread before extending support onto the sand. A slide parallel to the foot of the stairs can pass by without catching it. Beside the rails the existing Synty slide turns and draws inward as the leg extends. The correction eases out as the player stands. The draw transform and attached gear use the same pose. The player position, input, dodge direction, ordinary yaw and gameplay ramp are unchanged.

The slide is asymmetric. The largest measured sideways correction was 0.550 units on the side of the extended leg and 0.300 on the other side. The [measurements](comparison.txt) include the largest change between ticks. Check at gameplay speed whether the motion still feels centred over the player's position. An earlier experimental fit could move the rig 0.8 units to clear the rail. It was discarded.

## Stair checks

* [Foothold control](../foothold/diagonal.tsv), [Linux](linux-contact.txt) and [Windows](win-contact.txt) cover 32 diagonal paths. Each stair has uphill and downhill routes with a left or right dodge at either end. All 32 routes reached the intended level in each build. The 40 centreline paths cover running, strafing, two moving dodges and the standing dodge.
* The check separates the tread triangles from the posts, caps and beams. It casts down from the boots to measure board contact. For the rail test a posed vertex must lie between intersections with one individual timber, allowing a 0.001 unit margin. The count fell from 112 of 2,272 poses in Foothold to zero on the two desktops. An edge crossing without a vertex inside could be missed. The worst tread overlap fell from 0.262 to 0.125 world units. The underlying collision surface is a smooth ramp under stepped boards. Some clipping remains.
* An additional 104 poses exercise a parallel slide on sand in both directions. The player is positioned 1.25 units past the bottom, within the lower support search. This is a fixed pose sweep. The other 5,172 samples use the actual controller.
* The [donor script](../../../../scripts/canyon-treads-reference.mjs) samples the original Dust Devils `elevation` function at the same local distance and lateral offset. The [maximum floor difference](reference.txt) was below 0.0000005 world units. Dust Devils shows a running pose at the matching location. The Synty dodge and the rail adjustment belong to Roughshod. The reference checks heights and gives visual context. It cannot certify identical animation.

## Visual review still open

At Signal Ridge on tick 69, more of the trailing leg clears the wood. At the west stair on ticks 10–12 a separate issue is visible. The staircase can turn transparent around the player. In Dust Devils at `ffc1a9f`, `main.js` isolates the bridge deck materials for `fadeTrestle`. Roughshod also checks whether an elevated mesh obstructs a body ray, so one rail can trigger fading of the entire stair. The controller and mesh contact checks above are independent of this effect. The next comparison should keep the steps visible at the original camera angle and check rotated views and the road under the bridge separately.

* [Crop checks](pixels.txt) cover 96 unscaled frames, including 24 original Dust Devils views. Windows and Linux pixel values differ. [Browser checks](review.txt) covered the two stair sequences, all ten review steps and the notes export at desktop and mobile widths.
* [Linux movement](linux-motion.txt) and [Windows movement](win-motion.txt) matched 839 moves across 15 paths. The actual game also passed the [Linux visitor and tuning tests](linux-gds.txt) and [Windows visitor and tuning tests](win-gds.txt).
* [Linux](linux.txt) and [Windows](win.txt) each passed the 13 selected gameplay tests, including fire damage to the player and enemies, both river approaches, the crossing and the map. Four normal-damage replays per desktop covered 24 floors and 171 fights. The three recorded campaigns retained identical floor-exit and body records to Foothold. The launcher checks use private saves.
* The original Linux staging name was occupied by an earlier build. Staging stopped before replacing it. The new Linux build is under `build/switchback-stairs`. Windows uses `E:\Roughshod\canyon-transfer\switchback`. All previous playables remain in place.

## Reproduce the views

Run `build/deathward_gds_tests --canyon-treads OUTPUT/linux` and the Windows equivalent into `OUTPUT/win` with the packaged assets beside the executables. Run `node scripts/canyon-treads-reference.mjs OUTPUT/linux ../test-isaac --diagonal`. Omit the last flag for the 40 centreline paths. The original source is read from git revision `ffc1a9f`.

For the before views, use the same diagonal driver with Foothold's `src/render/CanyonFooting.hpp` and `src/render/PlayerModel.cpp` at `ec9a85d8` in a separate build. In that control only, log the known contact failures and continue to the end of each run. The two twelve-frame sequences under `OUTPUT/before` have names like `0-up-2-3.png` and `1-down-3-60.png` without the new `-right` suffix. Copy [capture.mjs](capture.mjs) next to a fresh copy of the viewer, then run `node path/to/capture.mjs OUTPUT` from the project root.
