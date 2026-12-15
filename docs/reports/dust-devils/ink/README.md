# Ink review, 15 December

[Ten decisions](../review.html) · [Compare the quick map](compare.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play the rebuilt game

Open `E:\Roughshod\canyon-transfer\ink` on Windows. The launchers run the same new `cmake\Release\deathward.exe`. Each uses a private session. Press **Esc** to continue from a checkpoint. Previous review folders retain their original builds.

On Linux, run `python3 scripts/canyon-review.py --root build/ink --short-dev --site inlet` from the repository. Replace `inlet` with the site in the second column.

| Windows | Linux site | What to check |
| --- | --- | --- |
| Play Boundary.cmd | `inlet` | Follow the boundary river from its waterfall to the footbridge. |
| Play River.cmd | `ford` | Cross the interior river beside the wagon. |
| Play Camp.cmd | `camp` | Walk into the entrance campfire on seed 42. A hit costs half a heart. |
| Play Fireplaces.cmd | `fires` | Touch a burning fireplace on seed 5. Put it out and repeat. |
| Play Route.cmd | `route` | After six clears on seed 42, press **M**, select **Bandit Bluff** beyond the upper bridge and press **Enter**. Travel back to **Entrance**. |
| Play Outlaws.cmd | `outlaw` | Watch the two pursuers approach from the upper right. |

The [other recorded encounters and stair check](../silhouette/README.md) are also available. **Play Layout.cmd** starts a fresh floor. Choice **1** gives nine rooms at 110%, **2** changes just the scale to 111% and **8** gives fifteen rooms at 150%. On Linux replace `--site inlet` with `--layout 879-15-150` for option 8. Use **Esc → Game Tuning** to edit the map, apply a rebuild or save the experiment.

[![Quick map above the crossing](climb.png)](climb.png)

## Matched captures

[All 404 readings](pairs.tsv) · [Five gameplay cases](gameplay.tsv) · [Summary](results.txt) · [Interactive comparison](compare.html)

The [browser runner](../../../../scripts/canyon-atlas-reference.mjs) executes Dust Devils `ffc1a9f`'s original `mapView` and CSS in Chromium with the graph visible to the player, visit state and window dimensions from the [native test](../../../../tests/canyon_atlas_checks.hpp). The previous build is Markers (`82016872`). The [verifier](verify.py) checks matching inputs and reference frames before comparing the unshifted renders. Every controlled native image matched between Linux and Windows. The browser and native images still differ.

We counted a pixel when any channel differed from its background by more than 12 levels. Mean error averages absolute RGB differences over the union of the two maps. Overlap divides the intersection by that union. The 404 cases include dark and sand backgrounds, two discovery states across eight layouts and twelve widths, plus ten additional states on both backgrounds.

| Measure | Markers | Ink |
| --- | ---: | ---: |
| Mean colour error on the map, out of 255 | 2.092 | 1.222 |
| Highest case mean | 3.995 | 2.823 |
| Lowest pixel overlap | 90.75% | 94.12% |
| Mean error across the entire crop | 0.216 | 0.130 |

Colour error fell in every controlled case. Overlap improved in 393 cases, tied in four and fell in seven. The largest loss was [0.327 percentage points on seed 38](compare.html#38-13-75-entry-701-sand). The gallery includes all seven losses, the [lowest overlap](compare.html#72-10-75-upper-701-dark) and the [largest remaining colour error](compare.html#83-14-111-upper-968-dark).

The first five gallery views use the original SVG over the same bare gameplay frame as the native HUD on Linux. They cover damage, dodge cooldown and twelve hearts at three resolutions. The Windows comparison uses its own underlying frame. Across both desktops the mean error in each gameplay case was below one level and overlap was at least 98.91%. The gallery has 96 controlled views alongside those five. Visual approval remains open.

## Rendering changes

[CanyonMapInk.hpp](../../../../src/render/CanyonMapInk.hpp) keeps the source view box, room radii, bridge angle and colours. The native renderer approximates Chromium's quadratic subdivision after scaling. Filled circle contours snap horizontally to 1/64 of a pixel and vertically to 1/4. Thin outline endpoints use 1/64 of a pixel on both axes. The subdivision choices were checked against isolated masks and a sweep of browser circle radii.

The CSS shadow uses a one-pixel vertical offset, a two-pixel blur and the colour `#200904`. The native blur now sums three boxes of widths 4, 4 and 5 before rounding once per axis. The tint is multiplied by shadow opacity before applying foreground coverage, then converted to straight alpha for raylib. The atlas test independently checks the resulting eleven-tap kernel on a 33 × 25 image. No gameplay, tuning or asset changes were needed.

The full map shares the shadow code. These checks show why a smaller mean error alone cannot establish parity.

* Discovery mask overlap in the opening view slipped from 99.850% to 99.842% despite lower mean error. See [Linux](linux-fog.tsv) and [Windows](win-fog.tsv).
* Of fifteen routes on each desktop, the 640-pixel return trip had the lowest overlap including shadows. It improved from 83.92% to 85.92% on [Linux](linux-routes.tsv) and from 84.14% to 86.13% on [Windows](win-routes.tsv). The light stroke alone fell from 97.01% to 95.78% in that view.
* Across 86 pins in twenty views, small shifts in the edges and interiors remain. See [Linux](linux-markers.tsv) and [Windows](win-markers.tsv).

## Checks

[Windows log](win.txt) · [Linux log](linux.txt) · [Campaign recording instructions](../silhouette/README.md#reproduce-the-checks)

All 20 selected tests passed on each desktop. Seeds 42, 38 and 81 replayed through 18 floors and 128 fights per platform. All floor exits and campaign summaries matched across both desktops and the two earlier builds. The interrupted Linux seed 38 run was repeated from the start. All five additional saves reopened.

The campfire and each of the seven burning fireplaces cost the player one half-heart and the test spider 10 HP on contact. After extinguishing a fireplace the same checks showed zero damage. Both river crossing saves resumed from disk.

Eleven checkpoint launches and layout choices 1 and 8 opened and closed the game on each desktop with audio muted. The original saves and selected presets stayed unchanged. Defender reported no detections on the three current Windows binaries. The first gallery check passed in Chromium but its wrapper tried to read the wrong log. The complete rerun passed the ten playtest steps, note retention and export, links, 101 gallery views and seven overlap-loss selections at widths 1290 and 390.

## Reproduce the map checks

Use a fresh output directory for each build, a graphical session, the [existing dependencies](../sundial/README.md) and an adjacent Dust Devils checkout. On Windows run the equivalent native capture commands with the matching test executable. Run the scripts against the resulting folders.

```sh
out=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/map.XXXXXXXX)
for mode in map-range map-snap atlas routes
do
  mkdir "$out/$mode"
  build/deathward_gds_tests "--canyon-$mode" "$out/$mode"
done
for mode in map-range map-snap
do
  node scripts/canyon-atlas-reference.mjs "$out/$mode" ../test-isaac --range
  python3 scripts/canyon-atlas-metrics.py "$out/$mode" --range
done
node scripts/canyon-atlas-reference.mjs "$out/atlas" ../test-isaac
python3 scripts/canyon-atlas-metrics.py "$out/atlas"
node scripts/canyon-atlas-reference.mjs "$out/routes" ../test-isaac --routes
python3 scripts/canyon-marker-metrics.py "$out" --panels "$out/panels.tsv" >"$out/markers.tsv"
python3 scripts/canyon-route-metrics.py "$out/routes" >"$out/routes.tsv"
```

Set `previous`, `linux` and `windows` to the Markers Linux, Ink Linux and Ink Windows output directories respectively. The verifier checks the capture inputs, metrics and desktop image pairs. Append `--publish` to regenerate the quick map tables and gallery images.

```sh
python3 docs/reports/dust-devils/ink/verify.py "$previous" "$linux" "$windows"
```
