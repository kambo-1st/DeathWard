# Ground enemies on the canyon floor

[Compare four encounters and three scale checks](compare.html) · [Transfer plan](../../../dust_devils_transfer.md) · [Earlier review](../containment/README.md)

## Play a fight

Each checkpoint comes from a normal seed 5 run. Use the matching executable and a copy of the save. The game [opens paused](paused.png). Press **Esc** to continue.

| Save in `canyon-play-5` | What to check |
| --- | --- |
| `floor-3-walker.save` | Room 7. A rat crosses the wagon tracks just right of the player. Watch its turns and try aiming at the body. The tail extends past the hit area. |
| `floor-3-dash.save` | Room 8. Look left of the tall spider and near the rocks on the right. Check whether the insects remain readable among the shadows. |
| `floor-4-split.save` | Room 2, the instant two insects appear next to a sealed passage. Their positions depend on where the parent dies. |
| `floor-5-brood.save` | Room 2, beside the bridge. Watch the smaller pursuer on the lower left. It has half the adult's radius. |

From the repository on Linux, run

```sh
session=$(mktemp -d "$PWD/build/ground-review-XXXXXX") &&
cp build/canyon-play-5/floor-3-walker.save "$session/campaign.save" &&
./build/deathward --canyon-expedition --save "$session/campaign.save"
```

For the native Windows build, run in PowerShell

```powershell
$root = Join-Path $env:LOCALAPPDATA 'Roughshod\canyon-transfer'
$session = New-Item -ItemType Directory -Path (Join-Path $root ([guid]::NewGuid().ToString()))
$save = Join-Path $session.FullName 'campaign.save'
Copy-Item (Join-Path $root 'canyon-play-5\floor-3-walker.save') $save -ErrorAction Stop
& (Join-Path $root 'cmake\Release\deathward.exe') --canyon-expedition --save $save
```

For a new campaign, use `--canyon-expedition --seed 5`. Add `--short-dev` for the Game Tuning window. The review requires no changes to the saved balance or view settings.

## Model choice

The Western, Town and Frontier source catalogs contain no matching rigged rat or insect. The [Roughshod animal catalog](../../../../assets/animals/CATALOG.md) identifies these existing rigs as **Polyperfect**. The Synty preference in the plan stands. Earlier references to Synty bees and spiders were incorrect.

The [renderer](../../../../src/render/EnemyModels.hpp) selects the existing rat for 21.0 and 853.0 and the cockroach for 217.0–3. The four shell colours distinguish the variants. The larger variant retains its larger radius. Idle, Walk and Run blend from the actor's current motion. The feet follow the lowest point of each pose vertically. The horizontal origin stays with the torso. Scale is uniform. The charge attack still uses its existing buffalo. Changes are confined to canyon presentation and tests. The packaged models, combat, hit detection, sounds, saves, editor and booth selections remain unchanged.

**Limitations.** The rat's tail and antennae on the insect are cosmetic extensions. Some insects are partially hidden by ground cover. The gold lines in the room 8 and bridge images came from [two attack warnings](guides.txt) on 15.0 and 42.0 with helpers off. The [existing toggle](../../visual-helpers-toggle/README.md) keeps attack warnings visible. The new small enemies drew zero guide pixels there. Revisit these marks when a replacement model has a readable attack cue. Human approval of the species, scale and visibility remains open.

## Matched views

The [donor runner](../../../../scripts/canyon-actors-reference.mjs) executes Dust Devils at `ffc1a9f`. It photographs the standing melee character at the seed 42 crossing with the same camera and foot position as the native actor. Dust Devils has no equivalent rat or insect. The comparison uses summed silhouette area at eight orientations. The ruler for the small rat is one quarter of the area of an adult at the same lens. Contrast is the difference between average luminance inside the mask and in a seven-pixel ring outside it.

| Body | Area relative to the reference | Donor contrast | Linux | Windows |
| --- | ---: | ---: | ---: | ---: |
| Cockroach | 100.10% | 34.2 | 34.5 | 34.7 |
| Adult rat | 100.24% | 34.2 | 35.9 | 36.0 |
| Small rat | 24.92% | 34.2 | 38.5 | 38.6 |

The [first shell](initial.md) scored 21.6. A cooler, darker tint improved its separation from the ground. [Linux](linux-metrics.md) and [Windows](windows-metrics.md) figures cover 22 views. These measurements describe the reference poses. They do not prove equal visibility in a moving fight.

The [Linux](linux-actors.txt) and [Windows](windows-actors.txt) checks measured 720 new pose samples per build. All fit the visibility bounds. Maximum vertical error against the requested floor and lift was 0.000000477 world units. The [combat pairs](compare.html) show the same replay ticks before and after the change. The [desktop comparisons](pixels.txt) cover 12 scenes. A repeated [cliff audit](cliffs.txt) measured at least 99.990568% overlap in 18 views. The [gallery check](gallery.txt) exercised all seven comparisons.

## Coverage

The [replay check](../../../../tests/canyon_completion_checks.hpp) now reports every live hostile entity and identity once per room, including later spawns and transformations. Tick zero is the first active step. A selected model that fails to load fails the test. The [audit script](../../../../scripts/canyon-cast-audit.py) rejects incomplete runs and duplicate observations.

The [Linux](linux-replays.txt) and [Windows](windows-replays.txt) runs cover 41 floors, 294 fights and 497 public room visits. Their [observations](samples.tsv) and [totals](cast.tsv) match. All 1,599 identities, entity IDs, rooms and first observed ticks matched the [prior samples](../containment/samples.tsv). Of these, 144 changed presentation. There were 78 rat and 66 insect appearances. Ready models rose from 977 to 1,121. The remaining 478 procedural observations span 92 identities. The counts measure these seven routes only.

The largest remaining families include explosive flyers (50), the enemy with detachable pieces (42) and charger variants (25). Preserve release, split and detonation cues when reviewing replacements. A procedural effect or projectile may need a different treatment from an enemy body.

## Verification

* The [Linux gameplay tests](linux-gameplay.txt) passed 31/31. The [canyon run](linux-canyon.txt) passed 17/19. The [legacy road and river rerun](legacy-rerun.txt) failed again. Both also [failed on the original code](baseline.txt) compiled at `e20c8aa9` with the same assets. The older layout lost a three-room road on seed 4 and a bank connection on seed 1. No test expectations were weakened.
* The [Windows suite](windows-final.txt) passed 36/36. The launching terminal disconnected. Results were read directly from the completed native CTest log.
* Seven active encounters reopened in fresh copies in the [Linux](linux-resume.txt) and [Windows](windows-resume.txt) main games. Closing on pause preserved each save byte for byte. The first Linux screen probe ran before the first frame was ready. The repeat waited for a rendered screen and checked the resulting image. The [snapshot schema](schema.txt) is unchanged.

Rebuild the review files from the repository with

```sh
cmake --build build --parallel 10 --target deathward deathward_gds_tests
build/deathward_gds_tests --canyon-actors build/critters-cast &&
node scripts/canyon-actors-reference.mjs build/critters-cast ../test-isaac &&
python3 scripts/canyon-actor-metrics.py build/critters-cast
for seed in 5 10 42 13 3 2 879
do
  build/deathward_gds_tests --canyon-completion "$seed" "build/canyon-play-$seed" >"build/canyon-play-$seed.log" || exit 1
done
python3 scripts/canyon-cast-audit.py build/critters-audit build/canyon-play-{5,10,42,13,3,2,879}.log
```
