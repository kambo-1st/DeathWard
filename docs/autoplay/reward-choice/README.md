# First offer versus scored rewards

The [experiment](experiment.json) uses the same [two-offer preset](choices.json) for both players. A presses 1. B scores the revealed items and can press 1 or 2. Both players shop using the same rules. No manual input, retries or balance changes enter the comparison.

**Follow-up.** The [rerun on all 11 affected seeds](../floors/README.md) resolved the 40 incomplete attempts. The original measurements below and their input recordings remain unchanged.

## Result on 19 December 2026

**Scoring produced two extra clears in 600 pairs.** The estimated difference is +0.33 percentage points with an exploratory 95% interval of −1.17 to +1.83 points, resampling whole worlds. The evidence supports keeping the current game balance while improving the simulated player. Human calibration is deferred.

| Synthetic player | Pairs | Menu reached | Different picks | A clears | B clears | A alone cleared | B alone cleared |
|---|---:|---:|---:|---:|---:|---:|---:|
| Beginner | 200 | 105 | 60 | 154 | 153 | 9 | 8 |
| Average | 200 | 111 | 61 | 184 | 187 | 1 | 4 |
| Expert | 200 | 112 | 62 | 190 | 190 | 1 | 1 |
| Total | 600 | 328 | 183 | 528 | 530 | 11 | 13 |

Both sides recorded 51 deaths and 11 route stalls. A timed out 10 times and B timed out 8 times. All 600 pairs matched up to the decision or through the entire trace. The 272 pairs that never opened the menu include 19 deaths on each side. All remain in the denominator.

In the 183 pairs where the picks differed, A cleared 160 and B cleared 162 across 72 worlds. The estimated difference in this subset is +1.09 points with an interval of −3.78 to +6.18. Mean health lost was 2.83 versus 2.91 half-hearts and mean combat time was 76.58 versus 76.52 seconds. In the 149 pairs where both finished after different choices, A averaged 78.66 seconds of fighting and B averaged 79.26. See the [audit](audit/audit.json).

**Review Rail Spike first.** B picked it over the first offer in 39 pairs on 15 worlds. Only A cleared in seven of those pairs and only B cleared in one. B lost 1.08 extra half-hearts on average. Inspect pair 32 for a specific example. These are associations with the bot's decision, with different opposing items and situations. Test the scoring rule before considering any change to the weapon.

## What to inspect

The attached [world rankings](audit/worlds.csv) count both A and B. When they never disagree, their outcomes repeat the same play. For example, four deaths in six attempts may represent two distinct players dying once each. Check the [issue list](audit/issues.csv) before attributing a low completion rate to enemies. The [upgrade breakdown](audit/upgrades.csv) groups by B's first different pick. Opposing offers, environments and player builds vary, so these rows cannot establish the intrinsic strength of an item.

### Navigation and combat observations

Of the 1,200 attempts, 1,058 cleared, 102 ended in death, 22 stalled and 18 timed out. Stalls or timeouts affected 22 pairs across 11 worlds. Three stair cases account for 18 of 22 stalled attempts. All three profiles stalled on both sides on those layouts. Six timeouts occurred while damaging a boss, six while following a trail, four while approaching a reward and two while shooting without damage in the final 15 seconds.

For combat review start with **20674967**, **33604368**, **95078252**, **80777833** and **50781316**. Each had four deaths in six starts, including two at the boss, with no stalls or timeouts. They are high-mortality examples in this sample. The profiles are synthetic and the sample per world is small.

These are diagnoses from the frozen controller. Separate instrumented replays reproduced the input traces byte for byte. The observations did not feed decisions.

| World | Pair | Observation | Follow-up test |
|---|---:|---|---|
| 60037289 | 35 | The route to the far stair landing was empty. Walking first to the near landing produced two waypoints and the route from there to the far landing produced one. | Follow the near approach before asking for the far side. |
| 97980548 and 43046510 | 199 and 396 | The same two-part path was available at two more stair stalls. On 97980548 all profiles stopped in room 1 before fighting. | Keep these as regressions across profiles. |
| 18029750 | 218 | Neither landing had a path from the final position. A path existed from the near landing to the far side. | Test backing up to the last reachable point before approaching the stairs. |
| 72300275 | 140 | The treasure goal was blocked for the player body. It had no path and the bot kept trying to reach the reward from over 12 units away. | Test a reachable interaction position near the reward. |
| 29123219 | 338 | The player stayed near the shop despite a three-waypoint exit path. | Compare the local movement and paid-contact avoidance decisions with route progress. |
| 33748096 | 30 | In room 6 the final 900 ticks had 29 shots, zero damage and one player position. At ticks 9,725 and 9,756 zero-width sight was clear to an enemy 5.22 units away. The next terrain sweep for both radius-0.14 bullets hit cover after about 1.74 units. | Test projectile-width clearance and reposition after repeated misses. |
| 52623463 | 16 and 18 | A was still damaging the boss when the timer expired. The 120 seconds include travel since the last encounter clear. | Separate time spent traveling from time spent fighting before changing combat balance. |

### Reproduction

See the [runner instructions](../../autoplay_balance_plan.md#isolating-reward-decisions). On Windows open `E:\Roughshod\canyon-transfer\autoplay\strategy`. **Open Report.cmd** opens the offline comparison. **Browse All.cmd** opens the replay browser. **Replay Stair Stall.cmd**, **Replay Blocked Shots.cmd** and **Replay Different Choices.cmd** select pairs 199, 30 and 32. Tab restarts the other side. Right skips five seconds and Up increases playback speed. **Run Sample Headless.cmd** runs the two control worlds locally at low priority.

The build and verification logs are in `E:\Roughshod\canyon-transfer\checks\autoplay\strategy`. The control worlds are separate from the sample. Both strategies agreed on world 42. On world 7 they chose different items at tick 593. Windows and Linux reproduced the controls' outcomes, ticks, combat times, shot counts, health lost, spending and choice counts.

The four-worker Linux run took 17 minutes 16 seconds. The independent audit checked both profiles, pre-choice inputs, recorded grants and 7,910 room records. All 86 headless replays covering both sides of every differing outcome, stall and timeout matched. No technical or comparison validation failure occurred. The browser check covered profile, world, split, menu, outcome and issue filters and a narrow viewport. The screenshot is `E:\Roughshod\canyon-transfer\checks\autoplay\strategy\report.png`.

The Windows build verified the archived inputs headlessly through the final ticks of pairs 199 A, 30 A and 32 B. The playback warning about a different build is expected for a Linux recording played on Windows. The Windows shortcuts were checked by echoing their commands. The graphical control test ran on a separate Linux virtual display.
