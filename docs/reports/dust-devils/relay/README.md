# Relay · automatic travel across cleared rooms

15 December 2026 · [Transfer plan](../../../dust_devils_transfer.md) · [Playable review](../review.html)

## What broke

An explored route could appear on the map and still stop partway through the walk. The earlier floor surveys walked to both ends of each passage explicitly. The atlas instead tried to reach the next room directly.

| Seed | Room scale | Stop on floor 1 | Repair |
|---|---|---|---|
| 2 | 110% and 150% | The player crossed the deck and stayed on the west cap. The lower room’s centre was occupied. | Walk to the surveyed landing inside the lower room. |
| 81 | 150% | A player standing across a large clearing could see an open route up the west stairs. The elevation pathfinder found no route from that position. | Walk to the foot on the ground grid, then check the route again. |
| 5 | 150% | A turn near a rock on the way to the boss left the player walking in place for the remainder of a 10,000-tick test. | Finish the turn at the planned corner when cutting it short would hit a solid object or deep water. |

[Original stops](stops.txt) use zero-based room and passage indices. The first two repairs are in [Game](../../../../src/core/Game.cpp). The third is in the [click movement controller](../../../../src/combat/Simulation.cpp). The last 0.04 units of a waypoint had previously been checked only against water. In the failed walk, the planned line at x = −83 cleared the rock. The player reached x = −82.999672 and could no longer advance along it.

Dust Devils at `ffc1a9f`, `main.js` lines 846–864, plans each map leg separately. Roughshod rechecks access as it goes. The destination fallback uses the same physical approaches as a manual crossing. It never issues a door interaction. Generation, player speed, collision sizes and the set of permitted routes are unchanged.

## Evidence

The [before and after survey](routes.tsv) covers seeds 2, 3, 5, 13, 14, 15, 38, 42, 81 and 879 across 186 generated floors on Linux. Room settings were 10 tiles at 75%, 14–18 at 110% and 20 at 150%. The diagnostic used the walk setup from [canyon_travel_tests.cpp](../../../../tests/canyon_travel_tests.cpp). It walked the public rooms, collected keys and paid for doors. Fights were cleared with debug commands and damage was disabled for this survey.

On a copy of each cleared floor, the diagnostic set the map destination to each public room in index order, starting at the boss room and ending there again. It advanced the actual Game controller until arrival or 10,000 ticks. It stopped the current floor at the first missed destination. The initial run stopped on four floors, so 18 of the scheduled arrivals were missing. The rerun reached **2,268 of 2,268** destinations across 5,760 passage legs in 2,725,301 ticks. This sample covers a sequence of destinations on each floor. It does not cover every ordered pair of rooms.

Three permanent cases in [canyon_floor](../../../../tests/canyon_floor_checks.hpp) set up the affected rooms directly at 150%. They check arrival, an idle controller, unchanged room clear count, no lost keys and unchanged locked doors. A key lying in the route can still be collected. The separate campaign replay uses ordinary combat and damage. The map round trip uses actual map input after reopening an earned save.

On the other 182 floors the number of arrivals and legs stayed the same. Relative to Glint, the completed sequences took two additional ticks on seed 2 at 75% on floor 6 and one on seed 81 at 150% on floor 4. The other 180 had identical total tick counts. The survey records arrival time only for successful walks.

The [Linux](linux.txt) and [Windows](win.txt) builds each passed nine focused tests. The three permanent cases took 502, 571 and 992 ticks respectively on both platforms. Relinking the Linux test with only `Simulation.cpp` from `54fa1fb5` reproduced the seed 5 failure. The first test draft required an unchanged key count. The route actually collected a loose key, so the checks now allow collection while guarding against lost keys and opened locks.

Seeds 2, 38, 42 and 81 replayed **24 floors and 171 fights** per platform with normal damage. On seeds 38, 42 and 81 the 767 recorded actor observations and 36 recording and replay floor summaries matched Glint per platform. The 30 separate fire checks include the campfire, which took one half-heart from the player and 10 HP from the spider. Lit and spent room fireplaces were both tested.

The [26 Windows capture pairs](captures.tsv) compare Relay to Glint on the same scenes. Three matched exactly. The largest mean absolute RGB difference across an entire image was 0.3764 on a 0–255 scale at the boundary river bank. The captures include moving effects and the development FPS readout. This checks for changes between Roughshod builds. The [Dust Devils comparisons](../review.html) and human visual review remain separate.

To repeat the permanent cases and the seed 2 campaign in a current Linux build, run

```sh
cmake --build build --target deathward_gds_tests
ctest --test-dir build -R '^canyon_(floor|six_floor_replay)$' --output-on-failure
```

## Try it

On Windows open `E:\Roughshod\canyon-transfer\relay\Play Route.cmd`. On Linux run the following from the repository root.

```sh
python3 scripts/canyon-review.py --root build/relay --short-dev --site route
```

Resume with **Esc**, press **M**, select **Bandit Bluff** and press **Enter**. Watch the climb and the deck crossing. Reopen the map, select **Entrance** and return via the one-way descent. This playable route uses seed 42. The three failure seeds are covered by the automated tests.

Each build has its own live saves. The Linux compatibility check correctly rejected a copy from Glint. Keep using the Glint executable for existing Glint runs. This revision changes movement and leaves the previous [visual comparisons](../glint/README.md) available for review.
