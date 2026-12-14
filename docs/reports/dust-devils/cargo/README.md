# Canyon enemies with cargo and weak spots

[Compare the seven encounters and nine scale checks](compare.html) · [Transfer plan](../../../dust_devils_transfer.md) · [Earlier ground enemies](../critters/README.md)

## Play a fight

Start with **seed 879, floor 8**. Press **Esc** on the [pause screen](paused.png). The two carriers on the right have rose ore on their backs. Watch how the load changes as you hit them. The loose pieces have their own movement. Try turning the camera to see the pieces from the other side.

From the repository on Linux, use the [review launcher](../../../../scripts/canyon-review.py). It copies a checkpoint to a new directory before starting the game.

```sh
python3 scripts/canyon-review.py carrier
```

Try `powder`, `flank` or `shed` in place of `carrier`. Use `--list` for all available fights. Use a full name like `42-3-boss` for a name that appears more than once. Add `--short-dev` or `--mute` as needed.

To open a checkpoint directly on Linux, use

```sh
session=$(mktemp -d "$PWD/build/cargo-review-XXXXXX") &&
cp build/canyon-play-879/floor-8-carrier.save "$session/campaign.save" &&
./build/deathward --canyon-expedition --save "$session/campaign.save"
```

The [launcher check](launcher.txt) opened the carrier fight and a boss with Game Tuning on Linux. Both opened separate copies and left the originals unchanged.

With the local Windows build, use PowerShell

```powershell
$root = Join-Path $env:LOCALAPPDATA 'Roughshod\canyon-transfer'
$session = New-Item -ItemType Directory -Path (Join-Path $root ([guid]::NewGuid().ToString()))
$save = Join-Path $session.FullName 'campaign.save'
Copy-Item (Join-Path $root 'canyon-play-879\floor-8-carrier.save') $save -ErrorAction Stop
& (Join-Path $root 'cmake\Release\deathward.exe') --canyon-expedition --save $save
```

For another encounter with a direct launch, substitute the path in the first column. Use a new copy each time. For a fresh expedition, use `--canyon-expedition --seed 879`. Add `--short-dev` for Game Tuning, with the existing Apply, export and `--overrides` workflow. No new balance, generation or view settings are needed for these models.

| Checkpoint | Room | What to watch |
| --- | ---: | --- |
| [canyon-play-879/floor-8-carrier.save](carrier.png) | 2 | Two loaded carriers just beyond the player |
| [canyon-play-879/floor-8-shed.save](shed.png) | 2 | Loose ore 54 simulation steps later |
| [canyon-play-5/floor-4-powder.save](powder.png) | 6 | A red bee with a volley and a bee with a crate near the bridge |
| [canyon-play-10/floor-3-bundle.save](bundle.png) | 2 | The smaller pursuer carries a bundle at the lower right |
| [canyon-play-10/floor-3-flank.save](flank.png) | 5 | The rose patch follows the buffalo's vulnerable rear through turns |
| [canyon-play-10/floor-4-herd.save](herd.png) | 5 | A blue buffalo at the lower edge of the frame. Only part of it is visible here |
| [canyon-play-10/floor-4-flood.save](flood.png) | 7 | A blue bee and buffalo in the same encounter |

## Model choice

The [canyon model selection](../../../../src/render/EnemyModels.hpp) uses Roughshod’s Synty Frontier thug and the [existing Polyperfect animal rigs](../../../../assets/animals/README.md). The [attachments](../../../../src/render/CanyonEnemyProps.hpp) reuse the shipped crate, bundle, ore and angular stone. No asset files changed. These are visual choices for review. The underlying enemies, damage, shot timing, movement and rewards are Roughshod's.

| Identities | Presentation | Observations |
| --- | --- | ---: |
| 25.0, 25.1, 25.2 and 819.0 | Two powder crate variants and a bundle follow the animated abdomen. The red volley variant carries nothing. | 64 |
| 310.0, subtypes 0–3, and 310.1 | The carrier's spine holds four, three, two or one pieces. Detached ore uses the live enemy's position and animation clock. | 42 |
| 23.1–3 | Blue, tar and rear-vulnerable buffalo. The last one's exposed patch tracks the active charge definition's offset and radius. | 25 |

The [renderer](../../../../src/render/Renderer.cpp) suppresses the replaced procedural bodies, retaining the existing attack effects. A temporary [shader colour](../../../../src/render/CanyonLight.hpp) lifts dark fur or clothing before the usual canyon lighting. A hit flash or status tint takes priority. The colour is reset after each actor. The earlier train and rider keep their original cargo tint.

## Comparison

* The [source capture](../../../../scripts/canyon-actors-reference.mjs) uses the Dust Devils code in the sibling checkout. Each new view has the same seed 42 melee reference. The gallery shares that identical image across all nine views. It is a scale and contrast reference for the retained Roughshod characters.
* The upright carrier matches the standing height of 2.01293 world units. Its projected area with cargo is 14.66% larger. The eight other shapes use mean projected area across eight directions. For the two larger buffalo the targets preserve the squared ratio of their existing radii to the ordinary charger's radius. The largest relative area error is 0.25% or less. See the [Linux table](linux-metrics.md), [Windows table](windows-metrics.md) and [measurement code](../../../../scripts/canyon-actor-metrics.py).
* The first pass measured the loose ore at 162.78% of its target and hid cargo under the insects. The revised ore measures 100.01%. The nine views now differ from the reference in local luminance contrast by at most 1.8 on Linux and 2.5 on Windows on a 0–255 scale. This is one sunlight sample. Movement, shadow and other zoom levels still need a human check.
* The [pose tests](../../../../tests/canyon_actor_checks.hpp) check 864 poses, including carried counts, detached positions, champion scaling, shrinking and conservative visibility bounds. Maximum weak spot centre error was 0.00000107 world units. See [Linux](linux-actors.txt) and [Windows](windows-actors.txt).
* All 22 earlier silhouettes and eight-angle masks matched the previous build exactly on each platform. Outside the live FPS display, two green-channel values on the distant fence differed by one on Linux and none differed on Windows. [Previous view comparison](previous-actors.txt).
* The [19 cross-platform game frames](desktop-pixels.txt) had mean absolute RGB error at most 0.217/255. The before/after slider uses the same rendering sequence on each side. An initial comparison mixed the live recording and replay cameras, which slightly changed the player's animation pose. The replacement pairs use identical recording steps and camera updates. The separate image probe ended during the last floor of seed 10 after all seven pairs were saved. The full gameplay replays below finished. All [16 gallery views](gallery.txt) opened and the slider responded.
* The [Linux cliff rerun](cliffs.txt) covers 18 views and 11 geometry comparisons. Minimum overlap was 99.990568% and maximum vertex difference was 0.00001666 world units. The [interactive cliff review](../cliffs/compare.html) remains available.

## Coverage

The [seven Linux runs](linux-replays.txt) and [seven Windows runs](windows-replays.txt) cover 41 floors, 294 fights and 497 public room visits. Both sets of summaries match the prior runs byte for byte. All 1,599 [observations](samples.tsv) match on both systems, including the first combat step of each actor or transformation. Relative to the [previous audit](../critters/samples.tsv), exactly 131 observations changed from procedural bodies to ready models. No other identity, spawn time or selection changed in those runs.

The [coverage table](cast.tsv) has 1,252 appearances with a loaded model and 347 procedural appearances across 80 identities. These include hazards, spawned children and parts. The seven runs sample the roster. They do not prove complete coverage. Bone throwers, summoned flies and burning pursuers were most frequent among the remaining bodies. Visual acceptance is open.

## Verification

The [Linux suite](linux-final.txt) passed 52 selected checks. The first parallel build attempted to copy the same audio directory twice. Rebuilding with one shared asset target succeeded and the packaged audio directory matched the source recursively. All 41 [Windows checks](windows-final.txt) passed. The launching terminal disconnected during CTest. The native job kept running. The results here come from its completed log with every test name and result checked.

Each main executable reopened the seven fights and two previous encounters from new copies. Closing on pause preserved the checkpoint bytes on [Linux](linux-resume.txt) and [Windows](windows-resume.txt). The [snapshot field check](schema.txt) still reports 236 records and 2,457 fields. Regenerate the local files with the matching build after a source change. These tests do not resolve the [older road and river](../critters/baseline.txt) or [older expedition](../expedition/baseline.txt) failures.

```sh
cmake --build build --parallel 10 --target deathward deathward_gds_tests
build/deathward_gds_tests --canyon-actors build/pack-cast &&
node scripts/canyon-actors-reference.mjs build/pack-cast ../test-isaac &&
python3 scripts/canyon-actor-metrics.py build/pack-cast
for seed in 5 10 42 13 3 2 879
do
  build/deathward_gds_tests --canyon-completion "$seed" "build/canyon-play-$seed" >"build/canyon-play-$seed.log" || exit 1
done
python3 scripts/canyon-cast-audit.py build/pack-audit build/canyon-play-{5,10,42,13,3,2,879}.log
```
