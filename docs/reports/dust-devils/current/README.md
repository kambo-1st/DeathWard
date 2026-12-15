# Current · The bridge and the two river courses

[Watch both crossings and compare the waterfalls](compare.html) · [Review all ten areas](../review.html)

On Windows, open `E:\Roughshod\canyon-transfer\current\`. Run **Play River.cmd** for the interior bridge or **Play Shore.cmd** for the boundary bridge. **Play Falls.cmd** starts beside the interior cascade. **Play Boundary.cmd** looks back at the boundary cascade. Press Esc to resume.

## Water colour

Dust Devils at `ffc1a9f`, `main.js`, draws the river in `landmark(12)` with a constant `0x08777e` surface and individual reflection shapes. Roughshod also varied the canyon water brightness by up to 3.5% with a sine wave driven by the desktop clock. That created different images of the same paused scene. [CanyonWater.cpp](../../../../src/render/CanyonWater.cpp) now uses the fixed gain for the transferred canyon. The other Roughshod water shader retains its animation.

The bed, both bank profiles, movement depth, river setting, light shallow-water cue and [reflections fitted along the channel](../../../../src/render/CanyonFordMesh.hpp) remain in Roughshod. Source and fitted cameras face the same compass direction on each frame. Watercourse lengths, bridge orientations, spillway widths, cliff positions, native Synty rock shapes and vegetation differ. The source layout check compares all 605 pieces **before** fitting. It cannot certify the bank joins.

## Results on 15 December

[Pixel measurements](checks.txt) · [Windows](win.txt) · [Linux](linux.txt) · [Playback and review controls](review.txt)

| Fixed camera | Previous Linux pixels changing by more than one level | Current Linux | Current Windows |
| --- | ---: | ---: | ---: |
| Interior bridge | 36,772 | 0 | 0 |
| Boundary bridge | 103,753 | 0 | 0 |

The previous readbacks used the Linux libraries from `18c553b2` with the added second capture. The game state and camera stayed fixed for a 0.6-second wait between draws. The readback excludes the top 24 rows containing the FPS counter. Windows repeated both views exactly. Linux changed one pixel on the interior bridge and two on the boundary bridge by one channel level. The cause of those three changes is unknown. The largest source component transform difference on either desktop was below 0.0000005.

* Each platform took 112 ticks each way on the interior bridge and 175 each way on the boundary bridge. Each leg had one entry and one exit. Health and room stayed unchanged. The two Windows clips retain the different speeds of progress across the two spans.
* The 120 matching camera headings on each river expose the front, back and sides of the waterfall. The four quarter-turn headings also agree with the independent native inspection views to within a mean maximum-channel difference of 0.112 out of 255. This last number compares two native captures of each site. The original source has a straight river. The review clips show the differences in the fitted terrain.
* The interior outlet is tucked into the cliff. From the side, the boundary outlet looks like a short outcrop surrounded by water on three sides. The boundary river must keep flowing past it. Human review of the silhouette, the shadow under the lip and both landings remains open.
* Both platforms passed 22 selected suites and the Game and Renderer regression. Four normal-damage replays covered 24 floors and 171 fights on each platform. The three recorded campaigns retained matching enemy and floor-exit rows from Denim. The save schema still has 236 records and 2,457 fields. Both desktops passed 30 contact checks at fires and 19 private launch checks. Four extra Windows starts included Play Canyon and the layout check covered two choices in one launcher. All 22 Windows launcher names are represented.
* The first compilation of the new test missed the namespace on a check and assigned an optional direction to a vector. Both builds passed after correcting the test. The two launcher drivers were interrupted with exit 143 after 13 Windows and 11 Linux checks. After closing the outstanding private Windows game, the remaining six Windows and eight Linux checks passed. The earlier interrupted windows do not count as passes.

## How to repeat the checks

Use a fresh scratch directory with room for the original PNGs. The reference script reads the pinned Dust Devils source, including its original lighting, drawing order and procedural landmark. The camera turns with the scene clock fixed. The native walk uses the movement controller from each saved approach, one simulation tick per sixtieth of a second and one capture every two ticks. The camera follows normally on the walk. The 120 waterfall views rotate in three-degree steps around a target 1.3 units above each outlet. The orbit is an inspection camera. The two walks use the game camera.

```sh
out=/mnt/e/Roughshod/canyon-transfer/checks/river-repeat
mkdir -p "$out/tmp"
export TMPDIR="$out/tmp"
build/deathward_gds_tests --canyon-ford "$out/sites"
build/deathward_gds_tests --canyon-river-motion "$out/sites" "$out/motion"
node scripts/canyon-ford-reference.mjs "$out/sites" ../test-isaac --orbit
python3 scripts/canyon-river-motion.py "$out/sites" --source "$out/sites" --motion "$out/motion" --output "$out/clips"
cp docs/reports/dust-devils/current/compare.html "$out/clips/"
```

The Python check uses Pillow and NumPy on the original 1280 × 800 readback. Encoding the 960 × 600 WebM previews also uses imageio-ffmpeg. The [game tests](../../../../tests/canyon_site_checks.hpp) check both entries and exits on each round trip, player health, encounter continuity and spillway framing. The [linked shader check](../../../../tests/canyon_camera_checks.hpp) also verifies that the canyon water program loaded and has no active desktop-time input.
