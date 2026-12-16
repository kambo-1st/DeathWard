# Quill · Read and follow the map

[Compare the map frames](compare.html) · [Ten playable checks](../review.html) · [Transfer progress](../../../dust_devils_transfer.md)

Open `E:\Roughshod\canyon-transfer\quill\Play Northwest.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/quill --site northwest --short-dev`. Press **Esc** to resume and **M** for the map. Select **Clearing 6** below the gold boss marker, check the destination, then press **Enter**. Try the return trip. **Play Canyon.cmd** starts the complete expedition.

## Legibility

Roughshod uses its own typeface. The shared font sampler mixed neighbouring mip levels and blurred short labels on the map. The [full map](../../../../src/render/CanyonMap.cpp) now averages 16 alpha samples within each screen pixel from the original font atlas. A small contrast adjustment around 50% coverage sharpens the edges. This is a Roughshod rendering choice. It leaves the font metrics, text layout, click targets and shared HUD sampler in place. If the shader fails, the regular font path is still available.

The developer export buttons now confirm **Map saved** or **Terrain saved** so a long filename cannot shrink the confirmation into unreadable text. PNGs still go into the active campaign's `maps` directory. The [junction check](../../../../tests/canyon_junction_checks.hpp) exercises both exports.

[Windows](win.tsv) and [Linux](linux.tsv) each cover six trips at ten window sizes from 640 × 480 to 3840 × 2160. The comparison uses actual game frames before and after the change. The same three panel interiors contained every changed pixel after excluding the variable FPS readout. All seven recorded rectangles in each layout were identical.

| Size | Windows Return edges, Felt → Quill | Linux Return edges, Felt → Quill |
| --- | ---: | ---: |
| 640 × 480 stress case | 32.08 → 42.39 | 32.08 → 42.39 |
| 1024 × 768 | 32.08 → 42.39 | 32.08 → 42.39 |
| 1280 × 800 | 30.72 → 39.43 | 30.72 → 39.43 |
| 1920 × 1080 | 29.19 → 35.53 | 29.19 → 35.53 |

These values measure the root mean square of differences in displayed brightness between adjacent pixels inside the Return button. The button contains the same text throughout. The [measurement](../../../../scripts/canyon-map-lettering.py) isolates the change in edge contrast. It cannot determine whether a person can read a caption comfortably. The gallery preserves the native pixels with lossless compression.

## Following the displayed route

The [route check](../../../../tests/canyon_atlas_checks.hpp) compares the actual drawn layer's ordered passages with the walkable selection on a separate copy of the same seed 42 floor. Debug commands clear the relevant encounters before the test. The walking controller then moves the player with normal simulation steps. Every room change must cross the next pair of rooms in the preview. Each walk must end in the selected room without another clear, death or pending movement.

| Trip | Passages | Windows and Linux simulation ticks |
| --- | ---: | ---: |
| Northwest outbound | 1 | 723 |
| Northwest return | 1 | 134 |
| Ridge to northwest | 3 | 1,437 |
| Climb and cross | 3 | 1,306 |
| One-way drop | 1 | 371 |
| Return by the stair | 2 | 964 |

The player can detour around local obstacles. This verifies room order and arrival. It does not claim that every footstep lies on the painted line. The start points are the room's debug arrival positions, which can be at an entrance or near the room centre.

**Remaining differences.** All 120 reports from the [pinned Dust Devils map](../../../../scripts/canyon-atlas-reference.mjs) and all 60 additional shaded-region checks retained their prior route metrics. The small northwest route still has [faint shadow differences](../umber/compare.html#linux-outbound-640x480). Quick map alignment, fog, lettering preference and visual approval remain open. The Dust Devils screenshots use its own objective text and typography.

## Repeat the comparison

Use a distinct output directory for each build and flag combination. Capture the old executable into `$before` and the new one into `$after`. The reference script uses the sibling Dust Devils checkout at the pinned revision. For the other trips, repeat without `--perimeter`. Add `--displays` to both test and reference commands for the additional five window sizes.

```bash
"$felt_tests" --canyon-routes "$before" --perimeter
"$quill_tests" --canyon-routes "$after" --perimeter
node scripts/canyon-atlas-reference.mjs "$before" ../test-isaac --routes --perimeter
python3 scripts/canyon-map-lettering.py "$before" "$after"
python3 scripts/canyon-route-metrics.py "$before" --reference "$before" --perimeter
python3 scripts/canyon-route-metrics.py "$after" --reference "$before" --perimeter
```

## Gameplay checks

[Windows records](win.txt) · [Linux records](linux.txt) · [Fireplace behavior and saves](../felt/README.md)

Each desktop passed all 26 selected canyon tests, the save checks, and the separate visitor, input and tuning checks. The crossing test covered 16 boundary and 20 interior sites. At the entrance three shots put out the fire. The test reloaded saves with a damaged fire and a spent one. At 14 other approaches the player extinguished the target in three or four shots. The contact checks covered lit and spent fires separately. The five replay seeds on each platform covered 32 floors, 229 fights and 388 public room visits. All 1,298 actor records, 64 recorded and replayed floor exits, 150 encounter entries and eight clears after reload matched Felt exactly.

An initial batch runner stopped partway through the campaigns. The interrupted results were kept apart and those campaigns ran again. Windows CTest continued independently. Its original CTest log contains 26 passes for the selected test names. The Linux log collection script also hit a shell parsing error after its final test. I had edited the shared script while Linux was running. I ran both log checks separately and verified all results against the completed test logs.

Each platform passed 24 launch checks on private copies, including the ten late-floor slots and the Northwest, Camp, Fireplaces, Boundary and River scenes. The original saves retained their hashes. The local and Windows review pages passed all ten steps and note export at 390 and 1290 pixels wide. Both galleries loaded all 12 lossless images and passed the zoom and fit checks.
