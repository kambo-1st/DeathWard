# Spur · faster stair and bridge detours

15 December 2026 · [Transfer plan](../../../dust_devils_transfer.md) · [Playable review](../review.html)

Open `E:\Roughshod\canyon-transfer\spur\Play Canyon.cmd` on Windows. To start on seed 42 with six rooms clear, open **Play Route.cmd**. On Linux run the following command at the repository root.

```sh
python3 scripts/canyon-review.py --root build/spur --short-dev --site route
```

Press **Esc**, then **M**. Select **Bandit Bluff** and press **Enter**. Try the return to **Entrance**. Watch the climb, bridge and drop. The timing case below uses seed 15 on floor eight. Keep earlier saves with their own executable.

## What changed

When the Dust Devils trail would run through a Roughshod obstacle, [the native pathfinder](../../../../src/world/CanyonCrossing.cpp) considers detours over the actual terrain. It used to sweep many long connections at 0.15-unit intervals, even when shorter routes would win. It now queues candidate connections in distance order and tests each one only while it can still reach an unsettled landing. A failed sweep leaves other approaches available.

Each search checks blocked landings once. Equal costs retain the original landing order, then the order in which the predecessors were reached. The queue can hold more entries than the old per-landing cost table. The height checks, one-way slide, physical walls, water and cover all use the same collision functions. There are no persistent caches, new settings or save fields.

## Measurements

Linux, seed 15, 20 tiles at 150%, eight floors. [Homing](../homing/README.md) is the baseline at `49228443`.

| What was timed | Homing | Spur |
|---|---:|---:|
| Slowest planning update on floor eight | 93.80 ms | 9.85 ms |
| Slowest planning update over all eight floors | 93.80 ms | 26.89 ms |
| Total controller time over 198,169 updates | 1,044 ms | 541 ms |

[Per-floor wall times](timing.tsv) come from separate runs of the instrumented controller. Filtering distant walls alone left an 87.83 ms peak. Spur uses deferred connection checks only. Floors one and four still exceeded a 16.7 ms frame budget. There is no general frame-rate guarantee.

For the [paired test](detours.tsv) both versions ran in one process on the same live floor-eight queries. Calls taking over 6 ms in the original ran six times with alternating order. Every returned waypoint matched byte for byte. The two slow searches took median thread CPU times of 190.52 and 149.58 ms under parallel load, falling to 6.47 and 6.70 ms. A [repeat under lighter load](repeat.tsv) measured 100.79 to 3.87 ms and 93.35 to 4.35 ms respectively. These timings isolate the native path function. The earlier table includes the survey search, validation and fallback in the controller.

## Checks

* The [detour test](../../../../tests/canyon_motion_checks.hpp) creates two equal routes, closes one approach, closes both and reopens them. The original implementation passed the fixture before the new build. Both rebuilt desktops ran it before the [pinned JavaScript comparison](../../../../scripts/canyon-motion-reference.mjs). Both outputs matched the [Linux](../homing/motion-linux.txt) and [Windows](../homing/motion-win.txt) reference reports, including all 25 waypoints and 839 movement samples.
* The [movement traces](traces.tsv) cover ten seeds at three sizes. A diagnostic copy of the cleared floor visited each public destination in order, then the exit. It used the original and new controllers separately, then the new game update loop. Every tick contributed the raw float bits of the player’s XYZ position and current click target, using zero for an absent target. Each column gives the resulting 64-bit rolling hash for that floor. The three runs matched on all 186 floors, 2,268 trips and 3,203,642 ticks. The survey skipped combat and disabled damage.
* [Linux](linux.txt) and [Windows](win.txt) each passed the 13 selected tests. Independent normal-damage replays covered seeds 2, 38, 42 and 81, totalling 24 floors and 171 fights per desktop. Both builds passed 30 checks of fire damage, reopened five recorded encounters and launched 13 private reviews. All 767 recorded actor observations and 36 exit rows for seeds 38, 42 and 81 matched Homing on each platform.

## Visual review

The [review page](../review.html) now derives the Windows path, Linux path and notes export from one build label. Previously the JSON still identified Glint. A [browser check](review.txt) at 1290 and 390 pixels opened all ten steps, loaded their screenshots, checked the launcher and comparison links and round-tripped the notes through a downloaded JSON file. The screenshots retain their original build credits. The test notes were synthetic.

The [26 Windows capture pairs](captures.tsv) compare the previous build with Spur. Seven matched exactly. The largest mean absolute RGB difference was 0.247 levels out of 255 at the boundary riverbank. The [26 current Linux and Windows pairs](desktops.tsv) differed by at most 0.559 levels on average per frame. Captures include the running counter and animated water. A capture’s displayed FPS can include setup and loading time. Measure responsiveness in play.

These are regression checks. For the source visuals see the [Dust Devils cliff and bank comparison](../bedrock/compare.html#shore), [stair contact](../footfall/compare.html), [character lighting](../glint/compare.html) and [quick minimap](../ink/compare.html). Human visual approval remains open.
