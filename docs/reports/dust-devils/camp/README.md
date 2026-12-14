# The entrance camp

[Compare the scenes and flames](compare.html) · [Generated entrance](entrance-roughshod.png) · [Beside the fire](wagon-roughshod.png) · [Transfer decisions](../../../dust_devils_transfer.md)

**14 December 2026.** The entrance fire is live in Roughshod’s main canyon renderer. Its sampled motion and point light intensity match Dust Devils. The images retain differences in the flame edges, room dimensions, models, ground and plant distribution. Human visual review is open.

## Play the review

On Linux from the repository, run

```sh
python3 scripts/canyon-review.py camp --short-dev
```

On Windows with the local transfer build, use `py -3 scripts\canyon-review.py camp --short-dev`. The [launcher](../../../../scripts/canyon-review.py) copies the original campaign into a private directory. Press **Esc** to continue. Zoom in on the fire and walk across the stones. The starting fire is decoration. It causes no damage and grants no healing or reward. Ordinary hostile fireplaces keep their own rules. The lamp on the crate, woodpile, ring, cargo, wagon and rough tracks remain Roughshod assets.

For a new run, use `./build/deathward --canyon-expedition --seed 42 --short-dev`. For the four-room test, use `./build/deathward --short-dev --canyon-crossing`. Walk north under the bridge and back. The fire stays visible in the passage. The light on the ground switches off after entering the north room and comes back upon returning to the south room. Check that the flames remain legible against the sand and that the entrance reads differently from a damaging fireplace.

**Esc → Game Tuning** still controls zoom, vegetation, room size and room count. Apply, save and reload the experiment using `--overrides`. The flame equations are fixed source behavior. There are no additional tunable parameters in this change.

## Source and placement

[Room probe](camp-roles.json) · [Source script](../../../../scripts/canyon-camp-reference.mjs) · [Placement](../../../../src/world/CanyonJunction.cpp) · [Flame equations](../../../../src/render/CanyonCamp.hpp)

The probe runs the actual Dust Devils scene at `ffc1a9f`. On seed 42 the start is south of the crossing. The source also has a distant rest camp. Roughshod retains its own room roles and does not add a healing room. The bridge itself never spawns a fire.

* The source fire is four units west and 5.7 units north of the start centre. Both seed 42 native entrances tested here use that offset. The fixed crossing now fits a ring and woodpile without requiring a solid wagon. In generated rooms, terrain support, roads, solid props, entrances and door approaches take precedence. Existing fallback positions around the wagon can be used if the source position is blocked. No solid or combat anchor moves.
* The source fire lies at X −3.54646, Z 9.55051 relative to the bridge. The configured Roughshod crossing puts it at X −3.54646, Z 16.25. The two passage shots use the same camera target, X 0 and Z 6. The close view aligns the cameras on their respective fires. The isolated comparisons use identical origins, camera spans and times.
* The source animates a group of ten octahedral flames and seventeen embers while the area is visible. Its orange sprite expands and contracts. Scene time advances by up to 50 ms a frame, including in the atlas. Airborne dust freezes there. The flame phase is visual session time and restarts on a fresh process. It never advances gameplay or consumes a random draw.
* The active start light sits 1.42 above the ring. Intensity is `13 + 2 cos(16t)` with range 6 and the original inverse-square decay and smooth cutoff. Roughshod’s character and sandstone materials use this flux in their existing direct-light evaluation. Western props and ground keep their own palette and daylight with a diffuse response to the new light. Four existing gameplay light slots remain available.

## Image checks

The [native test](../../../../tests/canyon_camp_checks.hpp) sampled 4,096 frames at 1/64-second intervals. The [source comparison](reference.txt) called the original campsite closure, read its live Three.js transforms and executed the original point light calculation. All **782,336** values matched after conversion to 32-bit floats. The [Windows and Linux traces](desktops.txt) were byte-identical. Desktop images have some differing pixels.

[Linux measurements](linux-metrics.md) · [Windows measurements](windows-metrics.md) · [Measurement script](../../../../scripts/canyon-camp-metrics.py) · [Gallery controls](gallery.txt)

| 1280 × 800 view | Linux overlap | Windows overlap |
| --- | ---: | ---: |
| First frame, span 8 | 99.09% | 99.04% |
| 0.625 s, span 8 | 99.01% | 99.01% |
| 1.875 s, span 21.6 | 96.99% | 96.94% |

These scores measure the intersection over union of bright pixels in the isolated fire. The dim outer halo, ground and actors are outside that metric. The isolated images include the lens and billboard, with terrain and sunshine removed. Native rendering resolves the depth-tested halo in the [lens pass](../../../../src/render/PostProcess.cpp) and converts emission through the shared display-space target. Three.js renders the sprite directly into its linear target. Edge differences remain visible under magnification. Neither these numbers nor the light-response counts establish whole-scene parity.

## Gameplay checks

[Linux camp](linux-checks.txt) · [Windows camp](windows-checks.txt) · [Linux suite](linux-suite.txt) · [Windows suite](windows-suite.txt) · [Desktop launches](windows-resume.txt) · [Linux launcher](launcher.txt)

The first fixed-crossing test used an expedition snapshot and failed because that review supports only session saves. The corrected test uses each mode’s own save path. It checks the render against the pre-draw snapshot, walks both directions under the bridge, stands inside the fire for 180 ticks and reopens the generated expedition. The Linux and Windows games each reopened the camp, dust, pursuer and boss checkpoints. All 18 selected checks passed on each desktop. The first Windows build shell ended before its child finished. The build outputs were checked and the final suite ran on the rebuilt executables.

[Replay comparison](replay-checks.txt) · [Linux replays](linux-replays.txt) · [Windows replays](windows-replays.txt) · [Cliff measurements](cliffs.txt) · [Dust motion](dust.txt) · [Actor visibility](pose-cache.txt) · [Particles](linux-particles.txt)

Seven seeds covered 41 floors, 294 fights and 497 room visits. Both platforms matched the earlier [gameplay summaries](../dust/README.md#saves-and-regressions) and [actor samples](../ash/README.md#coverage), including 1,599 observed actors and forms. The 18 cliff views, 11 surveys and plateau placement rows matched the preceding measurements. The transfer still needs human review. The previous visual and gameplay coverage limits remain.

## Reproduce

With the configured build, the adjacent Dust Devils checkout, Playwright, NumPy and Pillow, run

```sh
cmake -S . -B build
cmake --build build --parallel 6 --target deathward deathward_gds_tests
build/deathward_gds_tests --canyon-camp build/canyon-play-camp
node scripts/canyon-camp-reference.mjs ../test-isaac build/canyon-play-camp
python3 scripts/canyon-camp-metrics.py build/canyon-play-camp
python3 scripts/canyon-review.py camp --short-dev
```

Use a fresh output directory to keep old evidence. The launcher expects the directory shown here. [Dust](../dust/README.md#reproduce) and [encounter generation](../ash/README.md#reproduce) supply the other 48 saves. The development build fingerprint still binds each save to the corresponding build. The previous binaries and review files were preserved locally.
