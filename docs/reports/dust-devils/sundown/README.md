# Sundown · Reading the boar’s attack

15 December 2026 · [Compare six moments in the fight](compare.html) · [Canyon playtest](../review.html) · [Transfer decisions](../../../dust_devils_transfer.md)

## Try it

Open `E:\Roughshod\canyon-transfer\sundown\Play Guardian.cmd` on Windows. The checkpoint starts at the beginning of the [recorded fight](guardian.png) on the first floor of seed 42. Press **Esc** to resume. On Linux use the following command.

```sh
python3 scripts/canyon-review.py --root build/sundown --short-dev --site guardian
```

Watch the boar turn toward the player and dip its head. Try dodging the volley. For a second pass enable **Game Tuning → View → Helper guides** and apply the change. The gold circle should return. The white flash is the boar taking damage. The next visual decision is whether the motion and warning sound give enough notice during a fight, especially when hits interrupt the view.

## Why the circle appeared

The [boar controller](../../../../src/combat/Monstro.cpp) keeps the generic windup state for the whole attack. Its warning sound starts on selection. The attack lasts 66 controller frames at 30 Hz and releases the volley at frame 21. The circle stayed visible during all 45 frames of recovery. It outlined the boar, even though its shots travel toward the player.

The [renderer](../../../../src/render/Renderer.cpp) now lets Visual Helpers control that circle while the [existing boar animation](../../../../src/render/EnemyModels.hpp) plays in the canyon. If the boar model, idle or attack clip is unavailable, the warning remains. Other encounters, the ordinary booth mode, attack sounds, motion, damage, shot timing and saved settings retain their existing rules.

## Checks

The [build fingerprints and scan results](release.txt) identify the two executables. Earlier review folders keep their matching executables and saves.

The first volley began on simulation tick 96. There were no hostile shots on tick 136. All 13 appeared on tick 138, with eight still active on tick 166 and two on tick 226. The timeline matched on both desktops. Three normal-damage campaigns on seeds 38, 42 and 81 covered 18 floors and 128 fights. All 767 recorded actor observations and the floor summaries matched Compass on the same platform.

| Pixels changed by the generic warning | Linux guides off | Windows guides off | Linux guides on | Windows guides on |
| --- | ---: | ---: | ---: | ---: |
| Frame 10, windup | 0 | 0 | 3,173 | 2,117 |
| Frame 35, recovery | 0 | 0 | 2,795 | 1,845 |

With guides off, 703 to 925 pixels per Linux frame changed by more than four levels in a colour channel. All were inside the comparison window. With guides on, one pixel changed by one level during windup and the recovery frame matched exactly. The desktop builds differ slightly. Their mean absolute channel differences across the full images ranged from 0.1253 to 0.1468 out of 255.

* The [campaign test](../../../../tests/canyon_completion_checks.hpp) follows the first live volley from selection through recovery. Its [timeline](timing.txt) includes the last controller frame before release and all 13 hostile shots on release. The fight continues to a normal reward and exit.
* The [actor test](../../../../tests/canyon_actor_checks.hpp) draws the same boar pose twice, with and without the generic warning state. The animation uses the controller frame in both draws. With helpers disabled, the two images must match. With helpers enabled, the circle must be visible in both windup and recovery. The test also checks an unloaded model and a switch out of canyon presentation.
* [Full-frame differences](frames.tsv) use absolute channel differences on the 1280 × 800 captures. The first four measurement columns compare Linux before and after the change. The last column compares the two updated desktops. The [viewer](compare.html) uses the same unscaled 544 × 288 region on every frame, starting at pixel 520,198. The earlier capture runs Compass production code with the same extra capture calls as Sundown. This keeps camera updates and renderer history matched. The [older single shot](../compass/guardian.png) is provided for context. Roughshod owns this actor and combat sequence.
* [Linux](linux.txt) and [Windows](win.txt) record the canyon suites, fire contact checks, scene launches and original save checks. [Linux replays](linux-replay.txt) and [Windows replays](win-replay.txt) compare actor observations and floor summaries with Compass. The [Linux booth](linux-gds.txt) and [Windows booth](win-gds.txt) checks exercise the separate GDS mode. The [four river and fire launchers](four.txt) share the Windows game executable.

## Reproduce

Build `deathward_gds_tests`. Run `--canyon-actors` for the controlled render pairs. Run `--canyon-completion 42 OUTPUT` for the live volley. The actor check needs a graphics context. Use separate output folders for each platform and build.

For the [capture script](capture.mjs), place the earlier Linux recording under `before` and the updated recordings under `linux-moments/canyon-play-42` and `win-moments/canyon-play-42`. From the repository root run `node docs/reports/dust-devils/sundown/capture.mjs OUTPUT_ROOT`. The script uses the Playwright installation in the adjacent Dust Devils checkout.
