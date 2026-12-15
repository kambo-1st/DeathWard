# Waterline · 15 December

[Compare the maps](compare.html) · [Playtest all ten decisions](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play the four requested scenes

Open `E:\Roughshod\canyon-transfer\waterline-four` on Windows. The launchers start one rebuilt `cmake\Release\deathward.exe`. Each copies the selected save into a private session. Press **Esc** to play. On Linux, run `python3 scripts/canyon-review.py --root build/waterline --short-dev --site inlet` and substitute the site below.

| Windows | Linux site | What to try |
| --- | --- | --- |
| Play Boundary.cmd | `inlet` | Walk beside the waterfall, then press **M** and check the far end of the wooden bridge. |
| Play River.cmd | `ford` | Cross beside the wagon. Compare the banks before and after toggling developer reveal. |
| Play Camp.cmd | `camp` | Walk into the entrance fire. Look for a half-heart hit. |
| Play Fireplaces.cmd | `fires` | Approach a lit fireplace. After the damage cooldown, compare it with a spent one. |

[Four-launcher checks and checksums](four.txt) cover real Windows starts, clean exits and unchanged source saves. The full Windows build in `E:\Roughshod\canyon-transfer\waterline` has the same executable and four starting saves plus the other review locations. Stride and prior sessions remain separate.

## River map

The [before run](before.txt) exercised 16 boundary and 20 interior rivers. Three spans crossed the left map edge. Six extended under the numbered key and four combinations of layout and window size placed a control over the bridge. At least one of the centre or two landing samples fell below 240 of 255 opacity in 28 cases. The earlier [centre-only measurement](../stride/atlas-before.txt) used half opacity and found 18.

The new map uses the original terrain scale. The survey can move west by whole pixels within the generated terrain. When the east bank needs more space, the numbered key puts the room role below the name. The live controls reserve the crossing alongside the room pins. Discovery draws the host room's approach and full span with the same seven-unit width and blur as public trails. This changes neither the travel graph nor the river path.

[Linux](linux-atlas.txt) and [Windows](win-atlas.txt) cover nine seed and room-count combinations at 75%, 110%, 111% and 150%. Both recorded zero clipped decks, key conflicts, hidden active crossings, early reveals, missing waterfall centres or control overlaps. Control checks used widths of 640, 1024, 1280 and 1920 pixels. The tests also check the terrain boundary, detached mine clearance where present, and discovery after leaving. The narrowest key was 185 logical pixels wide. This sample leaves other seeds and extreme room settings unverified.

## Visual evidence

Dust Devils revision `ffc1a9f` supplies the browser camera and the original `atlas.js` discovery code. The comparison uses the same Roughshod photo, world bounds and two local bridge lines on both sides. The westward pan and extra lines accommodate Roughshod's river types. The comparison isolates map projection and discovery. It does not measure independent terrain generation.

| Scene | Seed | Rooms | Scale | Fog overlap | Uncovered pixels in clean export |
| --- | --- | --- | --- | --- | --- |
| [West bank](compare.html#west) | 14 | 9 | 110% | 99.774% | 0 |
| [Large rooms](compare.html#wide) | 14 | 9 | 150% | 99.718% | 0 |
| [East bank](compare.html#key) | 5 | 12 | 110% | 99.445% | 0 |
| [Interior bend](compare.html#bend) | 42 | 14 | 110% | 99.791% | 0 |

[Linux measurements](linux-maps.tsv) and [Windows measurements](win-maps.tsv) agree. The largest projection difference was 0.000162 pixels. The 3172 × 1984 clean exports have no visible clear colour. After switching reveal off, the discovery masks matched exactly and the screenshots matched outside the FPS counter. The gallery uses compressed copies, with both exports reduced to 1586 × 992 for comparison.

**Still open.** Fog overlap measures the intersection divided by the union of pixels at or above 128 alpha. East bank falls short of the existing 99.7% target. Seven pixels differed by more than five alpha levels there. The native and browser rasterizers still differ. The original seed 42 atlas suite reached at least 99.815% on both platforms. Human approval remains open for both bridge views, the compact key, fire contact and the overall transfer.

## What failed during development

[Earlier captures and tests](earlier-runs.txt) caught three issues. Increasing the camera width exposed the terrain boundary on two large exports. The [original margin samples](initial-limits.txt) show how far the photo extended past the grid. A fractional camera shift then put 13% water-coloured samples on the deck. Whole-pixel movement restored 0% on both tested bridges without relaxing the deck test. Finally, the old browser comparison lacked the local river strokes at the entrance. Exporting the geometry to the browser brought the original comparison back within its existing thresholds.

## Gameplay and build checks

[Linux log](linux.txt) · [Windows log](win.txt) · [Reference checks](reference.txt)

* All 21 selected canyon tests passed on each desktop. Seeds 42, 38 and 81 replayed 18 floors, 128 fights and 217 visits per platform. Their exit and replay summaries matched Stride. Five recorded encounters reopened. Eleven scene starts and two layout choices passed per platform.
* The entrance fire and seven lit fireplaces each took the player from six to five half-hearts and the test spider from 20.8 to 10.8 HP. Spent fireplaces caused no damage. This build retains the existing damage rules.
* The game uses the existing tuning editor and exports. There are no new balance settings. Only the test capture format changed after the playable build was assembled. Its executable hashes stayed unchanged.
* Microsoft Defender reported no detection for these Windows binaries. The earlier quarantined Markers test executable remains separate.

## Reproduce the checks

From the repository root with a built game, the local Dust Devils checkout, Playwright, NumPy and Pillow available, run the following. Choose a new output directory for each run.

```sh
out=$(mktemp -d /mnt/e/Roughshod/canyon-transfer/checks/river-map.XXXXXXXX)
build/deathward_canyon_travel_tests --river-atlas
build/deathward_gds_tests --canyon-ford "$out/ford"
build/deathward_gds_tests --canyon-sites "$out/sites"
build/deathward_gds_tests --canyon-bank-map "$out/atlas"
node scripts/canyon-atlas-reference.mjs "$out/atlas" ../test-isaac --rivers
python3 docs/reports/dust-devils/waterline/verify.py "$out/atlas"
```

The [earlier map checks](../ink/README.md) describe the original atlas, route and quick-map comparisons. Keep the two local strokes out of the travel graph.
