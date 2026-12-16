# Eddy · Sandstone on the bend

[Compare the winding bank](compare.html) · [Layout measurements](surveys.tsv) · [Ten playable reviews](../review.html)

On Windows open `E:\Roughshod\canyon-transfer\eddy\Play Boundary.cmd`. Press Esc, rotate around the waterfall and look along the waterline opposite the landing. The easiest angle in the comparison is **240° behind the waterfall**. **Play Shore.cmd** starts at the boundary bridge and **Play River.cmd** starts at the interior bridge. Their approach saves are independent.

On Linux use `python3 scripts/canyon-review.py --root build/eddy --site inlet --short-dev`. Use `shore` or `ford` for the bridge approaches.

## What was wrong

The boundary river bends away from the straight line through the bridge. Roughshod carved the correct terrain, then used the bridge line to decide which faces to paint with the low bank’s sand. On seed 14 this left dark triangles in a band of orange sandstone. In the 240° view, the face at pixel (50, 245) sits 1.13 units above the floor on the cliff side. It retained its source tint of (252, 149, 68) but rendered as ground. Adjacent faces with the same tint rendered as rock.

[CanyonTerrain.cpp](../../../../src/world/CanyonTerrain.cpp) now carries the bank identity from Roughshod’s nearest channel segment when it evaluates each vertex. A linear midpoint on a shared edge inherits the low bank when both endpoints belong to it. A face that still rises on the cliff side keeps the original Dust Devils sandstone. Ground-level faces and the low outer shore keep Roughshod sand. This uses the existing river sample. It adds no search, random draw or tuning field.

## What changed in the game

The [regression](../../../../tests/canyon_travel_tests.cpp) checks both materials on the final stitched mesh. Running it with Umber’s game library from `bdbdf07d` reproduces the failure at seed 14 and 75% room size. The test samples originally tinted triangles with a highest vertex from 0.05 to 1.4 units. All three vertices must be on the same side of the channel. The inside sample extends two units beyond the local half-width and the outside sample extends five.

| Linux survey | Umber | Eddy |
| --- | ---: | ---: |
| Sand on 85,571 raised cliff samples | 73,253 | 0 |
| Sandstone on 110,565 low bank samples | 0 | 0 |
| Stitched triangle count | 14,506,893 | 14,506,893 |

Each of the 36 layouts had the same vertex fingerprint across builds, including all 16 boundary and 20 interior layouts at 75%, 110%, 111% and 150%. The diagnostic starts at 14695981039346656037 and visits each face, vertex and XYZ float in stored order after stitching. It XORs each float’s unsigned 32-bit representation into the accumulator and multiplies by 1099511628211 modulo 2⁶⁴. This checks positions and ordering. The material flag is deliberately measured separately.

A separate Umber check sampled the lowest world-space vertices of 32 original Synty plant roots near the boundary and 36 near the interior. All intersected the local bank or spillway overhang. Measuring only the riverbed under the overhang gave a misleading gap of 2.44 units on one shrub. No plant or shadow moved in this change.

## Motion review

For the five fresh videos on Windows, open `E:\Roughshod\canyon-transfer\eddy\Review\water\compare.html`. Use the **Boundary river** tab to compare the original Dust Devils cascade with the current boundary river. **Interior river** shows the stream backed by an overhang. **Walk both bridges** shows side-by-side round trips with the gameplay camera. The two spans have different lengths and the shorter trip holds at the end. The viewer passed playback, pause, speed, frame step, end, restart and return-link checks at 1290 and 390 pixels wide.

The Dust Devils camera and both inspection cameras turn through 120 matching headings at 3° intervals. The walk captures are separate. They use the normal controller, with one capture per two gameplay ticks. Each bridge registered one entry and one exit in each direction without a room or health change. The interior took 112 ticks each way and the boundary took 175. The fresh source extraction from `ffc1a9f` matched all 605 original local landmark pieces on both platforms to within 0.000000479. The fitted river courses, cliff positions, bridge spans and selected Synty models differ by design. That transform check alone says nothing about a particular fitted bank.

At 240°, pixel (50, 245) on the inner slope changed from (181, 93, 59) to (233, 166, 76). Its largest channel difference from the rock at (50, 205) fell from 69 to 4. The water below at (50, 315) stayed (63, 125, 127) on both desktops. The [comparison](compare.html) uses lossless captures and includes the frame counter. The [per-frame measurements](frames.tsv) use the original 1280 × 800 readbacks before video compression and omit the first 24 rows containing that live counter.

Across 466 interior frames on the two desktops, two pixel samples differed by two channel levels. They were in Windows walk frame 34 and Linux orbit frame 77. All other differences were one level or less, so these captures are not pixel-identical. On the boundary river, differences above 12 levels appeared at 80 of 120 inspection angles on each platform, and in 22 Linux and 23 Windows walking frames. The largest affected region occurred near 264°. These are before-and-after measurements. The figures do not establish exact parity with the original scenery.

## Regression checks

[Linux](linux.txt) · [Windows](win.txt)

Each desktop passed 26 canyon suites plus the two geometry and vegetation checks. The seam test includes 78 surveys. Within its 19 boundary surveys it checked 105,071 raised faces and 136,869 low faces per platform. This includes three additional layouts beyond the before-and-after table. Both desktops also passed the visitor and editor checks, six save checks, and 16 boundary and 20 interior traversals covering 5,482 deep and 1,622 shallow samples. The original fire contact tests still show the player losing a half-heart and the spider losing 10 HP at a lit fireplace. Spent fireplaces caused neither injury.

Each build also passed 24 launch checks and reopened all 11 selected checkpoints. The five campaigns with normal damage covered 32 floors, 229 fights and 388 public room visits per platform. Recorded actors, exits, 150 entry measurements and eight resumed fight outcomes matched Umber.

## Reproduce

Run the following on each platform from its matching build. Use fresh scratch directories. For Umber, capture both walks and orbits under `$out/linux` and `$out/win` with that build’s saved sites. For Eddy use the commands below, substituting `win` for `linux` on Windows. The source script reads the pinned commit in the companion repository.

```sh
ctest --test-dir build -R '^canyon_(river_seams|ford|river_map|river_coverage)$' --output-on-failure
native="$out/new-linux"
build/deathward_gds_tests --canyon-ford "$native/sites"
build/deathward_gds_tests --canyon-river-motion "$native/sites" "$native"
mkdir -p "$out/source"
cp "$native/sites/ford.tsv" "$out/source/"
node scripts/canyon-ford-reference.mjs "$out/source" ../test-isaac --orbit
python3 docs/reports/dust-devils/eddy/check.py "$out" "$out/frames.tsv"
python3 scripts/canyon-river-motion.py "$out/new-win/sites" --source "$out/source" \
    --motion "$out/new-win" --output "$out/clips"
```

For offline playback, copy the [river viewer](../current/compare.html) to the clips folder alongside the five WebM files. The staged Windows viewer uses the Eddy label and a link back to its own review page.
