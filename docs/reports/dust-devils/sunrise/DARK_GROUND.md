# Roughshod’s dark ground · Sunrise

The **middle column** of `E:\Roughshod\canyon-transfer\Ground Colours.png` is the darker, red-brown sand from 15 December 2026. Open `Ground Colours.html` beside it for five views. [Compare the tracks](../ochre/compare.html#coat-track) in the repository. Select **Sunrise · Linux** and press **Other** for the dark version.

| Dark ground · Sunrise | Daylight correction · Ochre |
|---|---|
| ![Dark sand on the trail](../ochre/coat-track-before.webp) | ![Lighter daylight sand on the trail](../ochre/coat-track-linux.webp) |
| ![Dark ground beneath the bridge](../ochre/road-before.webp) | ![Corrected ground beneath the bridge](../ochre/road-linux.webp) |

## Play the preserved build

* Windows — `E:\Roughshod\canyon-transfer\sunrise\Play Outlaws.cmd`
* Linux — `python3 scripts/canyon-review.py --root build/sunrise --short-dev --site outlaw`

The Sunrise source is `2cdeb52b5111ec29dc16f58c572c5d0610db78c0`. Both saved executables matched the [original build hashes](release.txt) when archived. The next revision, `3fe0c873d0b35cb3e642511c2aa0c6ac79b2ba90`, introduced the lighter daylight correction.

## Restore the dark ground on a later build

Ask for **“Restore Sunrise dark ground from 2cdeb52b. Keep all later gameplay, assets and lighting changes.”** The saved [ground-only patch](restore-dark-ground.patch) changes one shader block in `src/render/CanyonScene.cpp`. It has no effect until applied and rebuilt. The current default remains Ochre.

For a source preview on a development branch, run these from the repository root.

```sh
patch=docs/reports/dust-devils/sunrise/restore-dark-ground.patch
git apply --check "$patch" && git apply "$patch"
cmake --build build --target deathward
```

If the check fails on a later revision, locate the canyon floor branch after bank sediment blending. In Sunrise, `canyonScenery(surface,world,n,shade)` feeds the original Western soil swatch directly to the canyon lighting. Use that result inside `playerOcclusionSurface`. Ochre first computes the sand's Western daylight colour and compensates for the canyon material response using `soilBlack`, `soilDiffuse` and `floorBlend`. Keep the terrain, track masks, texture, fog, current shadows and fire lighting intact.

The patch round trip on a scratch copy restored Sunrise's exact `CanyonScene.cpp` and then Ochre's exact file. The shared lighting helpers remain at the newer revision. The original `canyon_soil` test requires the lighter daylight result. If both looks become selectable, retain that test for Ochre and compare Sunrise against its own archived frames. For an uncommitted preview, `git apply -R --check "$patch" && git apply -R "$patch"` removes only the patch. Rebuild to use the previous appearance.
