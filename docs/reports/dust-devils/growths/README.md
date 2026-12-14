# Cacti and spider nests

[Open the visual comparison](compare.html) · [Return to the transfer plan](../../../dust_devils_transfer.md)

## Play a fight

Run `python3 scripts/canyon-review.py open --short-dev` at the repository root. Press **Esc**. Look just above the player for a violet sack between the wagon tracks. Its eggs brighten and a spider springs out. Try `rattle` to see the other motion. The same sack shakes but stays dark and releases nothing.

Use any key below in place of `open`. Each launch starts the main game paused with a private copy of the saved expedition. The Linux and Windows versions use their own matching saves. Use **Game Tuning → View** to adjust zoom or helpers and save the experiment. No new gameplay or tuning fields were added.

| Seed | Displayed floor, room | Keys in order | What to watch |
| --- | --- | --- | --- |
| 2 | 3, 2 | `scuttle`, `swell`, `lob` | Follow the walking cactus, the lime fruit as it stops, then the projectile and its shadow. |
| 2 | 4, 8 | `bud`, `bloom`, `scatter`, `wilt` | Find the idle cactus on the right, the four bright buds and the burst. The damaged plant is at 39% health. |
| 3 | 2, 5 | `acid`, `spray` | A tall cactus on the left of the crossing releases a single green projectile. |
| 10 | 2, 2 | `rattle`, `nest`, `shrink` | The unsuccessful shake ends. The sack later shrinks to reflect its remaining 56% health. |
| 10 | 2, 2 | `open`, `launch`, `airborne`, `land` | On a different route from **nest**, watch the eggs brighten, the spider leave, rise and return to the ground. |

The [gallery](compare.html) pairs the first 12 saves with their previous Roughshod renders at the [same simulation ticks](scenes.txt). The next three pairs compare consecutive stages of the new hatch. The last six compare scale against the same Dust Devils ranged actor. The three groups answer different questions. Only the last group uses Dust Devils images. [Gallery controls and image checks](gallery.txt) passed at desktop and phone widths.

## Art and timing

The [Town cacti](../../../../assets/props/actor-models/README.md#canyon-cacti) retain their original meshes and atlas. The violet sack reuses Roughshod's Synty grab bag. Three moving variants ride Roughshod's existing Polyperfect cockroach, following its animated back. The carrier is an exception to Synty sourcing. [Asset checks](assets.txt) cover extraction, manifests and installed desktop copies.

The [renderer](../../../../src/render/CanyonEnemyProps.hpp) reads the live [attack state](../../../../src/combat/Boils.cpp), including the fractional 30 Hz clock. Stationary growths scale by `0.55 + 0.45 × health / maximum health`. Moving ones retain their full size. The existing shrink effect applies independently. The themed colours, growth curve and buds are visual choices for Roughshod. Collision, damage, shot timing, enemy limits and rewards retain their existing rules.

* Four red buds indicate a scatter attack. One lime fruit indicates a lob. The controller chooses the actual number and direction of shots at release.
* Three violet eggs indicate a spider nest. A shake without a birth twists the sack. A pending attack stays bright while waiting for capacity. The light drops when the attack fires.
* Helpers default to off. When enabled the ring follows a charging body. It does not predict a target or random spread.

The normal seed 10 replay catches the shake. To test a successful birth, the [additional route](../../../../tests/canyon_completion_checks.hpp) starts from a copy of the earned **nest** save, sidesteps for five simulation ticks and waits without firing. At tick 1,766, parent 156 releases exactly one spider, ID 183, at controller frame 12. The spider rises above six world units and returns to its ground controller at tick 1,812. The threat count goes from seven to eight at release and reaches nine later. Each of the four states round-trips through the save codec. [Linux trace](linux-hatch.txt) and [Windows trace](windows-hatch.txt) agree.

## Coverage

Both desktops recorded **1,531 ready models in 1,599 observations** (95.7%), up from 1,510 in the [previous audit](../wheels/README.md#coverage). The seven expeditions cover 41 floors, 497 room visits and 294 fights. Each actor or transformation counts once per fight. The additional route is outside this count.

| Model | Identity | Observations |
| --- | --- | ---: |
| Barrel cactus | 30.0 | 3 |
| Flower cactus | 30.1 | 5 |
| Nest | 30.2 | 6 |
| Walking flower cactus | 88.1 | 7 |
| Walking barrel cactus and nest | 88.0 and 88.2 | 0 |

The [remaining 68 observations](cast.tsv) span 29 identities. [Raw observations](samples.tsv) match on both platforms. This measures model availability. Visibility and ease of recognition need separate checks. The walking barrel cactus and walking nest have controlled tests only.

## Checks and limits

* Both desktop builds passed 37 focused tests each. See the [Linux suite](linux-suite.txt) and [Windows suite](windows-suite.txt). The separate actor checks exercise all six forms in 384 states, including carrying, health loss, windup, blocked births, release, guide toggling and visibility. [Linux results](linux-actors.txt) and [Windows results](windows-actors.txt) include the previous families.
* The [campaign checks](replay-checks.txt) compare [Linux](linux-replays.txt) and [Windows](windows-replays.txt) against the previous summaries. The actor records agree apart from the new visual selections. The [Linux](linux-scenes.txt) and [Windows](windows-scenes.txt) combat moments match the earlier renderer's state traces.
* The main executables reopened all 16 new saves and left the originals intact. See [Linux](linux-resume.txt), [Windows](windows-resume.txt), [build identifiers](builds.txt) and [all 114 available starting points](launches.txt). The Windows hatch check first ran in a separate test executable while the suite held the regular one. Rebuilding the regular target and repeating the hatch produced the same trace.
* The [source comparison](../../../../scripts/canyon-actors-reference.mjs) measures the Dust Devils ranged role with the same lens. For the six new forms, total silhouette area across eight directions is 99.73–100.18% of the reference. Native heights are 1.11–1.86 world units against 2.31. Compare the [Linux measurements](linux-metrics.md) and [Windows measurements](windows-metrics.md). Similar area does not establish equal height, shape or readability.
* The [image check](images.txt) retained the previous 87 reference sets and native masks. The largest mean absolute channel difference across 22 new Linux/Windows pairs was 0.207 on a 0–255 scale. Individual pixels differ. The [18 cliff comparisons](cliffs.txt) retained their previous measurements. The [pose and particle tests](visibility.txt) passed. Camp and dust trajectories matched the earlier captures on both systems.
* **Visual review is open.** Check the dark resting cactus beside the tracks, the joint on the insect's back and whether the two nest motions are distinguishable with helpers off at gameplay zoom.

## Reproduce

Run from the repository root with a working graphical display. The source comparison uses Node.js 20 or newer and the adjacent Dust Devils checkout with Three.js, Playwright and Chromium. The measurement script uses NumPy and Pillow. Use a single build for the game, tests and saves.

```bash
cmake -S . -B build
cmake --build build --parallel 6 --target deathward deathward_gds_tests
build/deathward_gds_tests --canyon-actors build/bloom-cast &&
node scripts/canyon-actors-reference.mjs build/bloom-cast ../test-isaac &&
python3 scripts/canyon-actor-metrics.py build/bloom-cast

for seed in 5 10 42 13 3 2 879
do
  build/deathward_gds_tests --canyon-completion "$seed" "build/canyon-play-$seed" >"build/canyon-play-$seed.log" || exit 1
done
build/deathward_gds_tests --canyon-hatch build/canyon-play-10
python3 scripts/canyon-cast-audit.py build/bloom-audit build/canyon-play-{5,10,42,13,3,2,879}.log
build/deathward_gds_tests --canyon-camp build/canyon-play-camp
build/deathward_gds_tests --canyon-dust build/canyon-play-air
python3 scripts/canyon-review.py --list
```
