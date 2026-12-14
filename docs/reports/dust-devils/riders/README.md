# Wheels, wings and carriers

14 December 2026 · Roughshod canyon expedition · visual approval pending

## Play a fight

Run `python3 scripts/canyon-review.py motherlode --short-dev` from the repository root and press **Esc**. Look left of the player. A pair of loaded wheels rises above its shadow and releases a volley. Try `boulder` to play through the split, then `pebbles` to start one simulation step later. The reference saves stay separate from the copies used for play.

[Compare 48 pairs](compare.html) · [Browse 223 checkpoints](launches.txt) · [Open the transfer plan](../../../dust_devils_transfer.md)

| Start | What to look for |
| --- | --- |
| `wildfire`, `scorch` | Follow the flame from the top of the hare's jump to its landing. |
| `watchlight`, `lookout` | Look for the change in the lamp before and after the beam. |
| `spout`, `porter` | Follow the blue sack while its carrier turns. |
| `unfurl`, `crown` | Check whether the opening stones make the four directions readable. |
| `motherlode`, `scattershot` | Compare the rising cargo with the wheels on the ground. |
| `boulder`, `pebbles`, `rolling` | Watch the single load turn into smaller wheels. The impact hides part of the split for a frame. |
| `countershot`, `diveview` | Check the palm flash on the dark coat and the wing position during the dive. |

The controls, launcher and encounters run through the main game. `--short-dev` adds Game Tuning, which still supports Apply, Save and Open. The model bindings and rig offsets are part of the art. This change adds no gameplay settings, map generation draws or new source meshes.

## Coverage

The [nine campaigns](campaigns.txt) span 54 floors, 657 public visits and 388 fights per platform. All **2,155 actor observations** used loaded models, up from [2,136](../freight/README.md#coverage). The [actor list](cast.tsv) and [observation log](samples.tsv) count each combat actor and identity once per fight, including spawned children and transformations. This sample now covers all 13 previously procedural identities that appeared during those fights.

The separate Linux initial placement surveys cover the actors present when floors are built. They can miss later transformations, children and rare encounters. They overlap the campaign seeds, so the counts should stay separate.

| Seeds | Floors | Placements | Procedural | Distinct procedural identities | Evidence |
| --- | ---: | ---: | ---: | ---: | --- |
| 1–64 | 385 | 11,330 | 49 | 21 | [By seed](initial-seeds.tsv) · [By identity](initial-roster.tsv) · [Six rail yards](initial-tracks.tsv) |
| 65–128 | 390 | 11,543 | 45 | 19 | [By seed](fresh-seeds.tsv) · [By identity](fresh-roster.tsv) · [Six rail yards](fresh-tracks.tsv) |

The first sample previously had 176 procedural selections. The second sample found five more identities. [Merge the counts](merge.py) to see the [26 remaining identities](remaining.tsv) across 22,873 initial placements. The most frequent are Dinga, Nest and Hopper. Neither sample establishes full roster coverage.

## How the models work

| Mechanics IDs | Appearance in Roughshod |
| --- | --- |
| 60.0, 300.0 | A lamp on a crate turns with the beam. A stone bud opens around four firing lanes. |
| 40.0–2, 57.0–2 | Paired wheels show the charge direction. The larger version carries ore that lifts before the volley. The controller still owns the split. |
| 16.0, 22.0–1, 53.0–1 | Five Western coat variants. Three carry a sack. The others show a pulse at the hand. |
| 54.0 | A brown hare carries a flame attached to the chest. The body and flame share one jump height. |
| 25.3.0, 25.3.1, 25.4, 25.5 | Four honeybees with different tips or cargo. |
| 38.0, 38.1.0, 38.1.1, 38.3 | Four eagle appearances share the controller's teleport visibility and use the pack's attack animation during a dive. |

Western people and props use the existing Synty assets. The animated hare, honeybee and eagle use [Roughshod's Polyperfect catalog](../../../../assets/animals/README.md). [Model selection](../../../../src/render/EnemyModels.hpp) and [attached props](../../../../src/render/CanyonEnemyProps.hpp) use existing gameplay state. The art choices need visual review, particularly the wheel silhouettes, the blue sack, the two coats with hand effects and the white birds.

## Reference and limits

The [gallery](compare.html) separates two kinds of evidence. The first 26 pairs show Roughshod before and after at the same gameplay ticks. The [capture records](scenes.txt) identify the floor, room, tick and actor. The [save comparisons](save-digests.txt) cover the corresponding Linux snapshots. Every gameplay byte matched after removing the outer checksum and the 64-byte build fingerprint. In the combat pairs the viewer composites changed pixels over the current frame to reconstruct the older RGB image. Keep the paired PNG files together.

The last 22 pairs compare the native figures with the equivalent upright or ranged **role** in the actual Dust Devils seed 42 crossing. Dust Devils has no matching enemy for each Roughshod identity. The [reference script](../../../../scripts/canyon-actors-reference.mjs) renders the donor source with the same actor position, camera and player framing. The five standing figures use the reference rig height and sole, within 0.00005 world units. The other 17 use aggregate projected area over eight directions, within 1% of the target. For the small white bird the target is scaled by (0.35 / 0.55)², or about 40.5% of the full size. The [metric script](../../../../scripts/canyon-actor-metrics.py) also checks the difference in local luminance contrast against a limit of three for all 22 figures.

These measurements cannot establish identical pictures, animations or readability in every room. In `closed` the bee can hide the stones. The bird at `rustwing` is near the top edge of the frame. Use `unfurl` and `diveview` to see the same actors more clearly. The [first failed comparisons](first-fit.txt) show the lamp at 68.32% of its target and a white bird that was too dark on Windows. The lamp was recalibrated at the correct site and the white bird tint was lightened. The reference targets and limits stayed the same.

## Regression checks

The [previous binaries](previous-failures.txt) reproduced two controller test failures. The [old input pattern](old-controls.txt) left three targets beyond the effective range after teleportation. The test player now approaches at distances over five, backs off under three and strafes in between. The second test now uses current generated locations with the same four required identities. Its indices start at zero. The [rerun](controller-rerun.txt) retained the original player health, damage, shot timing and time limits. All [nine controller tests](controllers.txt) passed. These changes are confined to tests.

An initial Windows launch advanced a private copy of `wildfire` by about 0.62 seconds during concurrent validation. It did not touch the recorded checkpoint. Eight isolated launches subsequently preserved the starting snapshots. The cause of the earlier change is unresolved. The first phone-width browser test also assumed a resize resets the displayed pair. The corrected test checks the retained selection first and then exercises both arrows from the first pair.

The [Linux](linux-suite.txt) and [Windows](windows-suite.txt) reports cover the selected 28 gameplay and integration cases. The native actor checks on [Linux](linux-actors.txt) and [Windows](windows-actors.txt) exercise 1,408 poses for these 22 identities, including attack holds, teleport visibility, cargo, height and shadow bounds. The [Linux scale table](actors.md) compares 138 views with the donor. Windows scale verification is running again after the white bird correction. The recorded Windows suite and private launches predate that final tint adjustment. The [cliff comparison](cliffs.txt) retains the previous measurements. See also the [Linux graphics checks](linux-graphics.txt), [capture results](linux-captures.txt), [desktop and phone gallery tests](gallery.txt) and eight private launches each on [Linux](linux-resume.txt) and [Windows](windows-resume.txt).

## Reproduce

From the repository root with the desktop game and test binary built, run the following in Bash. The reference capture expects the neighbouring Dust Devils checkout with the code at `ffc1a9f`, its installed browser and a display. The commands regenerate review saves under `build/canyon-play-*`. Preserve any previous captures you need before reusing those paths.

```bash
set -e
build/deathward_gds_tests --canyon-actors build/riders-review
node scripts/canyon-actors-reference.mjs build/riders-review ../test-isaac
OPENBLAS_NUM_THREADS=1 python3 scripts/canyon-actor-metrics.py build/riders-review

for seed in 5 10 42 13 3 2 879 38 15
do
  build/deathward_gds_tests --canyon-completion "$seed" "build/canyon-play-$seed" >"build/canyon-play-$seed.log"
done
build/deathward_gds_tests --canyon-hatch build/canyon-play-10
build/deathward_gds_tests --canyon-camp build/canyon-play-camp
build/deathward_gds_tests --canyon-dust build/canyon-play-air
python3 scripts/canyon-cast-audit.py build/riders-audit build/canyon-play-{5,10,42,13,3,2,879,38,15}.log
python3 scripts/canyon-review.py --list
python3 scripts/canyon-review.py motherlode --short-dev
```

For the independent placement counts use the [Linux survey](../shells/initial.sh) with a Makefile build. Each invocation writes to a new directory and prints the path.

```bash
bash docs/reports/dust-devils/shells/initial.sh 1 build/riders-audit/samples.tsv
bash docs/reports/dust-devils/shells/initial.sh 65 build/riders-audit/samples.tsv
```

To merge new results, copy [merge.py](merge.py) and the campaign `cast.tsv` to an empty directory. Put the first survey's `initial-roster.tsv` and `initial-seeds.tsv` there and rename the second pair to `fresh-roster.tsv` and `fresh-seeds.tsv`. Run the copy of `merge.py` to create the combined list there.
