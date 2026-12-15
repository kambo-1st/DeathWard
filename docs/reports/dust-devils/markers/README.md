# Canyon playtest and full map

[Review the ten decisions](../review.html) · [Compare the map at two sizes](compare.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play

On Windows open `E:\Roughshod\canyon-transfer\markers`. The launchers use one native game in `cmake\Release\deathward.exe`. Each opens a private copy of a matching save. Press **Esc** to continue. Earlier review folders keep their own executables and saves.

On Linux use `python3 scripts/canyon-review.py --root build/markers --short-dev --site inlet` from the repository root. Replace `--site inlet` with another entry below.

| Windows | Linux | What to try |
| --- | --- | --- |
| Play Boundary.cmd | `--site inlet` | Follow the shoreline from the waterfall back over the bridge. |
| Play River.cmd | `--site ford` | Cross the interior river near the wagon. |
| Play Camp.cmd | `--site camp` | Touch the fire by the wagon. The default cost is half a heart. |
| Play Fireplaces.cmd | `--site fires` | Touch a lit fireplace, extinguish it and walk through its cold ring. |
| Play Route.cmd | `--site route` | Press M, select Bandit Bluff across the upper bridge and press Enter. Travel back to Entrance. |
| Play Stair.cmd | `--landing` | Climb the enlarged stair on floor 4. This inspection save skips the preceding floors. |
| Play Dust.cmd | `--site dust` | Turn and move through windblown dust on seed 42. |
| Play Tether.cmd | `--site tether` | Watch the eagle return to its handler on floor 4 of seed 81. |
| Play Rail Yard.cmd | `--site rail-yard` | Enter the moving cart fight on floor 3 of seed 38. |
| Play Guardian.cmd | `--site guardian` | Test the boss bar, hearts and dodge on floor 1 of seed 42. |

[![Route checkpoint with six clears](climb.png)](climb.png)

The six-clear travel save comes from a played campaign. The marker comparison uses a separate four-clear fixture to show the same selection in both renderers.

## Map rendering

The comparison uses Dust Devils `ffc1a9f`. The [reference script](../../../../scripts/canyon-atlas-reference.mjs) runs the original atlas code and CSS on the same terrain image, room graph, discovery state and destination as the game. It changes three objective indices to match the nine-room floor. This measures the overlay separately from terrain rendering.

The [map controls](../../../../src/core/CanyonMap.hpp) now use the source breakpoints, line heights, padding and pixel spacing. The renderer and mouse handler share the resulting screen rectangles. Panels move if they would cover a marker. Seed 43 at 75% size with 13 rooms needed a smaller outer margin at 640 × 480. The marker and terrain stay fixed. Short-dev moves the FPS counter to the left when the full map is open.

The [renderer](../../../../src/render/CanyonMap.cpp) caches the badge images and panel corners. It paints one shadow per badge and uses the existing DejaVu Sans glyphs for the shared symbols. Roughshod keeps its own lettering, objectives, shop and mine symbols, combat gates and discovery rules. No balance or generation settings changed.

## Measurements

The [marker comparison](../../../../scripts/canyon-marker-metrics.py) measures 86 pins across 20 matched views, including glyphs, backgrounds and outlines. Each row below averages the 20 per-view mean absolute RGB differences on a 0–255 scale. Lower values are closer to the browser. The previous captures used Linux at `b39e9dc1`.

| Region | [Earlier Linux](before.tsv) | [Current Linux](linux-markers.tsv) | [Current Windows](win-markers.tsv) |
| --- | ---: | ---: | ---: |
| Marker and eight-pixel surround | 13.66 | 5.64 | 5.64 |
| Interior | 18.78 | 6.35 | 6.35 |
| Border | 19.80 | 8.93 | 8.93 |

All 20 views improved in all three regions on each desktop. The largest control edge difference across 35 measured rectangles was 5.856 pixels at 1920 × 1080 on [Linux](linux-panels.tsv) and [Windows](win-panels.tsv). The game accepted reveal, hide, return and travel near the control edges at five sizes. The first automated click was correctly ignored by the exhibition startup guard. The test now waits for a neutral input frame.

**Remaining differences.** This is not pixel-identical. The source and native font edges, shadow coverage and panel widths differ. The projected path points still agree within 0.000077 map units in [15 Linux](linux-routes.tsv) and [15 Windows](win-routes.tsv) comparisons. The weakest path overlap including the shadow fell from 84.36% to 83.92% on Linux and from 84.58% to 84.14% on Windows at 640 × 480. Light-only overlap stayed at or above 95.36%. The quick map still shows edge differences across 404 comparisons per desktop. Its lowest overlap was 90.75%. Visual approval remains open.

## Gameplay checks

[Windows](win.txt) and [Linux](linux.txt) each passed all 16 focused tests. The 40-floor sweep covers eight window sizes, including portrait, with and without mine markers. The first attempt failed on seed 43 when the objective panel covered a selection ring. The final sweep includes that case on both platforms.

Previous review recordings targeted a departed buffalo, a changed cart ID, an eagle after its handler was hit and an actor that finished jumping earlier. The tests now check the actual attack phases as well as actor identity. The current winning rail-yard route passes the crate intact. A 51-step alternate input on a copy of the live fight verifies the intact boards, the impact flash and the damaged boards at 4, 3 and 2 HP. The campaign then resumes from the untouched original. The lit cart and the extinguished cart follow the ordinary inputs throughout.

Seeds 42, 38 and 81 replayed through 18 floors and 128 fights on each platform. The floor summaries matched. Both platforms reopened all four additional saves, and all ten listed launcher checks opened and closed the actual game with the originals unchanged. The launch tests used muted audio. The [playtest page](../review.html) passed all ten steps and note export at 1290 and 390 CSS pixels wide.

## Reproduce the comparison

Use a fresh output directory and a graphical session with the [existing browser dependencies](../sundial/README.md) and adjacent Dust Devils checkout.

```sh
out=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/atlas.XXXXXXXX)
mkdir "$out/routes" "$out/atlas"
build/deathward_gds_tests --canyon-routes "$out/routes"
build/deathward_gds_tests --canyon-atlas "$out/atlas"
node scripts/canyon-atlas-reference.mjs "$out/routes" ../test-isaac --routes
node scripts/canyon-atlas-reference.mjs "$out/atlas" ../test-isaac
python3 scripts/canyon-marker-metrics.py "$out" --baseline docs/reports/dust-devils/markers/before.tsv --panels "$out/panels.tsv"
python3 scripts/canyon-route-metrics.py "$out/routes" --baseline docs/reports/dust-devils/wayfinder/before.tsv
```

## Generate matching saves

Use the test executable built beside the game. Run these commands separately for each platform. Do not mix saves between builds.

```sh
out=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/encounters.XXXXXXXX)
build/deathward_gds_tests --canyon-dust "$out/canyon-play-air"
for seed in 42 38 81; do
    build/deathward_gds_tests --canyon-completion "$seed" "$out/canyon-play-$seed" || exit 1
done
printf '%s\n' 42-1-drift 42-1-boss 38-3-boss 81-4-tether >"$out/list.txt"
build/deathward_gds_tests --canyon-checkpoints "$out" "$out/list.txt"
```

On Windows pass the native recording directory as `-PlaytestDirectory` to [stage-canyon-review.ps1](../../../../scripts/stage-canyon-review.ps1) alongside `-ReleaseDirectory` and a fresh `-OutputDirectory`. The script reopens the saves with the selected build before publishing the local directory. Omitting that parameter keeps the smaller river and route review.

For Linux create a new folder for the matched binary, runtime assets and saves. The following example uses the validated recording directory above.

```sh
set -e
root=build/markers-new
mkdir "$root"
cp build/deathward "$root/"
ln -s ../assets "$root/assets"
cp -r docs/reports/dust-devils/minimap/presets "$root/"
for mode in ford sites travel-review; do
    build/deathward_gds_tests "--canyon-$mode" "$root/sites"
done
build/deathward_gds_tests --canyon-bank "$root/landing"
cp "$out/canyon-play-air/wind.save" "$root/sites/dust.save"
cp "$out/canyon-play-42/floor-1-boss.save" "$root/sites/guardian.save"
cp "$out/canyon-play-38/floor-3-boss.save" "$root/sites/rail-yard.save"
cp "$out/canyon-play-81/floor-4-tether.save" "$root/sites/tether.save"
python3 scripts/canyon-review.py --root "$root" --site fires
```
