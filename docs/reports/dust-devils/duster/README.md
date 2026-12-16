# Outlaw visibility on the expedition floor

16 December 2026 · [Compare nine views](people-review.png) · [Transfer plan](../../../dust_devils_transfer.md) · [Previous build](../projection/README.md)

Open `E:\Roughshod\canyon-transfer\duster\Play Pursuit.cmd` and resume with Esc. Try **Play Span.cmd** for the bridge or **Play Chute.cmd** for the yellow timber markings. **Compare Characters.html** shows four columns at game resolution. Click any crop to open the full frame. The gallery loaded all 36 linked frames in desktop Chrome.

On Linux use `python3 scripts/canyon-review.py --root build/duster --site pursuit`. The same command accepts `span`, `chute` or `camp`. **Play Canyon.cmd** and `build/duster/deathward --canyon-expedition --seed 42 --short-dev` start fresh. Use each build’s own saves. Projection and Rimrock remain separate.

## Where to look

The three previously reversed views now have the same ordering as Dust Devils with matching room dimensions and roads. The size of the difference still varies. On the east landing the outlaw is only slightly lighter than the deck. Check whether the hat and coat are easy to follow as the camera moves. At the chute, check the hand against the yellow board. The lantern and the standing deck pose are effectively tied on at least one platform.

The gap below is the mean brightness of the seven-pixel margin around the actor minus the actor’s mean brightness, in display levels from 0 to 255. A positive gap means the actor is darker.

| View | Fitted Dust Devils | Windows before → now | Linux before → now |
| --- | ---: | ---: | ---: |
| East landing | −9.216 | +1.743 → −0.405 | +1.372 → −0.762 |
| Chute top | +6.286 | −1.631 → +1.159 | −2.163 → +0.606 |
| Lantern | +2.063 | −0.331 → +0.548 | −0.875 → +0.011 |
| Standing on deck | −0.327 | −1.062 → −0.031 | −1.365 → −0.323 |

Across the same 42 views as [Projection](../projection/characters.tsv), 39 of 42 previously agreed and 42 of 42 agree now. Against **the original room layout**, 35 of 42 previously agreed and 38 of 42 agree now. Ascent, stride, return and the sixth underpass pose still differ. The [stair comparison](../spurs/README.md) shows how the road changes the background. The campfire also moves with the entrance room. The gallery shows both the same offset from each fire and the same offset from the bridge.

## What changed

The [canyon material](../../../../src/render/CanyonLight.hpp) uses Dust Devils `ffc1a9f` colours on the existing Synty outfits. The smaller hat takes the full bone colour. Both rigs take ink gloves and tan cuffs. The long hair of the first outfit takes the russet from the source palette. These are colour choices for the retained Western models. The source uses a different head shape and gloves with multiple colours. The changes use existing mesh swatches throughout play. No camera, location, state file, control, gameplay balance or asset change was necessary. Changing the trouser and boot colours during testing caused a new reversal on the bridge, so those materials retain their original colours.

[Asset checks](swatches.txt) confirm whole triangles and expected joints on both rigs. The captured poses, masks and eight-heading silhouettes remained identical between the native builds before and after the change. The bee and the hit, poison and champion control crops were unchanged. The game still uses the normal presentation outside canyon mode.

## Contrast tradeoff

The [measurements](check.py) include 42 expedition samples, 20 per outfit across eight idle and walking headings plus colour controls and recovery, and ten campfire samples repeated with the fire out. These are 102 samples per desktop, including repeated poses. Of these, 78 outlaw crops changed. The table covers those 78. Lower mean absolute error means closer to the fitted Dust Devils reference.

| Measurement | Windows before → now | Linux before → now |
| --- | ---: | ---: |
| Whole actor brightness | 3.331 → 2.575 | 3.356 → 2.587 |
| Surrounding gap | 9.850 → 9.505 | 10.137 → 9.733 |
| Outline contrast | 4.097 → 5.729 | 4.063 → 5.442 |
| Upper quarter | 9.606 → 8.496 | 9.612 → 8.461 |
| Middle 40% | 7.359 → 8.223 | 7.352 → 8.208 |
| Lower 35% | 5.858 → 4.525 | 6.014 → 4.580 |

**Visual approval remains open.** The new outfits have stronger outlines and darker midsections than the source on average. The outline measurement compares brightness three pixels apart across the mask horizontally and vertically. Each pair spans two consecutive pixels of the actor and two of the background. It describes local edges that a whole-body average can hide. The new outfits improve whole-body brightness in 55 of 78 samples on each platform. Whole-body agreement alone cannot establish equal visibility.

[Linux captures and measurements](linux-measurements.tsv) · [Windows captures and measurements](win-measurements.tsv) · [Linux checks](linux.txt) · [Windows checks](win.txt) · [Twelve focused tests per desktop](suite.tsv)

## Repeating the checks

1. Capture the previous renderer at `f386bb28` under `base-linux` and `base-win`, then the new one under `people-linux` and `people-win`. Run each build’s own `deathward_gds_tests --canyon-GROUP ROOT/FOLDER/GROUP --expedition` for `pursuit`, `span`, `underpass`, `visibility`, `outlaw`, `outlaw-second` and `firelight`. Substitute the group and absolute destination. Use the same seed 42 camera fixtures on both platforms.
2. Copy the native `actors.json` and `floor.json` to `ROOT/people-browser/GROUP`. For each group except `outlaw-second`, run `node scripts/canyon-actors-reference.mjs ROOT/people-browser/GROUP ../test-isaac --chrome --fit-basin` with the desktop Chrome renderer. Append the matching `--pursuit`, `--span` or `--underpass` switch for those three groups. Both outfits use the same source role. The original 42 fitted source captures were reused from Projection. The heading and campfire references were rendered afresh. The original layout comparison reads Projection’s recorded values.
3. From the repository root run `python3 -c "import runpy; runpy.run_path('scripts/canyon-outlaw-report.py')['swatch']('../test-isaac')"`. Run `python3 docs/reports/dust-devils/duster/check.py ROOT linux` and repeat with `win`. Then run `python3 docs/reports/dust-devils/duster/gallery.py ROOT OUTPUT` in a fresh output directory.
4. Run CTest for the names in [suite.tsv](suite.tsv) in the corresponding Release configuration. Both platforms also passed `deathward_expedition_save_tests` and the stage checks for the two river crossings, sites, map travel and landing. The full 40-test results in the plan apply to Projection.
