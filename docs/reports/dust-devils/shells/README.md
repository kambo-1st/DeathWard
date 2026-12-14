# The mask and the iron hatches

[Compare the images](compare.html) · [Transfer decisions](../../../dust_devils_transfer.md)

## Play a fight

Run `python3 scripts/canyon-review.py mask --short-dev` from the repository root and press **Esc**. Look left of the player. Follow the turquoise horns as you shoot the pursuer. When it splits, the coat wanders away and the mask follows you on a spider.

For an immediate look at the two targets, start with `parting`. For the armor test use `crank` and watch the stone on the lid. Blue means the plate is closed. Red means ordinary shots can hurt it. The smaller gold stones signal the coming volley.

| Seed | Displayed floor, room | Keys in order | What to watch |
| --- | --- | --- | --- |
| 2 | 6, 7 | `mask`, `sunder`, `parting`, `chase` | Follow the mask through the split, then follow the dark trail back to the spider. |
| 10 | 6, 2 | `cloak`, `twins` | Watch the split from the other side. |
| 13 | 5, 6 | `skitter` | The pursuing spider survives the coat. |
| 42 | 3, 8 | `crank`, `expose`, `salvo`, `latch`, `shut` | The iron lid lifts, fires three shots, then closes. The color follows vulnerability even after the volley. |
| 879 | 8, 7 | `copper` | The copper version has five ports and stays vulnerable. |
| 10 | 5, 5 | `roll`, `five`, `fanout` | A wheeled version roams, fires and takes a hit. |
| 3 | 4, 7 | `hover`, `levitate`, `midair` | The airborne lid opens in motion. Watch its shadow and the volley. |
| 42 | 3, 5 | `violet`, `curve` | Check the eagle’s violet warning against a white damage flash, then the homing shot. |

The launcher copies a recorded save into a private directory. Each key starts a fresh copy. The recording fixes the starting state. What happens after you resume depends on how you play. **Game Tuning → View** retains zoom, helper visibility and experiment export. No new gameplay or tuning values were introduced.

## What changes in play

* The [split controller](../../../../src/combat/BlackGlobin.cpp) produces independent actors. It does not reunite them. In seed 2, actor 20 is replaced at tick 236 by body 803 and pursuer 804. The parent and body share the cropped [Frontier coat](../../../../assets/enemies/western/README.md) and its full-size skeleton. The [Western cattle mask](../../../../assets/props/actor-models/manifest.json) moves from the neck to the thorax of Roughshod’s [existing Polyperfect spider](../../../../assets/animals/README.md). The spider is the animal exception to the Synty rule. The movement, damage-triggered births and trail still belong to the game.
* The [six armor controllers](../../../../assets/mechanics/hosts.mechanics) drive a Western crate, iron plate, clay pot and ore. The moving versions add spoked wheels. The heavy version raises a rock before its ground wave. [Host logic](../../../../src/combat/Hosts.cpp) determines the timing and fires the actual projectiles. A full event queue holds the charge until release. The ports show the size of the volley. They do not predict exact trajectories. Ordinary armor also has special damage exceptions, including burning.
* The first version put the blue or red stone on the front. It disappeared behind the housing when the enemy faced away. The stone now sits on top of the lid or boulder. [The shared transforms](../../../../src/render/CanyonEnemyProps.hpp) feed the color, shadow and visibility calculations. The cosmetic wheel rotation uses actor time and does not measure distance traveled. The old aim line is absent in canyon play. Helpers show the origin while the enemy is charging.
* The [previous eagle](../quills/violet.png) flashed white across the attack cue. The bird still flashes. The active cue retains violet for a homing shot and orange for an ordinary eagle or burrower. The body and cue share the same visibility fade. Midas keeps its gold treatment.

## Coverage

[The sample](samples.tsv) counts each actor or transformation once per fight, including spawned children and boss parts. It covers seven campaigns, 41 floors, 497 visits and 294 fights. Ready models rose from [1,550](../quills/README.md#coverage) to **1,570 of 1,599 observations** (98.2%). There are 29 procedural observations across 16 identities in [the audit](cast.tsv). A prepared model can be hidden or outside the view. Seven seeds cannot establish full roster coverage.

| Model | Internal identity | Observations |
| --- | --- | ---: |
| Coat with mask | 278.0 | 4 |
| Spider carrying mask | 279.0 | 4 |
| Empty coat | 280.0 | 4 |
| Iron hatch | 27.0 | 3 |
| Copper pot | 27.1 | 1 |
| Heavy stamp | 27.3 | 0 |
| Rolling iron hatch | 204.0 | 0 |
| Rolling copper pot | 247.0 | 2 |
| Floating hatch | 859.0 | 2 |

The heavy stamp and rolling iron hatch were absent from the seven complete runs. Their entries in the comparison gallery are controlled views. No encounter was inserted into a campaign.

### Wider room survey

I separately checked the starting roster of **385 generated floors** in seeds 1–64. These overlap six of the played seeds. The [seed totals](initial-seeds.tsv) cover 11,330 initial actors. Of those, 287 across 49 identities had no model selection. [The list](initial-roster.tsv) gives a seed, displayed floor, room and actor for each identity. The two most frequent gaps were Gurgle (32) and Splasher (24). Thirty-six procedural identities were absent from the seven recordings. Three others appeared only during play, bringing the two samples together to **52 known identities**.

The [Linux probe](initial.cpp) uses the normal game startup and the expedition’s room count and population. It bypasses fights and sets the clear and exit flags to obtain the next floor. It checks actor selection, without loading a mesh or proving it draws. It cannot count mid-fight summons, later inventory effects or every possible configuration. Repeat with `bash docs/reports/dust-devils/shells/initial.sh` from the repository root after building `deathward_gds_tests` using Linux Makefiles. The [aggregation script](initial.py) writes to the new temporary run directory in `build`.

### Two additional encounters and a terrain defect

**Follow-up.** The [rail report](../rails/README.md) covers the repairs, the full replays and the change to the test player. The measurements below describe the earlier build.

On displayed floor 3, seed 15 room 6 has [the heavy stamp](stamp.png) and seed 38 room 5 has [the rolling iron hatch](wheels.png). Both appeared in normal play. The [extra Linux records](extras.txt) stop short of complete campaigns and do not enter the seven-run sample.

* In seed 15 the bot stopped moving in [room 2 on floor 7](late.png). It retained five health units. The exposed line of sight to the iron hatch did not produce damage. Extending the fight from 9,500 to 15,000 updates did not clear it. A second, nonessential stone eye was still alive behind cover. The replay matched the stalled state. This does not establish a player soft lock.
* In seed 38 the bot exceeded its usual 9,500-update allowance at the floor 3 boss. It cleared the fight with a larger allowance and ordinary damage. The replay failed the [existing terrain check](../../../../tests/canyon_completion_checks.hpp) for a rail buried away from an entrance. A separate diagnostic printed every offending point in place of stopping, then replayed up to that exit. Its [yard view](yard.png) and [samples](track-samples.txt) document the defect. The terrain and reference heights matched at all 798 raised samples. Of these, 438 lie beyond the permitted opening, including 138 on the centerline. The failing assertion remains enabled in the game tests.

The [wider survey](survey.txt) found [six rail yards](initial-tracks.tsv). Seeds 10 and 44 passed. **Seeds 19, 38, 57 and 58 have buried track.** Each path is sampled every 0.1 unit at the center and both sides of a tie (±0.77). A sample fails when terrain height exceeds 0.05 at least 1.5 units along the path from either end. Counts include routes traversed in both directions. The original rectangular layout extends outside the irregular basin. Fit the yard inside the open ground while retaining the authored routes, visual and collision geometry, and the original cliff mesh.

## Visual checks

The [gallery](compare.html) starts with 19 earned combat checkpoints and one repeated eagle checkpoint. Each pair uses the same Roughshod room, actor, camera and tick. The last nine pairs use the [original Dust Devils renderer](../../../../scripts/canyon-actors-reference.mjs) from `ffc1a9f`, at matching world positions and camera settings. The split family uses the pursuer as its size reference. The six armor variants use the ranged reference.

The coat with its mask matches the 2.01293-unit standing height and 0.000286-unit sole clearance. Removing the mask leaves the shortened figure at its inherited scale. During the original walking clip, measured sole displacement ranged from −0.0211 to +0.0158 world units on a flat floor. The static sole check is separate. The spider and six armored bodies use combined silhouette area across eight directions. See the [calibration](calibration.txt), [Linux measurements](linux-metrics.md) and [Windows measurements](windows-metrics.md).

The eagle comparison at tick 410 shows 170 pixels with a channel change greater than seven levels, confined to the stone. The surrounding glow makes smaller differences. The entire frame at tick 421 matches the earlier recovery image. [Frame measurements](images.txt) include the cross-platform comparisons.

**Visual acceptance remains open.** Check the split while moving, the red and blue stones from the back and the small gold lights in shadow. The art and animation are Roughshod adaptations. Matching projected area does not imply matching shapes, heights or every angle.

## Regression checks

* The [initial Linux suite](linux-initial.txt) passed 41 of 42. The [initial Windows suite](windows-initial.txt) passed 40 of 42. The regular armor test also [failed before the transfer](baseline.txt) at `e20c8aa9`. Actor 55’s first tick was also its seven-frame cooldown check. Two blocked hits accrued one delay and that check spent it immediately. The revised test verifies aggregation, that consumption and the next tick without consumption. Both configuration tests now close the input stream before rewriting or removing temporary files. The [Linux rerun](linux-suite.txt) passed both cases. The [full Windows rerun](windows-suite.txt) passed all 42 selected tests. Neither correction changed combat.
* [Linux](linux-actors.txt) and [Windows](windows-actors.txt) check 576 additional states including camera and shadow bounds, armor changes, delayed shots, mask attachment and optional guides. The [96 native angle crops](directions.png) show eight orientations, idle then charging, for the six armored variants in table order. [Color counts](directions.txt) are a secondary check of the central area. Matching colors on the copper lid can also contribute.
* [The seven complete recordings](linux-replays.txt) and their [Windows counterparts](windows-replays.txt) matched the previous summaries. The [19 new checkpoints](scenes.txt) retained the same actor IDs and controller states, including release flags. [Replay checks](replay-checks.txt) compare the identity and tick of every recorded appearance. The optional nest branch also passed on [Linux](linux-hatch.txt) and [Windows](windows-hatch.txt).
* All 19 new saves and `violet` reopened in the actual game on [Linux](linux-resume.txt) and [Windows](windows-resume.txt). [Build and asset checks](builds.txt) include all [148 launcher keys](launches.txt), using each desktop’s own builds and saves.
* [The gallery check](gallery.txt) opened 29 pairs at two window sizes. For each combat pair the full new frame sits under a transparent layer containing the changed old pixels. [The comparison tool](../../../../scripts/canyon-combat-diffs.py) verifies the reconstructed original RGB channels exactly and records [frame hashes](differences.txt). This keeps two copies of unchanged terrain out of the report.
* [The 18 cliff views](cliffs.txt) retained their previous measurements. The [particle, visibility and pose checks](visibility.txt) passed. The previous 100 reference sets and native masks remained identical. The largest mean absolute channel difference in the 29 [Linux and Windows pairs](images.txt) was below 0.298 on a 0–255 scale. Individual pixels differ. The campfire and airborne dust traces matched the earlier native traces.

During calibration, a temporary Linux probe linked a stale map object after a renderer layout change. It crashed on the minimap. Recompiling the matching translation units corrected it. Interrupted Linux sessions were restarted and only finished checks are counted.

## Reproduce

Build from the repository root with a working graphical display. Use the same build to record and play the saves. The source comparison uses the sibling Dust Devils checkout with Node.js 20 or newer, Three.js, Playwright and Chromium. Python measurements use NumPy and Pillow.

```bash
cmake -S . -B build
cmake --build build --parallel 6 --target deathward deathward_gds_tests deathward_black_globin_tests deathward_host_tests deathward_hard_host_tests
ctest --test-dir build -R '^(black_globin_family|hosts|hard_host)$' --verbose
build/deathward_gds_tests --canyon-actors build/shell-cast &&
node scripts/canyon-actors-reference.mjs build/shell-cast ../test-isaac &&
python3 scripts/canyon-actor-metrics.py build/shell-cast

for seed in 5 10 42 13 3 2 879
do
  build/deathward_gds_tests --canyon-completion "$seed" "build/canyon-play-$seed" >"build/canyon-play-$seed.log" || exit 1
done
build/deathward_gds_tests --canyon-hatch build/canyon-play-10
python3 scripts/canyon-cast-audit.py build/shell-audit build/canyon-play-{5,10,42,13,3,2,879}.log
build/deathward_gds_tests --canyon-camp build/canyon-play-camp
build/deathward_gds_tests --canyon-dust build/canyon-play-air
python3 scripts/canyon-review.py --list
```
