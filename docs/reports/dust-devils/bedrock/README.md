# Bedrock · Riverbank seams and the four scene launchers

[Compare the crossings and cliffs](compare.html) · [Ten-decision playtest](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

On Windows open `E:\Roughshod\canyon-transfer\bedrock`. Each command starts `cmake\Release\deathward.exe` with a private copy of the corresponding checkpoint. Press **Esc** to resume. The earlier Horizon folder and its sessions remain separate.

| Windows | Linux site | In the game |
| --- | --- | --- |
| Play Boundary.cmd | inlet | Start by the waterfall on seed 14. Turn the camera as you step onto the bridge. |
| Play River.cmd | ford | Follow the near bank past the wagon on seed 42. Check the join at both ends of the bridge. |
| Play Camp.cmd | camp | Walk into the entrance fire. Check the red hearts after contact. |
| Play Fireplaces.cmd | fires | Try an active fireplace, put one out, wait for damage immunity to expire and walk over its ashes. |

On Linux run `python3 scripts/canyon-review.py --root build/bedrock --short-dev --site inlet` and substitute the desired site. The [four Windows checks](four.txt) cover the executable, launcher files, private saves, real window opening, clean close and unchanged source checkpoint hashes. [Build hashes](release.txt) identify the two executables.

## Terrain coverage

An edge of one triangle sometimes touched two or four shorter edges on a riverbank. The triangles described the same line in world space, but their endpoints could round to different pixels. On distant cliffs, projecting onto the horizontal plane also discarded some thin vertical faces. Both issues could leave gaps as the camera moved.

The [original survey](baseline.txt) at `78902c27` found 95 unmatched interior edges in 16 of 36 dry layouts, 217,627 in the 16 boundary layouts and 124,555 in the 20 interior layouts. These counts describe edges in the mesh. Only a small fraction exposed a background pixel in the tested views. The [first failing regression](before-seams.txt) reproduces the problem on seed 8.

The renderer now shares exact intermediate vertices with adjacent faces. It keeps vertical triangles and preserves the middle point of a collapsed triangle on the remaining long edge. The ground and the water clipping use the same prepared surface. Roughshod still selects the river type, course, bed and wading rules. The wooden deck and falls stay in place. There is no new setting or save format.

| Bridge | Earlier Linux frames with gaps | Earlier exposed pixels | Bedrock Linux | Bedrock Windows |
| --- | ---: | ---: | ---: | ---: |
| Boundary, seed 14 | 117 of 128 | 322 | 0 | 0 |
| Interior, seed 42 | 123 of 128 | 412 | 0 | 0 |

The [earlier Linux run](before-pixels.txt) and the [Linux](linux-pixels.txt) and [Windows](win-pixels.txt) repeats draw the actual expedition's terrain alone over black. Water, characters, props and interface elements cannot cover a gap. Each test reads 1280 × 800 pixels at 32 points along the bridge for each of four quarter turns. An initial standalone arena produced a different boundary crossing. Only the corrected expedition views enter the table. The [full game frames](game.tsv) include animated water and an FPS counter. Their pixel differences measure a different thing.

On [Linux](linux-edges.txt) and [Windows](win-edges.txt), all 78 surveys had one outer loop, two oppositely directed faces at every interior edge and no collapsed faces. The test checks 38 dry, 19 boundary and 21 interior surfaces before the intentional openings for pits and rails. A [further Linux sweep](sweep.txt) checked 50,995,261 triangles across 126 generated layouts. The sweep records dry, boundary and interior as 0, 1 and 2. This is sampled coverage. It does not prove that every possible camera position and seed is free of seams.

## Matched cliffs

Both [Linux](linux-cliffs.txt) and [Windows](win-cliffs.txt) used the browser reference from Dust Devils at `ffc1a9f`, with the same survey, camera and crop as the native build. Across 36 views the minimum rock mask overlap was 99.991329%. The largest bidirectional nearest-vertex distance across 20 surveys was 0.00002291 world units. The [Linux image checks](images.tsv) found no changed pixels in the controlled dry captures against Horizon. All 44 published reference and native images available for those comparisons matched their hashes, so the two dry comparisons reuse those images. The remaining small differences from Dust Devils and visual approval are open.

## Gameplay checks

The first repair also split the simulation's river contact triangles. It changed floating-point intersection results. Seed 42 then diverged on floor four and failed the buffalo encounter on floor seven. [Isolation runs](isolation.txt) traced this to the river subdivision. The final implementation stores the linear cuts and applies them to the render copy. The recording and replay returned to 19,127 commands on floor four and the expected buffalo charge at tick 211.

The rail-yard assertion originally compared the rendered cliff triangles after pit cutting with the unsplit collision mesh. It failed on seed 38. It now compares the prepared display mesh on either side of the pit operation, retaining the exact per-vertex and material checks and separate collision checks. [Linux](linux-rails.txt) and [Windows](win-rails.txt) record the original assertion, six generated rail layouts and the replay.

* [Linux](linux-replay.txt) and [Windows](win-replay.txt) compare actor, exit and campaign summaries with Horizon for seeds 38, 42 and 81. These cover five, seven and six floors respectively.
* The [Linux](linux-rivers.txt) and [Windows](win-rivers.txt) river checks cover 36 layouts. The [Linux](linux-fires.txt) and [Windows](win-fires.txt) fire checks cover entrance damage, dodge, enemy damage, live tuning and export. All 14 lit approaches removed one half-heart. The 14 spent approaches left all six half-hearts intact. Each of the seven tested lit fireplaces also took the spider from 20.8 to 10.8 HP. Ashes left its health unchanged.
* [Linux](linux.txt) and [Windows](win.txt) list the 23 selected canyon tests and the playable starts. This run covers the transfer work. Visual approval of the two river courses and the other items in the playtest remains open.

## Repeat the core checks

Use a fresh output directory for the [matched dry views](../survey/README.md). With the desktop targets built, run the following from the repository root.

```sh
ctest --test-dir build -R '^canyon_(river_seams|river_coverage|fire_walk|camp|ford)$' --output-on-failure
build/deathward_gds_tests --canyon-rails
for seed in 38 42 81; do build/deathward_gds_tests --canyon-completion "$seed" || exit 1; done
```
