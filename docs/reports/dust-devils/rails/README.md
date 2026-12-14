# Rail yards in the canyon

[Compare the four repairs](compare.html) · [Transfer plan](../../../dust_devils_transfer.md) · [Earlier survey](../shells/README.md#two-additional-encounters-and-a-terrain-defect)

## Play the repaired yard

Run `python3 scripts/canyon-review.py 38-3-boss --short-dev` and press **Esc**. Look along the short bend to the right of the entrance and follow the cart around the bottom loop. The miner, decoys and passenger carts follow the same paths as the steel rails. For comparison, use `10-3-boss` for a yard that already fit. The launcher copies the save into a private directory. Both fights use equipment and health earned in the main game.

**Visual acceptance remains open.** Check the clearances and whether the gate frames look grounded. Shortening a yard pulls some gates away from the canyon rim. This is most obvious in the upper half of the [seed 57 overview](yard-57.png). Also check the pace of the boss fight on a shorter circuit.

## The defect

The earlier seed 10 fix kept the original cliff triangles intact during pit placement. It still projected a rectangular rail grid over the entire boss room. In four of the six rail encounters from seeds 1–64, tracks crossed the curved rim away from their gates. [The original measurements](../shells/initial-tracks.tsv) found 3,830 failing samples, including 1,200 on route centerlines. These include the same physical track traversed in both directions. The original seed 38 replay [failed the rail assertion](../shells/extras.txt) after recording a successful fight.

The [new placement](../../../../src/world/RailArena.cpp) first tries the original yard. It uses the [existing terrain intersection routine](../../../../src/world/CanyonAppearance.cpp) to trace five lines over each straight or curved segment at tie height. These follow the cart center, the steel rails at ±0.55 and the ends of the ties at ±0.77. Only the first and last 1.5 units of each route can enter rock. A collision makes the game refit the grid around its original center in steps of 2.5% of the original width and depth. The first passing footprint wins. This preserves the layout, route order, relative proportions and gate assignments. Destructible rocks and their drops now use the same inset origin as the tracks, pits and gates.

The change uses no random numbers. It retains the boss room dimensions, terrain, player movement, cart speed, damage, loot rules and original handling of rectangular arenas. Shorter paths do change travel times and can change the outcome of combat. The step size is an internal geometry search increment. No tuning value or save field was added. The existing room controls and exported settings still feed generation. Saved expeditions use the existing build identity check, so a save recorded with the previous executable needs that executable.

## Measured clearance

| Seed | Displayed floor | Room | Layout | Original width × depth | Fitted width × depth | Failing samples before → after |
| --- | ---: | ---: | ---: | --- | --- | ---: |
| 10 | 3 | 11 | 5225 | 32 × 36 | Unchanged | 0 → 0 |
| 19 | 3 | 12 | 5224 | 36 × 36 | 32.4 × 32.4 | 636 → 0 |
| 38 | 3 | 12 | 5224 | 40 × 32 | 36 × 28.8 | 438 → 0 |
| 44 | 4 | 12 | 5225 | 32 × 40 | Unchanged | 0 → 0 |
| 57 | 3 | 12 | 5228 | 36 × 32 | 28.8 × 25.6 | 1,173 → 0 |
| 58 | 4 | 12 | 5229 | 36 × 36 | 27.9 × 27.9 | 1,583 → 0 |

* The [initial population survey](survey.txt) regenerated 385 floors. The [new six-yard sample](survey.tsv) has no failures among 73,962 measurements. The earlier total was 83,532 because routes were longer. The seed totals and model selections matched the [earlier roster](../shells/initial-roster.tsv) byte for byte.
* The [permanent regression](../../../../tests/canyon_completion_checks.hpp) enters those six boss rooms without playing earlier fights. It checks every rock triangle and gain, pit collision and exposed pit height, track spacing from decorations, rock placement and route endpoints. It independently samples both ends of each tie and the center every 0.1 unit. It checks the restored snapshot against the original bytes. Compare [the original failures](before.txt) with the matching [Linux](linux-rails.txt) and [Windows](windows-rails.txt) reports. The ordinary and reversed routes use the same physical geometry.
* A [separate Linux diagnostic](layouts.cpp) applied all 15 authored layouts in each orientation to copies of those six basins. The [180 combinations](layouts.txt) covered 1,452 paths. It sampled seven offsets every 0.05 unit outside the openings. All 8,501,871 samples passed. Tested scale factors range from 75% to 100%. This is a geometry experiment. The game did not select all those encounters, and those forced combinations were not fought.
* The [18 matched Dust Devils cliff views](cliffs.txt) and camera settings retained their prior measurements. The rail yards are a Roughshod gameplay feature. [The yard gallery](compare.html) therefore compares native captures before and after the fix with the same seed, position, camera and view span. The camera is widened to 39 for those pictures, leaving the game's player zoom label unchanged. [Reconstruction checks](differences.txt) verify the original RGB values, and [the browser check](gallery.txt) exercised both controls at two sizes. For the two unchanged layouts, seed 44 matched every pixel and seed 10 differed by one level at one pixel. [Linux and Windows images](pixels.txt) differ by less than 0.343 levels per channel on average, with individual differences up to 45.
* These tests cover the reported seeds and chosen layouts. They are not exhaustive over all seeds or settings. Only the openings may contain raised samples. Some pit cells still lie under the original rim. The tests do not establish that every gate looks anchored in the cliff.

## Combat and walking

**Follow-up on 14 December.** The [projectile regression](../leaps/README.md#seed-15) explains the seed 15 divergence recorded below. The newer nine campaign summaries and actor records match across platforms. These earlier measurements remain here for comparison.

The test pilot previously kept shooting a closed iron hatch in seed 15, floor 7, room 2. Blocked damage adds opening delay in the [unchanged controller](../../../../src/combat/Hosts.cpp). After 30 seconds in a prolonged fight, the revised pilot now releases the trigger when its armored target is shut. The floor cleared with ordinary damage. The rail boss also has the same 36,000-update test allowance as the other long encounter. The prior 9,500-update allowance was too short on seed 38. Both limits belong to the recorder.

In the next Windows test, the floor 8 pilot [died crossing room 8](walk.txt) with a half-heart left. A projectile reached it in an already cleared room. The old assertion combined death and walking failure. They now have separate messages. Short waits failed. At one remaining health unit the pilot now predicts seven updates on a disposable copy. It can press the existing dodge control without cancelling the click. The replay uses only the recorded inputs. The game receives no health, movement, collision or weapon changes.

The [Linux runs](linux-additional.txt) and [Windows runs](windows-additional.txt) include the additional encounters. The previous seven summaries matched the earlier sample on [Linux](linux-previous.txt) and [Windows](windows-previous.txt). Each platform now has **nine complete campaigns, 54 floors, 657 public room visits and 388 fights**. Each replay matched its own recording. The two platforms produced different input histories on seed 15’s last floor. The first difference in [the actor observations](actor-differences.txt) appears in room 4, before the Windows dodge in room 8. Both platforms finished with one health unit. Linux finished with 174 coins and Windows with 173. The exact cause of the earlier divergence remains open. Over all nine runs, [Linux](cast-linux.tsv) logged 2,104 modeled appearances out of 2,155, and [Windows](cast-windows.tsv) logged 2,099 out of 2,150. Each saw 51 procedural appearances across 22 identities.

Both the [Linux suite](linux-suite.txt) and the [Windows suite](windows-suite.txt) with its [separate clearance test](windows-clearance.txt) passed 24 cases. The earlier interrupted batch runs were excluded from pass counts. The first Windows rebuild after the pilot change linked an old test object. Recompiling the test translation unit brought in the new code. The optional nest branch passed on [Linux](linux-hatch.txt) and [Windows](windows-hatch.txt). The repeated campfire and airborne dust traces matched the earlier native traces.

The [review launcher](../../../../scripts/canyon-review.py) has [161 starting points](launches.txt) in these two builds. The actual game reopened the repaired yard, an unchanged yard, the floor 7 boss and the mask on [Linux](linux-resume.txt) and [Windows](windows-resume.txt). Human review and full roster replacement remain open.

## Reproduce

From the repository root with a working graphical display, use one build for the test recorder and main game.

```bash
cmake -S . -B build
cmake --build build --parallel 6 --target deathward deathward_gds_tests deathward_rail_tests deathward_hornfel_tests deathward_rail_passenger_tests
ctest --test-dir build -R '^(authored_rails|hornfel_boss|rail_passengers|canyon_rail_clearance)$' --output-on-failure
build/deathward_gds_tests --canyon-rails build/rail-views
for seed in 38 15 10
do
  build/deathward_gds_tests --canyon-completion "$seed" "build/canyon-play-$seed" >"build/canyon-play-$seed.log" || exit 1
done
python3 scripts/canyon-review.py 38-3-boss --short-dev
```

With a Linux Makefiles build, run `bash docs/reports/dust-devils/shells/initial.sh` for the population survey and `bash docs/reports/dust-devils/rails/layouts.sh` for the controlled layout sweep. Both write to fresh directories under `build`.
