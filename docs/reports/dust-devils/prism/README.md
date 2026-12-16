# Prism · Light on the cliff edges

[Compare the screenshots](compare.html#mouth-110) · [Ten playable checks](../review.html) · [Transfer decisions](../../../dust_devils_transfer.md)

Open `E:\Roughshod\canyon-transfer\prism\Play Junction.cmd`. Walk the entrance bend at 110%, then try 111% in Game Tuning. **Play Perch.cmd** starts above the stairs. **Play Canyon.cmd** opens the expedition. On Linux run `python3 scripts/canyon-review.py --root build/prism --site perch` or `build/prism/deathward --short-dev --canyon-expedition --seed 42`. Keep the Original view selected.

## Why some edges were dark

Dust Devils at `ffc1a9f` requests two samples in `canyon.js lens()`. The [later framebuffer measurement](../relief/README.md) found that the reference browser allocated four. The camera effect reads that result with bilinear filtering. Roughshod shares a display-colour render target across art styles. Wick averaged and filtered the encoded values and decoded the result on each lens tap. At a half-black, half-white edge that gives about 0.214 units of light. Dust Devils expects 0.5.

[PostProcess](../../../../src/render/PostProcess.cpp) now reads the actual sample count of the shared depth buffer, decodes each colour sample, averages the light into a half-float target and feeds it directly to the lens. The dust coverage channel is already linear. The depth resolve, contact shadows, translucent deck and lantern layers retain their own paths. The original ground, assets, controls, gameplay, presets and layout generator are unchanged. The new path uses the existing Original style selection and has no separate tuning value.

The [render test](../../../../tests/canyon_dust_checks.hpp) draws two known colours into different samples of a pixel and reads back the resolved floating-point channels. It checks the source equation, switches to Cel, switches back to ordinary non-canyon rendering, then returns to the Original canyon. Both desktops used two samples. Repeating after resizing recreates the buffers and checks those transitions again.

This corrects the order of operations on the two tested desktops. The scene still uses Roughshod’s materials and shadows and passes through an intermediate half-float encoding. WebGL and desktops lacking a sampleable HDR target retain the earlier resolve. Neither fallback was validated here.

## Matched renders

The [browser reference](../../../../scripts/canyon-cliff-reference.mjs) runs the pinned JavaScript over the same fitted survey and camera coordinates. [Measurements](compare.py) compare the actual 1280 × 800 images to Wick (`f3d95137`) and Prism. Each average below weights pixels equally. The score is mean absolute RGB error out of 255. Lower is closer.

| Region | Windows before → now | Views improved | Linux before → now | Views improved |
| --- | ---: | ---: | ---: | ---: |
| Shared rock, including the outline | 0.31582 → 0.31263 | 32/42 | 0.35872 → 0.35649 | 27/42 |
| Interior, three pixels inside | 0.29837 → 0.29611 | 29/42 | 0.34007 → 0.33841 | 24/42 |
| Strong interior edges | 2.59835 → 2.38799 | 42/42 | 2.85013 → 2.66666 | 42/42 |

Strong edges are the 1,325,905 interior samples on each platform where the source luminance spans more than 24 levels in a 3 × 3 window. The count of interior pixels with any channel more than eight levels off fell from 271,668 to 252,820 on Windows and from 291,280 to 273,326 on Linux. The largest increase on the full shared rock was 0.004262 at the Windows seed 879 entrance and 0.003662 on the Linux seed 424 floor. [Windows results](win-rock.tsv) · [Linux results](linux-rock.tsv)

All 42 native silhouette masks on each desktop remain identical to Wick. The minimum overlap with the browser is 99.991329%. The [Linux](linux-cliffs.md) and [Windows](win-cliffs.md) audits match all 23 dry vertex sets and the ordered walls. The [plateau audit](caps.tsv) retains all 840 original cap triangles and 1,685 thin closure triangles on 56 plateaus. Those additional faces intentionally close the small openings documented in [Cornice](../cornice/README.md).

The [gallery](compare.html) contains eleven cliff views and five character views. For each cliff camera, [the crop selector](gallery.py) uses the source image alone to find the 384 × 240 window with the most high-contrast rock detail. All five images in each group use the same coordinates. The viewer can magnify the centre and show channel differences at six times brightness. The stored images are lossless and verified against the original RGB windows.

## Character contrast remains open

The PNGs for all 42 native character masks per desktop were byte-identical across builds. The five contrast reversals persist in both builds. See [the stationary outlaw](compare.html#coat-lamp), [sixth walking pose](compare.html#pass-5), [west span](compare.html#west-span), [east landing](compare.html#east-end) and [chute](compare.html#top-mark). These compare the existing Synty models and animations to the source models at the same camera and foot positions.

The brightness gap measures the seven-pixel surround minus the body. The mean absolute gap error across all 42 views increased from 10.281 to 10.675 on [Windows](win-poses.tsv) and from 10.501 to 10.891 on [Linux](linux-poses.tsv). Twelve views improved per desktop. The light calculation stays consistent across all materials. Selective character colour and visibility still need review.

The camera suite also captures five player positions by the entrance campfire. An initial count included these in the 42-view set. The separate camp manifest supplies their camera coordinates. All five additional character masks were byte-identical across the two native builds. On [Windows](win-camp.tsv), mean body brightness error fell from 0.926 to 0.562 and contrast error rose from 9.402 to 9.578. On [Linux](linux-camp.tsv) the corresponding numbers were 0.948 to 0.564 and 9.480 to 9.655. These measurements cover the light on the player. Fire damage is tested separately.

## Gameplay checks

[Windows](win.txt) and [Linux](linux.txt) passed the 26 canyon suites, including the resize, terrain, river, stairs, crossing, fire, atlas, encounter, travel, camera and dust checks. Both passed six save checks and the main visitor and Game Tuning tests. The five recorded and replayed campaigns covered 32 floors, 229 fights and 388 room visits per desktop. Both platforms agreed on 150 encounter entries and eight resumed fight outcomes. The checkpoint checks reopened eleven private saves.

The two rivers retained 16 boundary and 20 interior crossings. At the lit entrance fire, contact reduced player health from six half-hearts to five and enemy health from 20.8 to 10.8. The approach test covered 14 lit and 14 spent fireplaces.

All 24 launcher probes on each desktop passed with private copies. The Windows Defender scan reported no detection for these executables. The ten-step review, comparison links, note export, 16-view lighting gallery, keyboard navigation, magnification, difference mode and platform selector passed on both the repository and portable pages at 1290 and 390 pixels wide. Existing Wick saves and the two earlier executables were preserved.

## Reproduce

Use the matching native test executable and runtime assets for each version, with `platform` set to `linux` or `win`. Set `out` to an empty capture root and use native paths on each platform. In the example, `wick` and `prism` refer to their respective deathward_gds_tests executables.

```bash
"$prism" --canyon-dust
"$wick" --cliff-floor-audit "$out/before-$platform"
"$prism" --cliff-floor-audit "$out/after-$platform"
for group in camera visibility span underpass; do
    mkdir -p "$out/base-$platform/$group" "$out/new-$platform/$group"
    "$wick" "--canyon-$group" "$out/base-$platform/$group"
    "$prism" "--canyon-$group" "$out/new-$platform/$group"
done
```

With the Dust Devils checkout beside Roughshod, run from the Roughshod root using the shared output folder. The recorded comparisons reused identical browser survey files after checking all four camera manifests for equality.

```bash
for folder in before-linux after-linux after-win; do
    node scripts/canyon-cliff-reference.mjs "$out/$folder" ../test-isaac
done
for platform in linux win; do
    python3 scripts/canyon-cliff-metrics.py "$out/after-$platform" --exact
    python3 scripts/canyon-cliff-caps.py "$out/after-$platform"
done
for group in camera visibility span underpass; do
    driver=actors
    flags=()
    case "$group" in
        camera) driver=camera ;;
        span|underpass) flags=("--$group") ;;
    esac
    node "scripts/canyon-$driver-reference.mjs" "$out/base-linux/$group" ../test-isaac "${flags[@]}"
done
report=docs/reports/dust-devils/prism
python3 "$report/compare.py" "$out" "$out/gallery"
python3 "$report/gallery.py" "$out" "$out/gallery"
cp "$report/compare.html" "$out/gallery/"
```
