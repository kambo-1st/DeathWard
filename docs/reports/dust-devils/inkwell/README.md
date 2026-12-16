# Inkwell · The northwest road

[Compare the map edges](compare.html) · [See the post-boss map](northwest-inbound.png) · [Review all ten decisions](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

On Windows open `E:\Roughshod\canyon-transfer\inkwell\Play Northwest.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/inkwell --site northwest --short-dev`.

Press **Esc** to resume, then **M**. Select **Clearing 6** just below the gold boss marker. Look at the first few dashes near the top edge of the map. Press **Enter** to walk there, open the map again and take the road back to the boss room.

The checkpoint uses the actual seed 42 campaign after nine clears and the first boss reward. It opens a private copy with eight earned half-hearts. The automated test reopened the save, clicked both pins, started travel with Enter and reached both rooms without a health change or another clear. **Play Route.cmd** still starts the bridge and chute trip. **Play Canyon.cmd** starts or resumes the full campaign. Keep older saves with their own builds.

## What changed

The [earlier route tests](../stencil/README.md) stayed in the transparent center of the map. In Dust Devils at `ffc1a9f`, the CSS gradient on `#valley:after` covers the terrain and SVG road together. The room pins sit above it. Roughshod previously applied the gradient only to the terrain.

The [map renderer](../../../../src/render/CanyonMap.cpp) now applies the [same gradient](../../../../src/render/CanyonMapInk.hpp) to the route and its drop shadow. The gradient uses the source center at 46% on both axes and stops at 42%, 79% and 100% of the farthest-corner ellipse. The colour transform is affine, so applying it to both layers before blending preserves the cached terrain and the road’s alpha. The gameplay rules, controls, exports and quick minimap have no changes.

## Measurements

[All routes](routes.tsv) · [Light and shadow separately](shadows.tsv) · [Checks](checks.txt)

Each desktop has three northwest trips and three center trips at ten window sizes from 640 × 480 to 3840 × 2160. The comparison runs the original SVG, CSS, projection and itinerary against the same exported room graph, discovery state and terrain photograph. The baseline uses the Shale game code with the added test routes. The two platforms use separate reference captures. The interactive crops show the northwest road. For the longer ridge trip, measurements include the entire shaded part of the trip.

| Mean across 60 northwest views | Shale | Inkwell |
| --- | ---: | ---: |
| Whole route RGB error out of 255 | 1.766 | 1.065 |
| Shaded section RGB error | 2.634 | 1.162 |
| Whole route with shadow, intersection over union | 96.26% | 96.31% |
| Shaded section with shadow, intersection over union | 94.84% | 94.92% |
| Shaded section light stroke overlap | 98.51% | 98.51% |

Colour error fell in all 60 comparisons. Whole-route overlap including the shadow rose in 34, fell in 18 and held steady in eight. The lowest whole-trip overlap was 85.29%. The [640 × 480 outbound view](compare.html#linux-outbound-640x480) had 79.72% overlap on just the shaded section. The 60 center routes and all 120 unselected images matched pixel for pixel outside the live FPS panel. All eight terrain photographs matched.

The [measurement script](../../../../scripts/canyon-route-metrics.py) compares changes between selected and unselected frames outside pin outlines. The threshold is a change larger than 12 in any channel. The separate light check uses positive changes. Restricting the shaded sample to pixels where the source brightened by more than 12 gave mean error of 6.082 before and 2.163 after. For source pixels where no channel increased and one darkened by more than 12, error fell from 0.576 to 0.568.

## Checks and limitations

[Windows](win.txt) · [Linux](linux.txt)

The two platforms each passed 24 selected suites including the new perimeter regression. Five campaign replays per desktop covered 32 floors, 229 fights and 388 public room visits. The actor records, exits, 150 entry measurements and eight resumed fight outcomes matched Shale. The visitor, editor, save, river and fireplace checks also passed. The 20 launch checks per desktop cover Northwest, Route, Perch, both river types, Camp, Fireplaces, Ambush, ten late-floor starts and two dry layouts.

The first texture check treated final opacity as proof of full stroke coverage. A 254-alpha dash edge reached 255 when composited with the shadow on both desktops. The revised check tests the upper colour bound on every opaque pixel and requires full-colour samples inside the transparent center and two parts of the gradient. The paired screenshots measure the whole rendered result. A separate compilation error in the new trip test was fixed by supplying the live mine visibility setting. The initial staging controller stopped before the launchers were ready. Fresh staging checks used the finished folders.

The renderer still has differences in antialiasing and faint shadows. Native pins, Synty assets and font choice remain visible in the comparison. The full-map and quick-map appearance in play still need human review.

## Reproduce the northwest comparisons

Use the [Stencil prerequisites](../stencil/README.md#reproduce). The test with no output path checks the texture directly. Each comparison directory must be fresh. For the 720p through 4K set add `--displays` to the capture, reference and measurement commands.

```sh
ctest --test-dir build -R '^canyon_route_perimeter$' --output-on-failure
out=/mnt/e/Roughshod/canyon-transfer/checks/my-northwest-comparison
build/deathward_gds_tests --canyon-routes "$out" --perimeter
node scripts/canyon-atlas-reference.mjs "$out" ../test-isaac --routes --perimeter
python3 scripts/canyon-route-metrics.py "$out" --perimeter
python3 scripts/canyon-route-metrics.py "$out" --perimeter --shaded
```

[compare.py](compare.py) assembles the gallery from `before` and `after` folders with `linux` and `win` subfolders. Each holds captures named `rim`, `rim-extra`, `center` and `center-extra`, the matching TSV outputs and two additional `-shaded.tsv` tables for the perimeter. The center sets omit `--perimeter`. The extra sets use `--displays`. Generate the reference in the corresponding before directory and supply it to the after measurement with `--reference`.
