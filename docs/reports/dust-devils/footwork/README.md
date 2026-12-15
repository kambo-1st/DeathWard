# Footwork on the bridge and chute

[Compare the eight positions](compare.html) · [Bridge start](span.png) · [Chute start](chute.png) · [All ten areas](../review.html)

## Play the crossing

On Windows open `E:\Roughshod\canyon-transfer\footwork`. Use **Play Canyon.cmd** for the expedition or pick a checkpoint below. On Linux run `python3 scripts/canyon-review.py --root build/footwork --site span` or change the last argument to `chute`.

| Windows launcher | What to try |
|---|---|
| Play Span.cmd | Press Esc. Walk both ways, turn the camera and watch the foot on the higher board. Check that the body follows the curve without a vertical jump. |
| Play Chute.cmd | Press Esc. Dodge downhill over the yellow arrows. Look for an abrupt lift, a hovering boot or a foot through a board. |
| Play Route.cmd | Open the map with M. Select the eastern plateau and travel there. Return to the entrance using the one-way chute. |

The two [new saves](../../../../tests/canyon_completion_checks.hpp) branch from the seed 42 map walk after six rooms have cleared. Only the copy cancels its pending travel command. Both checkpoints reopen paused with all three hearts, normal damage and the earned inventory. The tests resume each one and move 1.76 units in 20 ticks. The original trip finishes with the same clear count and health.

## Where the boots meet the wood

The [mesh](../../../../src/render/CanyonCrossingMesh.hpp) and [foot placement](../../../../src/render/CanyonFooting.hpp) now share the plank angles, bolt locations and raised arrow dimensions from Dust Devils `main.js` at `ffc1a9f`, function `buildTrestle`. Each foot samples the tilted top faces under its vertices. The span uses the higher walking layer only. On the chute the existing knee adjustment accommodates each raised arrow. During a downhill dodge the pose leans into the incline. These are rendering changes. The continuous collision surface, Synty animations, player controls and input timing are preserved. No new setting was introduced.

### Maximum penetration in world units

| 121 centre positions each | Footholds | Footwork |
|---|---:|---:|
| Bridge, player | 0.0947213 | <0.000001 |
| Bridge, outlaw | 0.0334713 | <0.000001 |
| Chute, player | 0.0729924 | <0.000001 |
| Chute, outlaw | 0.0729918 | <0.000001 |

The [Linux](linux-contact.txt) and [Windows](win-contact.txt) checks cast rays from the posed model against the actual triangle mesh. Both also tested 20,700 points across the bridge boards and fasteners, 3,900 points on the chute and arrows, and 121 pairs of positions on the deck and road below.

A ray over a gap in the chute initially retried diagonally, sampling wood 0.02 units farther uphill. All 19 apparent misses over tolerance in that diagnostic came from the displaced ray. The new retry moves across the gap at the same downhill distance. Recompiling the previous Linux renderer at `e54cdab0` with that measurement reproduced both old maxima. The historical Windows numbers use the original retry.

The [controller check](../../../../tests/canyon_actor_checks.hpp) runs, strafes while firing, slides and rolls. It crosses the span both ways and the chute downhill. Among 1,034 poses over the bridge and 222 over the chute the deepest overlap was 0.000366449 units on the bridge. All passed the 0.001 limit. Positions over open air are excluded. The initial downhill slide reached 0.619 units of vertical correction. Leaning along the slope reduced it to 0.293414. The standing roll still has a one-tick change of 0.237704 units. Check its motion in play. These samples cannot guarantee clearance at every angle or perfect ground contact for every animation.

## Visual evidence

[33 lossless crops](views.txt) cover two Western models, both slopes, three arrows and the road below. They use seed 42 and eight phases of each game's own walk cycle. The before column uses the previous Linux renderer with the new capture harness. The collision anchor and camera match the pinned source within 0.0001 pixels in these eight comparisons. The road crop had zero changed pixels between the two Linux renders. The source sometimes keeps an opaque span when entering the shade after crossing. Both reference frames are available in [the road view](compare.html#beneath).

The additional eight player camera checks initially rejected any lift on the bridge. They now require positive correction on inclined wood and zero correction on level ground and the road. They check the original rig height accounting for knee flex on the chute. The player projection differed from the donor by at most 0.000133 pixels. Appearance still differs. For example, the stair view on Linux measures local contrast of 7.5 against 24.5 in the reference. The Synty character models, rough ground, route geometry and surrounding props also affect the picture. Visual approval remains open.

## Reproduce the measurements

Run from the repository root with a fresh output directory and Dust Devils available alongside Roughshod.

```sh
build/deathward_gds_tests --canyon-span "$out/actors"
node scripts/canyon-actors-reference.mjs "$out/actors" ../test-isaac --span
build/deathward_gds_tests --canyon-camera "$out/camera"
node scripts/canyon-camera-reference.mjs "$out/camera" ../test-isaac
python3 scripts/canyon-camera-metrics.py "$out/camera"
build/deathward_gds_tests --canyon-treads
build/deathward_gds_tests --canyon-travel-review "$out/sites"
```

## Gameplay and Windows launch checks

[Linux](linux.txt) and [Windows](win.txt) each passed the 19 selected suites including the camera rerun, visitor and tuning checks, and 30 lit and spent fire contacts. Four replays covered 24 floors and 171 fights on each platform. For seeds 42, 38 and 81 the recorded enemy and floor exit rows matched Footholds. An early Linux batch stopped with exit 143 after six suites. The full batch and the two interrupted recordings were run again. Both platforms initially failed the camera test described above. Only the camera checks changed before its successful rerun. [Viewer checks](review.txt) covered both the repository and portable pages.

**Windows startup.** During a muted launch of Play Span the window stopped responding. The main thread was blocked in a 48-byte console write reporting successful display initialization. I stopped only that private test after checking its executable, command and unchanged save. Redirecting the output of the start command alone yielded an empty log. Using `start /B` with both streams redirected gave the game a working independent output file.

The [launcher results](startup.txt) cover all 22 Windows checks, including choices 1 and 8 in Play Layout and choice 1 in Play Heights. Span and layout 8 each passed three more launches while the calling process left both output pipes unread. Every log recorded display initialization, a rendered canyon and a clean close. This reproduces the blocked output conditions. The earlier Footholds timeout did not have a recorded stack, so its cause is still uncertain. A direct invocation of the executable bypasses the launcher redirection.

Each private session keeps its own `game.log`. Play Canyon, Play Crossing and Play Wide Canyon replace `canyon.log`, `canyon-crossing.log` and `wide-canyon.log` respectively in the review folder. The Linux launch scripts and earlier review packages retain their original behaviour.
