# Foothold · 15 December

[Stair viewer](compare.html) · [Ten decisions](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

On Windows open `E:\Roughshod\canyon-transfer\foothold\Play Stair.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/foothold --short-dev --landing`. Resume with **Esc**. Move toward the flag, then dodge onto the steps. Come down and start the slide about two units before the bottom. Try the same approach diagonally near either rail. The playable landing uses seed 61.

Windows **Review.html** in the same folder includes the ten current screenshots, links to the stair and quick map comparisons, launcher names and note export. For the frame-by-frame seed 42 comparison open **Review\stairs\compare.html**. Watch ticks 4 and 5, then try the second stair. The running views serve as a control.

## What changed

[The presentation code](../../../../src/render/CanyonFooting.hpp) now eases the moving dodge into the slope over the reach of the extended leg. The pitch reaches 55% of the slope by the time the hips reach the first board. While the legs tuck up, the animation stays relative to the plane through the board centres. The collision ramp and the authored animation clips are unchanged.

[Measured paths](motion.tsv) · [Image and pose checks](comparison.txt) · [Previous build](../tracer/README.md)

| Largest change in vertical correction over one tick | Tracer | Foothold |
| --- | ---: | ---: |
| Slide onto a stair | 0.360 | 0.214 |
| Slide off a stair | 0.398 | 0.269 |
| Dodge starting from rest | 0.317 | 0.272 |
| Run | 0.147 | 0.147 |
| Fire sideways while running | 0.143 | 0.143 |

These are world units at 60 Hz. The [game test](../../../../tests/canyon_actor_checks.hpp) now requires a change below 0.30 across the 40 centreline paths and a peak correction below 0.54 during each active slide. The previous renderer exceeded both limits. The largest lift during a slide fell from 0.626 to 0.518. The worst active boot overlap on entry increased from 0.108 to 0.120. On exit it fell from 0.107 to 0.103. During the airborne portion of the standing dodge the largest measured clearance increased from 0.292 to 0.402. Running still has 0.125 overlap at a riser. Visual review remains open.

## Diagonal approaches

A [separate Linux diagnostic](diagonal.tsv) replayed 32 approaches across four stairs. Each flight was traversed uphill and downhill, with a diagonal slide left or right at entry or exit. The controller used ordinary movement and dodge inputs after the rooms were cleared. Each run ended on the intended level, at least one unit beyond the flight. The test separated the tread mesh from the side rails and posts before casting down from the boots. An initial ray through the entire mesh counted overhead rails as flooring. The table corrects that error.

| Linux run | Largest overlap with a tread | Largest change per tick | Poses with a vertex inside a rail or post |
| --- | ---: | ---: | ---: |
| Tracer | 0.262 | 0.387 | 116 of 2,272 |
| Foothold | 0.262 | 0.284 | 112 of 2,272 |
| Lower landing experiment | 0.125 | 0.284 | 111 of 2,272 |
| Lower landing with turning experiment | 0.125 | 0.273 | 85 of 2,272 |

The bottom corner is still a problem. The player centre leaves the side of the ramp while the back leg is over the last board. For example, on Signal Ridge at tick 69, descending diagonally to the right, the centre is 0.434 past the bottom and 1.923 from the centreline. The renderer drops support outside 1.9. The mesh checks count poses with at least one vertex between the vertical intersections of a single rail or post, with a 0.001 margin. This can miss edge-only intersections. It measures the visible model, separately from the player's collision body.

Both experiments ran in test executables only. The first retains support over the foot of the stairs on flat ground for the trailing leg, checking the lateral extent of the boards. The second also turns the sliding pose toward the flight near the sides. The next check is to rule out unwanted lift when sliding past the bottom without using the stairs and to check pose changes when the direction reverses. The early parallel diagnostic stopped with status 143. The individual replays subsequently completed.

## Evidence

* [Tracer](before-contact.txt), [Linux](linux-contact.txt) and [Windows](win-contact.txt) matched on position, timing, phase and direction at 2,900 poses on 40 paths. The original [Dust Devils elevation](reference.txt) at `ffc1a9f` matched within 0.000000477. The [Linux](linux-motion.txt) and [Windows](win-motion.txt) motion comparisons each checked 839 moves on 15 paths.
* The [viewer](compare.html) uses 48 samples per build. All 192 crops were verified against their original frames. All 24 running crops on Linux were identical to Tracer. Dust Devils shows a running pose at matching locations with its original room size and art. The side-by-side views cannot establish identical animation. [Viewer checks](review.txt) covered both window widths, image alignment and the ten-step notes export.
* [Linux](linux.txt) and [Windows](win.txt) each passed the 13 selected tests, 30 fire contacts, 13 launcher checks and four normal-damage campaign replays through 24 floors and 171 fights. The separate [Linux visitor and tuning tests](linux-gds.txt) and [Windows visitor and tuning tests](win-gds.txt) also passed. The previous playables remain available.

For a fresh comparison follow the [stair capture instructions](../footfall/README.md#reproduce-the-comparison) using Tracer at `2e1084bc` as the Linux control. The new contact assertions apply to the current build. Use a separate capture folder and run the [capture script](../footfall/capture.mjs) from a copy beside the new comparison outputs.
