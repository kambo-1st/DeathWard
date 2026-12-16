# Desktop cliff comparison

**Correction, 16 December.** This report uses a fitted sand plane at 0. The [original Dust Devils ground box](../ground-contact/README.md) exposes more of the lowest shelf. The 101-pixel figure applies only to the fitted comparison.

16 December 2026 · [Switch browsers and builds](compare.html) · [Measured results](checks.txt) · [Windows](win.tsv) · [Linux](linux.tsv)

**Recommended for playtesting.** On Windows open `E:\Roughshod\canyon-transfer\rimrock\Play Canyon.cmd`. On Linux run `build/rimrock/deathward --canyon-expedition --seed 42 --short-dev`. Use the saves supplied with this build. **Review.html** in the Windows folder has ten optional checks and exports notes.

## Why the reference changed

Dust Devils at `ffc1a9f`, line 329 of `canyon.js`, requests two samples in its half-float scene buffer. The earlier capture ran in Chromium with SwiftShader. Its driver allocated four, and [Relief](../relief/README.md) requested four to match. The same source in desktop Chrome on the RTX 4070 Ti SUPER actually gets two. The initial desktop probe stopped at our old four-sample assertion. The capture now checks the source request and the selected backend's actual allocation independently. The 28 position files and 19 wall files were identical between browsers.

Rimrock requests two in the main game. The existing linear-light resolve, contact shadows and translucent deck use the number actually allocated. The test checks a separate two-sample depth allocation and the fraction of light from one covered sample in two window sizes. Game settings, palette, materials, collision, saves and combat rules retain their existing owners. No new setting is needed for the graphics driver's sample allocation.

## Matched renders

The 42 views cover 23 dry surveys with identical cameras. They use the actual donor terrain fitted to the selected Roughshod dimensions. The two native builds ran on the same GPU in Windows and Linux under WSL. The original software comparison remains alongside the desktop result. For each pixel we compare rock coverage before grading in quarter-pixel units. Overlap is the sum of lesser coverages divided by the sum of greater coverages.

| Reference | Sepia pixels with unequal coverage | Rimrock pixels with unequal coverage | Sepia overlap | Rimrock overlap |
| --- | ---: | ---: | ---: | ---: |
| Chrome · RTX 4070 Ti SUPER | 42,322 | 101 | 99.95544% | 99.99982% |
| Chromium · SwiftShader | 23,004 | 42,794 | 99.97880% | 99.95522% |

Both native platforms gave the same coverage counts. Of the 43,008,000 pixels in the desktop comparison, none switched from completely covered to completely uncovered. In the [101 residual pixels](residual.tsv) the coverage differs by one of two samples. Nine of those pixels have a possible sample position within 0.02 pixels of a projected upper wall edge. In all nine the game fills a sample left open in the browser. The distance is consistent with the [existing rim closure](../cornice/README.md). Distance alone cannot establish cause. Seventeen differences occur on layouts without plateaus. The other 75 lie farther from the upper rim.

### Average absolute colour error against desktop Chrome

| Region | Windows, Sepia → Rimrock | Linux, Sepia → Rimrock |
| --- | ---: | ---: |
| Edge with the selected Roughshod sand and tracks | 11.519 → 10.805 | 10.718 → 9.937 |
| Same edge with black ground in both renders | 4.055 → 1.387 | 3.565 → 0.480 |
| Interior rock | 0.369 → 0.223 | 0.285 → 0.136 |

The scale runs from 0 to 255. The edge is the three-by-three neighbourhood of the reference silhouette. Interior rock requires a seven-by-seven patch of rock. All three errors fell in all 42 desktop views on each platform. The software comparison got worse, including the interior in all 42 views. We recommend the original request because it follows the source and matches the actual desktop GPU. The extra sealing triangles, colours, remaining edge differences and human visual review stay open.

## Playable checks

[Windows logs](win.txt) · [Linux logs](linux.txt) · [Review all ten areas](../review.html)

Each desktop passed [all 40 canyon tests](acceptance.md#test-results), including the original group of 26. The first Windows run reported two timeouts after a gap of nearly nine hours. Both passed separately on the same executables. The five campaign replays covered 32 floors, 229 fights and 388 public room visits. The two Roughshod river types retained 16 boundary and 20 interior checks. Three shots put out the entrance fire. All 14 other fire targets went out in three or four shots. The first standalone checkpoint recheck could not open its list. Recreating the list from the ten late-floor slots and the ambush restored that check. Both systems reopened all 11 checkpoints. The visitor flow, tuning, private saves and late-floor launches are included in the logs.

### Fresh experiment and resume

The [startup checks](settings.txt) used the staged game executables on both systems. A fresh seed 42 campaign loaded a version 3 experiment with an 11-room fixed schedule, 111% room size, two enemy copies, the river and mine mapping off, an extra dynamite chance of 17.25%, 165% zoom and 173% vegetation. The second process passed seed 879 and its 15-room preset with the same save. All four saved profiles equalled the original experiment. Both starts on each platform produced 357,110 terrain triangles, 127 chunks, 8,340 instances and 587 plants. Changing the expected population to one made the check fail as intended.

To repeat on Linux run these commands from the repository with a fresh empty directory in `RUN`. Close each game normally after the scene appears. The second startup should say that it resumed the saved canyon. On Windows use the matching `cmake\Release\deathward.exe`, build folder and paths. Keep the two standard output logs in plain text.

```bash
check=docs/reports/dust-devils/rimrock/settings.py
python3 "$check" build/rimrock --write "$RUN/experiment.json"
build/rimrock/deathward --canyon-expedition --short-dev --mute --seed 42 --overrides "$RUN/experiment.json" --save "$RUN/campaign.save" >"$RUN/log0.txt"
cp "$RUN/campaign.save" "$RUN/initial.save"
build/rimrock/deathward --canyon-expedition --short-dev --mute --seed 879 --overrides build/rimrock/presets/879-15-150.json --save "$RUN/campaign.save" >"$RUN/log1.txt"
python3 "$check" build/rimrock --check "$RUN"
```

The separate `deathward_gds_tests --canyon-expedition` run on each system exercises live Apply, JSON save and reload, a fixed-count descent and retry after death. These tests do not simulate typing in the desktop editor.

## Reproduce

Use the Sepia test binary at `d863c959` and the current test binary beside their respective game assets. Set `ROOT` to an absolute, fresh output directory. Generate a camera manifest, then run both references. The second command that invokes Node uses the installed Windows Chrome through Windows Node and Playwright. Check the renderer and sample lines before comparing results.

```bash
mkdir -p "$ROOT/hardware" "$ROOT/reference"
build/deathward_gds_tests --cliff-floor-audit "$ROOT/manifest"
cp "$ROOT/manifest/views.json" "$ROOT/reference/"
cp "$ROOT/manifest/views.json" "$ROOT/hardware/"
node scripts/canyon-cliff-reference.mjs "$ROOT/reference" ../test-isaac --contours
"/mnt/c/Program Files/nodejs/node.exe" "$(wslpath -w "$PWD/scripts/canyon-cliff-reference.mjs")" \
    "$(wslpath -w "$ROOT/hardware")" "$(wslpath -w "$(realpath ../test-isaac)")" \
    --contours --chrome --two-samples
```

For each platform run `deathward_gds_tests --cliff-contours OUTPUT HARDWARE` once per build, using the platform's native paths. HARDWARE is the hardware reference directory. Name the four output directories `before-win`, `before-linux`, `result-win` and `result-linux` inside the root. This particular comparison checks four samples before and two afterwards. Keep separate results for other driver configurations.

```bash
report=docs/reports/dust-devils/rimrock
python3 "$report/measure.py" "$ROOT" "$ROOT/report"
python3 "$report/residual.py" "$ROOT" > "$ROOT/report/residual.tsv"
python3 "$report/gallery.py" "$ROOT" "$ROOT/report"
cp "$report/compare.html" "$ROOT/report/"
```
