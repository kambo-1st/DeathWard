# Iron guards and scavengers

[Compare nine combat moments and twelve size references](compare.html) · [Transfer plan](../../../dust_devils_transfer.md#6-character-models-and-animations)

## Play a fight

From the repository root, run `python3 scripts/canyon-review.py guard --short-dev`. Press **Esc**. Look just above and to the right of the player. A guard is approaching across clear ground. Circle around it and shoot from the red side. Try `pair` next to see what happens when the ore breaks loose.

Each launch copies a saved, normal-damage replay encounter into a private directory. The player keeps the items, health and companions earned on that route. **Game Tuning → View** controls zoom and helpers. Apply and export use the existing editor. The models add no combat settings.

| Use this key | Seed · floor · room | What to look for |
| --- | --- | --- |
| [guard](guard.png) | 42 · 5 · 8 | The iron plate turns with the protected side. |
| [hinge](hinge.png) | 5 · 5 · 2 | Two carriers have larger red stones. Watch for the split. |
| [pair](pair.png) | 42 · 5 · 8 | The loose stone and the flashing coat are right beside the player. |
| [runner](runner.png) | 5 · 5 · 2 | A fast guard carries a copper plate. |
| [swoop](swoop.png) | 5 · 4 · 2 | Follow the slate bird as it turns into a dash. |
| [rust](rust.png) | 5 · 4 · 2 | Keep clear of the red bird when it dies. |
| [escort](escort.png) | 10 · 6 · 2 | The pale bird and its smaller companions approach together. |
| [satellite](satellite.png) | 10 · 6 · 2 | Watch the escort's orbit. |
| [adult](adult.png) | 42 · 7 · 7 | Watch the large bird at the left cliff. |

The [full list](launches.txt) includes earlier encounters. The [nine captures](scenes.txt) use the same actor IDs, ticks and distances in the prior and current renderers. The comparison uses the previous game renderer with only the capture triggers added. The two games have different enemies and attacks. The Dust Devils pictures are size and contrast references for the two roles.

## Coverage

The [seven campaigns](replay-checks.txt) include 41 floors, 497 visits and 294 fights. The [sample list](samples.tsv) counts each actor and transformation once per fight. The same 1,599 entries matched on Linux and Windows, including identity, entry tick and entity ID. Both sets of [Linux](linux-replays.txt) and [Windows](windows-replays.txt) summaries match the preceding lantern build. These checks cover the sampled routes. They cannot establish balance or roster coverage for every seed.

| Group | Additional appearances with a loaded model |
| --- | ---: |
| Five guard variants and the loose stone | 31 |
| Three ordinary birds and the adult | 16 |
| Orbiting escort and paired shooter | 5 |
| Total | 52 |

The model count rose from 1,430 to 1,482 (92.7%). [41 identities still use procedural shapes](cast.tsv) across 117 observations. The reflecting guard appeared only in controlled views and its dedicated placement test. The paired shooter appeared once in a campaign outside the nine checkpoints. The next group of stone attackers and the related suction hazard accounts for 28 observations.

## Models and cues

* The guard bodies reuse the Synty Thug01, Thug02 and cropped Thug02 rigs. The plate and ore follow the animated chest. The game still uses its [directional armour check](../../../../src/combat/MasksAndRemnants.cpp). Exposed ore indicates the open side of that test. There is no separate ore hitbox on the intact body. The reflecting guard changes plate colour after its turn delay.
* On separation the coat has two plates and no exposed stone. The ore follows its own entity, collision and jump height. The renderer never adds a second jump arc. The existing [linked lifecycle and attack timings](../../../../assets/mechanics/knights.mechanics) are unchanged.
* The birds and bees use Roughshod’s [Polyperfect animal collection](../../../../assets/animals/README.md). The vulture uses its Fly clip, with separate plumage for each variant. The adult keeps the existing burrow, hidden and falling states. The paired bee uses the active shot timing, and its guide disappears when visual helpers are off. Other modes keep their previous selections.
* These are presentation choices for review. In particular, keep an eye on how clearly the red ore reads during a turn, how easy the loose stone is to find in the flash, and how the burrowing adult reads as a bird.

## Measurement

The [reference script](../../../../scripts/canyon-actors-reference.mjs) renders the actual Dust Devils source at `ffc1a9f`. It matches the camera, crossing, actor and player positions. Scale and adjacent-ground contrast are measured separately in [Linux](linux-metrics.md) and [Windows](windows-metrics.md) captures.

Full guards use the pursuer's 2.01293 unit standing height at radius 0.7. The heavier guard retains its 0.75 radius ratio. The cropped coat inherits the full rig's scale. Plate width can increase projected area. The other seven views use the combined silhouette area across eight headings with a 1% tolerance, including the adult's squared radius ratio. Contrast tolerance is three luminance levels out of 255 for these twelve reference poses. The guards cover about 12–36% more pixels than the reference across eight headings with their kit. The 65 previous masks and eight-heading images were unchanged in the Linux rerun. These measurements do not establish matching silhouettes in every pose, shadow or weather condition.

The [flight probe](flight.txt) found a wing reaching 0.65 units below the ground. The final placement uses 64 samples over the full downstroke at load time. The paired bee has additional clearance during its attack. The animation probe repeated 200 poses per checked variant. [Linux](linux-actors.txt) and [Windows](windows-actors.txt) also exercised 1,440 poses across this and the preceding group, including shrink, champion size, armour orientation, reflection timing, wing clearance, hidden bodies, hopping, guide visibility and culling bounds.

## Checks and limitations

* The original [test run at the plan checkpoint](baseline.txt) failed two historical room witnesses. The updated tests use the current generator's actual placements and retain the original checks for difficulty bands, legal footprints, controller activation, combat and respawn. No spawn rules changed.
* [Build fingerprints](builds.txt) identify the source, assets and matching checkpoint sets. A [Windows relink](build-retry.txt) initially failed while the replay process held the test executable. The retry succeeded after replay ended. The replay and capture used the same Windows source and save identifier as the subsequent build. A Linux capture interrupted by its shell was rerun from the start.
* All 32 [Linux tests](linux-suite.txt) passed. The [Windows suite](windows-suite.txt) passed 31 and failed during temporary file removal in the orbiting enemy test. The test held its own input stream open. After closing that stream, the [Windows rerun](windows-maw.txt) and [Linux rerun](linux-maw.txt) passed. This last change affects the test fixture only.
* [Visibility and particles](visibility.txt) · [Cliff comparison](cliffs.txt) · [Desktop image differences](images.txt)
* [Linux game launches](linux-resume.txt) · [Windows game launches](windows-resume.txt) · [Gallery controls](gallery.txt)
* Human review remains open. See the [transfer plan](../../../dust_devils_transfer.md) for the other outstanding visual and play checks.

## Reproduce

Run from the repository root. The source comparison uses the adjacent Dust Devils checkout with Three.js, Playwright and Chromium. The measurement script uses NumPy and Pillow.

```bash
cmake -S . -B build
cmake --build build --parallel 6 --target deathward deathward_gds_tests
build/deathward_gds_tests --canyon-actors build/iron-cast &&
node scripts/canyon-actors-reference.mjs build/iron-cast ../test-isaac &&
python3 scripts/canyon-actor-metrics.py build/iron-cast

for seed in 5 10 42 13 3 2 879
do
  args=("$seed")
  case "$seed" in
    5|10|42|879) args+=("build/canyon-play-$seed") ;;
  esac
  build/deathward_gds_tests --canyon-completion "${args[@]}" >"build/canyon-play-$seed.log" || exit 1
done
python3 scripts/canyon-cast-audit.py build/canyon-play-audit build/canyon-play-{5,10,42,13,3,2,879}.log
build/deathward_gds_tests --canyon-camp build/canyon-play-camp
build/deathward_gds_tests --canyon-dust build/canyon-play-air
python3 scripts/canyon-review.py --list
```
