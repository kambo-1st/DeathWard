# Burrowers, eagles and ore carts

[Compare the images](compare.html) · [Transfer decisions](../../../dust_devils_transfer.md)

## Play a fight

Run `python3 scripts/canyon-review.py rise --short-dev` at the repository root. Press **Esc**. Look by the cliff just below and to the right of the player. A meerkat rises from the sand, spits, then dives. To enter a different fight, replace `rise` with a key below.

| Seed | Displayed floor, room | Keys in order | What to watch |
| --- | --- | --- | --- |
| 879 | 8, 2 | `rise`, `puff`, `trio`, `dive`, `below` | Follow the meerkat through its three-shot attack. When it vanishes, its shadow should go with it. |
| 879 | 4, 6 | `glide`, `talon`, `soar` | The eagle over the bones pulls up and releases one shot. Check its wings and the gold stone at its beak. |
| 42 | 7, 8 | `scarlet` | The red eagle pursues the player at close range. It releases four shots on defeat. |
| 42 | 3, 5 | `violet`, `curve` | A hit flash turns the eagle white just before a homing shot. The violet colour returns as it recovers. |
| 42 | 3, 5 | `haul`, `drop` | One end of the ore cart lights up. Its heading stays fixed as the player moves. |
| 879 | 5, 5 | `double`, `splitshot` | Both ends light up, then fire in opposite directions. Follow the projectiles and their shadows. |

Each review uses the regular game and a private copy of an earned save. Press **Esc** to pause. In **Game Tuning → View**, switch helpers on to compare the guides or adjust the zoom. Save the experiment to reuse the settings. These appearances add no tuning fields and do not change the default controls, balance or booth presentation.

## What drives each attack

The [model selector](../../../../src/render/EnemyModels.hpp) enables these appearances in the canyon. The [ore and stone placement](../../../../src/render/CanyonEnemyProps.hpp) reads the active attack definitions and actor clocks. All three families keep their existing 30 Hz event logic, projectile limits, collision, damage and rewards. The renderer samples the fractional frame, holds a pending attack at release and removes the bright signal as soon as the shot is accepted.

* The [burrower](../../../../src/combat/Lumps.cpp) uses the existing meerkat's standing and attack clips. The floor clips its body during a dive and emergence. Its visibility comes from the live controller. An attack can interrupt either movement. Three small pieces of Synty ore follow the animated head during windup.
* The [flying chasers](../../../../src/combat/MawFamily.cpp) use the eagle's flight and attack clips. The ordinary bird carries a gold stone, the homing bird carries a violet stone, and the red pursuer has no windup. Ground clearance includes the low point of both the wingbeat and attack.
* The [wandering shooters](../../../../src/combat/Spitties.cpp) reuse the Synty [quarry cart and load](../../../../assets/enemies/quarry/manifest.json). One or two bright stones mark the locked forward or opposing directions. The stream variant also pulses its load with its separate walking attack. Its scatter directions are chosen at release. The cart body follows the controller while its load moves independently. The wheels are part of the static mesh.
* The [helpers](../../../../src/render/MonsterVisuals.hpp) are optional. A guide that previously appeared during the eagle windup now respects the setting. The two-ended cart uses the committed axis. No guide predicts a random scatter.

The animal models are from Roughshod's [existing Polyperfect library](../../../../assets/animals/README.md). The Synty sources in this checkout do not supply corresponding animated animal rigs. The enemy choices and the stone signals are adaptations for Roughshod. Dust Devils supplies the environment and scale references.

## Coverage

[The audit](cast.tsv) counts each actor or transformation once per fight, including spawned children and boss parts. The seven seeds cover 41 floors, 497 room visits and 294 fights. Coverage rose from [1,531](../growths/README.md#coverage) to **1,550 of 1,599 observations** (96.9%). The [sample](samples.tsv) still contains 49 procedural appearances across 23 identities. A ready model can be hidden underground or out of view, so this count cannot establish visibility. It also cannot establish coverage outside these seven campaigns.

| Model | Internal identity | Observations |
| --- | --- | ---: |
| Burrowing meerkat | 56.0 | 5 |
| Eagle | 26.0 | 5 |
| Red eagle | 26.1 | 1 |
| Violet eagle | 26.2 | 2 |
| Ore cart | 31.0 | 5 |
| Purple stream cart | 31.1 | 0 |
| Two-ended cart | 243.0 | 1 |

The purple stream cart occurs in the controlled tests only. The next group in this sample is the pursuer that separates into a head and a body. Its three identities account for twelve observations.

## Visual checks

The [gallery](compare.html) starts with 15 Roughshod combat pairs. Each pair uses the same campaign, room, actor and simulation tick before and after the change. The final seven pairs use the [Dust Devils renderer](../../../../scripts/canyon-actors-reference.mjs) at `ffc1a9f`, the same floor position and the same camera. The red eagle uses the pursuer reference. The other six use the ranged reference.

The upright meerkat follows the height and sole clearance of the ranged role, 2.31468 and 0.000286 world units. Its projected area differs. The birds and carts retain their proportions and use combined silhouette area across eight directions. Their first renders ranged from 52.62% to 200.81% of the reference area. [The calibration log](calibration.txt) shows the adjustments. The final comparisons use the [Linux measurements](linux-metrics.md) and [Windows measurements](windows-metrics.md).

**Visual approval remains open.** Check whether the white damage flash obscures the homing cue, whether the cart ends stand out in shadow and whether the three small stones are readable before the burrower fires. The height and area measurements use one controlled crossing. They cannot establish readability throughout the campaign.

## Tests and limits

Both desktops passed all 39 selected tests after a focused rerun. The original [Linux](linux-suite.txt) and [Windows](windows-suite.txt) runs each passed 38. Both failed `spitty_family` at the same point. The [pre-transfer build](baseline.txt) at `e20c8aa9` reproduced the same 70.2175 HP remaining at 40 seconds.

The [test player](../../../../tests/spitty_tests.cpp) previously used a speed of 26 for predicting target movement and circled 6–12 units from the target. It now reads the starting shot speed from the game (8 here) and follows the expedition test's closer 4–5 unit spacing. The original time limit, normal damage, starting inventory and all three victory assertions remain. Only this test changed after the suite run. The [Linux rerun](linux-spitty.txt) and [Windows rerun](windows-spitty.txt) both defeated the stream variant in 24.2 seconds with three health units left. They also reached all three controllers through ordinary room generation outside the canyon. This does not constitute a difficulty assessment by a player.

* The [Linux](linux-actors.txt) and [Windows](windows-actors.txt) model checks include 672 states for seven variants, including hidden bodies, carried cues, held shots, elevation, shrinking, guide settings and conservative bounds. In the ordinary eagle's windup the helper check counted 0 pixels with helpers off and 430 with them on.
* The [campaign summaries](replay-checks.txt) matched the prior [Linux](linux-replays.txt) and [Windows](windows-replays.txt) runs. The [Linux](linux-scenes.txt) and [Windows](windows-scenes.txt) traces matched the 15 earlier combat moments. The previous earned hatch also still passed on [Linux](linux-hatch.txt) and [Windows](windows-hatch.txt).
* All 15 new saves reopened in the main game on [Linux](linux-resume.txt) and [Windows](windows-resume.txt). [Build and asset checks](builds.txt) cover all [129 launcher keys](launches.txt) with their own platform's save version.
* The [gallery check](gallery.txt) opened 22 pairs at two viewport sizes. The [image check](images.txt) retained the earlier 93 reference sets and native masks. The largest mean absolute channel difference across the 22 Linux and Windows pairs was 0.247 or less on a scale of 0–255. Individual pixels differ. The final six area measurements range from 99.57% to 100.26%. The upright meerkat has 79.57% of the ranged silhouette area at the matched standing height.
* The [18 cliff comparisons](cliffs.txt) retained their previous measurements. The [particle, pose and visibility checks](visibility.txt) passed. The campsite and dust trajectories matched the previous captures on each desktop.

## Reproduce

Build from the repository root with a working graphical display. Use the same build to record and play the saves. The source comparison uses the sibling Dust Devils checkout with Node.js 20 or newer, Three.js, Playwright and Chromium. Python measurements use NumPy and Pillow.

```bash
cmake -S . -B build
cmake --build build --parallel 6 --target deathward deathward_gds_tests deathward_spitty_tests
ctest --test-dir build -R '^spitty_family$' --verbose
build/deathward_gds_tests --canyon-actors build/quill-cast &&
node scripts/canyon-actors-reference.mjs build/quill-cast ../test-isaac &&
python3 scripts/canyon-actor-metrics.py build/quill-cast

for seed in 5 10 42 13 3 2 879
do
  build/deathward_gds_tests --canyon-completion "$seed" "build/canyon-play-$seed" >"build/canyon-play-$seed.log" || exit 1
done
build/deathward_gds_tests --canyon-hatch build/canyon-play-10
python3 scripts/canyon-cast-audit.py build/quill-audit build/canyon-play-{5,10,42,13,3,2,879}.log
build/deathward_gds_tests --canyon-camp build/canyon-play-camp
build/deathward_gds_tests --canyon-dust build/canyon-play-air
python3 scripts/canyon-review.py --list
```
