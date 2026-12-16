# Where the cliffs meet the sand

[Compare the same edge with and without sand colour](compare.html) · [Windows measurements](win.tsv) · [Linux measurements](linux.tsv) · [Test output](checks.txt)

**16 December 2026.** [Relief](../relief/README.md) remains the playable build. This check changes only the capture tools. It isolates the cliff edge in all 42 dry views on both desktops. The [browser reference](../../../../scripts/canyon-cliff-reference.mjs) uses Dust Devils at `ffc1a9f` fitted to the same room and road dimensions. The [desktop tests](../../../../tests/canyon_cliff_checks.hpp) use the main game’s terrain and Original lens. The gallery shows five examples with [crop positions](crops.tsv) chosen from the browser mask alone.

## How much of the colour difference comes from the ground?

The normal views reproduce Relief’s average error in each outline band to six decimals. The second pass keeps the depth of the sand and the sun shadows. It supplies black for ground colour before the lens in both renderers. The sky and lens still affect these pixels. The values below are mean absolute RGB differences out of 255 across the same 214,110 pixels. Each pixel touches both ground and rock in the 3 × 3 reference neighbourhood.

| Ground | Windows | Linux |
| --- | ---: | ---: |
| Roughshod sand and tracks against the plain reference floor | 9.843 | 10.462 |
| Black in both scenes | 2.209 | 3.219 |
| Black, limited to 191,783 pixels with equal coverage counts | 1.367 | 2.474 |
| Black, limited to 22,327 pixels with different counts | 9.440 | 9.618 |

The difference shrank in every view. The [seed 879 entrance](compare.html#entrance-150-rooms15-seed879) still has the largest difference with black ground on each desktop. Keep the chosen Roughshod colour, texture and tracks.

## How much of the pixel does the rock cover?

The last pair in the gallery shows white rock on black ground, before grading. The tests read the actual four-sample scene buffers. Each pixel has a count between zero and four. The [measurement](measure.py) sums the lower of the two counts at each pixel and divides by the sum of the higher counts. It reports the fraction of rock coverage shared by the two images. Equal counts can come from different positions within a pixel.

Windows and Linux produced identical counts. Against Dust Devils the overlap was **99.9788%** overall and at least **99.9489%** in each view. The lowest was [the bend](compare.html#bend-110-floor). Of 43,008,000 pixels, 22,736 differed by one sample, 267 by two and one by three. None switched between fully covered and completely uncovered. The 677 differences outside the original outline band are included. This measure is separate from the [single-sample silhouette](../relief/README.md).

## Does splitting the bottom layer cause the difference?

Roughshod intersects the bottom shelf with the sand and keeps a closed walking surface. Dust Devils extends its faces below the sand. In the five views without elevated rooms, the browser also exported every original triangle, including buried corners. A third desktop pass uploaded those positions unchanged and drew the same 500 × 500 flat ground plane. The sum of absolute differences in coverage counts changed from 2,248 to 2,244 on both desktops. Two views improved and three worsened slightly. Replacing the sealed surface would leave most of this difference in place.

This comparison covers dry terrain. The extra plateau rim faces, residual outline and shading differences, river banks in motion and visual approval remain open. The [fireplace checks](checks.txt) also passed again, including three ordinary shots at the entrance, partial and spent saves, damage to the player and enemies, and 14 lit and spent approaches.

## Reproduce

Use the GDS test executable for each desktop and a fresh output directory. Set `ROOT` to an absolute path. Generate one camera manifest and share the reference folder between the two runs. For Windows use native paths with the Windows executable.

```bash
build/deathward_gds_tests --cliff-floor-audit "$ROOT/reference"
node scripts/canyon-cliff-reference.mjs "$ROOT/reference" ../test-isaac --contours
build/deathward_gds_tests --cliff-contours "$ROOT/result-linux" "$ROOT/reference"
"$WIN_TESTS" --cliff-contours "$(wslpath -w "$ROOT/result-win")" "$(wslpath -w "$ROOT/reference")"
report=docs/reports/dust-devils/contour
python3 "$report/measure.py" "$ROOT" "$ROOT/report"
python3 "$report/gallery.py" "$ROOT" "$ROOT/report"
cp "$report/compare.html" "$ROOT/report/"
```

The coverage check requires the measured four-sample configuration. Run `deathward_gds_tests --canyon-camp` and `deathward_canyon_travel_tests --fires` for the separate fire checks.
