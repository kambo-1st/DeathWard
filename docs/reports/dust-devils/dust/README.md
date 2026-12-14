# Dust at the crossing

[Compare the crossing, underpass and four isolated frames](compare.html) · [Transfer decisions](../../../dust_devils_transfer.md) · [Previous camera review](../camera/README.md)

**14 December 2026.** The sampled motion matches Dust Devils exactly. The rendered edges differ slightly. The crossing views also show differences in how camps and plants are arranged. Human review is open.

## Play the review

From the repository on Linux, open the first room with the [checkpoint launcher](../../../../scripts/canyon-review.py).

```sh
python3 scripts/canyon-review.py drift --short-dev
```

With the local Windows build use `py -3 scripts\canyon-review.py drift --short-dev`. The launcher copies the save into a private directory. It leaves the original intact. The launcher's other fights use the same build.

Watch the faint golden particles over the dark cliff while paused. Press **Esc** to play. Move and zoom to check the size and direction of the particles. Press **M** to open and close the map. The full map stops the dust clock. The pause menu keeps the air moving. Closing a restored save without playing preserves its checkpoint. The separate Roughshod storm remains available under **Game Tuning → View**.

For the comparison location, run `./build/deathward --short-dev --canyon-crossing` on Linux. For a fresh generated expedition use `./build/deathward --canyon-expedition --seed 42 --short-dev`. The motion applies in the main game’s canyon modes.

## Source and timing

Dust Devils at `ffc1a9f` initializes 140 points with `Math.random`. Its frame loop adds the horizontal step, stores it as a 32-bit float, updates height with the sine of the new position and only then resets a position past 18 to −18. Each visible frame contributes at most 50 ms. Positions follow the player in X and Z and stay independent of the player's elevation.

The [native implementation](../../../../src/core/CanyonDust.hpp) uses a private per-floor random stream so trials are repeatable and gameplay randomness is untouched. The [reference script](../../../../scripts/canyon-dust-reference.mjs) reads the original initialization, time cap and loop from Git. It supplies identical random draws independently to JavaScript. An ordinary uninstrumented Dust Devils session starts with different random positions.

| Test clock | Frames including initial state | Boundary resets |
| --- | ---: | ---: |
| 60 Hz | 4,097 | 291 |
| 30 Hz | 4,097 | 580 |
| 144 Hz | 4,097 | 125 |
| Variable, including zero and a 200 ms hitch | 4,097 | 353 |

The [Linux trace](linux-reference.txt) and [Windows trace](windows-reference.txt) each matched all **6,882,960 coordinates** in JavaScript. The [game tests](../../../../tests/canyon_dust_checks.hpp) also check the strict boundary, full occlusion, pause, atlas input, expedition and crossing saves, rejection of nonfinite data and repeated draws. [Linux checks](linux-checks.txt) · [Windows checks](windows-checks.txt).

## Image comparison

Both games draw soft, additive 2.5-pixel points with depth testing. Roughshod accumulates brightness in the unused alpha channel of the canyon render target and adds the source colour in linear space before the lens pass. The original implementation integrated motion analytically and drew camera-facing quads. An early point test overestimated total brightness by about 24%. Matching transparent black on the outside of the original radial texture and filtering RGB and alpha separately corrected that excess.

The [desktop comparison](desktop.txt) found identical isolated images on Linux and Windows. The full scenes include the live FPS display and other rendering differences. The gallery shows two complete scenes and four isolated views at 1280 × 800. For the isolated views, the source game’s actual Three.js point cloud renders into a black target. Its red channel measures brightness. The native images show the corresponding resolved coverage from the game’s world pass. The gallery can magnify and brighten both sides. Measurements use the unmodified readbacks.

* [Linux comparison](linux-metrics.md) and [Windows comparison](windows-metrics.md) cover the starting frame, two later frames, and a translated and zoomed frame. Each visible cluster has a counterpart. Total brightness differs by less than 1% in each frame. The largest measured centre displacement is under 0.34 pixels.
* The two renderers request two samples. Chromium used four in this capture, while the desktop builds used two. Individual edge pixels differ by up to 12/255. The sum of absolute differences is 16.44–17.69% of source brightness on Linux. These percentages count both lighter and darker edges.
* A [separate four-sample diagnostic](four-samples.md) reduced the relative error to 4.96–6.01%. This explains some of the difference. It does not establish a pixel match. The game retains the source request of two samples.
* The full frames show real differences outside the dust pass. The reference has a lit fire and a nearby vegetation cluster. The [room audit](#which-room-owns-the-camp) identifies the site. Native ground, tracks, camera controls and weather remain in place.

## Which room owns the camp?

The [source probe](../../../../scripts/canyon-camp-reference.mjs) loads Dust Devils at `ffc1a9f`, finds the actual flame groups and reads the active light from the two comparison cameras. Run `node scripts/canyon-camp-reference.mjs ../test-isaac` to repeat the [seed 42 measurements](camp-roles.json).

The fire just south of the bridge belongs to Crossroads, the start room. Its centre is at X −3.54646, Z 9.55051 relative to the bridge. The other fire belongs to Prospector Camp, a rest room far outside these views. West Fork to the north is a fight. Both camera positions are in the passage. The comparison starts in room 0 and keeps its light at intensity 15 at time zero. During play Dust Devils keeps the last room until the player enters another one. Returning from the north should leave the visible flames in place with their point light off until re-entry.

In [Roughshod](../../../../src/world/CanyonJunction.cpp), the fixed four-room crossing starts in the south with no wagon. Its camp placement currently depends on finding a wagon. Generated floors separately fit a cold Synty ring and woodpile next to the opening wagon. The [subsequent entrance review](../camp/README.md) adds the fire, halo and point light. These older frames show the gap before that change. They must stay independent of the damaging fireplaces and must not introduce a healing service or change any routes.

## Saves and regressions

The simulation [field schema](schema.txt) remains at 236 records and 2,457 fields. The generated canyon envelope is now version 2 and the crossing envelope is version 3. They carry an optional cloud outside the simulation. The ordinary expedition format and the mechanics and preset data are unchanged. The existing build fingerprint still binds development saves to their executable. Earlier review saves need the earlier binary. The local review saves have been regenerated.

[Replay checks](replay-checks.txt) compare [Linux](linux-replays.txt) and [Windows](windows-replays.txt) with the preceding [cast audit](../ash/README.md#coverage). All 41 floors, 294 fights, 497 visits and 1,599 observed actors and forms matched. The simulation-only summaries have an eight-byte increase for the absent cloud flag. The [launcher check](launcher.txt) opened the new location and two earlier checkpoints. A live Linux launch confirmed motion behind the pause menu and an unchanged private save. The [gallery check](gallery.txt) exercised all six views, the split control and narrow layout.

[Linux tests](linux-suite.txt) · [Windows tests](windows-suite.txt) · [Pose and visibility checks](pose-cache.txt) · [Linux particle rendering](linux-particles.txt) · [Windows particle rendering](windows-particles.txt) · [Windows game launches](windows-resume.txt) · [Cliff check](cliffs.txt)

All 17 selected checks passed on each desktop after the rebuild. The Windows test build initially reused objects compiled with older header layouts. The save test failed to link, the particle rendering test exited abnormally and the dust test initially omitted the new save export. The first Windows geometry test crashed using an object that predated the appearance header. After recompilation, the [isolated geometry run](windows-geometry.txt) and the suite passed. Rebuilding the dependent sources restored the checks. The game and its built-in editor were rebuilt as well. A raw comparison of the cliff logs also flagged blank lines between tables. All 18 view rows, 11 surveys and the mesa placement measurements matched the [preceding cliff tables](../ash/cliffs.txt).

## Reproduce

From the repository with a configured Linux build, the adjacent Dust Devils checkout, Playwright, NumPy, Pillow and SciPy installed, run

```sh
cmake --build build --parallel 6 --target deathward deathward_gds_tests
build/deathward_gds_tests --canyon-dust build/canyon-play-air
node scripts/canyon-dust-reference.mjs build/canyon-play-air ../test-isaac
python3 scripts/canyon-dust-metrics.py build/canyon-play-air
python3 scripts/canyon-review.py drift --short-dev
```

Use a new output directory to keep old evidence. The test writes a temporary binary motion trace and a fresh seed 42 save. The launcher's `drift` name expects the directory shown above. The [encounter generation commands](../ash/README.md#reproduce) regenerate the other 47 checkpoints. No source game files are modified.
