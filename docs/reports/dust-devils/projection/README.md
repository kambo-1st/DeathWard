# Dry cliffs in the expedition

16 December 2026 · [Compare three locations](compare.html) · [Plan](../../../dust_devils_transfer.md) · [Earlier ground measurement](../ground-contact/README.md)

Open `E:\Roughshod\canyon-transfer\projection\Play Canyon.cmd` for seed 42. The same folder has **Compare Cliffs.html**. Use **1** for Dust Devils, **2** for the previous Windows build, **3** for the new Windows build and **4** for Linux. The page offers shaded terrain, stone on black and a coverage mask. The smaller copy in this report includes the coverage masks. The 36 full-size views and nine difference counts were verified in desktop Chrome.

On Linux use `build/projection/deathward --canyon-expedition --seed 42 --short-dev`. For example, `python3 scripts/canyon-review.py --root build/projection --site ford` opens the river crossing. The previous Rimrock and Glass builds and their saves remain separate. Use the checkpoints for the selected build.

## How the rock meets the sand

Dust Devils `ffc1a9f` builds the first slope from the original triangle fan in `canyon.js`, with vertices below the sand. The top of the ground box in `main.js` sits at −0.05. Roughshod previously projected the lower parts onto the walking plane at 0 and drew that as a second floor. The [corrected browser comparison](../ground-contact/README.md) exposed the missing stone.

The main renderer now draws each original shelf triangle once. All its clipped rock pieces fade together. The original sand elevation receives shadows with Roughshod’s soil texture, colour and tracks. The 410 × 410 top extends when needed to support larger generated layouts. The orthographic play camera uses the source depth interval from 0.1 to 150. It restores the previous interval before leaving the view.

The closed contact mesh remains at walking height. Native collision, aiming and placement use that surface. This preserves the small vertical offset between the logical floor and visible dry sand. A carved bank, wet edge or pit blocks restoration of an overlapping rock triangle. The vertices at the edge of those cuts stay on their original surface. Check the player’s boots, the wagon wheels, the stair foot and any close view of props on flat sand in play.

## Desktop comparison

The two builds were captured at the same 42 cameras as the [previous audit](../ground-contact/README.md). Desktop Chrome 158.0.8127.108 on the RTX 4070 Ti SUPER rendered the source with two samples per pixel. Each set covers 43,008,000 pixels. These counts describe the silhouette. They do not measure shading, animation or the whole game.

| Metric across 42 views | Windows before | Windows now | Linux before | Linux now |
| --- | ---: | ---: | ---: | ---: |
| Pixels with unequal rock coverage | 109,644 | 97 | 109,644 | 98 |
| Pixels switching fully between sand and rock | 69,295 | 0 | 69,295 | 0 |
| Mean colour error at the edge with native sand | 14.815 | 10.838 | 13.988 | 9.917 |
| Mean colour error at the edge with black sand | 13.773 | 1.408 | 12.963 | 0.477 |
| Mean colour error in the rock interior | 0.239 | 0.223 | 0.152 | 0.136 |

The errors use the 0–255 channel scale. Edges use the three-by-three neighbourhood of the source silhouette. Interior rock requires a seven-by-seven patch of rock. Each of the four comparisons improved in all 42 views per desktop. The largest remaining difference is seven pixels in one view. Each differs by one of the two coverage samples. [Windows](win.tsv) and [Linux](linux.tsv) give per-view measurements.

All five direct comparisons of the first shelf’s triangle stream matched the pinned source, including vertex order within each triangle and the faces that lie wholly below the walking surface. They contain 820, 820, 576, 850 and 1,123 triangles. The first two use different cameras on the same layout. The [Windows](win-geometry.md) and [Linux](linux-geometry.md) checks also match the positive vertex sets of 23 layouts and the ordered walls of 19. All [56 plateau caps](caps.tsv) keep the original 840 triangles. Roughshod still adds 1,685 small triangles to seal the upper rims. Exact colour, coverage and appearance remain open.

### Software browser exception

The separate Linux Chromium run used SwiftShader. It allocated four samples after the same two-sample request. Coverage differences fell from 136,762 pixels to [42,440 against Windows](software-win.tsv) and [42,438 against Linux](software-linux.tsv). Colour errors also fell in every view. The complete-switch check **fails** for both platforms. At pixel (953, 563) in the east landing view at 110% with seed 72, SwiftShader gives no rock coverage. Desktop Chrome and both native builds give full coverage. The first run halted at the Windows assertion. The measurement now reports all failed views at the end and still exits with a failure. No change was made to the game to match this pixel.

## Character visibility

[Compare the three locations](people-review.png) · [42 expedition poses](characters.tsv)

The Windows review folder includes **Compare Characters.html**. Click a crop for the entire frame. The first two columns use a fresh desktop Chrome capture from the pinned Dust Devils game with its original ground, lighting and actors. The second uses the same fitted room dimensions and roads as the expedition. Roughshod keeps the Synty models and animations.

Relative to the original floor, seven of the 42 poses reverse the sign of the local brightness difference on each platform. With matching dimensions, the three west stair differences and one underpass difference disappear. Three remain. A positive value means the surroundings are brighter than the actor. The measurement uses the actor mask and its seven-pixel surroundings. It cannot certify visibility while playing.

| Pose | Fitted Dust Devils | Windows | Linux |
| --- | ---: | ---: | ---: |
| East bridge landing | −9.216 | +1.743 | +1.372 |
| Top of the chute | +6.286 | −1.631 | −2.163 |
| Beside the lantern | +2.063 | −0.331 | −0.875 |

The [earlier measurements](../spurs/README.md) used a software browser and an earlier build. This is a new baseline. It does not isolate a change in clothing or in lighting.

## Game checks

All [40 canyon tests](suite.tsv) passed on [Linux](linux.txt) and [Windows](win.txt). The first 24 ran through CTest. The other 16 used the exact commands and working directories from CTest’s JSON list. Times include concurrent checks. Use these results for regression checks only. The camera test and the binary identity checks ran separately. For a full rerun after rebuilding the test binaries, run `ctest --test-dir build -R '^canyon_' --output-on-failure`, adding `-C Release` on Windows.

- Each platform completed 40 generated floor checks, 900 stair views, 98 floors of navigation with 2,212 crossings, and five campaign replays over 32 floors, 229 fights and 388 room visits. The navigation test skips combat. The campaigns play through fights.
- The entrance fire went out after three shots. Seven other fireplaces took three shots and seven took four. Live and spent contact tests covered the player and enemies. The original mine entry, return trip, river settings, rebuilds, saved choices, rail clearance, routes and both crossings after reload passed.
- The camera test checks that each contact triangle owns an occlusion entry, that clipped rock children fade as one and that the camera’s clip range is restored. The Linux test translation unit was rebuilt after a header changed during the initial compile. The final camera suite used the added assertions.
- The first Windows packaging shell ended while its travel process was still running. Once the process had ended, a separate run regenerated and verified the trip and landing. The staged executable matches the tested binary. Both Windows and Linux review folders contain fresh checkpoints. No older package was replaced.

Human review of both crossings, dry ground contact, shadows, actor visibility and map readability remains open. The ordinary hub and GDS routes remain separate.

## Reproduce the comparisons

Use the [ground contact commands](../ground-contact/README.md#reproduce) to create the `source` directory. Put the native captures from `d04e8495` under `before-win` and `before-linux`. Run each current test executable with `--cliff-contours OUTPUT SOURCE`, using platform-native paths, to produce `result-win` and `result-linux`. For the earlier build the uncut diagnostic needs the same first five raw source buffers. The optional uncut image still uses the fitted contact plane. All silhouette measurements here use the native coverage files, never that diagnostic image.

```bash
report=docs/reports/dust-devils/projection
python3 "$report/measure.py" "$ROOT" "$ROOT/desktop-results"
python3 "$report/gallery.py" "$ROOT" "$ROOT/gallery" --full
mkdir "$ROOT/software"
cp "$ROOT/source/views.json" "$ROOT/software/"
node scripts/canyon-cliff-reference.mjs "$ROOT/software" ../test-isaac --contours --source-ground
python3 "$report/measure.py" "$ROOT" "$ROOT/software-results" --software
```

For the geometry checks put the files from the browser and one native directory together, retaining the native `views.json`. Run `python3 scripts/canyon-cliff-metrics.py FOLDER --exact` and `python3 scripts/canyon-cliff-caps.py FOLDER` for each desktop. The native contour pass also compares the five first-shelf streams to the uncut source files.

For each of `pursuit`, `span`, `underpass` and `visibility`, use the corresponding test executable with `--canyon-GROUP ROOT/people-OS/GROUP --expedition`. Use `linux` or `win` in place of OS. Under WSL the following captures both original and fitted browser scenes with the native Windows GPU.

```bash
for group in pursuit span underpass visibility; do
    out="$ROOT/people-browser/$group"
    mkdir -p "$out"
    cp "$ROOT/people-linux/$group/"{actors,floor}.json "$out/"
    flags=()
    if [ "$group" != visibility ]; then flags+=("--$group"); fi
    for scene in original fitted; do
        if [ "$scene" = fitted ]; then flags+=(--fit-basin); fi
        "/mnt/c/Program Files/nodejs/node.exe" "$(wslpath -w "$PWD/scripts/canyon-actors-reference.mjs")" \
          "$(wslpath -w "$out")" "$(wslpath -w "$(realpath ../test-isaac)")" --chrome "${flags[@]}"
    done
done
python3 "$report/characters.py" "$ROOT" "$ROOT/characters.tsv"
python3 "$report/people-gallery.py" "$ROOT" "$ROOT/gallery"
```
