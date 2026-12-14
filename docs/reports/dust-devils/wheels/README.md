# Stone wheels and traps

[Compare 13 combat moments and 10 size references](compare.html) · [Transfer plan](../../../dust_devils_transfer.md#6-character-models-and-animations)

## Play a fight

Run `python3 scripts/canyon-review.py axes --short-dev` from the repository root and press **Esc**. Look below and to the right of the player. The outgoing shots travel between the orange tips because the wheel has already turned toward its **next** volley. See whether you can read the direction before it fires again.

Use any key below in place of `axes`. [The launcher](../../../../scripts/canyon-review.py) takes a private copy of progress earned in the main game. Use `--list` for the [full selection](launches.txt). Use a matching executable and saves on each platform. **Game Tuning → View** retains zoom, helper visibility and experiment export. No new balance settings are required.

| Key | Seed · floor · room | What to watch |
| --- | --- | --- |
| [axes](axes.png), [diagonal](diagonal.png) | 10 · 3 · 7 | Alternating four-way volley. The two saves are 15 simulation steps apart. |
| [still](still.png), [draw](draw.png) | 10 · 4 · 7 | The wheel to the left alternates between a pause and an inward spiral of teal fragments. |
| [arc](arc.png) | 10 · 6 · 7 | The lobber on the upper left flashes as it prepares to throw. |
| [watch](watch.png) | 42 · 6 · 5 | The wheel on the right tracks the player before firing. |
| [quake](quake.png), [wave](wave.png) | 13 · 3 · 6 | Check the airborne wheel against the far cliff, its shadow and the travelling wave after it lands. |
| [fixed](fixed.png), [spent](spent.png) | 879 · 3 · 8 | The pressure plate stops the fixed shooter. Existing projectiles continue. |
| [fan](fan.png) | 879 · 4 · 5 | Check the three close tips and their spread during a short windup. |
| [ember](ember.png), [flare](flare.png) | 879 · 7 · 7 | The tip brightens by the left wall. The beam crosses the clearing nine steps later. |

## Coverage

In the [seven recorded campaigns](samples.tsv), 1,510 of 1,599 observed actors and transformations used loaded models, up from 1,482 in the [guard review](../iron/README.md#coverage). The [remaining 89 observations](cast.tsv) cover 33 identities. These are counts of appearances across fights. They do not measure the percentage of the entire roster that has a model.

| Group | Added appearances | Identities seen |
| --- | ---: | ---: |
| Aimed, lob and triple | 12 | 3 |
| Fixed and alternating | 9 | 2 |
| Beam | 4 | 1 |
| Suction | 2 | 1 |
| Quake | 1 | 1 |
| Total | 28 | 8 |

## Models and cues

The Town [cart wheel](../../../../assets/props/actor-models/wheel.manifest.json) and angular rock form the base. The other parts reuse Roughshod’s Western lantern, clay pot and ore. The [extractor](../../../../scripts/export_canyon_lantern.py) copies the wheel’s 376 triangles and original atlas. Run `python3 scripts/export_canyon_lantern.py wheel` to reproduce it. The original model licences apply.

The [renderer](../../../../src/render/CanyonEnemyProps.hpp) reads the current [statue definitions](../../../../assets/mechanics/statues.mechanics). A [shared direction calculation](../../../../src/combat/StatueLanes.hpp) keeps the triple spread, alternating axes and shot order in step with the existing controller. The suction cycle, shutdown, hop and attack timing come from the simulation. The tip uses separate lighting so that it remains visible on the dark wheel. A disabled wheel loses its warning but keeps its solid body. Turning off helpers hides the optional guides. Real shots, beams and waves stay visible.

This treatment applies to the canyon modes only. The existing controls, pressure plates, clear rules, health, damage, shot speed, inventory, rewards and model collision rules remain in force. The supply mechanism is separate.

## Measurement

The [source comparison](../../../../scripts/canyon-actors-reference.mjs) renders the actual Dust Devils crossing and ranged actor at `ffc1a9f`. Each distinct role, camera anchor, elevation and position is rendered once per fresh browser session. Ten wheel views share the same ranged reference. The source supplies character scale and contrast. Roughshod supplies these mechanisms and their behaviour.

The [measurement script](../../../../scripts/canyon-actor-metrics.py) compares silhouette area summed over eight headings. The rotating beam uses the squared radius ratio (0.6/0.7)². Contrast is the absolute mean luminance difference between the masked actor and a seven-pixel margin. Both games use the same projected floor point. The controls do not establish shape or motion equivalence.

Across the new views the largest area difference from the scaled target was 0.26%. The reference contrast was 59.3 levels out of 255. Native values ranged from 58.7 to 60.3 on the [Linux](linux-metrics.md) and [Windows](windows-metrics.md) builds. The mechanisms are wider and shorter than the source character. Their native heights range from 1.04 to 1.30 units compared with 2.31 in the reference.

The combat slider pairs the previous and current Roughshod renderers at the [same replay ticks](scenes.txt). In the quake view, the whole body clears the floor, but the warm haze and sandstone reduce contrast near the far wall. During the triple windup the three tips are close together. These two views need particular attention at gameplay zoom. The rotating beam, permanent variants and other unsampled definitions have controlled checks only.

## Checks and limitations

* [Linux](linux-actors.txt) and [Windows](windows-actors.txt) exercised all 16 non-supply definitions in 512 states, including the alternating, disabled, shrunken, lifted and suction phases. The four quake directions each produced zero guide pixels with helpers off and 56 or 58 with helpers on.
* On both desktops 34 of 35 tests passed on the first suite run. The original quake test placed its actor above the road outside the active room. Moving the fixture into the southern clearing retained the room boundary rule and the pixel thresholds. The first Windows relink reused the old test object. Recompiling the test translation unit brought the change into the [regular test executable](test-build.txt). Both reruns passed. [Linux suite](linux-suite.txt) · [Linux rerun](linux-actor-rerun.txt) · [Windows suite](windows-suite.txt) · [Windows rerun](windows-actor-rerun.txt)
* All three controller checks passed on the [original checkpoint](baseline.txt). The current game replayed 41 floors with normal damage, 497 visits and 294 fights on each platform. The [Linux](linux-replays.txt) and [Windows](windows-replays.txt) summaries match the previous review. All 13 recorded stone states match their earlier ticks. [Comparison log](replay-checks.txt)
* Each desktop build has [86 combat checkpoints and two environmental scenes](launches.txt). All 13 new saves reopened in the actual game with the original snapshots preserved. [Linux](linux-resume.txt) · [Windows](windows-resume.txt) · [Builds](builds.txt)
* The existing 77 sets of source images, masks, rotations and metadata survived the reference capture change byte for byte. Across 23 new Linux and Windows screenshot pairs, the largest mean channel difference was 0.289 out of 255. Individual pixels differ more. [Image checks](images.txt) · [Gallery controls](gallery.txt) · [Asset exports](assets.txt)
* The [18 cliff comparisons](cliffs.txt) reproduced all previous measurements. The camp and airborne particle traces also matched the earlier review on both platforms. [Pose and particle checks](visibility.txt)
* Human review of silhouette, contrast and attack readability is open. The ten reference views show scale and local contrast on one crossing, which cannot establish visibility throughout the campaign.

## Reproduce

Run from the repository root. The source comparison uses Node.js 20 or newer and the adjacent Dust Devils checkout with Three.js, Playwright and Chromium. The measurement script uses NumPy and Pillow.

```bash
cmake -S . -B build
cmake --build build --parallel 6 --target deathward deathward_gds_tests
build/deathward_gds_tests --canyon-actors build/stone-cast &&
node scripts/canyon-actors-reference.mjs build/stone-cast ../test-isaac &&
python3 scripts/canyon-actor-metrics.py build/stone-cast

for seed in 5 10 42 13 3 2 879
do
  args=("$seed")
  case "$seed" in
    5|10|42|13|879) args+=("build/canyon-play-$seed") ;;
  esac
  build/deathward_gds_tests --canyon-completion "${args[@]}" >"build/canyon-play-$seed.log" || exit 1
done
python3 scripts/canyon-cast-audit.py build/canyon-play-audit build/canyon-play-{5,10,42,13,3,2,879}.log
build/deathward_gds_tests --canyon-camp build/canyon-play-camp
build/deathward_gds_tests --canyon-dust build/canyon-play-air
python3 scripts/canyon-review.py --list
```
