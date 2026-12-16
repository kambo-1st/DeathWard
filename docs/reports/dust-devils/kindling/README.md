# Kindling · Under the trestle

[Five matched views](compare.html) · [Walk past the lantern](compare.html#pass-3) · [Ten playable checks](../review.html)

On Windows open `E:\Roughshod\canyon-transfer\kindling\Play Crossing.cmd`. On Linux run `build/kindling/deathward --short-dev --canyon-crossing --seed 42`. Use the Original style and the starting camera angle. Follow the road under the high wooden span and return. Look for an abrupt dark stripe on the hat, coat or boots. The boards should return to solid timber above and beyond the underpass. **Play Canyon.cmd** opens the expedition. Use the saves supplied with this build.

## Why the boards looked dark

In Dust Devils at `ffc1a9f`, `main.js fadeTrestle` sets the span’s opacity to 0.19 and disables depth writes for a player below 1.6 units with |x| < 7 and −6 < z < 2 relative to the crossing. The previous Roughshod build used the same conditions. It blended the timber in display space before the contact shadow. At the lantern the source renderer draws both actor shadows, eight batches of bridge pieces and then the light sprites.

[WesternScene](../../../../src/render/WesternScene.cpp) now sends the faded span to a separate layer. [CanyonScene](../../../../src/render/CanyonScene.cpp) writes premultiplied linear colour. The [lens](../../../../src/render/PostProcess.cpp) blends the result over the shadowed road before applying the lantern glow. For each layer the transmitted light is 0.81 of the incoming light. Two boards therefore cover 34.39%. Sharing the scene depth keeps foreground bodies in front of the bridge. The scene and contact layers still share their original depth samples. The bridge buffer is allocated on first use and released on resize or unload.

This change applies to the Original canyon style. Other styles and direct rendering keep the existing fade. A framebuffer allocation failure logs a warning and uses the prior path. The extra layer costs about 23.4 MiB at 1280 × 800 with two colour samples and a resolved RGBA16F texture. No model, animation, lighting slider, export field or gameplay rule changed.

## Matched captures

[Frame measurements](frames.tsv) use the original 1280 × 800 renders. The 368 × 240 gallery crops use the projected feet as the anchor, with more space above for the face. The reference renders the actual browser game at `ffc1a9f`, seed 42. A [known material state issue](../camera/README.md) can leave the original deck opaque after approaching from above. Each comparison uses the correctly faded source frame, captured by starting the camera under the bridge.

The source mask selects pixels whose largest channel difference exceeds two levels between those two Dust Devils exposures. Both native builds use that same mask. Across the five views this covers 282,016 pixel samples. Mean absolute RGB error on a 0–255 scale fell from **11.199 to 9.950** on Linux and **11.198 to 9.952** on Windows. Every view improved on this measure. The 27 other before-and-after views per desktop matched to within one level on Linux and exactly on Windows. These comparisons exclude the top 24 rows containing the FPS display. Actor masks matched in all 32 views on each platform.

The table shows the signed brightness gap between each model’s seven-pixel surround and its own silhouette. Positive means the surroundings are brighter. The games retain different models, poses and soil.

| View | Dust Devils | Linux before | Linux now | Windows before | Windows now |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Player on road](compare.html#road) | 21.17 | 28.66 | 28.34 | 28.97 | 28.68 |
| [Player by the railing](compare.html#shade) | 49.44 | 42.65 | 43.03 | 43.09 | 43.46 |
| [Outlaw by lantern](compare.html#coat-lamp) | 4.67 | −6.13 | −2.46 | −5.50 | −1.82 |
| [Bee by lantern](compare.html#bee-lamp) | 35.66 | 15.03 | 16.47 | 15.65 | 17.11 |
| [Moving outlaw beneath](compare.html#beneath) | −10.53 | −4.61 | −6.06 | −4.31 | −5.76 |

Under the bridge the player’s mean body brightness rose from 61.32 to 68.39 on Linux and from 61.33 to 68.38 on Windows. Dust Devils measured 69.88. The stationary outlaw still has the opposite contrast at the lantern. The outlaw’s and bee’s body brightness alone moved slightly farther from the reference there.

## One shrub and ten walking poses

The new [walk](compare.html#pass-0) starts on the −6 boundary and ends beyond +2. It samples eight intervening walk phases, keeping both actors four units apart along x and one apart along z. These are matched poses at fixed camera offsets. They do not measure character speed. At the [lantern](compare.html#pass-3) the moving outlaw has contrast −6.08 in Dust Devils, −7.37 on Linux and −6.98 on Windows. The brightness order agrees in nine of ten poses on each desktop.

At [pose six](compare.html#pass-5), select **Hide the reference shrub**. The browser removes the one shrub at (2.6264, −3.1588) and its ground shadow after generation. Unmodified reference frames, masks and eight-heading silhouettes were byte-identical across the two runs with the shrub present. The masks also remained identical with it hidden. The [control](shrub.tsv) shifts contrast from −3.24 to +2.80. Roughshod measures +8.32 and +8.79. The shrub accounts for about half this difference. Hiding it worsens the match in the previous pose. We kept both games’ colour and placement choices. Human readability, residual scenery and character differences remain open.

## Reproduce

Use the Eddy executable built from `fa5f1389` and the current build. On each platform use `linux` or `win` for `platform` and a shared empty capture root for `out`. The two executable variables point to the respective `deathward_gds_tests` programs with their matching assets.

```sh
for scene in camera visibility span; do
    "$eddy" --canyon-"$scene" "$out/before-$platform/$scene"
    "$kindling" --canyon-"$scene" "$out/after-$platform/$scene"
done
"$kindling" --canyon-underpass "$out/after-$platform/underpass"
```

From the repository root with the sibling Dust Devils checkout available, run the source captures and measurements once.

```sh
node scripts/canyon-camera-reference.mjs "$out/before-linux/camera" ../test-isaac
node scripts/canyon-actors-reference.mjs "$out/before-linux/visibility" ../test-isaac
node scripts/canyon-actors-reference.mjs "$out/before-linux/span" ../test-isaac --span
walk="$out/after-linux/underpass"
node scripts/canyon-actors-reference.mjs "$walk" ../test-isaac --underpass
node scripts/canyon-actors-reference.mjs "$walk" ../test-isaac --underpass --lamp-control
report=docs/reports/dust-devils/kindling
python3 "$report/check.py" "$out" "$out/gallery"
python3 "$report/shrub.py" "$walk" "$out/gallery"
ctest --test-dir build -R '^canyon_(camera|dust|visibility)$' --output-on-failure
```

The [rendering test](../../../../tests/canyon_dust_checks.hpp) compares one and two white boards over black with opaque swatches encoding the expected linear radiance. Its initial opaque-cover check failed on both platforms because the test disabled depth writes before submitting the cover. Flushing it first, as the real scene does, fixed the test without changing production code. Both platforms passed the checks before and after resizing. The [camera test](../../../../tests/canyon_camera_checks.hpp) checks the real span, the return trip, storms and unchanged simulation state.

## Playable checks

[Linux](linux.txt) and [Windows](win.txt) each passed the 26 canyon suites, two geometry and vegetation checks, six save checks, visitor and tuning tests, and 24 launches with private saves. All eleven selected checkpoints reopened. The five normal-damage campaigns on each platform covered 32 floors, 229 fights and 388 public room visits. Recorded actors, exits, 150 entry measurements and eight resumed fight outcomes matched Eddy. The two river courses and fire contacts retained their regression checks. The review links, five comparisons, ten walking poses, shrub switch and notes export passed at 390 and 1290 pixels wide. The portable river clips in the Windows viewer come from Eddy.

The first run of the separate checkpoint comparison stopped during Windows playback. Repeating the Windows checkpoint check completed all eleven cases. The three recorded campaigns with entry measurements matched the Linux results. Human visual acceptance and full parity are open.

The first `--list` check reported no recordings in the staged build. [The launcher](../../../../scripts/canyon-review.py) now lists exactly the 44 available options there, including the 25 sites, 10 late saves, eight layouts and stair landing. The 115 keys from a full recording folder matched the previous launcher on each platform.
