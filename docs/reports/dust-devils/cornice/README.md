# Cornice · Plateau tops and wall joins

[Inspect the triangles](compare.html) · [Check all ten decisions](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

Open `E:\Roughshod\canyon-transfer\cornice\Play Perch.cmd`. Press Esc, step to the edge of the stairs, then turn the camera to check the top of the cliff against the sand below. On Linux use `python3 scripts/canyon-review.py --root build/cornice --site perch --short-dev`. **Play Junction.cmd** opens the seed 42 dry layout. **Play Canyon.cmd** opens the integrated campaign with rivers enabled under the original seed rules. Keep previous saves with their own build.

## Original faces and sealed edges

The [renderer](../../../../src/render/CanyonScene.cpp) now draws the original cap triangles in the order emitted by Dust Devils. In the source at `ffc1a9f`, `canyon.js mesa()` subdivides the wall into columns up to 1.45 units wide. It triangulates only the original rim corners for the top. One top edge can meet several short wall edges.

The [builder](../../../../src/world/CanyonCrossing.cpp) retains those original faces, their winding and the single colour draw for each ear. For each intermediate wall point it adds one thin triangle along the **outside edge only**. All its vertices already belong to the wall. It uses the parent face's colour and an upward normal because its projected winding can flip at subpixel scale. The triangles are at the end of the same mesh and require no extra draw call. Collision retains the previous positive-area subdivision and its traversal order. Keeping that second set of triangles costs one additional CPU position array per plateau.

[The cap audit](caps.tsv) checks the actual uploaded positions against the original browser export. On 19 elevated layouts, Windows and Linux reproduced all 840 source triangles in order and all 94,932 wall entries on 56 plateaus. The 1,685 additional triangles form strips along the rim. Together they give all 2,637 short wall edges a matching top edge. The largest distance from a wall vertex to the straight line through the original corners was 0.0000090699 world units. The [game tests](../../../../tests/canyon_junction_checks.hpp) check exact opposite uses of all edges above the buried base independently for display and collision.

The [previous build](../pocket/README.md) passes the older subdivision test and fails the new ordered-face check. Both builds draw 2,525 triangles across the plateau tops in this set. The difference is where the subdivisions occur. The viewer projects the captured vertex indices over the original screenshots. Its optional white lines show the top triangulation and teal dots show all wall columns. The strips coincide with the outer edges at this resolution.

## Do the strips close a real gap?

The [capture test](../../../../tests/canyon_cliff_checks.hpp) rotates through 24 headings around the west mesa on seed 42, without scenery, underlying ground or lower cliffs. Each pair uses one uploaded mesh. The first draw omits the final strip and the second includes it. Only the vertex count changes. This isolates the effect of the closure on each desktop. It is separate from the Dust Devils browser comparison.

| Desktop | Interior samples filled | Additional sample at outline | Lost samples | Enclosed holes left |
| --- | ---: | ---: | ---: | ---: |
| [Windows](win-rim.tsv) | 7 | 1 | 0 | 0 |
| [Linux](linux-rim.tsv) | 5 | 1 | 0 | 0 |

All added samples are within 0.02 pixels of a projected upper wall edge. The first four-neighbour flood fill reported one remaining black sample on both desktops at 270°. At (401, 747) the pixel touches the background diagonally. Its center lies 0.091 pixels from the open **bottom** edge and 79.18 pixels from the nearest upper edge. The [coverage test](coverage.py) retains the four-neighbour counts, checks both distances for each exception and rejects any enclosed hole under eight-neighbour connectivity. This sweep tests one mesa at one zoom and pitch.

## What still differs

All 23 dry surveys have identical positive-height vertex sets. The 42 original 1280 × 800 cameras per desktop show no change in silhouette from Pocket. Against Dust Devils the lowest silhouette overlap is 99.991329%. The largest mean absolute colour difference within the rock is 0.368 levels on [Windows](win-cliffs.md) and 0.432 levels on [Linux](linux-cliffs.md), excluding a three-pixel band at the sand boundary. These are isolated terrain renders using fitted Roughshod room dimensions.

[The silhouette audit](outline.tsv) accounts for every mismatched sample without discarding the boundary. Of 926 differing samples on Windows and 920 on Linux, 814 and 808 respectively touch the silhouette in both images. That includes one diagonal contact per desktop. For each of the 112 remaining samples on each desktop Roughshod drew rock where the browser drew background. All 112 lie within 0.040782 pixels of a projected upper wall edge. The browser reported four subpixel bits. These observations are consistent with rounding at the long and short edges. They do not prove a single cause for every pixel.

The second comparison includes the boundary. It measures the sum of absolute RGB changes against Dust Devils only at pixels that differ between the native builds.

| Desktop | Changed pixels across 42 views | Prior error | New error | Closer views | Farther views | Tied |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [Windows](win-change.tsv) | 5,138 | 8,902 | 8,482 | 25 | 8 | 9 |
| [Linux](linux-change.tsv) | 5,145 | 8,965 | 8,750 | 22 | 11 | 9 |

The extra rim strip is a deliberate departure from the source mesh. Shading, the sampling of outer edges and human review in motion remain open. No gameplay tuning, scene assets, preset or user save was edited.

## Playable checks

[Windows](win.txt) and [Linux](linux.txt) each passed the 26 selected canyon suites, the visitor and tuning tests, six save checks and 24 launches with private saves. All eleven selected checkpoints reopened. The five recorded and replayed campaigns on each desktop covered 32 floors, 229 fights and 388 public room visits. Recorded enemies, exits, 150 entry measurements and eight resumed fight outcomes matched Pocket. The two river courses retained 16 boundary and 20 interior checks. Fire checks covered the entrance and 14 approaches each to lit and spent fireplaces.

## Reproduce

Use the Pocket test binary from `67e76293` and the current test binary with their matching assets. For each desktop run the commands below with `os` set to `win` or `linux` and the appropriate native paths for the executables and output folders. For a Windows executable launched in WSL, convert the folder argument using `wslpath -w`. Run the remaining commands from the Roughshod root using Linux paths and the sibling Dust Devils checkout.

```bash
"$previous" --cliff-floor-audit "$out/before-$os"
"$current" --cliff-floor-audit "$out/after-$os"
node scripts/canyon-cliff-reference.mjs "$out/after-$os" ../test-isaac
python3 scripts/canyon-cliff-metrics.py "$out/after-$os" --exact
python3 scripts/canyon-cliff-caps.py "$out/after-$os"
```

Generate the shared baseline browser captures once. During the recorded run, all four camera and survey manifests matched, so the two current-build checks reused these reference files.

```bash
node scripts/canyon-cliff-reference.mjs "$out/before-linux" ../test-isaac
python3 scripts/canyon-cliff-caps.py "$out/before-linux" --split
report=docs/reports/dust-devils/cornice
python3 "$report/coverage.py" "$out"
python3 "$report/outline.py" "$out" > "$report/outline.tsv"
python3 "$report/gallery.py" "$out"
```
