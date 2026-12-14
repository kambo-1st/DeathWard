# Beacon · plateau scenes and fire contact

14 December 2026 · [Open the comparison](compare.html#cart) · [Review all ten decisions](../review.html) · [Transfer plan](../../../dust_devils_transfer.md)

## Play the main game

On Windows open `%LOCALAPPDATA%\Roughshod\canyon-transfer\beacon\Play Heights.cmd`. On Linux run `python3 scripts/canyon-review.py --site fires` from the checkout. Press **Esc** to resume. Each launch uses a private copy and allows Game Tuning. Keep earlier saves with their original builds. For a normal expedition use **Play Canyon.cmd** or [the full launch command](../../../short_development_mode.md#generated-cliffs-and-stair-forks).

| Key | Linux site | What to check |
| --- | --- | --- |
| 1 | [west](compare.html#west) | Bridge approach, rails, flag and barrel |
| 2 | [east](compare.html#east) | Crate, barrel, tall cactus and descent |
| 3 | [tower](compare.html#tower) | Tower roof, light and silhouette |
| 4 | [cart](compare.html#cart) | Loaded cart, lamp and four barrels. Choose the earlier build for the old scale. |
| 5 | [ruins](compare.html#ruins) | Lamps at the far end of the stone arch |
| 6 | [fires](compare.html#fires) | Seed 5, room 5 with seven live fireplaces and its ordinary enemies |
| 7 | [camp](compare.html#camp) | Seed 42, entrance by the wagon |

Choices 1–5 skip to an overlook on a 15-room floor and clear that encounter for inspection. Choice 6 skips the approach and preserves the live encounter. Choice 7 uses the normal walk from spawn. The checks reopen all seven saves with invulnerability disabled. [Desktop launch checks](launches.txt) and [browser checks](browser.txt) cover the menu, Linux commands, both page widths and all 20 images. The first Windows menu lost the selected number when a variable was set. The corrected menu reads the choice before assigning it. Cancel and all seven choices passed.

## Fire contact

The [renderer](../../../../src/render/Renderer.cpp) draws both rings with the same model. The entrance ring belongs to the camp scenery. An active floor fireplace is a [combat actor](../../../../src/combat/EnvironmentActors.cpp). The [first-floor records](floor-fires.tsv) show zero combat fireplaces on seed 42. Four of the 17 recorded opening floors have them. This sample covers specific campaigns and does not estimate spawn probability.

| Controlled contact | Player, half-hearts | Ordinary spider, HP |
| --- | --- | --- |
| Seed 42 scenic camp | 6 → 6 | 20.8 → 20.8 |
| Seed 5 lit fireplace | 6 → 5 | 20.8 → 10.8 |
| Same fireplace extinguished | 6 → 6 | 20.8 → 20.8 |

The [Linux](linux-sites.txt) and [Windows](windows-sites.txt) contact tests used separate copies of the resumed simulation for the player and spider. They retained one generated fireplace at a time and removed other actors that could hit the player. A second check [walked into all 14 fires](walks.txt) on seed 5 in room 5 and seed 81 in room 6. The same routes with the fires spent caused no damage. An earlier walk with all enemies present took damage before reaching the fire, including on the extinguished route. A recent hit or dodge can protect the player on arrival.

The [swarm spider rule](../../../../src/combat/FireReactions.cpp) excludes fireplace contact. The variant test left the swarm at 15.04 HP and the ordinary spider at 10.8 HP. [Linux](linux-fire.txt) and [Windows](windows-fire.txt) passed all three fire suites. No gameplay or balance rule changed. **Game Tuning → Rooms → Doors and breakables → Fire contact damage** controls player damage. Its default 0.5 heart is stored as one half-heart in `room_props.fire_damage_half_hearts`. It can already be edited and exported.

## What changed on the plateaus

The previous cart was too small. The final argument to the source wagon call is a rotation of 0.65 radians. The Synty two-wheel cart now aligns the centre of its bed to that anchor, carries a barrel and crate, and has four barrels on the ground nearby. The bed fit and wheel silhouette are specific to Roughshod. The water tower uses the existing Western asset. A first pass gave it a height of 5.475. The source measurement rejected that height. Its fitted envelope now spans 4.85 vertically.

The two outer rails use the existing bridge timber. Four flags reuse [one Frontier pole and cloth](../../../../assets/western/README.md#canyon-flags). The crossing uses 14 lights on the largest layout, including the four bridge lights. The two glow sprites on each lantern now rotate with the parent and cart in both render paths. Scenic cargo stays separate from rewards and combat collision. The density check rebuilds vegetation at zero and restores the 250% setting. No new tuning fields were needed.

### Matched views

The [reference script](../../../../scripts/canyon-landmark-reference.mjs) reads `main.js` at Dust Devils `ffc1a9f`, observes the original scene graph before batching and projects the same local camera targets. The browser comparison uses the original 1280 × 800 RGB frames in lossless WebP. The [source](landmarks-source.tsv), [Linux](linux-landmarks.tsv) and [Windows](windows-landmarks.tsv) files contain 49 geometry and placement records, 20 lookout glow sprites and five camera records. The [largest numeric difference](landmarks.txt) was below 0.000006 in world coordinates and 0.00013 pixels in projection. These measures cover selected anchors, dimensions and directions. They do not measure pixel identity of different meshes.

For the three lookouts, the optional **same lighting distance** view changes one input to the original lighting function. It uses the character's distance from the map origin on the Roughshod floor. At the stone arch the distances are 91.95 and 134.81. The source sun intensity falls from 4.304 to 2.605. This explains the cooler scene at the new location. Both unmodified exposures remain available. Roughshod keeps the source lighting formula. Ground colour, other rooms, caster silhouettes and enemies can still differ.

The [Linux](linux-rock.txt) and [Windows](windows-rock.txt) cliff checks compare 36 views and 20 geometry samples each against the original renderer. Minimum silhouette intersection over union was 99.991329%, with 33 unmatched pixels at the bend. The largest bidirectional vertex distance was 0.00002291. These measurements apply to the sampled terrain. Visual acceptance of the model fits, lighting and gameplay views remains open.

## Gameplay verification

Both builds passed the eight selected canyon tests ([Linux](linux-suite.txt), [Windows](windows-suite.txt)) and normal visitor and tuning checks ([Linux](linux-gds.txt), [Windows](windows-gds.txt)). The [seed 42 route](route.txt) passed on both. The initial command used half-spans 7 and 9 where the tool requires full spans. The corrected command uses 14 and 18.

The [17 recordings and replays](replays.tsv) cover 103 floors, 740 fights, 1,253 room visits, 4,050 actor records and seven alternate input sequences. [All 292 checkpoints reopened](restored.txt) on each platform. The comparison matched the preceding Sundial replay hashes and restored rows. Two Linux batches ended early with status 143. Interrupted seeds were rerun, then the complete result set was checked. The Windows test wrapper also ended early during the eight-test suite. Its native CTest log records all eight results. Only the final Beacon build contributes to these results.

## Reproduce the checks

Use a fresh output directory for each build. Run the following from the repository root with the desktop dependencies and the Dust Devils checkout available.

```sh
cmake --build build -j4 --target deathward deathward_gds_tests deathward_canyon_travel_tests deathward_fire_reaction_tests deathward_spider_variant_tests
out=$(mktemp -d build/beacon-check.XXXXXX)
build/deathward_gds_tests --canyon-sites "$out/sites"
build/deathward_gds_tests --cliff-floor-audit "$out/floor-audit"
build/deathward_gds_tests --canyon-camera "$out/camera"
node scripts/canyon-landmark-reference.mjs "$out/camera" ../test-isaac
node scripts/canyon-cliff-reference.mjs "$out/floor-audit" ../test-isaac
python3 scripts/canyon-cliff-metrics.py "$out/floor-audit"
ctest --test-dir build -R '^(canyon_fire_walk|monster_fire_reactions|spider_variants)$' --output-on-failure
build/deathward_canyon_travel_tests --walk 42 110 14 18
```

For the complete replay comparison use [the campaign instructions](../survey/README.md) and [the verification script](../survey/verify.py). The site saves are separate from the 292 recorded checkpoints.
