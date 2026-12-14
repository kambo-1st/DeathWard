# Generated cliffs and stair forks

14 December 2026 · [Compare 22 views](compare.html) · [Ten review steps](../review.html) · [Transfer decisions](../../../dust_devils_transfer.md)

## Play the bend

On this Windows machine, double-click `%LOCALAPPDATA%\Roughshod\canyon-transfer\summit\Play Canyon.cmd`. The game is `cmake\Release\deathward.exe` inside that directory. It uses a separate `review.save`. The previous Outpost executable and saves are still in `..\outpost`.

On Linux, use `./build/deathward --canyon-expedition --seed 42 --short-dev --save "$PWD/build/summit-review.save"`. [Tuning and save instructions](../../../short_development_mode.md#generated-cliffs-and-stair-forks).

Walk beneath the deck, clear the room and turn west towards the stairs. Look at the inside of the bend, the top edge of the cliff and where the stair joins the road. Cross overhead and descend on the opposite side. Compare 110% and 111% using **Apply & rebuild floor**. Try nominal 10 tiles at 75% for a tight fork. Check the same path on the quick map. Human review remains open.

## What changed

The earlier generated-floor check used a straight approach in both engines. That assumption hid a real discrepancy. Dust Devils at `ffc1a9f` builds an approach around the last point on the public side road still on the room side of the foot. A missing side road leaves a direct approach. Roughshod now uses those samples for its terrain cuts and the route shown on the map. A detached mine leaves no public road to follow. The retained wagon tracks, ground material and room controls are unchanged.

A second issue affected the order in which the distance field sees the cuts. Dust Devils' `trail.js` interleaves each room with its outgoing roads, then adds lookouts and finally the crossing. The running minimum affects which distant ellipses its field can skip. [Reversing only the approach order](order-test.txt) changed 12 field samples on seed 72. Passage IDs still start with the underpass, stairs, deck and descent. A separate list preserves survey order without renumbering them.

The old straight-line inside point could then fall on a bank on the corrected bend. The lower approach now chooses a point on the surveyed trail inside the encounter threshold and clear of the seal. The elevation pathfinder also considers centreline samples. Every edge retains the existing directed collision checks. There is no teleport or relaxation of the one-way drop.

## Measurements

The test starts the main game, rebuilds the floor with the actual controls and captures its terrain and [camera inputs](views.json). The comparison reads the original JavaScript from the sibling repository at `ffc1a9f`. It uses Roughshod's generated graph, dimensions, room positions and bend parameters. It builds its own room and road clearings, applies the original stair branch from `buildCrossing()`, and runs Dust Devils' field, basin, mesa and lighting code. Neither native vertices nor the native stair choice are supplied to the reference.

| Measurement | Linux | Windows |
| --- | ---: | ---: |
| Matched views | 36 / 36 | 36 / 36 |
| Complete vertex comparisons in both directions | 20 / 20 | 20 / 20 |
| Minimum rock-mask intersection over union | 99.991329% | 99.991329% |
| Maximum vertex distance in world units | 0.00002291 | 0.00002291 |
| Highest mean absolute RGB error out of 255 | 0.432 | 0.368 |
| Highest 99th percentile RGB error | 7 | 6 |

[Linux](linux-metrics.txt) · [Windows](windows-metrics.txt) · [Initial comparison](original-metrics.txt) · [Previous terrain against corrected reference](before-metrics.txt) · [Failure log](initial.txt)

* The [initial comparison](original-metrics.txt) found a vertex difference of 0.12341560 on seed 72 despite the mask passing. With the corrected source fork, the previous terrain missed the limits on 12 views and nine meshes. On seed 42, nine rooms at 110%, rock overlap rose from 98.069875% to 99.995716%. Seed 72 now measures 0.00000429 at the worst vertex.
* The original limits are rock overlap of at least 99.99%, vertex distance at most 0.00005, mean absolute RGB error at most 1 and 99th percentile at most 8. The colour comparison omits three pixels at the sand boundary. The rock masks cover the entire image. Different triangle splits and vertex multiplicities are allowed. The plateau dressing check still compares the original two-mesa fixture.
* The new nine surveys cover room counts 9 through 15, 75%, 110%, 111%, 150%, Automatic, fixed minimum and maximum spans and the case with both mines. Two cameras inspect each survey. The other 18 views comprise the original 14 fixed views and four generated lookout and bend views. The [gallery](compare.html) shows the generated views. Use [the earlier gallery](../cliffs/compare.html) for the fixed comparisons.
* This measures cliff rendering for the stated inputs. The ground, shadows, vegetation assets, actors, weather and selected gameplay systems have their own treatment. Numerical agreement within the listed tolerances does not establish a pixel-identical final game or equivalence for every possible seed.

## Gameplay checks

[Linux](linux-suite.txt) and [Windows](windows-suite.txt) passed 28 selected tests each. The first builds with the new geometry failed three of those tests on both systems. The [40 generated floors](sweep.txt) now include the previously rejected seed 9 landing at 111%. The [90 walked floors](travel.txt) cover 2,019 crossings including the previous failures at 75% on seeds 13 and 42. The walk test skips combat. Separate [map](map-metrics.txt) and [dressing](dressing-metrics.txt) comparisons passed on Linux. The [gallery check](gallery.txt) exercised the image selectors and review page at two viewport sizes.

Both platforms recorded and replayed the same [17 campaigns](campaigns.txt) with 103 floors, 1,253 public room visits and 740 fights. They include both previously blocked clicks on seeds 38 and 83. The [comparison](replays.tsv) covers floor summaries, 4,051 actor observations, input choices and preview events. The totals count each campaign once. Each platform checks its own replay. The cross-platform comparison uses logged events and checkpoint state, so it cannot establish bitwise equality of all simulation state.

The original automated player's timing changed when it entered rooms from a different angle. On seeds 5, 42, 43 and 879 its first choices could lead to death or a timeout. The test planner tried one or both strafe directions on disposable copies in seven fights. The accepted commands still had to clear each actual fight and replay it, without extra lives, increased time, health or damage. This measures reachability under those inputs. It cannot establish difficulty or a general win rate.

### Why seed 15 changed

The earlier Linux and Windows recordings disagreed on floor three. At tick 16,581 the roaming enemy numbered 22 picked destinations one float step apart on the Z axis. The first difference in recorded velocity followed at 16,619. By tick 17,424 the automated player chose different movement. The previous Windows run missed the fourth-floor encounter saved as `lastcast`.

The canyon controller still draws the same random angle. It now evaluates sine and cosine in double precision before rounding to the existing float direction. Other modes keep their previous rotation code. Floor three took 30,275 commands on Linux and 30,552 on Windows before the change. Both now take 30,552 and capture `lastcast` at tick 473. See [the trace](seed-15.txt). The other 16 Linux campaign summaries were unchanged. A new cliff capture differed from the previous Linux capture in one colour channel by one level at one pixel on the east view of seed 255. The masks, vertices and reported metrics were unchanged.

### Play a recorded moment

The earlier Outpost and Survey builds keep their original saves. Summit has a new recording for every [preview key](../outpost/launches.txt). The actual game constructor opened private copies of all 292 files on each platform. Room, health and remaining threats [matched for every key](restored.txt). A separate [Windows executable check](windows-resume.txt) started fresh, reloaded and opened three fights. Those four resumed saves retained their hashes after closing while paused.

Try `15-4-lastcast` for the fourth-floor encounter or `10-2-launch` to watch [the nest release its spider](nest.txt). On Linux run `python3 scripts/canyon-review.py 15-4-lastcast --short-dev --root build/summit`. In Windows PowerShell run

```powershell
py -3 scripts/canyon-review.py 15-4-lastcast --short-dev --root "$env:LOCALAPPDATA\Roughshod\canyon-transfer\summit"
```

Press **Esc** to continue. Each launch uses a separate copy.

## Reproduce

From the repository root with the desktop dependencies and `../test-isaac` available, run

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target deathward deathward_gds_tests deathward_canyon_travel_tests -j4
build/deathward_gds_tests --cliff-floor-audit build/survey-repeat
node scripts/canyon-cliff-reference.mjs build/survey-repeat ../test-isaac
python3 scripts/canyon-cliff-metrics.py build/survey-repeat
build/deathward_gds_tests --canyon-floor-sweep
build/deathward_canyon_travel_tests
build/deathward_gds_tests --canyon-completion 42
```

The existing `--cliff-audit` still produces the shorter comparison. Regenerate the capture manifest when changing game versions so the reference has the public road endpoints and grid coordinates.

To check the saved moments, use an empty output directory on each platform. The following commands show the Linux layout. On Windows run the corresponding Release test binary and keep the same relative directories. Capture its output as UTF-8 or PowerShell UTF-16.

```sh
run=build/survey-runs
mkdir -p "$run"
for seed in 1 2 3 5 10 13 14 15 38 41 42 43 69 81 82 83 879
do
  build/deathward_gds_tests --canyon-completion "$seed" "$run/canyon-play-$seed" > "$run/canyon-play-$seed.log" || exit 1
done
build/deathward_gds_tests --canyon-hatch "$run/canyon-play-10"
build/deathward_gds_tests --canyon-camp "$run/canyon-play-camp"
build/deathward_gds_tests --canyon-dust "$run/canyon-play-air"
build/deathward_gds_tests --canyon-checkpoints "$run" docs/reports/dust-devils/outpost/launches.txt > "$run/reopen.log"
```

Once both directories are accessible, run `python3 docs/reports/dust-devils/survey/verify.py build/summit /mnt/c/Users/bohus/AppData/Local/Roughshod/canyon-transfer/summit` for the local builds or supply the two new directories. The script checks the named files and compares the two sets of logs.
