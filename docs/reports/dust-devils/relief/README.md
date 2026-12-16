# Relief · Cliff edges at gameplay zoom

[Compare 15 views](compare.html#mouth-110) · [Canyon playtest](../review.html) · [Transfer decisions](../../../dust_devils_transfer.md)

**16 December 2026.** On Windows, open `E:\Roughshod\canyon-transfer\relief\Play Canyon.cmd` to play the integrated expedition. Try **Play Junction.cmd** for the dry bend, **Play Perch.cmd** for the stair lip, and **Play Boundary.cmd** and **Play River.cmd** for the two river profiles. On Linux use `build/relief/deathward --short-dev --canyon-expedition --seed 42` or `python3 scripts/canyon-review.py --root build/relief --site perch`.

## What the browser actually draws

In `canyon.js` at `ffc1a9f`, Dust Devils requests two samples per pixel on the linear scene target. The [browser capture](../../../../scripts/canyon-cliff-reference.mjs) now reads the bound framebuffer just before the first scene draw. Chromium with ANGLE and SwiftShader [reported four samples and half-float colour](driver.txt). The first two images and their silhouette masks were byte-identical with and without that measurement. The sample count can vary on other drivers.

The previous Roughshod build used two samples on both test desktops. [PostProcess](../../../../src/render/PostProcess.cpp) now requests four for the Original canyon view and retains two for the other canyon styles. The contact shadows and translucent trestle read the actual sample count from the depth buffer they share. Switching styles releases those dependent layers together. Ordinary views retain their existing render targets. This change adds no user setting. The existing style selection remains editable and exportable.

The [render checks](../../../../tests/canyon_dust_checks.hpp) measured four samples in Original, two in Cel and four on return, both before and after a resize. A single covered colour sample contributes one quarter of the linear light in Original. The existing contact, trestle, deck cover and dust tests passed. Four samples use more memory and bandwidth. Performance on the exhibition laptops and hardware limited to fewer samples remains unmeasured.

## Matched cliffs

Each desktop has 42 paired views of 23 dry surveys at 1280 × 800. The browser uses the actual Dust Devils generator fitted to the same room and road inputs. The [measurement script](measure.py) reuses the [Prism comparison](../prism/compare.py). The table shows mean absolute RGB differences from Dust Devils out of 255, weighted by pixels. Lower is closer.

| Region | Windows, Spurs → Relief | Views improved | Linux, Spurs → Relief | Views improved |
| --- | ---: | ---: | ---: | ---: |
| Shared rock | 0.31263 → 0.16485 | 42/42 | 0.35649 → 0.25562 | 42/42 |
| Three pixels inside the shared rock | 0.29611 → 0.15008 | 42/42 | 0.33841 → 0.23792 | 42/42 |
| Strong interior edges | 2.38799 → 0.74517 | 42/42 | 2.66666 → 1.26378 | 42/42 |
| Both sides of the sand boundary | 10.19380 → 9.84304 | 41/42 | 10.62494 → 10.46168 | 35/42 |

Strong edges span more than 24 brightness levels in a 3 × 3 window in the reference. Each platform has 1,325,905 such pixels. The number of interior pixels with any channel more than eight levels off fell from 252,820 to 60,997 on Windows and from 273,326 to 100,525 on Linux. [Windows measurements](win-rock.tsv) · [Linux measurements](linux-rock.tsv)

The separate boundary measure uses all 214,110 pixels whose 3 × 3 neighbourhood includes both land and rock in the reference mask. It also picks up the requested Roughshod ground colour, sand texture and tracks. The largest increases were 0.151 at the [Windows shelves](compare.html#shelves-110-outline) and 0.216 at the [Linux seed 879 entrance](compare.html#entrance-150-rooms15-seed879-outline). The [gallery](gallery.py) uses the eleven earlier cliff windows and four views centred on the densest parts of the reference outline. All stored crops are lossless. The difference display multiplies the differences by six.

The [Windows](win-cliffs.md) and [Linux](linux-cliffs.md) audits found exact positive-height vertex sets in all 23 surveys. The ordered wall checks passed. Both cap audits reproduced [the earlier triangle report](../prism/caps.tsv) byte for byte, including 840 source top faces and 1,685 additional triangles that close tiny gaps at 2,637 wall joins. All native silhouette masks match Spurs. The lowest mask overlap with the browser is 99.991329%. The [outline audit](../cornice/README.md) explains the remaining sample differences. The new sampling improves the lit image. The extra faces, small silhouette differences and remaining differences in shading still preclude a claim of exact visual equivalence.

## Repeated frames and gameplay

The first run failed the camera test on both desktops and the actor test on Linux. An isolated Linux boar check produced five changed pixels on the first run and one on the next. The [diagnostic captures](repeated-draws.tsv) alternate three Ready draws with three Windup draws. The second and third Ready frames at controller frame 10 differed at five display pixels despite identical pose, state and depth. The table counts changes from the preceding draw. The display count resets at iteration zero for each group. The raw depth and colour counts continue between groups.

The [frame check](../../../../tests/canyon_frame_checks.hpp) now compares disputed pixels with up to eight additional pairs. Each disputed location must reproduce an original RGBA value exactly in both states. At least one pair must also reproduce both complete hat regions exactly in the [camera check](../../../../tests/canyon_camera_checks.hpp). A first revision required the hat to match on every repeat and still failed in a Linux run. The final control preserves the first pair and requires an exact repeat of the entire region. Synthetic tests confirmed that a persistent one-byte change in either pixel format still fails. [The boar check](../../../../tests/canyon_actor_checks.hpp) additionally measures submitted geometry at frames 10 and 35. With helpers disabled, the warning added zero primitives on both desktops. With helpers enabled it added 36. Small frame-to-frame colour differences remain possible.

[Windows results](win.txt) · [Linux results](linux.txt)

All 26 selected canyon suites passed across the initial run and the two focused reruns on each desktop. The logs keep the initial failures. The reruns changed the test harness only. The Windows test build relinked the working executable. The packaged game retains its original scanned checksum and its executable code section matches the relinked file. The Linux game is byte-identical to the packaged copy.

Each platform passed five campaign replays covering 32 floors, 229 fights and 388 room visits. Actor and exit records match Spurs on all five seeds. The three seeds with detailed encounter traces also match on entry and clear. The save, visitor and tuning checks passed. The fire tests covered damage, shooting, partial saves and extinguished fires. River checks included 16 boundary and 20 interior crossings. Each desktop reopened 11 checkpoints and verified 24 launches with private saves. The offline review pages passed link, navigation and notes export checks at 390 and 1290 pixels wide. Human play and visual approval remain open.

## Reproduce the visual comparison

Keep separate builds of Spurs at `1a0616df` and Relief. For each desktop run the following commands with the corresponding test executables and a fresh output root. Use the same camera manifests and share the browser captures between both desktop comparisons.

```bash
"$spurs_tests" --cliff-floor-audit "$root/before-$os"
"$relief_tests" --cliff-floor-audit "$root/after-$os"
"$relief_tests" --canyon-dust
```

Once both sets exist, run the browser reference once and repeat the geometry and image checks.

```bash
node scripts/canyon-cliff-reference.mjs "$root/before-linux" ../test-isaac
for os in win linux; do
  cp "$root/before-linux/"*-dust-devils* "$root/after-$os/"
  python3 scripts/canyon-cliff-metrics.py "$root/after-$os" --exact
  python3 scripts/canyon-cliff-caps.py "$root/after-$os"
done
report=docs/reports/dust-devils/relief
python3 "$report/measure.py" "$root" "$root/gallery"
python3 "$report/gallery.py" "$root" "$root/gallery"
cp "$report/compare.html" "$root/gallery/"
```
