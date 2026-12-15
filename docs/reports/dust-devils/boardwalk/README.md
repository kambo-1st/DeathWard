# Boardwalk · 15 December

[Stair comparison](compare.html) · [Ten-area review](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

On Windows open `E:\Roughshod\canyon-transfer\boardwalk\Play Stair.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/boardwalk --short-dev --landing`. Press **Esc**, head toward the flag and dodge next to each railing. Turn the camera and check both landings. **Play Crossing.cmd** gives access to the underpass. **Play Canyon.cmd** starts a new expedition.

The playable landing is on seed 61. The [comparison](compare.html) uses seed 42, 15 rooms, and the same diagonal dodge input as [Switchback](../switchback/README.md). Check the west stair at tick 10. The new view is on the left. The right selector offers the previous Linux build, the new Windows build and Dust Devils. The donor uses a running pose at the matched coordinates. Roughshod keeps the Synty model and slide.

## Cause and fix

The native stair used one mesh for the boards, caps, posts and both handrails. If a visibility ray to the player touched even one post, the renderer faded the whole flight. On the recorded ascent the problem started at tick 6. The player appeared to cross empty space.

In Dust Devils at `ffc1a9f`, `buildTrestle` gives the deck its own copies of the materials. Only these enter `fadeTrestle`. The [live source check](materials.txt) found 37 west stair pieces, 33 chute pieces and 26 tread and rail pieces on each lookout. Their materials stayed opaque and wrote depth in all eight views. Below the span, the deck used opacity 0.19 with depth writes disabled.

[The renderer](../../../../src/render/CanyonScene.cpp) now uses the same deck rule for the elevated crossing at the 45°/43° reference angle. The existing trigger uses feet below 1.6, a horizontal distance under 7 and a longitudinal offset strictly between −6 and 2. At other angles the camera still uses visibility rays. The [timber builder](../../../../src/render/CanyonCrossingMesh.hpp) now sends the two sides of each stair or chute into separate meshes. A railing can fade independently while the surface stays opaque under the player. Ground cliffs and ordinary scenery retain their separate visibility code.

## Evidence

* The [visibility sweep](visibility.tsv) is identical on Linux and Windows. Each of the four stairs and the chute had 5 positions along its length, 3 lanes, 4 camera headings and 3 zoom levels. All 900 samples kept the boards solid. At the reference angle the rays encountered a side rail in 15 cases. Neither side faded there. In 135 rotated views one side faded. In no sample did both sides disappear. This sweep measures runtime visibility flags. It uses 900 camera placements per platform.
* [Linux](linux-camera.txt) and [Windows](win-camera.txt) each checked the 3,948 uploaded triangles and their paint against the unsplit mesh. Twelve camera and zoom pairs kept the upper deck opaque and revealed the lower road. Both the 2,900 centreline and 2,272 diagonal movement traces were byte-identical to Switchback on the same desktop. The 104 flat-ground poses also passed. The measured 0.125-unit worst board overlap from Switchback remains.
* [Camera measurements](comparison.txt) cover eight positions against the [original source](source-camera.txt). The deck opacity, floor height, camera offset and projection matched within the camera test tolerances. The standing views, their masks, five additional landmarks and storm frame matched the prior Linux build outside the live FPS display except for a single one-level channel change in the sunlight view.
* [Frame checks](pixels.txt) cover all 48 new unscaled crops. The first three ascent frames and all 12 Signal Ridge descent frames stayed identical to the Linux control. The west stair changed on ticks 6 through 14. The viewer reuses the matched [source and previous build](../switchback/compare.html) images. The original ground, player and room geometry differ from Roughshod’s selected combination. The [browser checks](review.txt) cover the desktop and narrow views and both review exports.

* The [26 Windows views](sites.tsv) include both river types, their banks, falls and bridges, the camp, the fireplaces and the landing. The first comparison found 257 and 256 changed pixels above six levels on two ford maps. Those pixels were in the live FPS counter. [Renderer::draw](../../../../src/render/Renderer.cpp) moves it to the left when the map opens. Excluding just that 96 × 18 panel at its actual position in each view, the largest channel difference from Switchback was 5 out of 255.
* [Linux](linux.txt) and [Windows](win.txt) each passed 13 selected canyon tests, 30 fireplace contact checks, five saved preview reloads and 13 private launches. Four normal-damage replays covered 24 floors and 171 fights on each platform. Exit and body records for seeds 42, 38 and 81 matched Switchback. The first Windows replay batch and Linux test command stopped with status 143. Both passed on a fresh run after their processes had exited. The interrupted logs are in `E:\Roughshod\canyon-transfer\checks\boardwalk\interrupted`.
* The visitor and tuning checks passed on [Linux](linux-gds.txt) and [Windows](win-gds.txt). Movement comparisons against Dust Devils covered 839 moves across 15 paths on [Linux](linux-motion.txt) and [Windows](win-motion.txt).

## Remaining review

Check the rail transition while turning, and player visibility around tall fitted rock and river sections. The reference camera now keeps all raised crossing pieces except the trestle opaque. The original renderer has no equivalent of Roughshod’s freely rotated camera. Visual acceptance of those additional views is open.

## Reproduce

Run the following from the project root using an empty output directory for each build. Use the Windows equivalents for the second set of native captures. The source checks read the pinned revision without changing the donor worktree.

```sh
build/deathward_gds_tests --canyon-camera OUTPUT/linux-camera
build/deathward_gds_tests --canyon-treads OUTPUT/linux
node scripts/canyon-camera-reference.mjs OUTPUT/linux-camera ../test-isaac
node scripts/canyon-visibility-reference.mjs ../test-isaac
```

The previous Linux camera captures came from `6e9da5be`. Copy [capture.mjs](capture.mjs) to a fresh comparison directory and run `node path/to/capture.mjs OUTPUT` with both `OUTPUT/linux` and `OUTPUT/win` present. The viewer uses the sibling Switchback gallery for its control and donor images.
