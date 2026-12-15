# Footfall · Stair contact in motion

**15 December 2026 · Visual review open.** [Compare the stairs](compare.html) or open the [ten-part playtest](../review.html). The west stair and the turn at Smuggler’s Perch show the moving dodge and ordinary running at both ends. The worst measured overlap during an active slide fell from 0.290 to 0.108 world units. The deepest remaining overlap across all inputs is 0.125 on a normal running stride at Signal Ridge.

## Play it

On Windows open `E:\Roughshod\canyon-transfer\footfall\Play Stair.cmd`. On Linux run this command from the project directory.

```sh
python3 scripts/canyon-review.py --root build/footfall --short-dev --landing
```

This private save starts paused at the boundary river on seed 61, floor one, at 75% room scale. Press **Esc**, run toward the flag and tap **Space** just before the steps. Run down again. Look at the leading boot crossing the bottom edge and at the height of the shoulders as the slide ends. Use **Play Layout.cmd** choice 8 for another run with all three additional lookouts. The [full image](approach.png) and measurements use a controlled 15-room run on seed 42. The displayed FPS includes test capture work.

## What changed

The extended leg in Roughshod’s sliding animation could reach the first board while the renderer still treated the player as standing on the bank. Partway up, the previous vertical adjustment hit its 0.65 limit. The renderer now checks 1.3 units either side of the landings during that slide. It eases in up to half the stair pitch across the animation and eases out at the landing. The posed boots, clothes, hand attachment, shadow and visible model use the same transform. This is a fit for Roughshod’s retained Synty animation. The collision ramp, speed, dodge duration, combat and terrain generation are unchanged. The river decks, flat ground, chute and standing roll get no tilt. No tuning field or save format changed.

## Measurements

The test starts on level ground with both adjoining rooms cleared. A real 60 Hz simulation runs uphill and downhill on the west stair, Signal Ridge, Smuggler’s Perch and Sun Temple. Each direction covers running, firing sideways while moving, sliding onto the stair, sliding off and starting a roll while stationary. The board test casts down at posed low vertices against the actual triangle mesh. Negative distance means a vertex is inside the wood. A positive height can be a raised foot, especially when the other foot is on the bank. A missing board under the sampled vertices is excluded from the extrema.

| Worst observed value, world units | Sundown on Linux | Footfall on Linux and Windows |
| --- | ---: | ---: |
| Overlap during an active slide onto the stair | 0.290 | 0.108 |
| Overlap during an active slide off the stair | 0.252 | 0.107 |
| Running overlap | 0.125 | 0.125 |
| Maximum vertical correction | 0.650 | 0.626 |
| Largest change in correction in a tick | 0.487 | 0.398 |

The [trace comparison](comparison.txt) covers 2,900 poses on 40 paths. All recorded positions, dodge timers, animation phases and distances matched exactly across the three runs at the exported precision. See [Sundown](before-contact.txt), [Linux](linux-contact.txt) and [Windows](win-contact.txt). The first test incorrectly expected upper room admission one unit beyond the stair. The corrected test checks the actual height and distance at the landing. Combat admission uses its existing separate threshold.

The [reference check](reference.txt) evaluated the same local distances through Dust Devils `ffc1a9f`, using its `trail.js` elevation function. Maximum floor height error was 0.000000477. The separate [Linux](linux-motion.txt) and [Windows](win-motion.txt) movement checks covered 839 moves across 15 paths with a maximum displacement error below 0.000035. Matching those heights does not imply perfect alignment of a moving boot with every board.

The viewer shows 48 camera positions per build. All 192 lossless crops match their original pixels. The two Linux builds produced identical running crops at all 24 control positions. The 24 sliding frames show the change. Dust Devils supplies the original camera and stair at the corresponding distance and facing with a fixed running pose. It has different actors, decoration and room sizes. These comparisons cannot establish exact animation parity. The rigid boots can still intersect a riser, and the change in lift can still be visible as the slide ends. Diagonal dodges, crowds and the feel of that transition need play review.

## Regression evidence

Both [Linux](linux.txt) and [Windows](win.txt) passed 23 selected canyon tests, including the new moving stair check in the actor test, and 30 fireplace contact cases. Both completed normal-damage campaigns on seeds 38, 42 and 81 with 18 floors and 128 fights in total per desktop. The [Linux replay](linux-replay.txt) and [Windows replay](win-replay.txt) matched Sundown’s actor observations and end-of-floor summaries. The first Windows campaign job ended early with status 143. A fresh run completed all three campaigns and reopened all five saved encounters.

[The four requested launchers](four.txt) use one [rebuilt executable](release.txt). The ordinary visitor and tuning tests passed on [Linux](linux-gds.txt) and [Windows](win-gds.txt). No previous playable was replaced.

## Reproduce the comparison

Use an empty working directory on E: for each capture set. The native test outputs the trace and 48 full game frames. The source script reads the pinned Git objects in the adjacent Dust Devils checkout.

```sh
out=/mnt/e/Roughshod/canyon-transfer/checks/stair-review
build/deathward_gds_tests --canyon-treads "$out/linux"
node scripts/canyon-treads-reference.mjs "$out/linux" ../test-isaac
node scripts/canyon-motion-reference.mjs build/deathward_canyon_travel_tests ../test-isaac
```

For all four columns put the Windows test output in `win` and the Linux baseline in `before` under that directory. The baseline uses the renderer from `abdf184b` with the same sampling loop and without the new pitch and overlap assertions. Generate the source views against `before` and run `node docs/reports/dust-devils/footfall/capture.mjs "$out"` from the repository root. Each 256 × 192 crop starts at (512, 300) in a 1280 × 800 frame.
