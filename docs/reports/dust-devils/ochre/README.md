# Ochre · readable characters on Roughshod ground

15 December 2026 · [Transfer plan](../../../dust_devils_transfer.md) · [Seventeen comparisons](compare.html) · [Ten-decision playtest](../review.html)

On Windows open `E:\Roughshod\canyon-transfer\ochre\Play Outlaws.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/ochre --short-dev --site outlaw`. Resume with Esc. Two pursuers approach from the upper right. Watch the coat and the boots against the ruts, then move toward the bridge and compare the player with the shadow. Try `Play Dust.cmd` or `--site dust` for the [windy entrance](breeze.png).

[![Two approaching outlaws on seed 42](outlaw.png)](outlaw.png)

The [four requested Windows launchers](four.txt) share the same executable. **Play Boundary** opens on the [shore by the waterfall](shore-falls.png), **Play River** at the [interior bridge](ford.png) and **Play Camp** at the [entrance fire](camp.png). **Play Fireplaces** starts at the ordinary destructible fires. The wind preview shows the Linux game immediately after resuming the private save. The earlier Sunrise preview showed an isolated particle mask and now labels it accordingly. The previous [Sunrise build](../sunrise/README.md) remains available.

## What was wrong

The new physical lighting worked on controlled colours. However, the colour of the floor in Roughshod includes its original daylight. Feeding only the raw Western atlas swatch into the new lighting left the dirt too dark. The effect also darkened the wagon tracks. On the [earlier Linux build](soil-baseline.txt), all 34 style and detail combinations missed the native daylight comparison. The average absolute channel error over those combinations was 28.74 levels out of 255.

The [reference probe](../../../../scripts/canyon-soil-reference.mjs) runs Dust Devils at `ffc1a9f`. It keeps the original camera offset, first climate, three light sources and earth material. It substitutes controlled colours for the source sand and tracks. In a floating-point target, a flat dielectric with fixed lighting has reflected light equal to its black response plus its diffuse response times its linear colour. The [measured values](earth.json) at black and white also predict mid-grey and the two source trail colours within one millionth per channel.

The [terrain shader](../../../../src/render/CanyonScene.cpp) first computes the colour the selected Roughshod style would give the ground in full daylight. It converts that colour to linear light, subtracts the black response and divides by the diffuse response. This determines the sand's reflectance. The normal terrain blend limits the correction to the same part of the ground that carries the soil detail. The game then lights it with the current sun, sky, fog, shadows and fires. The original ground texture, bank sediment and road masks still supply the surface. The coefficients come from the reference material and camera. There is no new brightness control, actor-specific change or change to saved settings.

## What the tests prove

The new `canyon_soil` test draws the seed 42 crossing’s actual sand underlay, texture and road at the original 43° camera pitch. It renders once with Western daylight and once with canyon lighting. The four-unit window sits in front of the fog plane, with cast shadows disabled. The check compares all 1,024,000 pixels in each of 17 styles with ground detail on and off. A spread check rejects an empty or uniform patch. [Linux](linux-soil.txt) and [Windows](win-soil.txt) each measured a maximum difference of one level per RGB channel before grading. This comparison only covers the flat, fully lit patch.

[Ground, prop and character charts](lighting.tsv) test illumination independently of the floor colour. The ground charts sit above the soil blend and keep the original input swatches. [Linux cliff comparisons](linux-cliffs.md) and [Windows cliff comparisons](win-cliffs.md) check the same 36 views per desktop and terrain geometry. Minimum rock mask overlap was 99.991329% per desktop. The controlled charts retained a maximum pre-grade interior error of one channel level. [Linux camera bounds](linux-camera.md) and [Windows camera bounds](win-camera.md) preserve the difference between source and native silhouettes.

## Visibility in play

The [viewer](compare.html) compares 17 scenes across four captures with [68 pixel-checked crops](images.txt). The [full readings](contrast.tsv) include the body, the seven-pixel surround and their signed difference. A positive gap means the actor is darker than its surroundings. The reference uses the corresponding Dust Devils role at matched projected feet. Roughshod keeps the chosen models, trails, room sizes and hit effects. All 250 measurements include actual Linux before and after frames with identical silhouette masks. Some samples repeat a location with a different pose, light or game effect.

| View | Dust Devils | Sunrise Linux | Ochre Linux | Ochre Windows |
| --- | ---: | ---: | ---: | ---: |
| [Outlaw on trail](compare.html#coat-track) | 32.63 | −2.30 | 23.98 | 24.34 |
| [Bee over trail](compare.html#bee-track) | 58.74 | 17.88 | 41.90 | 42.37 |
| [Player in scrub](compare.html#scrub) | 53.58 | 28.56 | 53.21 | 53.62 |
| [Player below bridge](compare.html#road) | 21.17 | 21.59 | 37.43 | 37.76 |

Across [186 enemy views](summary.txt), mean absolute error in the signed gap against the source fell from 21.59 on the previous Linux build to 2.60 on Linux and 3.09 on Windows. The count within three levels changed from one to 158 on Linux and 127 on Windows. These are sample counts. The earlier [pre-Sunrise comparison](../lighting/README.md) had 173 and 172 within three levels under fixed scenery light. Neither the counts nor the flat-soil check establish visual parity.

The largest remaining differences are the [bumblebee](compare.html#bumblebee), [buffalo](compare.html#buffalo), [honeybee](compare.html#honeybee), [queen](compare.html#queen) and [boar](compare.html#boar). The bumblebee’s body is within three levels of the corresponding role on Linux, while its surroundings are 28 levels darker. For the honeybee the surrounding brightness is within two levels and the body is 14 levels too dark. The buffalo sits between these cases. The deck still reverses the direction of local contrast. The sixteen separate views of the coat and bee improved from 27.00 mean absolute error to 12.80 on Linux and 12.45 on Windows.

The player in the scrub and both characters on the track moved closer to the source. The low road moved farther away. The [upper plateau](compare.html#west) still has too much contrast. Roughshod’s [hit flash](compare.html#hit) remains separate from the neutral character material. Check the contrast in motion and compare body brightness separately from the background before tuning the remaining differences. Visual approval is open.

## Verification and reproduction

* [Linux](linux.txt) and [Windows](win.txt) each passed the same 24 selected canyon tests, 30 fire contact checks and 13 private launches. The first Linux run exited with status 143 after two passing cases. Once the process had stopped, the remaining 22 cases ran in a separate invocation. The Windows run passed in one invocation.
* [Linux campaign replays](linux-replay.txt) and [Windows campaign replays](win-replay.txt) matched Sunrise across 18 floors and 128 fights on seeds 42, 38 and 81. The comparison includes 767 actor observations on each platform. [Linux game and editor](linux-gds.txt) and [Windows game and editor](win-gds.txt) cover visitor resets, tools and settings. See [build hashes and scan](release.txt).
* The [browser checks](page.txt) cover the ten review steps, both note exports and 102 slider comparisons at desktop and mobile widths. The paired captures use [capture.mjs](capture.mjs). The first source coefficient check had an incorrectly escaped pattern. After correcting that checker the fresh reference values matched the original measurements byte for byte.

Run these from the repository root with a working graphics display and a built test target.

```bash
node scripts/canyon-soil-reference.mjs ../test-isaac --check
ctest --test-dir build -R '^canyon_soil$' --output-on-failure
```

For the full contrast set use a fresh working directory with `before`, `linux` and `win` subdirectories. Run the corresponding graphics test binary with `--canyon-camera`, `--canyon-visibility`, `--canyon-outlaw`, `--canyon-firelight` and `--canyon-actors`, each followed by its own output directory named after the mode without the prefix. The prior Linux renderer is `2cdeb52b`. Generate the pinned source captures under `before` with `scripts/canyon-camera-reference.mjs` for camera and `scripts/canyon-actors-reference.mjs` for the other four sets. Each Node script takes the output directory followed by `../test-isaac`. From the repository root run [contrast.py](contrast.py) with the working directory to print the TSV. [summary.py](summary.py) takes the TSV directory and filename.
