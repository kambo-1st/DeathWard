# Sole · player contact on canyon stairs

[Compare the boots](compare.html) · [Full view](approach.png) · [Ten-area review](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

From the Windows review folder open **Play Stair.cmd**. On Linux use `python3 scripts/canyon-review.py --root build/sole --short-dev --landing`. Resume with **Esc**. Dodge toward the flag beside one handrail. Turn the camera, descend diagonally and try the other rail. Look for an abrupt change in knee height, a hanging boot or a disappearing character on the last step. The playable landing uses seed 61. The measured four flights use seed 42 with 15 rooms.

## What changed

The Roughshod character runs on the continuous Dust Devils ramp. The visible staircase has discrete boards. A single smooth lift left the high boot inside a step whenever one leg needed more clearance than the other.

[CanyonFooting](../../../../src/render/CanyonFooting.hpp) now uses the board spacing, overlap and top landing from the [rendered stair](../../../../src/render/CanyonCrossingMesh.hpp). [PlayerModel](../../../../src/render/PlayerModel.cpp) measures the posed legs and bends each knee toward its existing bend direction. It preserves the thigh and shin lengths and foot orientation, then checks the result for remaining contact from the rest of the pose. A residual vertical adjustment can still move the whole character. The adjustment runs after mixing the original Synty clips on living players. The controller, dodge, camera, collision ramp and save data are unchanged.

The [independent check](../../../../tests/canyon_actor_checks.hpp) casts rays against the actual board triangles from low model vertices. It tests running, strafing, rolling and sliding at both ends of all four flights. The diagonal passes approach both rails. The check samples vertices and ticks. It cannot exclude a triangle crossing between vertices, a foot hanging above a tread or a visible hitch between poses.

## Measurements

| Cases | Poses over boards | Thread overlaps above 0.001 | Sole overlaps above 0.001 | Largest lift change per tick, Thread → Sole |
| --- | ---: | ---: | ---: | ---: |
| 40 straight paths | 2,482 | 1,750 | 0 | 0.27156 → 0.28508 |
| 32 diagonal paths | 2,018 | 1,433 | 0 | 0.28297 → 0.28516 |

[All 5,172 poses](measurements.tsv) include 672 poses clear of the board footprint. Positions, timing and lateral shift matched Thread at the precision of the trace on both platforms. The worst measured penetration fell from 0.124733 to less than 0.000001 world units. The peak change in vertical correction increased slightly, within the 0.30 guard. Watch that change at normal speed. The 2,272 diagonal checks retained rail clearance. The 243,084 bone measurements per platform stayed within 0.000002 of their animated lengths.

* [Linux](linux-contact.txt) and [Windows](win-contact.txt) passed 839 moves against the original controller. The [original elevation function](reference.txt) at Dust Devils `ffc1a9f` matched the traced stair heights within 0.00000048 world units. The 72 matched comparisons use the original run pose for the donor. The Roughshod character's slide, appearance and posture differ.
* The [visibility sweep](../boardwalk/visibility.tsv) stayed identical over 900 camera placements per desktop. In the two four-angle sequences the hat and torso remain visible. At the default angle on the west stair the near rail hides part of the boot. On the descent the post and lower leg line up at the quarter turn. These images do not establish that the motion will feel natural in play.
* [Linux](linux.txt) and [Windows](win.txt) each passed 13 selected gameplay suites, 30 fire contact checks, 28 walking approaches, five preview reloads and 13 private launches. Four replayed expeditions per desktop covered 24 floors and 171 fights. The exit and actor records for seeds 42, 38 and 81 matched Thread. Both staged executables matched their builds and the prior 82 inputs and 26 Linux preview saves and presets kept their hashes.
* [Viewer checks](review.txt) covered both copies of the ten-area review and note export, plus 224 pairs at each of two viewport widths. The Windows copy is in `E:\Roughshod\canyon-transfer\sole\Review.html`.

## Limits and failed runs

The correction can skin the player a second time on affected frames. Its performance cost is unmeasured. Enemies retain their existing support and reached 0.119 units of overlap on a stair. The separate player measurements for the deck and chute still reach 0.095 and 0.073. Visual approval remains open.

The first leg trial exceeded the slide lift limit. The next passed the moving tests but failed the standing west stair check. A narrower surface lookup missed the ends of the top and bottom boards. The final version includes the lookout landing and the small gaps between boards. An interrupted build left a zero-byte Linux renderer object. Rebuilding that object fixed the link failure. The interrupted Windows test runs were repeated from fresh output folders. Their partial logs remain under `checks\sole\interrupted` on E.

## Reproduction

Use an empty output folder per build. Capture `before` using the previous Linux build at `9f915afd`. Capture `linux` and `win` with the current native test binaries. Run the two reference commands on the previous trace to produce the original Dust Devils views at the same locations. The verification script compares the motion and timing of both new traces to that trace before writing the viewer data.

```sh
build/deathward_gds_tests --canyon-treads OUTPUT/linux
build/deathward_gds_tests --canyon-camera OUTPUT/linux-camera
node scripts/canyon-treads-reference.mjs OUTPUT/before ../test-isaac
node scripts/canyon-treads-reference.mjs OUTPUT/before ../test-isaac --diagonal
node scripts/canyon-motion-reference.mjs build/deathward_canyon_travel_tests ../test-isaac
python3 docs/reports/dust-devils/sole/verify.py OUTPUT --publish
```
