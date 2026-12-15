# Where the waterfall meets the cliff

[Compare four angles](compare.html) · [Player view](ford-falls.png) · [All ten areas](../review.html) · [Transfer status](../../../dust_devils_transfer.md#implementation-status)

The interior waterfall on seed 42 had a second stretch of water behind it. The rounded end of the channel was visible from the normal gameplay camera. The new view carries the cliff over that stretch. A boundary river still runs past the side of the waterfall.

## Play

Open `E:\Roughshod\canyon-transfer\watershed`. Each scene launcher starts a private copy of a saved game with earlier encounters skipped. Press **Esc** to resume. **Play Canyon.cmd** uses its own expedition save.

| Windows launcher | Linux site | What to look for |
| --- | --- | --- |
| Play Falls.cmd | falls | Seed 42, 14 rooms. Turn around the lip and look behind the sandstone. |
| Play River.cmd | ford | Walk both ways on the interior bridge near the wagon. |
| Play Boundary.cmd | inlet | Seed 14, nine rooms. Check the open channel, the outcrop and the far landing. |
| Play Camp.cmd | camp | Walk into the entrance fire. |
| Play Fireplaces.cmd | fires | Compare a lit fireplace with one you have put out. |

On Linux use `python3 scripts/canyon-review.py --root build/watershed --site falls`. Substitute any site in the table. The Windows comparison is in `Review\spillway\compare.html` and also opens from **Review.html**.

## How it fits

Dust Devils at `ffc1a9f` places the spillway at the head of the stream in `main.js`, in the landmark for room index 12. Roughshod's [native planner](../../../../src/world/CanyonRiver.cpp) extends the interior channel beyond the last room. [The river construction](../../../../src/world/CanyonTerrain.cpp) now retains a section of the original survey rock as a visual overhang when the falls face an inaccessible end. The front blends into the backing boulders. The outer edges sink under the eroded banks. The native water level, river course, carved bed, bridge, wading rules and collision triangles remain in place. The atlas continues to sample the native terrain.

Side inlets, boundary rivers and endpoints inside another playable clearing stay open. [The scene renderer](../../../../src/render/CanyonScene.cpp) draws the survey colours and moves existing shelf plants, branch tips and small rocks up to the visible surface at their original horizontal positions. There is no new model, tuning field, random stream or save field. The existing river setting still supports staged Apply, export and reload.

## Evidence

* The [source replay](source.txt) checks all 605 components of the original landmark before fitting. The largest local transform error was below 0.0000005. The [reference script](../../../../scripts/canyon-ford-reference.mjs) uses the source renderer and centres the camera on the lip. Three extra camera turns are inspection views. The game retains its own course, Synty assets, shadows, actors and interface.
* The [first test](source.txt) counted just the overhang and missed the boulders supporting the waterfall. The [final test](../../../../tests/canyon_site_checks.hpp) checks the cliff and actual Synty rock triangles, excluding glints. It sampled 15,732 wet positions at 0.3-unit spacing behind 17 falls on each platform. The rock mesh covered 21 positions missed by the cliff alone. Three visible samples belonged to the shallow bank on seed 6 at 75%. None exposed deep water. Three additional layouts kept a shared channel open. These are sampled measurements.
* [Linux](linux.txt) and [Windows](win.txt) each passed 17 selected suites, visitor and tuning checks, five save reloads and 15 launch checks. The native river checks cover 16 boundary and 20 interior layouts, including 5,482 deep and 1,622 shallow samples. Four normal-damage replays covered 24 floors and 171 fights per platform. The recorded exits and body states for seeds 42, 38 and 81 matched Packing.
* The [dry Linux](linux-cliffs.txt) and [dry Windows](win-cliffs.txt) comparisons against Dust Devils used 36 views and 20 vertex sets per platform. Minimum cliff mask overlap was 99.991329%. Maximum bidirectional vertex distance was 0.00002291 world units. These figures describe dry cliffs only.
* [Live screenshots](frames.txt) differ even on the untouched outer bank. Water animation reads the desktop clock. In a separate [Linux control](clock.txt) the renderer saw a fixed 2.5 seconds, with and without the overhang. Six bridge views were identical. The other two had one and two changed pixels respectively, by one channel level. The first 24 rows containing the FPS counter were excluded from the measurements. The [viewer](review.txt) uses full frames with lossless compression.

Human approval of the fitted banks, boulder silhouettes and the transition to the shelf remains open. Check the source, both river types and the previous scene in the viewer. The interior and boundary courses have different viewing angles relative to the water.
