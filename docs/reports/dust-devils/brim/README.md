# The cowboy on the west stair

15 December · [Compare the 17 views](compare.html) · [Ten decisions](../review.html) · [Implementation status](../../../dust_devils_transfer.md#implementation-status)

Open `E:\Roughshod\canyon-transfer\brim\Play Stair.cmd` and press Esc. Climb halfway, turn on the dark steps and follow the hat against the rail. **Play Pursuit.cmd** opens a live encounter. On Linux run `python3 scripts/canyon-review.py --root build/brim --landing --short-dev`. For the fight replace `--landing` with `--site pursuit`.

## Why the background changes

| Dust Devils, original | Dust Devils, fitted cliff | Footwork, Linux | Brim, Windows |
| --- | --- | --- | --- |
| ![Open ground behind the player](stairs-source.webp) | ![Rock behind the player](turn-0-source.webp) | ![Grey hat](stairs-before.webp) | ![Brown felt and brass trim](stairs-win.webp) |

The [control](../../../../scripts/canyon-stair-contrast.mjs) replaces just the cliff field in the original running game at `ffc1a9f`. It keeps the original character, camera, tread, lighting and scenery in place. The first shot had to reproduce the unmodified reference PNG byte for byte. Loading a second terrain module before startup changed the cosmetic draws in the first attempt. Loading it after that shot fixed the discrepancy. The survey runs in an independent module with the same source functions as the [terrain comparison](../../../../scripts/canyon-cliff-reference.mjs). Only the cliff changes in these control views. The road paint and scenery still belong to the original game.

The original player's mean brightness was 69.35 with a surround of 93.85. With the four-room cliff it was 68.90 against 67.80. In [four fitted layouts](compare.html#fit), changing the room inputs moves the signed gap from −1.13 to +20.51. The geometry check on these four inputs found [99.9957% or greater mask overlap](geometry.md) and a maximum vertex distance of 0.00002291. It used the Linux terrain from Footwork. Brim leaves those meshes alone.

## What changed in Roughshod

The existing Synty model keeps its geometry, animations, scale and atlas. [PlayerModel](../../../../src/render/PlayerModel.cpp) marks 12 underside, 24 edge, 48 felt and 32 band faces when loading the mesh. The marks occupy the otherwise empty secondary texture coordinates of the hat in memory. In bind space the felt swatch is also used on the boots. A height check excludes them. The [shader](../../../../src/render/CanyonLight.hpp) applies the dark underside, ochre rim, brown felt, ink and brass colours from `frontier.js` with the source light response. These five colours are fixed materials. The remaining Western material has a fitted linear light multiplier of 1.60, previously 1.38. This accounts for the different clothing and coverage. It is an adaptation. Hurt and death retain the original rendering. There are no new settings or save fields.

## What still differs

[Linux](linux.tsv) and [Windows](win.tsv) use the same reference frames. The eight camera positions compare against the original route. The eight headings compare against the fitted four-room cliff. Each uses its own projected character mask. The same seven-pixel surround as the earlier checks gives a signed brightness gap, positive for a darker character. The top sample uses the first 20 occupied rows of the character mask. Edge measures the mean absolute brightness change across that upper silhouette at a three-pixel horizontal or vertical offset.

| Mean absolute error against the original route, eight camera positions | Footwork Linux | Brim Linux | Brim Windows |
| --- | ---: | ---: | ---: |
| Body brightness | 3.31 | 2.50 | 2.57 |
| Signed brightness gap | 8.63 | 8.28 | 8.44 |
| Upper silhouette brightness | 4.28 | 2.89 | 3.11 |
| Upper silhouette edge | 9.93 | 10.13 | 10.02 |

The deck and underpass gaps both moved closer. The straight-on west stair remains difficult. Its gap changed from +7.52 to +6.62 on Linux and measured +6.87 on Windows. The original route measured +24.50. Even with the matched cliff, the player stands differently and sits higher on the treads to keep boots clear. In the [eight-heading control](compare.html#turn-0) the new hat lowered mean edge error from 15.17 to 5.99 on Linux and 14.97 to 6.20 on Windows. It also increased whole-body gap error from 6.11 to 9.41 and from 6.30 to 9.64 respectively. Both sides of that control use Brim's new coat response. The trim-off picture is a separate control from the Footwork baseline. Readability in motion and visual approval remain open.

## Reproduce

Use the Linux test executable from `91481317` for the first capture and matching Brim executables on each platform for the last two. Substitute the corresponding local Windows paths for the Windows capture. From the repository root run

```sh
"$footwork" --canyon-camera "$out/before"
"$footwork" --cliff-floor-audit "$out/audit"
node scripts/canyon-camera-reference.mjs "$out/before" ../test-isaac
node scripts/canyon-stair-contrast.mjs "$out/before" "$out/audit/views.json" ../test-isaac
build/deathward_gds_tests --canyon-camera "$out/linux"
"$windows" --canyon-camera "$(wslpath -w "$out/win")"
python3 scripts/canyon-hat-metrics.py "$out/before" "$out/linux"
python3 scripts/canyon-hat-metrics.py "$out/before" "$out/win"
```

The [camera check](../../../../tests/canyon_camera_checks.hpp) verifies panel membership and compares two full renders per heading. The initial comparison caught the live FPS text changing. It now renders the game beneath that counter. A scratch trial also found a single one-level background difference on the first frame after jumping from the chute. A warm-up frame lets foreground and shadow state settle before comparing all pixels. All 75 comparison images are unscaled 212 × 162 crops beginning at (534, 306) in 1280 × 800 captures. They were checked against the original pixels after lossless encoding.

## Gameplay checks

[Windows](win.txt) and [Linux](linux.txt) each passed the 22 selected tests. The Linux batch terminated with exit 143 after 21 passes. The cause is unknown. The remaining actor test passed on its own. Each platform replayed seeds 2, 42, 38 and 81 across 24 floors and 171 fights. For the last three seeds all 767 actor observations and 36 exit rows matched Footwork per platform. The 30 fire contacts, visitor controls, saved checkpoints and live tuning checks also passed. All 18 private launches passed per platform. Windows also passed four isolated launches including the seed 42 expedition.

The [offline checks](review.txt) cover all comparison crops, switching builds, playtest links and exporting notes. The [dust check](dust.md) compared 6,882,960 motion values without a difference. All eight isolated brightness masks retained the 1.59–1.77% discrepancy on the standard Chromium renderer. Both desktop tables were identical. The [alternate browser renderer discrepancy](../air/README.md) remains open.
