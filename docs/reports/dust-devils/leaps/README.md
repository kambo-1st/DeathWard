# Leaps, throws and charges

[Compare the frames](compare.html) · [Transfer decisions](../../../dust_devils_transfer.md) · [Earlier rail yards](../rails/README.md)

## Play a fight

Run `python3 scripts/canyon-review.py pitcher --short-dev` from the repository root and press **Esc**. Look left of the player. A green coat raises a pot as a rabbit crosses the fight. Replace `pitcher` with another name from the table to start at a different moment. Each run uses a private copy of a real campaign save.

| Start | What to watch |
| --- | --- |
| `pitcher`, `hoist`, `toss` | Check whether the green coat and throwing arm read before the projectile appears. The pot overlaps the face from some angles. |
| `bound`, `skyward`, `touchdown`, `landed` | Follow the brown rabbit through a short jump or a high leap. Watch the feet and the gap to the shadow. |
| `web`, `pounce`, `scuttleback` | The jumping spider passes very close to the gunslinger. Check their silhouettes as they overlap. |
| `stampede`, `thunder`, `graze` | Follow the larger russet buffalo through a charge and turn. |
| `flask`, `sluice` | The blue, headless walker carries a small barrel cactus. It fires as it moves. |

Turn on **Game Tuning → View → Visual Helpers** to compare the targeting circles. The [full list](launches.txt) has 179 starting points. **Visual acceptance remains open.** The pale rabbit and orange coat have controlled comparisons only. The orange coat carries a lantern instead of a pot. No new setting or export field was needed.

## Models and motion

The [model selector](../../../../src/render/EnemyModels.hpp) uses Roughshod’s [Synty coats](../../../../assets/enemies/western/README.md), clay pot, lantern and [barrel cactus](../../../../assets/props/actor-models/README.md). The two rabbits, yellow spider and Cape buffalo use Roughshod’s [existing Polyperfect animal catalog](../../../../assets/animals/README.md). These are proposed visual choices for review. The game still owns the original health, contact radius, movement speed, firing cadence and drops.

* The [hand attachments](../../../../src/render/CanyonEnemyProps.hpp) follow the animated right hand. The two aimed throws use the loaded shooting frame and duration. If a throw waits for capacity, the hand stays raised and the prop remains visible until release. The wandering actor has no windup. Its cactus stays in hand.
* The [hop controller](../../../../src/combat/TargetHops.cpp) already computes the height of each jump. The rabbit and spider sample their skeletal clips at the same fraction of the arc, with the bottom of the mesh aligned to the controller height. The renderer adds no second arc.
* The heavier charger uses the existing buffalo walk and run, with its native size relative to the ordinary buffalo. The spider initially covered 213% of the reference area. Refitting brought it to 99.96%.
* The first screenshots exposed yellow targeting circles even with helpers disabled. The final [warning pass](../../../../src/render/MonsterVisuals.hpp) follows the helper switch for both jumping species and the throwers in canyon play. The ordinary presentation retains its earlier warnings.

## Measurements

The 116 comparisons on [Linux](actors.md) and [Windows](windows-actors.md) use the [actual Dust Devils renderer](../../../../scripts/canyon-actors-reference.mjs) in the sibling checkout, at matching camera and actor coordinates. The final seven rows cover this batch. The two intact coats match the ranged reference height of 2.31468 within 0.00005 world units. The headless coat keeps its shorter silhouette. All three use the reference foot position. Animals use total silhouette area from eight directions. The pale rabbit and buffalo retain the original squared radius ratios of 117.36% and 156.25%. All four area measurements are within 0.2% of their individual targets. For these seven views the difference in local luminance contrast is below two levels on a 0–255 scale. This measurement is specific to the sampled camera, lighting and poses.

The [gallery](compare.html) pairs the seven source views with 18 before-and-after Roughshod combat frames. [Recorded ticks](scenes.txt), [RGB differences](differences.txt) and [save digests](save-digests.txt) bind the two sets of gameplay images to the same encounters. For each save comparison, omit the outer checksum line and the 64-byte build identifier after the schema hash. The rest of all 18 saves matched byte for byte. The live loader still checks the original build identifier. The [desktop and phone viewer checks](gallery.txt) exercised both directions of all 25 comparisons.

## Seed 15

Both old builds could repeat their own input tapes. On floor 8 in room 2, the walking boil consumed the same number of random values but assigned two values to different parts of its projectile radius. In the [recorded trace](regression.txt), command 563 produced a third radius of 0.195006922 on Linux and 0.141953602 on Windows. The third projectile persisted for an extra command on Windows. The first movement difference appeared at command 1038. The earlier [actor comparison](../rails/actor-differences.txt) first detected the outcome in room 4.

[Explicit draw order](../../../../src/combat/LobFlight.hpp) keeps the existing Linux order for the size bit and the fractional offset. Other affected lob controllers also sequence their draws, including the optional leaper draws and angle before distance for scatter. No seed, probability, combat coefficient or save field changed. The [regression test](../../../../tests/boil_tests.cpp) failed on the previous Windows build and passed on the previous Linux build. It checks all three radii and the final random state on both emitting bodies.

| Floor 8 | Commands | Final health | Coins |
| --- | ---: | ---: | ---: |
| [Linux before](linux-before.txt) and [after](linux-after.txt) | 22,173 | 1 | 174 |
| [Windows before](windows-before.txt) | 20,435 | 1 | 173 |
| [Windows after](windows-after.txt) | 22,173 | 1 | 174 |

The earlier [Hardy movement test](../../../../tests/hardy_tests.cpp) failed against the preserved library as well. At tick 96 the supposedly unobstructed charge crossed the player at one frame rate and stopped against the player at the other. The four-second test now keeps the player and wall outside the motion, verifies a real launch and retains the old tolerance. The separate collision behavior at 30 and 120 Hz remains different. The natural placement check now uses seed 36, floor index 2, room index 7, verified against the earlier library. Seed 5 no longer supplied that resident.

## Coverage

Nine campaigns covered [54 floors, 657 visits and 388 fights](campaigns.txt) per platform. The [2,155 actor records](samples.tsv) include transformations, summons and boss parts, counting each identity once per actor per fight. The [nine-run counts](cast.tsv) include 2,124 with models and 31 procedural selections across 17 identities. The earlier Linux build had 2,104 with models and 51 procedural selections. Both platforms now agree on the campaign summaries and actor records. These checks do not establish equality of every floating point operation or every possible campaign.

The separate [64-seed initial placement survey](initial-seeds.tsv) covers 385 generated floors, including 11,330 initial selections. Of those, [176 across 42 identities](initial-roster.tsv) were procedural. Four additional identities appeared during fights. The [combined list](remaining.tsv) has 46 known gaps. Rail-mounted fires, movable TNT and hot coals are the next group to investigate. The [six rail yards](initial-tracks.tsv) retained zero overlaps outside their entrances.

## Verification

The [Linux](linux-suite.txt) and [Windows](windows-suite.txt) runs each passed 33 selected suites before the final helper cleanup. The Linux wrapper received a termination signal after all four stages had written their results. The [cliff measurements](cliffs.txt) matched all 18 earlier comparison rows. The first temporary scale probe linked old renderer objects after the model array grew and crashed. Rebuilding the matching renderer corrected it. An early seven-view reference manifest lacked projection fields. The complete native manifest passed the source checks.

The final helper pass repeated the full campaign runs and actor checks. The Windows launcher process ended before its child programs. I checked all nine completed record and replay logs directly, then repeated the actor, camp, dust and nest checks under a fresh launcher. [Linux](linux-actors.txt) and [Windows](windows-actors.txt) exercise 448 states across the seven additions, including hand contact, release, queued shots, airborne height, shrink, camera and shadow bounds. The guide tests render zero warning pixels when disabled and visible pixels when enabled. The [Linux graphics checks](linux-graphics.txt) cover pose caching and Western scene models. [All Linux capture stages](linux-captures.txt) passed. The two platforms produced identical raw dust and camp motion samples. [Linux](linux-resume.txt) and [Windows](windows-resume.txt) opened six sampled fights in the main game. Keep review saves with their own build.

## Reproduce

From the repository root with a working display, use one build for the game and the recorder. The three seeds below provide all 18 new combat views. Add 5, 10, 13, 3, 2 and 879 to repeat the wider campaign sample.

```sh
cmake -S . -B build
cmake --build build --parallel 6 --target deathward deathward_gds_tests deathward_boil_tests deathward_hardy_tests
ctest --test-dir build -R '^(boil_family|hardy_family|canyon_actors)$' --output-on-failure
for seed in 38 42 15
do
    build/deathward_gds_tests --canyon-completion "$seed" "build/canyon-play-$seed"
done
build/deathward_gds_tests --canyon-actors build/leap-comparison
node scripts/canyon-actors-reference.mjs build/leap-comparison ../test-isaac
python3 scripts/canyon-actor-metrics.py build/leap-comparison
python3 scripts/canyon-review.py pitcher --short-dev
```
