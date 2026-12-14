# Airborne dust and the river crossing

**Playable in Roughshod, 14 December.** [Compare the two scenes and eight masks](compare.html) or [inspect the river](../ford/compare.html#deck). The new dust edges pass the original browser comparison at all four resolutions. The alternate browser renderer still differs. Visual review remains open.

| Review | Windows under `%LOCALAPPDATA%\Roughshod\canyon-transfer\air\` | Linux from the checkout |
| --- | --- | --- |
| River bridge | `Play River.cmd` | `python3 scripts/canyon-review.py --site ford` |
| Dust in the sun at the elevated bridge | `Play Dust.cmd` | `python3 scripts/canyon-review.py drift --short-dev` |
| Fresh 14-room expedition | `Play Canyon.cmd`, select 42 / 14 / 110% | `python3 scripts/canyon-review.py --layout 42-14-110` |

Both saved views open paused with a private save. Look for pale flecks over rock, then press **Esc**. At the river, walk along each rail to the opposite bank and use **M** to return. The elevated bridge lets the road pass underneath. These are separate landmarks.

## What changed

The [point shader](../../../../src/render/PostProcess.cpp) now evaluates four coverage samples on a 2.5-pixel square. It snaps the centre to the reference rasterizer’s sixteenth-pixel grid. The 4.25-pixel bounding square lets all touched pixels reach the fragment shader. Only coverage inside the original square adds light. The world still uses its existing depth buffer and two samples on the tested machines. This avoids increasing the scene’s sample count. We did not benchmark the change.

* [Before](base.md), the four matched masks differed by 16.44–17.69% of source brightness. This is the sum of absolute pixel differences divided by summed source intensity, measured on the isolated particles before tone mapping.
* [Linux](linux-source.md) and [Windows](windows-source.md) now differ from the standard Chromium SwiftShader capture by 1.59–1.77% across all eight masks. The largest centre displacement is 0.0223 pixels. The number of illuminated pixels matches for each view. The isolated desktop masks match each other exactly. A solid cube hides all 140 particles in [the complete occlusion test](behind-roughshod.png). [Partial occlusion](compare.html#cover) retains 1,193 lit pixels.
* The same runs against Chromium with ANGLE and Mesa llvmpipe [fail on Linux](linux-vulkan.md) and [fail on Windows](windows-vulkan.md) in all eight views, with 31.38–33.79% absolute error. Both sets of reference images were captured on Linux. These failures describe the difference from an alternate browser, not a second game rendering path. A [diagnostic shader](air-references.txt) sampled texture coordinates on 116 isolated points after the captures. The median offset was (+0.0006, +0.0017) pixels on SwiftShader and (+0.4995, −0.5002) on llvmpipe. A half-pixel correction would move the light away from the particle centre on the standard reference. The game keeps the centred texture.
* The unmodified Dust Devils motion loop at `ffc1a9f` matched all 6,882,960 coordinates per desktop at 30, 60 and 144 Hz and an uneven timestep. [Linux trace](linux-motion.txt) and [Windows trace](windows-motion.txt). No field or save format changed.

The [gallery](compare.html) reuses the six earlier source frames after pixel equality checks. It adds four new source captures and all ten new native views. The gameplay pairs retain the selected native ground, actors, vegetation assets and interface. Only the isolated masks are scored. [Gallery controls](gallery.txt) passed at browser widths 360 and 1,440.

## River and gameplay checks

[Source placement](ford-source.txt) matched all 605 pieces on each desktop. The [movement reference](bank-motion.txt) compared 159,840 water samples and 12,800 steps across 32 generated bridges per desktop. Both [Linux](linux.txt) and [Windows](windows.txt) passed the bridge walks, rail returns, seals, keys, editor toggle, export, saved crossing and discovered return route. Eligibility remains conditional on the terrain. [Banks](../banks/README.md) explains the rail movement and the separate original river generator.

[Same-desktop comparisons](screen-replay.txt) against `8a866d9e` omit the live FPS counter. Each river map was unchanged. Three gameplay views per desktop changed at 1,098–1,155 pixels with a peak channel change of 22. The seed 42 record and replay matched all 49 fights, 84 visits and 325 actor records across seven floors. The digest columns compare previous and current Linux followed by previous and current Windows. [12 Linux suites](ctest.txt) passed. Private saves reached game windows and closed cleanly on [Linux](live.txt) and [Windows](winlive.txt). An incremental Windows build initially reused the older four-frame test. Recompiling the test object and relinking produced the nine native masks, including complete occlusion.

## Repeat the checks

Use a fresh output directory with the matching game build. The reference scripts read the pinned revision from the sibling checkout and use its installed Three.js and Playwright packages.

```sh
out=build/check-air
mkdir -p "$out"
build/deathward_gds_tests --canyon-dust "$out"
node scripts/canyon-dust-reference.mjs "$out" ../test-isaac
python3 scripts/canyon-dust-metrics.py "$out"
build/deathward_gds_tests --canyon-ford "$out/sites"
node scripts/canyon-ford-reference.mjs "$out/sites" ../test-isaac
node scripts/canyon-motion-reference.mjs build/deathward_canyon_travel_tests ../test-isaac --ford
```

For the separate backend diagnostic, use a distinct reference directory. The last command currently returns failure under the same thresholds.

```sh
node scripts/canyon-dust-reference.mjs "$out/alternate" ../test-isaac --source-only --vulkan
python3 scripts/canyon-dust-metrics.py "$out" "$out/alternate"
```
