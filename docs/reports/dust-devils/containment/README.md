# A sealed fight on seed 5

[Compare the pictures](compare.html) · [Transfer decisions](../../../dust_devils_transfer.md) · [Other playable fights](../bosses/README.md)

## Play a specific fight

The checkpoints below come from a normal run in the main game. Each starts [paused](paused.png). **Esc** resumes. Choose a copy so dying, changing settings or saving leaves the original intact.

| Save in `canyon-play-5` | What to watch |
| --- | --- |
| `floor-3-orbit.save` | Room 6. Approach the edge and move back along it. Watch the two bees turn along the sandstone and the green spider wind up. |
| `floor-3-orbit-west.save` | Room 7. Check the visibility of the second orbiting pair over cover. The body flashes yellow before a shot. |
| `floor-4-gate.save` | Room 2, at entry. The fight includes an enemy that splits in two. Its position on death depends on how you play. |
| `floor-4-split.save` | Exactly when the two smaller enemies appeared in the recorded run. Both should be on your side of the sealed passage. |

On Linux, run from the project directory.

```sh
session=$(mktemp -d "$PWD/build/edge-review-XXXXXX") &&
cp build/canyon-play-5/floor-3-orbit.save "$session/campaign.save" &&
./build/deathward --canyon-expedition --save "$session/campaign.save"
```

On Windows, run in PowerShell.

```powershell
$root = Join-Path $env:LOCALAPPDATA 'Roughshod\canyon-transfer'
$session = New-Item -ItemType Directory -Path (Join-Path $root ([guid]::NewGuid().ToString()))
$save = Join-Path $session.FullName 'campaign.save'
Copy-Item (Join-Path $root 'canyon-play-5\floor-3-orbit.save') $save -ErrorAction Stop
& (Join-Path $root 'cmake\Release\deathward.exe') --canyon-expedition --save $save
```

For a new playthrough, use `--canyon-expedition --seed 5` with a fresh save. Add `--short-dev` to use the tuning window. The earned saves are local outputs tied to their specific build. Regenerate them after rebuilding.

## Why the fight stayed sealed

The [earlier timeouts](../bosses/extra-seed.txt) turned out to involve actual movement. The [diagnostic trace](diagnosis.txt) records the first failure, a second failure uncovered by the first fix and both corrections.

* **Floor 3, room 6.** The orbit controller used a free ellipse centred on the player. In 9,995 sampled positions, 4,249 placed a flyer outside its room and 2,189 placed one in solid rock. Those counts overlap. A surviving actor still had 19.2 HP after 306 player shots.
* **Floor 4, room 2.** A parent died next to the closed gate at X 17.8173–18.2373. The birth routine tested the destination for clearance. Its fallback put one child at X 18.733 beyond the seal. It reached room 1 and then room 5. The player could never follow it through the closed gate.

[Orbit movement](../../../../src/combat/Willos.cpp) still computes the native angle, spacing, tracking and carry. Generated fights try the original displacement first and slide along an edge if the swept body would cross it. Height and projectile origin follow the flight surface over ordinary cover. [Spawn placement](../../../../src/combat/Monsters.cpp) checks room ownership before accepting each free offspring candidate. The same split now produces children at X 16.1673 and 16.647. Both were born inside the active room.

The [stair test](../../../../tests/canyon_encounter_checks.hpp) checks an ordinary shot and an attack allowed to pass through a prop. The latter still injures the player through cover. The same attack stops at the rock lip. The test also traces the closed stair gate. The terrain trace includes both sides of the raised surfaces. Legacy room collision and ordinary damage, weapon range and timing are unchanged.

## What passed

**Playback.** All seven seeds (3, 5, 10, 13, 42, 2 and 879) produced victories and then replayed from the initial state with the same commands, without the planner. The [Linux trace](linux-replays.txt) and [Windows trace](windows-replays.txt) cover 41 floors, 294 fights and 497 public room visits per platform. The [test](../../../../tests/canyon_completion_checks.hpp) compares each exit snapshot byte for byte within its build, collects the boss reward and checks that victory banks the proceeds once. The seed 5 run finished with five half-hearts, 13 items and 95 coins.

The two orbit groups produced 875 and 7,238 monitored positions. All passed the ownership and flight-clearance tests. Of these, 1,940 were above Y 1.1 and 1,563 were in the warning phase. This includes the arrival step of each actor. The earlier diagnostic starts at the next combat step and counts four fewer samples. The test also verifies the two child identities at birth and watches for entry into another encounter.

**Fresh process.** [Linux](linux-resume.txt) and [Windows](windows-resume.txt) opened the orbit, split, rail yard and train saves with a conflicting seed. Each loaded the saved floor and closed with unchanged campaign bytes. The first Windows command ended after the applications had closed. An independent repeat verified all four files. The [schema](fields.txt) still has 236 records and 2,457 fields. This does not make saves from older builds interchangeable.

**Graphics.** The [18 cliff comparisons](cliffs.md) retained at least 99.990568% rock-mask overlap. The largest sampled vertex discrepancy was 0.00001666 units. [Desktop captures](frames.txt) for eight combat moments had mean absolute RGB differences of 0.126–0.217 on the 0–255 scale. Some individual pixels differed by up to 144. The victory image matched exactly. These desktop comparisons measure two builds of Roughshod.

## Appearance and outstanding work

The [six comparisons](compare.html) include two matched changes of body, one fight at two different times and three matched camera pairs with Dust Devils at `ffc1a9f`. The two earlier gameplay frames already have the containment fixes. The scale pairs use the same camera target, projected feet and floor height. They have different room sizes, scenery, ground materials and models.

The [Linux measurements](linux-scale.md) and [Windows measurements](windows-scale.md) use the original Dust Devils ranged and melee roles. The animal fit compares silhouette area over eight directions. Contrast is the luminance difference between the body and its seven-pixel surroundings. The original green spider scored 21.6 against a reference of 34.2. The table shows the adjusted values.

| Polyperfect animal | Reference role | Area relative to reference | Reference contrast | Linux | Windows |
| --- | --- | ---: | ---: | ---: | ---: |
| Orbiting bumblebee | Ranged | 100.11% | 51.6 | 51.1 | 51.6 |
| Green spider | Melee | 100.30% | 34.2 | 34.9 | 35.2 |
| Yellow spider | Melee | 100.30% | 34.2 | 35.1 | 35.4 |

These measurements concern the standard poses. Smaller variants and swarm members use reduced spans. The campaign keeps the existing colliders, hit points and attack timing. The attack pose samples the controller frame. The orbiting bee still flashes on alternating pairs of warning frames, and the swarm follows its original hop height. The [Linux](linux-actors.txt) and [Windows](windows-actors.txt) checks cover 252 pose samples, including the attack and the bounding volume used for visibility. The six variants drew zero aiming-guide pixels with helpers off. Other enemies still use their existing attack warnings. Human review of silhouettes, motion, warning visibility and play difficulty is open.

### Which bodies still need work

[The later ground animal review](../critters/README.md#coverage) supersedes this count. The following observations describe the earlier build.

The [selection counts](cast.tsv) and [individual samples](samples.tsv) came from an instrumented Linux pass over the seven routes. For every fight the diagnostic checked all live, non-friendly actors at entry and after each combat step. It recorded each distinct entity ID and monster identity once per fight, including transformations, offspring, environmental actors and separate boss parts. It checked the actual canyon model selection, preparation and readiness. These counts do not measure screen time or the entire game catalog. The names in the table are internal mechanics identifiers.

* 977 of 1,599 observations had a ready asset selection. The new six variants account for 44 of them. No selected asset failed to prepare.
* 622 observations across 98 identities still used the procedural path. The most frequent were 217.0 (56), 853.0 (40) and 21.0 (38). Together these three account for 134 appearances. Seed 5 shows all three. Check the existing animal rigs against movement and attack cues before choosing replacements.
* The renderer keeps the normal campaign and booth model selections. The new bindings apply to the canyon transfer modes.

### Regression checks

The initial [Linux suite](linux-suites.txt) and [Windows suite](windows-suites.txt) found two stale seeded-room assertions. The same tests failed on [the pre-transfer source](parent.txt) at `e20c8aa9`. The nine exact identities are still generated at their original floor depths. Only the test seeds and room numbers changed. The [Linux](linux-variants.txt) and [Windows](windows-variants.txt) reruns still require legal placement, dormant animation, no off-room attacks and actual controller activation. The final [Linux](linux-final.txt) and [Windows](windows-final.txt) runs cover 45 and 34 selected tests, respectively. The Windows console session disconnected while CTest was running. The Windows table comes from the native CTest log.

## Repeating the checks

```sh
cmake --build build --parallel 10 --target deathward deathward_gds_tests
build/deathward_gds_tests --canyon-completion 5 build/canyon-play-5
build/deathward_gds_tests --canyon-encounter
build/deathward_gds_tests --canyon-actors build/route-cast
node scripts/canyon-actors-reference.mjs build/route-cast ../test-isaac
python3 scripts/canyon-actor-metrics.py build/route-cast
ctest --test-dir build -R '^canyon_(actors|encounter|completion|rail_completion|orbit_completion)$' --output-on-failure
```
